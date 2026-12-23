// 화면 글자 기록과 값 변경 감시 — 부른 뒤부터만 매 프레임 훑어 안 쓰는 게임은 비용을 내지 않는다
#include "Records.h"

#include "Blueprint/UserWidget.h"
#include "Components/TextRenderComponent.h"
#include "Components/WidgetComponent.h"
#include "Misc/CoreDelegates.h"
#include "Misc/OutputDevice.h"
#include "Misc/OutputDeviceRedirector.h"
#include "Nodes.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Props.h"
#include "Serialization/JsonSerializer.h"
#include "UObject/ObjectKey.h"
#include "UObject/UObjectIterator.h"

namespace ControlCli
{
	void FFeed::Add(FJson Item)
	{
		FScopeLock Lock(&Gate);
		Item->SetNumberField(TEXT("seq"), ++Last);
		Items.Add(MoveTemp(Item));
		if (Items.Num() > Keep) Items.RemoveAt(0);
	}

	FJson FFeed::Since(int64 N)
	{
		FScopeLock Lock(&Gate);
		FJson R = Ok();
		R->SetNumberField(TEXT("last"), Last);
		// 게임이 다시 켜지면 번호가 1부터라, 받아 둔 번호가 더 크면 다 주고 알린다
		if (N > Last)
		{
			R->SetBoolField(TEXT("restarted"), true);
			N = 0;
		}
		const int64 First = Last - Items.Num() + 1;
		if (N + 1 < First) R->SetNumberField(TEXT("dropped"), First - N - 1);
		TArray<TSharedPtr<FJsonValue>> Out;
		for (int64 i = FMath::Max(N + 1, First); i <= Last; ++i) Out.Add(MakeShared<FJsonValueObject>(Items[int32(i - First)]));
		R->SetArrayField(Key, Out);
		return R;
	}

	FString Mask(const FString& Text)
	{
		FString Out;
		for (int32 i = 0; i < Text.Len();)
		{
			int32 End = i;
			while (End < Text.Len() && (FCharAnsi::IsAlnum(Text[End]) || Text[End] == '_' || Text[End] == '-')) ++End;
			if (End - i >= 40) Out += TEXT("***");
			else Out += Text.Mid(i, FMath::Max(End - i, 1));
			i = FMath::Max(End, i + 1);
		}
		return Out;
	}

	FString Stamp()
	{
		return FDateTime::UtcNow().ToIso8601();
	}

	// ── 로그 · 알림 ──

	static FFeed Logs(TEXT("logs"), 500);
	static FFeed Errors(TEXT("errors"), 200);
	static FFeed Events(TEXT("events"), 200);

	// Blueprint 실행 오류(빈 참조 · 0 으로 나누기 · 배열 밖 번호)를 엔진은 경고로 적는다. 바로 뒤에 따로 적는 호출 자리 줄은 세지 않는다
	static bool IsScriptError(const TCHAR* Text, int32 Level, const FName& Category)
	{
		static const FName Script = TEXT("LogScript");
		const auto Is = [Text](const TCHAR* Head) { return FCString::Strncmp(Text, Head, FCString::Strlen(Head)) == 0; };
		return Level == ELogVerbosity::Warning && Category == Script && !Is(TEXT("Script call stack")) && !Is(TEXT("Script Msg called by"));
	}

