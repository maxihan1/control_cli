// 주소 풀이 — 이름 · /경로 · //*[@tag=Player] 같은 선택자. 규칙과 실패 글은 src/select.ts · Unity Select.cs 와 같다
#include "Nodes.h"

#include "Components/PrimitiveComponent.h"
#include "Components/Widget.h"
#include "GameFramework/Actor.h"

namespace ControlCli
{
	static const TCHAR* const Keys[] = { TEXT("name"), TEXT("tag"), TEXT("layer"), TEXT("component"), TEXT("text"), TEXT("id") };

	struct FCondition
	{
		FString Key;
		FString Value;
		// contains 면 일부만 맞아도 된다
		bool bPart;
	};

	struct FStep
	{
		FString Raw;
		bool bDeep = false;
		FString Name;
		TArray<FCondition> Conditions;
		TOptional<int32> Index;
	};

	static FString Bad(const FString& Target, const FString& Why)
	{
		return FString::Printf(TEXT("주소 %s 의 꼴이 틀렸습니다 — %s"), *Target, *Why);
	}

	static bool IsIndex(const FString& S)
	{
		const FString Digits = S.StartsWith(TEXT("-")) ? S.Mid(1) : S;
		return !Digits.IsEmpty() && !Digits.GetCharArray().ContainsByPredicate([](TCHAR C) { return C != 0 && !FChar::IsDigit(C); });
	}

	// [ 를 닫는 ] — = · , 바로 뒤에서 연 따옴표 안의 ] 는 값의 일부다([contains(@text,"[QA] 갑옷")]). 안 닫힌 따옴표는 보통 글자다
	static int32 CloseOf(const FString& Target, int32 Open)
	{
		for (int32 j = Open + 1; j < Target.Len(); ++j)
		{
			const TCHAR C = Target[j];
			if (C == ']') return j;
			if (C != '"' && C != '\'') continue;
			int32 k = j - 1;
			while (k > Open && Target[k] == ' ') --k;
			if (k <= Open || (Target[k] != '=' && Target[k] != ',')) continue;
			const int32 q = Target.Find(FString::Chr(C), ESearchCase::CaseSensitive, ESearchDir::FromStart, j + 1);
			if (q > 0) j = q;
		}
		return INDEX_NONE;
	}

	static FString AddCondition(FStep& Step, const FString& Inside, const FString& Target)
	{
		if (IsIndex(Inside))
		{
			if (Step.Index) return Bad(Target, FString::Printf(TEXT("순번이 둘입니다 [%s]"), *Inside));
			Step.Index = FCString::Atoi(*Inside);
			return {};
		}
		FString Key, Value;
		const bool bPart = Inside.StartsWith(TEXT("contains(@")) && Inside.EndsWith(TEXT(")"));
		const bool bFits = bPart ? Inside.Mid(10, Inside.Len() - 11).Split(TEXT(","), &Key, &Value) : Inside.StartsWith(TEXT("@")) && Inside.Mid(1).Split(TEXT("="), &Key, &Value);
		if (!bFits) return Bad(Target, FString::Printf(TEXT("[%s] 는 [@칸=값] · [contains(@칸,값)] · [순번] 중 하나여야 합니다"), *Inside));
		if (!MakeArrayView(Keys).ContainsByPredicate([&Key](const TCHAR* K) { return Key.Equals(K, ESearchCase::CaseSensitive); }))
			return Bad(Target, FString::Printf(TEXT("모르는 칸 @%s — %s"), *Key, *FString::Join(MakeArrayView(Keys), TEXT(" · "))));
		Value.TrimStartAndEndInline();
		if (Value.Len() >= 2 && (Value[0] == '"' || Value[0] == '\'') && Value[Value.Len() - 1] == Value[0]) Value = Value.Mid(1, Value.Len() - 2);
		Step.Conditions.Add({ Key, Value, bPart });
		return {};
	}

