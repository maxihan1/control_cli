// 게임 안 127.0.0.1 포트로 JSON 명령 한 줄을 받아 게임 스레드에서 차례로 처리하고 한 줄로 답한다
#pragma once

#include "Answer.h"
#include "Relay.h"

class FSocket;

namespace ControlCli
{
	class FServer
	{
	public:
		FServer();
		~FServer();

		void Tick();

		// 포트와 연결을 다 닫는다. 끝내기 요청이 오면 엔진이 셰이더 준비를 기다리는 동안(첫 실행은 20초쯤) 새 명령이 붙지 않게 먼저 닫는다
		void Close();

	private:
		struct FPeer
		{
			int32 Id;
			FSocket* Socket;
			TArray<uint8> In;
			TArray<uint8> Out;
			// 상대가 보내기를 끝냈다. 받아 둔 명령의 답까지 보내고 닫는다
			bool bEnded = false;
		};

		struct FItem
		{
			// relay 로 온 것은 INDEX_NONE
			int32 Peer;
			FString Line;
			TFunction<void(const FString&)> Reply;
			// Line 을 푼 것. JSON 이 아니면 비어 있다
			FJson Command;
			TFunction<FJson()> Later;
		};

		void Listen(int32 Port);
		bool Read(FPeer& P);
		static bool Write(FPeer& P);
		void Run();

		FSocket* Listener = nullptr;
		// 주소가 없으면 비어 있다
		TSharedPtr<FRelay> Relay;
		TArray<FPeer> Peers;
		int32 LastId = 0;
		// 받은 차례. 여러 프레임 걸리는 명령이 끝나야 다음을 꺼낸다
		TArray<FItem> Queue;
		bool bRunning = false;
	};
}
