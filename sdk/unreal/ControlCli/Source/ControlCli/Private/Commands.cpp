// 명령 표 — 이름마다 처리 함수 하나. caps 는 이 표에서 나온다
#include "Commands.h"

#include "Camera/CameraComponent.h"
#include "GameFramework/Actor.h"
#include "Misc/App.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/EngineVersion.h"
#include "Nodes.h"

namespace ControlCli
{
	// sdk/unreal/ControlCli/ControlCli.uplugin 의 VersionName 과 같다(src/protocol.test.ts 가 본다)
	static const TCHAR* const SdkVersion = TEXT("0.1.0");

	static FString Str(const FJsonObject& C, const TCHAR* Key)
	{
		FString V;
		C.TryGetStringField(Key, V);
		return V;
	}

	static bool Flag(const FJsonObject& C, const TCHAR* Key)
	{
		bool V = false;
		C.TryGetBoolField(Key, V);
		return V;
	}

	// camera 칸 — 비면 nullptr(주 카메라). 틀리면 이유를 돌려준다
	static FString CameraOf(const FJsonObject& C, const UCameraComponent*& Out)
	{
		Out = nullptr;
		const FString Address = Str(C, TEXT("camera"));
		if (Address.IsEmpty()) return {};
		const FFound F = Find(Address, false);
		if (F.Trail.IsEmpty()) return F.Problem;
		const AActor* A = Cast<AActor>(F.Trail.Last());
		Out = A ? A->FindComponentByClass<UCameraComponent>() : nullptr;
		return Out ? FString() : FString::Printf(TEXT("%s 에 CameraComponent 가 없습니다"), *Address);
	}

	static FAnswer FindOne(const FJsonObject& C)
	{
		const UCameraComponent* Camera;
		const FString Problem = CameraOf(C, Camera);
		if (!Problem.IsEmpty()) return Fail(Problem);
		const bool bAll = Flag(C, TEXT("inactive"));
		const FFound F = Find(Str(C, TEXT("target")), bAll);
		if (F.Trail.IsEmpty() && !F.bMissing) return Fail(F.Problem);
		FJson R = Ok();
		R->SetBoolField(TEXT("found"), F.Trail.Num() > 0);
		return F.Trail.IsEmpty() ? R : Describe(F.Trail, bAll, Camera, R);
	}

	static FAnswer FindMany(const FJsonObject& C)
	{
		const UCameraComponent* Camera;
		FString Problem = CameraOf(C, Camera);
		TArray<FTrail> Trails;
		const bool bAll = Flag(C, TEXT("inactive"));
		if (!Problem.IsEmpty() || !FindAll(Str(C, TEXT("target")), bAll, Trails, Problem)) return Fail(Problem);
		TArray<TSharedPtr<FJsonValue>> Found;
		for (const FTrail& T : Trails) Found.Add(MakeShared<FJsonValueObject>(Describe(T, bAll, Camera, MakeShared<FJsonObject>())));
		FJson R = Ok();
		R->SetArrayField(TEXT("found"), Found);
		return R;
	}

	static FAnswer FindPoint(const FJsonObject& C)
	{
		FVector2D At;
		if (!C.TryGetNumberField(TEXT("x"), At.X) || !C.TryGetNumberField(TEXT("y"), At.Y)) return Fail(TEXT("find-at 에 x · y 가 필요합니다"));
		const UCameraComponent* Camera;
		const FString Problem = CameraOf(C, Camera);
		if (!Problem.IsEmpty()) return Fail(Problem);
		const FTrail T = FindAt(At, Camera);
		FJson R = Ok();
		R->SetBoolField(TEXT("found"), T.Num() > 0);
		return T.IsEmpty() ? R : Describe(T, false, Camera, R);
	}

	struct FCommand
	{
		const TCHAR* Name;
		FAnswer (*Run)(const FJsonObject&);
	};

	// protocol/commands.json 의 명령 이름과 같은 차례(src/protocol.test.ts 가 본다)
	static const FCommand Commands[] = {
		{ TEXT("ping"), [](const FJsonObject&) -> FAnswer { return Ping(); } },
		{ TEXT("tree"), [](const FJsonObject&) -> FAnswer { return Dump(); } },
		{ TEXT("find"), FindOne },
		{ TEXT("layout"), [](const FJsonObject& C) -> FAnswer { return Layout(Str(C, TEXT("target"))); } },
		{ TEXT("find-all"), FindMany },
		{ TEXT("find-at"), FindPoint },
	};

	// protocol/commands.json 의 features
	static const TCHAR* const Features[] = {
		TEXT("rect"),
	};

	static TArray<FString> Caps()
	{
		TArray<FString> Out;
		for (const FCommand& C : Commands) Out.Add(C.Name);
		for (const TCHAR* F : Features) Out.Add(F);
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
