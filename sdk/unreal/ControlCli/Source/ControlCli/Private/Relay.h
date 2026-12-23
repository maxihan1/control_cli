// relay — 게임이 밖으로 WebSocket 을 걸어 원격 CLI 의 명령을 받는다(주소는 instrument --relay 가 Config/DefaultGame.ini 에 넣는다)
#pragma once

#include "CoreMinimal.h"

class IWebSocket;

namespace ControlCli
{
	class FRelay : public TSharedFromThis<FRelay>
	{
	public:
		using FReply = TFunction<void(const FString&)>;
		using FRun = TFunction<void(FString Line, FReply Reply)>;

		// Port 는 13100 이 아닌 포트로 띄웠을 때만 0 이 아니다. relay 가 한 PC 의 클라이언트 둘을 이것으로 나눈다
		FRelay(const FString& Address, int32 InPort, FRun InRun);

		// 못 붙거나 끊기면 2초마다 다시 건다. 상태가 바뀔 때만 로그를 남긴다
		void Tick();

	private:
		void Down();
		FString Hello() const;

		FString Url;
		int32 Port;
		FRun Run;
		TSharedPtr<IWebSocket> Socket;
		double RetryAt = 0;
		bool bUp = false;
		bool bTold = false;
	};
}
