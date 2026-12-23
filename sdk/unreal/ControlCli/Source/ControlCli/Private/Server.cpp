// TCP 13100 — 줄 단위로 받아 차례로 돌리고, 답은 다 나갈 때까지 프레임마다 이어 보낸다
#include "Server.h"

#include "Commands.h"
#include "Common/TcpSocketBuilder.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Nodes.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Records.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "SocketSubsystem.h"
#include "Sockets.h"
#include "State.h"

namespace ControlCli
{
	static constexpr int32 DefaultPort = 13100;

	static void Destroy(FSocket* S)
	{
		S->Close();
		ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->DestroySocket(S);
	}

	FString Print(const FJson& R)
	{
		FString Out;
		FJsonSerializer::Serialize(R.ToSharedRef(), TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Out));
		return Out;
	}

	FServer::FServer()
	{
		// 실행 인자 --control-cli-port=<n>. 없거나 1~65535 가 아니면 13100
		int32 Port = DefaultPort;
		if (!FParse::Value(FCommandLine::Get(), TEXT("-control-cli-port="), Port) || Port < 1 || Port > 65535) Port = DefaultPort;
		Listen(Port);
		FString Address;
		GConfig->GetString(TEXT("ControlCli"), TEXT("Relay"), Address, GGameIni);
		if (!Address.TrimStartAndEnd().IsEmpty()) Relay = MakeShared<FRelay>(Address.TrimStartAndEnd(), Port == DefaultPort ? 0 : Port, [this](FString Line, FRelay::FReply Reply) { Queue.Add({ INDEX_NONE, MoveTemp(Line), MoveTemp(Reply) }); });
	}

	FServer::~FServer()
	{
		Close();
	}

	void FServer::Listen(int32 Port)
	{
		const FIPv4Endpoint At(FIPv4Address::InternalLoopback, Port);
		// 엔진의 AsReusable 은 SO_REUSEPORT 까지 켜서 둘째 게임이 같은 포트를 조용히 나눠 갖는다. 먼저 걸어 보고 받는 쪽이 있으면 열지 않는다
		bool bTaken = false;
		if (FSocket* Probe = FTcpSocketBuilder(TEXT("ControlCliProbe")).AsBlocking().Build())
		{
			bTaken = Probe->Connect(*At.ToInternetAddr());
			Destroy(Probe);
		}
		if (!bTaken) Listener = FTcpSocketBuilder(TEXT("ControlCli")).AsNonBlocking().AsReusable().BoundToEndpoint(At).Listening(8).Build();
		if (Listener)
		{
			UE_LOG(LogControlCli, Display, TEXT("[ControlCli] 127.0.0.1:%d 에서 명령을 받습니다"), Port);
		}
		else
		{
			UE_LOG(LogControlCli, Warning, TEXT("[ControlCli] 127.0.0.1:%d 를 열지 못했습니다 — 같은 PC 의 다른 클라이언트는 --control-cli-port=<n> 으로 띄웁니다"), Port);
		}
	}

	void FServer::Close()
	{
		Relay.Reset();
		Queue.Empty();
		for (const FPeer& P : Peers) Destroy(P.Socket);
		Peers.Empty();
		if (Listener) Destroy(Listener);
		Listener = nullptr;
	}

	void FServer::Tick()
	{
		if (!Listener && !Relay) return;
		bool bPending = false;
		while (Listener && Listener->HasPendingConnection(bPending) && bPending)
		{
			FSocket* S = Listener->Accept(TEXT("ControlCliPeer"));
			if (!S) break;
			S->SetNonBlocking(true);
			Peers.Add({ ++LastId, S });
		}
		for (int32 i = Peers.Num() - 1; i >= 0; --i)
		{
			if (Read(Peers[i])) continue;
			Destroy(Peers[i].Socket);
			Peers.RemoveAt(i);
		}
		if (Relay) Relay->Tick();
		KeepReachable();
		TickLevels();
		TickRecords();
		Run();
		for (int32 i = Peers.Num() - 1; i >= 0; --i)
		{
			FPeer& P = Peers[i];
			const bool bWaiting = P.Out.Num() > 0 || Queue.ContainsByPredicate([&P](const FItem& X) { return X.Peer == P.Id; });
			if (Write(P) && !(P.bEnded && !bWaiting)) continue;
			Destroy(P.Socket);
			Peers.RemoveAt(i);
		}
	}

	// 받은 줄을 줄 세운다. 바로 끊어야 하는 상대면 false
	bool FServer::Read(FPeer& P)
	{
		uint8 Buffer[16384];
		int32 Count = 0;
		while (!P.bEnded)
		{
			P.bEnded = !P.Socket->Recv(Buffer, sizeof(Buffer), Count);
			if (Count <= 0) break;
			P.In.Append(Buffer, Count);
		}
		int32 End;
		while (P.In.Find('\n', End))
		{
			const FUTF8ToTCHAR Text(reinterpret_cast<const ANSICHAR*>(P.In.GetData()), End);
			FString Line = FString::ConstructFromPtrSize(Text.Get(), Text.Length()).TrimStartAndEnd();
			P.In.RemoveAt(0, End + 1);
			// 명령은 늘 { 로 시작하는 JSON 한 줄이다. 이 컴퓨터 브라우저에서 연 사이트가 이 포트로 HTTP 요청을 보내면
			// 요청 줄 · 머리 줄 뒤에 본문 줄이 명령으로 읽힌다. 다른 글자로 시작하는 줄이 오면 답하지 않고 끊는다
			if (!Line.StartsWith(TEXT("{"))) return false;
			Queue.Add({ P.Id, MoveTemp(Line), [this, Id = P.Id](const FString& Answer)
			{
				// 답할 때 이미 끊겼으면 버린다
				if (FPeer* To = Peers.FindByPredicate([Id](const FPeer& X) { return X.Id == Id; }))
				{
					const FTCHARToUTF8 Bytes(*Answer);
					To->Out.Append(reinterpret_cast<const uint8*>(Bytes.Get()), Bytes.Length());
					To->Out.Add('\n');
				}
			} });
		}
		return true;
	}

	// 보낼 수 있는 만큼 보낸다. 상대가 사라졌으면 false
	bool FServer::Write(FPeer& P)
	{
		int32 Sent = 0;
		while (P.Out.Num() > 0)
		{
			if (!P.Socket->Send(P.Out.GetData(), P.Out.Num(), Sent)) return ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->GetLastErrorCode() == SE_EWOULDBLOCK;
			P.Out.RemoveAt(0, Sent);
		}
		return true;
	}

	void FServer::Run()
	{
		// 명령이 게임의 대화창 같은 것을 띄우면 그 안에서 프레임이 돌아 다시 들어온다
		if (bRunning) return;
		const TGuardValue<bool> Guard(bRunning, true);
		while (Queue.Num() > 0)
		{
			FJson R;
			if (Queue[0].Later) R = Queue[0].Later();
			else
			{
				FJson& C = Queue[0].Command;
				if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Queue[0].Line), C) || !C) R = Fail(TEXT("명령은 JSON 한 줄이어야 합니다 — {\"cmd\":\"ping\"}"));
				else
				{
					FAnswer A = Handle(*C);
					R = MoveTemp(A.Now);
					Queue[0].Later = MoveTemp(A.Later);
				}
			}
			if (!R) return;
			const FItem Done = MoveTemp(Queue[0]);
			Queue.RemoveAt(0);
			if (Done.Command) LogCommand(*Done.Command, R);
			Done.Reply(Print(R));
		}
	}
}
