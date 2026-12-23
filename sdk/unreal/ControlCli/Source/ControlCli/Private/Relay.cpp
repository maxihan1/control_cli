// 붙자마자 "hello <ping 답 + 기기>" 를 보내고, "<번호> <명령>" 을 받아 "<번호> <답>" 으로 돌려준다
#include "Relay.h"

#include "Commands.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformProperties.h"
#include "HAL/PlatformTime.h"
#include "IWebSocket.h"
#include "WebSocketsModule.h"

namespace ControlCli
{
	static constexpr double RetrySeconds = 2;

	FRelay::FRelay(const FString& Address, int32 InPort, FRun InRun) : Url(Address), Port(InPort), Run(MoveTemp(InRun))
	{
		Url.RemoveFromEnd(TEXT("/"));
		Url += TEXT("/game");
	}

	void FRelay::Tick()
	{
		if (Socket || FPlatformTime::Seconds() < RetryAt) return;
		Socket = FWebSocketsModule::Get().CreateWebSocket(Url);
		Socket->OnConnected().AddSPLambda(this, [this]
		{
			bUp = true;
			bTold = false;
			Socket->Send(TEXT("hello ") + Hello());
			UE_LOG(LogControlCli, Display, TEXT("[ControlCli] relay %s 에 붙었습니다"), *Url);
		});
		Socket->OnMessage().AddSPLambda(this, [this](const FString& Message)
		{
			FString Number, Line;
			if (!Message.Split(TEXT(" "), &Number, &Line)) return;
			// 답할 때 이미 끊겼으면 버린다. relay 가 CLI 에 "명령 중에 끊김"으로 알린다
			Run(Line.TrimStartAndEnd(), [To = Socket.ToWeakPtr(), Number](const FString& Answer)
			{
				if (const TSharedPtr<IWebSocket> S = To.Pin(); S && S->IsConnected()) S->Send(Number + TEXT(" ") + Answer);
			});
		});
		Socket->OnConnectionError().AddSPLambda(this, [this](const FString&) { Down(); });
		Socket->OnClosed().AddSPLambda(this, [this](int32, const FString&, bool) { Down(); });
		// 게임이 허용 목록(Online.HttpManager)에 없는 주소를 막아 두면 Connect 안에서 바로 Down 이 불린다. 소켓은 Connect 가 끝난 뒤에 놓는다
		const TSharedPtr<IWebSocket> Keep = Socket;
		Keep->Connect();
	}

	void FRelay::Down()
	{
		if (bUp || !bTold) UE_LOG(LogControlCli, Display, TEXT("[ControlCli] relay %s %s — %.0f초마다 다시 겁니다"), *Url, bUp ? TEXT("와 끊겼습니다") : TEXT("에 붙지 못했습니다"), RetrySeconds);
		bTold = true;
		bUp = false;
		Socket.Reset();
		RetryAt = FPlatformTime::Seconds() + RetrySeconds;
	}

	FString FRelay::Hello() const
	{
		const FString Platform = FPlatformProperties::IniPlatformName();
		// 기기 id 가 없는 플랫폼(PC)은 그 컴퓨터의 로그인 id 로 구분한다
		const FString Device = FPlatformMisc::GetDeviceId();
		FJson R = Ping();
		R->SetStringField(TEXT("platform"), Platform == TEXT("Mac") ? TEXT("macOS") : Platform == TEXT("IOS") ? TEXT("iOS") : *Platform);
		R->SetStringField(TEXT("model"), FPlatformMisc::GetDeviceMakeAndModel());
		R->SetStringField(TEXT("device"), FPlatformProcess::ComputerName());
		R->SetStringField(TEXT("deviceId"), Device.IsEmpty() ? FPlatformMisc::GetLoginId() : Device);
		if (Port != 0) R->SetNumberField(TEXT("port"), Port);
		return Print(R);
	}
}
