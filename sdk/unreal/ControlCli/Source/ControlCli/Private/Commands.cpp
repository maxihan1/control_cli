// 명령 표 — 이름마다 처리 함수 하나. caps 는 이 표에서 나온다
#include "Commands.h"

#include "Camera/CameraComponent.h"
#include "GameFramework/Actor.h"
#include "HAL/PlatformOutputDevices.h"
#include "Input.h"
#include "Misc/App.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/EngineVersion.h"
#include "Misc/Paths.h"
#include "Nodes.h"
#include "Props.h"
#include "Records.h"
#include "State.h"

DEFINE_LOG_CATEGORY(LogControlCli);

namespace ControlCli
{
	// sdk/unreal/ControlCli/ControlCli.uplugin 의 VersionName 과 같다(src/protocol.test.ts 가 본다)
	static const TCHAR* const SdkVersion = TEXT("0.2.0");

	FString Str(const FJsonObject& C, const TCHAR* Key)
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

	FString CameraOf(const FJsonObject& C, const UCameraComponent*& Out)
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
		FLevels Known;
		for (const FTrail& T : Trails) Found.Add(MakeShared<FJsonValueObject>(Describe(T, bAll, Camera, MakeShared<FJsonObject>(), &Known)));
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
		bool bPasses;
		const TArray<FTrail> All = FindAt(At, Camera, bPasses);
		FJson R = Ok();
		R->SetBoolField(TEXT("found"), All.Num() > 0);
		if (All.IsEmpty()) return R;
		TArray<TSharedPtr<FJsonValue>> Under;
		FLevels Known;
		for (int32 i = 1; i < All.Num(); ++i) Under.Add(MakeShared<FJsonValueString>(PathOf(All[i], false, &Known)));
		if (Under.Num() > 0) R->SetArrayField(TEXT("under"), Under);
		if (bPasses) R->SetBoolField(TEXT("passes"), true);
		return Describe(All[0], false, Camera, R, &Known);
	}

	static bool bSdkLog = false;

	static FAnswer SdkLog(const FJsonObject& C)
	{
		bSdkLog = Flag(C, TEXT("on"));
		FJson R = Ok();
		R->SetBoolField(TEXT("on"), bSdkLog);
		return R;
	}

	static TArray<TSharedPtr<FJsonValue>> Args(const FJsonObject& C)
	{
		const TArray<TSharedPtr<FJsonValue>>* V;
		return C.TryGetArrayField(TEXT("args"), V) ? *V : TArray<TSharedPtr<FJsonValue>>();
	}

	// 주소 하나를 짚어 그것에 하는 일
	template <typename T>
	static FAnswer On(const FJsonObject& C, T Do)
	{
		const FFound F = Find(Str(C, TEXT("target")), Flag(C, TEXT("inactive")));
		return F.Trail.IsEmpty() ? Fail(F.Problem) : Do(F.Trail.Last());
	}

	// 번호 뒤만 가져가는 기록
	static FAnswer Since(const FJsonObject& C, FJson (*Read)(int64))
	{
		double N = 0;
		C.TryGetNumberField(TEXT("since"), N);
		return N < 0 ? Fail(TEXT("since 는 0 이상이어야 합니다")) : Read(int64(N));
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
		{ TEXT("click"), Gesture },
		{ TEXT("drag"), Gesture },
		{ TEXT("type"), Type },
		{ TEXT("get"), [](const FJsonObject& C) { return On(C, [&C](UObject* N) { return GetProp(N, Str(C, TEXT("prop"))); }); } },
		{ TEXT("tap"), Gesture },
		{ TEXT("key"), Key },
		{ TEXT("screenshot"), [](const FJsonObject& C) -> FAnswer { return Screenshot(Str(C, TEXT("format"))); } },
		{ TEXT("errors"), [](const FJsonObject& C) { return Since(C, ErrorsSince); } },
		{ TEXT("layout"), [](const FJsonObject& C) -> FAnswer { return Layout(Str(C, TEXT("target"))); } },
		{ TEXT("call"), [](const FJsonObject& C) { return On(C, [&C](UObject* N) { return CallOn(N, Str(C, TEXT("method")), Args(C)); }); } },
		{ TEXT("set"), [](const FJsonObject& C) { return On(C, [&C](UObject* N) { return SetProp(N, Str(C, TEXT("prop")), Str(C, TEXT("value"))); }); } },
		{ TEXT("static-call"), [](const FJsonObject& C) -> FAnswer { return CallStatic(Str(C, TEXT("method")), Args(C)); } },
		{ TEXT("static-get"), [](const FJsonObject& C) -> FAnswer { return GetStatic(Str(C, TEXT("prop"))); } },
		{ TEXT("static-set"), [](const FJsonObject& C) -> FAnswer { return SetStatic(Str(C, TEXT("prop")), Str(C, TEXT("value"))); } },
		{ TEXT("pref-get"), [](const FJsonObject& C) -> FAnswer { return PrefGet(Str(C, TEXT("key")), Str(C, TEXT("type"))); } },
		{ TEXT("pref-set"), [](const FJsonObject& C) -> FAnswer { return PrefSet(Str(C, TEXT("key")), Str(C, TEXT("value")), Str(C, TEXT("type"))); } },
		{ TEXT("pref-delete"), [](const FJsonObject& C) -> FAnswer { return PrefDelete(Str(C, TEXT("key"))); } },
		{ TEXT("pref-clear"), [](const FJsonObject&) -> FAnswer { return PrefClear(); } },
		{ TEXT("timescale-get"), [](const FJsonObject&) -> FAnswer { return TimeScale(); } },
		{ TEXT("timescale-set"), [](const FJsonObject& C) -> FAnswer { return SetTimeScale(C); } },
		{ TEXT("scenes"), [](const FJsonObject&) -> FAnswer { return Levels(); } },
		{ TEXT("scene-load"), [](const FJsonObject& C) -> FAnswer { return LoadLevel(Str(C, TEXT("name")), Str(C, TEXT("mode"))); } },
		{ TEXT("scene-unload"), [](const FJsonObject& C) -> FAnswer { return UnloadLevel(Str(C, TEXT("name"))); } },
		{ TEXT("find-all"), FindMany },
		{ TEXT("find-at"), FindPoint },
		{ TEXT("components"), [](const FJsonObject& C) { return On(C, [](UObject* N) { return Components(N); }); } },
		{ TEXT("members"), [](const FJsonObject& C) { return On(C, [&C](UObject* N) { return Members(N, Str(C, TEXT("component"))); }); } },
		{ TEXT("text-set"), [](const FJsonObject& C) { return On(C, [&C](UObject* N) { return SetText(N, Str(C, TEXT("target")), Str(C, TEXT("text"))); }); } },
		{ TEXT("touch-down"), TouchDown },
		{ TEXT("touch-move"), TouchNext },
		{ TEXT("touch-up"), TouchNext },
		{ TEXT("swipe"), Gesture },
		{ TEXT("long-press"), Gesture },
		{ TEXT("mouse-move"), Mouse },
		{ TEXT("scroll"), Mouse },
		{ TEXT("key-down"), Key },
		{ TEXT("key-up"), Key },
		{ TEXT("tilt"), Tilt },
		{ TEXT("pointer"), Pointer },
		{ TEXT("input-reset"), ResetInput },
		{ TEXT("logs"), [](const FJsonObject& C) { return Since(C, LogsSince); } },
		{ TEXT("events"), [](const FJsonObject& C) { return Since(C, EventsSince); } },
		{ TEXT("sdk-log"), SdkLog },
		{ TEXT("texts"), [](const FJsonObject& C) { return Since(C, TextsSince); } },
		{ TEXT("watch"), [](const FJsonObject& C) -> FAnswer { return Watch(Str(C, TEXT("target")), Str(C, TEXT("prop"))); } },
		{ TEXT("changes"), [](const FJsonObject& C) { return Since(C, ChangesSince); } },
		{ TEXT("search"), [](const FJsonObject& C) -> FAnswer { return Search(Str(C, TEXT("value")), Flag(C, TEXT("next"))); } },
		{ TEXT("console"), [](const FJsonObject& C) -> FAnswer { return Console(Str(C, TEXT("command"))); } },
	};

	// protocol/commands.json 의 features
	static const TCHAR* const Features[] = {
		TEXT("rect"),
		TEXT("nested"),
		TEXT("keys"),
		TEXT("multipad"),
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
		// 게임이 죽으면 CLI 가 이 둘로 이유를 찾는다(이 컴퓨터의 게임일 때)
		R->SetNumberField(TEXT("pid"), FPlatformProcess::GetCurrentProcessId());
		R->SetStringField(TEXT("log"), FPaths::ConvertRelativePathToFull(FPlatformOutputDevices::GetAbsoluteLogFilename()));
		TArray<TSharedPtr<FJsonValue>> Names;
		for (const FString& N : Caps()) Names.Add(MakeShared<FJsonValueString>(N));
		R->SetArrayField(TEXT("caps"), Names);
		return R;
	}

	FAnswer Handle(const FJsonObject& C)
	{
		FString Name;
		C.TryGetStringField(TEXT("cmd"), Name);
		const FString Limit = Limits(C);
		if (!Limit.IsEmpty()) return Fail(Limit);
		for (const FCommand& K : Commands) if (Name.Equals(K.Name, ESearchCase::CaseSensitive)) return K.Run(C);
		return Fail(FString::Printf(TEXT("모르는 명령입니다: %s (%s)"), *Name, *FString::Join(Caps(), TEXT(" · "))));
	}

	void LogCommand(const FJsonObject& C, const FJson& Reply)
	{
		const FString Cmd = Str(C, TEXT("cmd"));
		static const TSet<FString> Quiet = { TEXT("logs"), TEXT("events"), TEXT("errors"), TEXT("sdk-log"), TEXT("texts"), TEXT("changes") };
		if (!bSdkLog || Quiet.Contains(Cmd)) return;
		FString Line = TEXT("[ControlCli] ") + Cmd;
		for (const TCHAR* K : { TEXT("target"), TEXT("to"), TEXT("name"), TEXT("method"), TEXT("prop"), TEXT("key") }) if (const FString V = Str(C, K); !V.IsEmpty()) Line += TEXT(" ") + V;
		TArray<FString> Secrets;
		for (const TCHAR* K : { TEXT("text"), TEXT("value") })
		{
			const FString V = Str(C, K);
			if (V.IsEmpty()) continue;
			Line += FString::Printf(TEXT(" %s=***"), K);
			Secrets.Add(V);
		}
		const int32 Before = Secrets.Num();
		for (const TSharedPtr<FJsonValue>& A : Args(C)) if (const FString V = ToText(A); !V.IsEmpty()) Secrets.Add(V);
		if (Secrets.Num() > Before) Line += TEXT(" args=***");
		if (Reply->GetBoolField(TEXT("ok"))) Line += TEXT(" — 성공");
		else
		{
			FString Error = Str(*Reply, TEXT("error"));
			for (const FString& S : Secrets) Error.ReplaceInline(*S, TEXT("***"), ESearchCase::CaseSensitive);
			Line += TEXT(" — 실패: ") + Error;
		}
		UE_LOG(LogControlCli, Log, TEXT("%s"), *Line);
	}
}
