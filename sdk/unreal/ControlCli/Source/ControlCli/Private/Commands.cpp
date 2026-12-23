// 명령 표 — 이름마다 처리 함수 하나. caps 는 이 표에서 나온다
#include "Commands.h"

#include "Misc/App.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/EngineVersion.h"

namespace ControlCli
{
	// sdk/unreal/ControlCli/ControlCli.uplugin 의 VersionName 과 같다(src/protocol.test.ts 가 본다)
	static const TCHAR* const SdkVersion = TEXT("0.1.0");

	struct FCommand
	{
		const TCHAR* Name;
		FAnswer (*Run)(const FJsonObject&);
	};

	// protocol/commands.json 의 명령 이름과 같은 차례(src/protocol.test.ts 가 본다)
	static const FCommand Commands[] = {
		{ TEXT("ping"), [](const FJsonObject&) -> FAnswer { return Ping(); } },
	};

	static TArray<FString> Caps()
	{
		TArray<FString> Out;
		for (const FCommand& C : Commands) Out.Add(C.Name);
		return Out;
	}

	FJson Ping()
	{
		FString Version;
		GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), Version, GGameIni);
		FJson R = Ok();
		R->SetStringField(TEXT("app"), FApp::GetProjectName());
		R->SetStringField(TEXT("version"), Version);
		R->SetStringField(TEXT("engine"), TEXT("unreal"));
		R->SetStringField(TEXT("engineVersion"), FEngineVersion::Current().ToString(EVersionComponent::Patch));
		R->SetStringField(TEXT("sdkVersion"), SdkVersion);
		R->SetNumberField(TEXT("protocol"), 2);
		TArray<TSharedPtr<FJsonValue>> Names;
		for (const FString& N : Caps()) Names.Add(MakeShared<FJsonValueString>(N));
		R->SetArrayField(TEXT("caps"), Names);
		return R;
	}

	FAnswer Handle(const FJsonObject& C)
	{
		FString Name;
		C.TryGetStringField(TEXT("cmd"), Name);
		for (const FCommand& K : Commands) if (Name.Equals(K.Name, ESearchCase::CaseSensitive)) return K.Run(C);
		return Fail(FString::Printf(TEXT("모르는 명령입니다: %s (%s)"), *Name, *FString::Join(Caps(), TEXT(" · "))));
	}
}