	struct FLogDevice : FOutputDevice
	{
		virtual void Serialize(const TCHAR* Text, ELogVerbosity::Type Verbosity, const FName& Category) override
		{
			const int32 Level = Verbosity & ELogVerbosity::VerbosityMask;
			if (Level == ELogVerbosity::NoLogging || Level > ELogVerbosity::Log) return;
			const bool bError = Level <= ELogVerbosity::Error || IsScriptError(Text, Level, Category);
			const auto Item = [&, At = Stamp(), Message = Mask(Text)]
			{
				FJson R = MakeShared<FJsonObject>();
				R->SetStringField(TEXT("occurredAt"), At);
				R->SetStringField(TEXT("type"), Level == ELogVerbosity::Fatal ? TEXT("Exception") : bError ? TEXT("Error") : Level == ELogVerbosity::Warning ? TEXT("Warning") : TEXT("Log"));
				R->SetStringField(TEXT("message"), Message);
				R->SetStringField(TEXT("stack"), Category.ToString());
				return R;
			};
			Logs.Add(Item());
			if (bError) Errors.Add(Item());
		}
		virtual bool CanBeUsedOnAnyThread() const override { return true; }
		virtual bool CanBeUsedOnMultipleThreads() const override { return true; }
	};
	static FLogDevice Device;

	void StartRecords()
	{
		GLog->AddOutputDevice(&Device);
		FCoreDelegates::ApplicationWillEnterBackgroundDelegate.AddLambda([] { AddEvent(TEXT("game.paused")); });
		FCoreDelegates::ApplicationHasEnteredForegroundDelegate.AddLambda([] { AddEvent(TEXT("game.resumed")); });
	}

	void StopRecords()
	{
		if (GLog) GLog->RemoveOutputDevice(&Device);
	}

	FJson LogsSince(int64 N) { return Logs.Since(N); }
	FJson ErrorsSince(int64 N) { return Errors.Since(N); }
	FJson EventsSince(int64 N) { return Events.Since(N); }

	void AddEvent(const TCHAR* Type, const TMap<FString, FString>& Fields)
	{
		FJson Item = MakeShared<FJsonObject>();
		Item->SetStringField(TEXT("occurredAt"), Stamp());
		Item->SetStringField(TEXT("type"), Type);
		for (const TPair<FString, FString>& F : Fields) Item->SetStringField(F.Key, F.Value);
		Events.Add(Item);
	}

	// ── 화면 글자 ──

	static FFeed Texts(TEXT("texts"), 500);
	// 지난 프레임에 떠 있던 글자. 비어 있으면 아직 훑지 않는다
	static TOptional<TMap<FObjectKey, FString>> Shown;

	static void See(const FTrail& Trail, TMap<FObjectKey, FString>& Now, bool bRecord, FLevels& Known)
	{
		UObject* N = Trail.Last();
		if (const TOptional<FString> T = TextOf(N); T && !T->IsEmpty() && !Now.Contains(FObjectKey(N)))
		{
			const FString* Before = Shown ? Shown->Find(FObjectKey(N)) : nullptr;
			if (bRecord && (!Before || *Before != *T))
			{
				FJson Item = MakeShared<FJsonObject>();
				Item->SetStringField(TEXT("occurredAt"), Stamp());
				Item->SetStringField(TEXT("text"), Mask(*T));
				Item->SetStringField(TEXT("path"), PathOf(Trail, false, &Known));
				Texts.Add(Item);
			}
			Now.Add(FObjectKey(N), *T);
		}
		if (N->IsA<AActor>()) return;
		for (UObject* K : Children(N, false))
		{
			FTrail Next = Trail;
			Next.Add(K);
			See(Next, Now, bRecord, Known);
		}
	}

	// 위젯과 월드의 글자(TextRender · 떠 있는 UI)만 본다. Actor 를 다 훑으면 큰 맵에서 매 프레임 무겁다
	static void ScanTexts(bool bRecord)
	{
		TMap<FObjectKey, FString> Now;
		FLevels Known;
		for (UObject* N : Screens(false)) See({ N }, Now, bRecord, Known);
		for (const FTrail& T : Boards()) See(T, Now, bRecord, Known);
		for (TObjectIterator<UTextRenderComponent> It; It; ++It)
		{
			if (It->GetWorld() != GameWorld() || !It->IsRegistered() || !It->IsVisible()) continue;
			if (const FTrail T = TrailOf(It->GetOwner()); T.Num() > 0) See(T, Now, bRecord, Known);
		}
		Shown = MoveTemp(Now);
	}