	// / 로 시작하지 않으면 이름 그대로(아래 어디서나 그 이름). 형식이 틀리면 이유를 돌려준다
	static FString Parse(const FString& Target, TArray<FStep>& Out)
	{
		if (Target.IsEmpty()) return TEXT("주소가 비었습니다");
		if (!Target.StartsWith(TEXT("/")))
		{
			FStep& S = Out.AddDefaulted_GetRef();
			S.Raw = S.Name = Target;
			S.bDeep = true;
			return {};
		}
		int32 i = 0;
		while (i < Target.Len())
		{
			const int32 Start = i;
			FStep S;
			S.bDeep = Target.Mid(i, 2) == TEXT("//");
			i += S.bDeep ? 2 : 1;
			const int32 NameStart = i;
			while (i < Target.Len() && Target[i] != '/' && Target[i] != '[') S.Name.AppendChar(Target[i++]);
			while (i < Target.Len() && Target[i] == '[')
			{
				const int32 End = CloseOf(Target, i);
				if (End < 0) return Bad(Target, FString::Printf(TEXT("%s 를 닫는 ] 가 없습니다"), *Target.Mid(i)));
				const FString Inside = Target.Mid(i + 1, End - i - 1);
				// 조건 · 순번이 아닌 [ ] 는 이름의 일부다([DOTween] · Slot[A]). 단계 전체가 이름이고 끝의 [숫자]만 순번이다
				if (!IsIndex(Inside) && !Inside.StartsWith(TEXT("@")) && !Inside.StartsWith(TEXT("contains(")))
				{
					const int32 Slash = Target.Find(TEXT("/"), ESearchCase::CaseSensitive, ESearchDir::FromStart, NameStart);
					i = Slash < 0 ? Target.Len() : Slash;
					S.Name = Target.Mid(NameStart, i - NameStart);
					S.Conditions.Reset();
					S.Index.Reset();
					int32 Open;
					if (S.Name.EndsWith(TEXT("]")) && S.Name.FindLastChar('[', Open) && Open > 0 && IsIndex(S.Name.Mid(Open + 1, S.Name.Len() - Open - 2)))
					{
						S.Index = FCString::Atoi(*S.Name.Mid(Open + 1));
						S.Name.LeftInline(Open);
					}
					break;
				}
				const FString Problem = AddCondition(S, Inside, Target);
				if (!Problem.IsEmpty()) return Problem;
				i = End + 1;
			}
			if (i < Target.Len() && Target[i] != '/') return Bad(Target, TEXT("] 뒤에는 / 가 와야 합니다"));
			if (S.Name.IsEmpty()) return Bad(Target, TEXT("단계마다 이름이나 * 가 있어야 합니다 (예: //*[@tag=Player])"));
			if (S.Name == TEXT("..") && (S.bDeep || S.Conditions.Num() > 0 || S.Index)) return Bad(Target, TEXT(".. 은 /.. 꼴로만 씁니다"));
			S.Raw = Target.Mid(Start, i - Start);
			while (S.Raw.StartsWith(TEXT("/"))) S.Raw.RightChopInline(1);
			Out.Add(MoveTemp(S));
		}
		return {};
	}

	static TArray<FString> Values(UObject* N, const FString& Key)
	{
		TArray<FString> Out;
		const AActor* A = Cast<AActor>(N);
		if (Key == TEXT("name")) Out.Add(NameOf(N));
		else if (Key == TEXT("id")) Out.Add(IdOf(N));
		else if (Key == TEXT("text"))
		{
			if (const TOptional<FString> T = TextOf(N)) Out.Add(*T);
		}
		else if (Key == TEXT("tag") && A)
		{
			for (const FName& T : A->Tags) Out.Add(T.ToString());
		}
		// 에디터의 Layer 는 패키징하면 사라진다. 뜻이 가장 가까운 것은 충돌 프리셋이다
		else if (Key == TEXT("layer") && A)
		{
			TInlineComponentArray<UPrimitiveComponent*> All(A);
			for (const UPrimitiveComponent* C : All) Out.AddUnique(C->GetCollisionProfileName().ToString());
		}
		else if (Key == TEXT("component"))
		{
			for (const UObject* P : PartsOf(N)) for (const UClass* C = P->GetClass(); C && C != UObject::StaticClass(); C = C->GetSuperClass()) Out.AddUnique(ClassNameOf(C));
		}
		return Out;
	}

	static bool Fits(UObject* N, const FStep& S)
	{
		if (S.Name != TEXT("*") && !NameOf(N).Equals(S.Name, ESearchCase::CaseSensitive)) return false;
		for (const FCondition& C : S.Conditions)
		{
			if (!Values(N, C.Key).ContainsByPredicate([&C](const FString& V) { return C.bPart ? V.Contains(C.Value, ESearchCase::CaseSensitive) : V.Equals(C.Value, ESearchCase::CaseSensitive); })) return false;
		}
		return true;
	}

	// 형제 묶음마다 순번을 센다. // 는 아래 모든 층의 묶음이다
	static void Gather(const FTrail& Trail, const TArray<UObject*>& Under, bool bDeep, bool bAll, TArray<TPair<FTrail, TArray<UObject*>>>& Out)
	{
		Out.Add({ Trail, Under });
		if (!bDeep) return;
		for (UObject* N : Under)
		{
			FTrail T = Trail;
			T.Add(N);
			Gather(T, Children(N, bAll), bDeep, bAll, Out);
		}
	}

