// 표준 화면 에디터 타깃
using UnrealBuildTool;

public class ControlCliSampleEditorTarget : TargetRules
{
	public ControlCliSampleEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("ControlCliSample");
	}
}
