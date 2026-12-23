// control_cli 플러그인 모듈 — 의존은 엔진 Runtime 모듈만 쓴다(Developer · Editor 모듈을 쓰면 고객 빌드가 EULA 의 Engine Product 가 된다)
using UnrealBuildTool;

public class ControlCli : ModuleRules
{
	public ControlCli(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "ApplicationCore", "AssetRegistry", "ImageCore", "InputCore", "Slate", "SlateCore", "UMG", "Json", "Sockets", "Networking", "Projects", "WebSockets",
		});
	}
}