	// 맞은 것마다 뿌리에서 그것까지의 줄. 비면 Stop 이 끊긴 단계다
	static TArray<FTrail> Select(const TArray<FStep>& Steps, bool bAll, int32& Stop)
	{
		TArray<FTrail> Trails = { {} };
		for (Stop = 0; Stop < Steps.Num(); ++Stop)
		{
			const FStep& S = Steps[Stop];
			TArray<FTrail> Next;
			for (const FTrail& T : Trails)
			{
				if (S.Name == TEXT(".."))
				{
					if (T.Num() > 1) Next.Add(FTrail(T.GetData(), T.Num() - 1));
					continue;
				}
				TArray<TPair<FTrail, TArray<UObject*>>> Groups;
				Gather(T, T.IsEmpty() ? Roots(bAll) : Children(T.Last(), bAll), S.bDeep, bAll, Groups);
				for (const auto& [Up, Under] : Groups)
				{
					TArray<UObject*> Hit = Under.FilterByPredicate([&S](UObject* N) { return Fits(N, S); });
					if (S.Index)
					{
						const int32 At = *S.Index >= 0 ? *S.Index : Hit.Num() + *S.Index;
						Hit = Hit.IsValidIndex(At) ? TArray<UObject*>{ Hit[At] } : TArray<UObject*>();
					}
					for (UObject* N : Hit)
					{
						FTrail Found = Up;
						Found.Add(N);
						Next.Add(MoveTemp(Found));
					}
				}
			}
			// 같은 것에 두 길로 닿으면(// 를 두 번 · 형제의 ..) 하나만 남긴다
			TSet<UObject*> Seen;
			Trails.Reset();
			for (FTrail& T : Next)
			{
				bool bAgain;
				Seen.Add(T.Last(), &bAgain);
				if (!bAgain) Trails.Add(MoveTemp(T));
			}
			if (Trails.IsEmpty()) break;
		}
		return Trails;
	}

	// 같은 이름의 형제가 있으면 [순번]을 붙인다
	FString PathOf(const FTrail& Trail, bool bAll, FLevels* Known)
	{
		FLevels Own;
		FLevels& Levels = Known ? *Known : Own;
		FString Out;
		UObject* Up = nullptr;
		for (UObject* N : Trail)
		{
			if (!Levels.Contains(Up))
			{
				auto& Level = Levels.Add(Up);
				for (UObject* X : Up ? Children(Up, bAll) : Roots(bAll)) Level.FindOrAdd(NameOf(X)).Add(X);
			}
			const FString Name = NameOf(N);
			const TArray<UObject*>* Twins = Levels[Up].Find(Name);
			Out += TEXT("/") + Name;
			if (Twins && Twins->Num() > 1) Out += FString::Printf(TEXT("[%d]"), Twins->IndexOfByKey(N));
			Up = N;
		}
		return Out;
	}

	// 끊긴 단계 이름이 (대소문자 없이) 든 것 셋까지
	static void Near(const TArray<UObject*>& Level, const FTrail& Trail, const FString& Name, bool bAll, TArray<FString>& Out)
	{
		for (UObject* N : Level)
		{
			if (Out.Num() == 3) return;
			FTrail T = Trail;
			T.Add(N);
			if (NameOf(N).Contains(Name)) Out.Add(PathOf(T, bAll));
			Near(Children(N, bAll), T, Name, bAll, Out);
		}
	}

	FFound Find(const FString& Target, bool bAll)
	{
		FFound F;
		TArray<FStep> Steps;
		F.Problem = Parse(Target, Steps);
		if (!F.Problem.IsEmpty()) return F;
		int32 Stop;
		TArray<FTrail> Trails = Select(Steps, bAll, Stop);
		if (Trails.Num() == 1) F.Trail = MoveTemp(Trails[0]);
		else if (Trails.IsEmpty())
		{
			const bool bBare = !Target.StartsWith(TEXT("/"));
			TArray<FString> Similar;
			if (Steps[Stop].Name != TEXT("*") && Steps[Stop].Name != TEXT("..")) Near(Roots(bAll), {}, Steps[Stop].Name, bAll, Similar);
			F.bMissing = true;
			F.Problem = FString::Printf(TEXT("%s오브젝트 중에 %s 이 없습니다%s%s"), bAll ? TEXT("") : TEXT("켜진 "), *Target,
				bBare ? TEXT("") : *FString::Printf(TEXT(" (%s 에서 끊김)"), *Steps[Stop].Raw),
				Similar.IsEmpty() ? TEXT("") : *(TEXT(" — 이름이 비슷한 것: ") + FString::Join(Similar, TEXT(" · "))));
		}
		else if (Target.StartsWith(TEXT("/"))) F.Problem = FString::Printf(TEXT("%s 에 맞는 것이 %d개라 하나를 고를 수 없습니다 — [순번] · 조건을 더하거나 find-all 로 경로를 봅니다"), *Target, Trails.Num());
		else F.Problem = FString::Printf(TEXT("%s 이 %d개라 하나를 고를 수 없습니다 — 경로로 주소를 씁니다"), *Target, Trails.Num());
		return F;
	}

	bool FindAll(const FString& Target, bool bAll, TArray<FTrail>& Out, FString& Problem)
	{
		TArray<FStep> Steps;
		Problem = Parse(Target, Steps);
		if (!Problem.IsEmpty()) return false;
		int32 Stop;
		Out = Select(Steps, bAll, Stop);
		return true;
	}
}
