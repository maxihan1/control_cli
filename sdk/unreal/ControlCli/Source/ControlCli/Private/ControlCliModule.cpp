// 게임이 켜질 때 서버를 띄우고 프레임마다 돌린다 — 에디터 · cook 에서는 아무것도 하지 않는다
#include "Containers/Ticker.h"
#include "Misc/CoreDelegates.h"
#include "Modules/ModuleManager.h"
#include "Records.h"
#include "Server.h"

class FControlCliModule : public IModuleInterface
{
	TUniquePtr<ControlCli::FServer> Server;
	FTSTicker::FDelegateHandle Ticker;

	virtual void StartupModule() override
	{
		if (GIsEditor || IsRunningCommandlet()) return;
		ControlCli::StartRecords();
		Server = MakeUnique<ControlCli::FServer>();
		Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([this](float)
		{
			Server->Tick();
			return true;
		}));
		FCoreDelegates::OnEnginePreExit.AddLambda([this] { Server->Close(); });
	}

	virtual void ShutdownModule() override
	{
		FTSTicker::RemoveTicker(Ticker);
		Server.Reset();
		ControlCli::StopRecords();
	}
};

IMPLEMENT_MODULE(FControlCliModule, ControlCli)