	FJson TextsSince(int64 N)
	{
		if (!Shown) ScanTexts(false);
		return Texts.Since(N);
	}

	// ── 값 감시 ──

	struct FWatch
	{
		FString Target;
		FString Prop;
		TWeakObjectPtr<UObject> Object;
		TSharedPtr<FJsonValue> Value;
		FString Seen;
		// 없어진 것을 이때부터 다시 찾는다
		double FindAt = 0;
	};

	static FFeed Changes(TEXT("changes"), 500);
	static TArray<FWatch> Watches;

	static FString AsText(const TSharedPtr<FJsonValue>& V)
	{
		FString Out;
		FJsonSerializer::Serialize(TArray<TSharedPtr<FJsonValue>>{ V }, TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Out));
		return Out;
	}

	// 화면에서 뗀 위젯은 메모리에 한참 남는다. 그려지지 않으면 없어진 것으로 본다
	static bool IsAlive(const UObject* X)
	{
		const UWidget* W = Cast<UWidget>(X);
		return X && (!W || W->GetCachedWidget());
	}

	// 등록할 때 찾은 것을 계속 읽는다. 없어지면(다시 만든 플레이어 · HUD) 주소로 다시 찾는다
	static FJson Read(FWatch& W)
	{
		if (W.Target.IsEmpty()) return GetStatic(W.Prop);
		if (!IsAlive(W.Object.Get()))
		{
			const double Start = FPlatformTime::Seconds();
			if (Start < W.FindAt) return Fail(FString());
			TArray<FTrail> Found;
			FString Problem;
			FindAll(W.Target, false, Found, Problem);
			// 큰 맵에서는 찾기가 한 프레임을 넘긴다. 든 시간의 20배를 쉬어 게임이 느려지지 않게 한다
			const double End = FPlatformTime::Seconds();
			W.FindAt = End + (End - Start) * 20;
			if (Found.Num() != 1) return Fail(Problem);
			W.Object = Found[0].Last();
		}
		return GetProp(W.Object.Get(), W.Prop);
	}

	// 처음 읽기가 실패하면 등록하지 않고 그 실패를 준다. 같은 칸을 다시 보내면 값만 준다
	FJson Watch(const FString& Target, const FString& Prop)
	{
		FWatch W{ Target, Prop };
		if (!Target.IsEmpty())
		{
			const FFound F = Find(Target, false);
			if (F.Trail.IsEmpty()) return Fail(F.Problem);
			W.Object = F.Trail.Last();
		}
		FJson R = Read(W);
		if (!R->GetBoolField(TEXT("ok")) || Watches.ContainsByPredicate([&](const FWatch& X) { return X.Target == Target && X.Prop == Prop; })) return R;
		W.Value = R->TryGetField(TEXT("value"));
		W.Seen = AsText(W.Value);
		Watches.Add(MoveTemp(W));
		return R;
	}

	FJson ChangesSince(int64 N)
	{
		return Changes.Since(N);
	}

	void TickRecords()
	{
		if (Shown) ScanTexts(true);
		for (FWatch& W : Watches)
		{
			// 읽히지 않는 프레임은 건너뛰고 앞 값을 둔다
			const FJson R = Read(W);
			if (!R->GetBoolField(TEXT("ok"))) continue;
			const TSharedPtr<FJsonValue> Value = R->TryGetField(TEXT("value"));
			FString Seen = AsText(Value);
			if (Seen == W.Seen) continue;
			FJson Item = MakeShared<FJsonObject>();
			Item->SetStringField(TEXT("occurredAt"), Stamp());
			if (!W.Target.IsEmpty()) Item->SetStringField(TEXT("target"), W.Target);
			Item->SetStringField(TEXT("prop"), W.Prop);
			Item->SetField(TEXT("value"), Value);
			Item->SetField(TEXT("before"), W.Value);
			Changes.Add(Item);
			W.Value = Value;
			W.Seen = MoveTemp(Seen);
		}
	}
}
