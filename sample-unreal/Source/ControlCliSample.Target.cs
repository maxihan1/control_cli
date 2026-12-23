// 표준 화면 게임 타깃
using UnrealBuildTool;

public class ControlCliSampleTarget : TargetRules
{
	public ControlCliSampleTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("ControlCliSample");
	}
}
