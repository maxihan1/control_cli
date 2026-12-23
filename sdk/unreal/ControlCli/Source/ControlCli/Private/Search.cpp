// 값으로 칸을 찾는다 — 게임이 선언한 칸 중 값이 같은 것을 후보로 들고, 다음 값으로 다시 읽어 좁힌다(이름 난독화 대안)
#include "Records.h"

#include "Components/Widget.h"
#include "GameFramework/Actor.h"
#include "Nodes.h"
#include "Props.h"
#include "UObject/EnumProperty.h"
#include "UObject/TextProperty.h"

namespace ControlCli
{
	static constexpr int32 MaxDepth = 4;
	static constexpr int32 MaxElements = 100;
	static constexpr int32 MaxHits = 10000;
	static constexpr int32 MaxShown = 100;

	struct FHit
	{
		// 비면 static 주소다
		FString Target;
		FString Prop;
		TWeakObjectPtr<UObject> Object;
		TSharedPtr<FJsonValue> Value;
	};

	// 비어 있으면 처음 검색 전이다
	static TOptional<TArray<FHit>> Hits;

	// 숫자 글자면 숫자 칸, 아니면 글자 칸(열거 이름도)과 비교한다. 참거짓은 안 본다
	static bool Same(const TSharedPtr<FJsonValue>& V, const FString& Want)
	{
		if (V->Type == EJson::Number) return Want.IsNumeric() && V->AsNumber() == FCString::Atod(*Want);
		return V->Type == EJson::String && V->AsString().Equals(Want, ESearchCase::CaseSensitive);
	}

	struct FSeeker
	{
		const FString& Want;
		UObject* On;
		// 주소. 값이 맞은 것이 있을 때만 부른다. 비면 static 이다
		TFunctionRef<FString()> Target;
		// 지금 훑는 딸린 것과 칸을 선언한 클래스
		const UObject* Part = nullptr;
		const UClass* Declared = nullptr;

		// 클래스 이름을 앞 단어로 쓴다. 같은 클래스의 컴포넌트가 앞에 또 있으면 그것이 짚이니 컴포넌트 이름으로
		FString Head() const
		{
			const FString Class = ClassNameOf(Declared);
			FString Probe = Class + TEXT(".x");
			return PartOf(On, Probe) == Part ? Class : Part->GetName();
		}

		// Path 는 앞 단어를 뺀 .칸[.칸…]
		void See(const FProperty* P, const void* At, const FString& Path, int32 Depth)
		{
			if (Hits->Num() >= MaxHits) return;
			if (P->IsA<FNumericProperty>() || P->IsA<FEnumProperty>() || P->IsA<FStrProperty>() || P->IsA<FNameProperty>() || P->IsA<FTextProperty>())
			{
				const TSharedPtr<FJsonValue> V = ToJson(P, At);
				if (Same(V, Want)) Hits->Add({ Target(), Head() + Path, On, V });
				return;
			}
			if (Depth >= MaxDepth) return;
			if (const FArrayProperty* A = CastField<FArrayProperty>(P))
			{
				FScriptArrayHelper H(A, At);
				for (int32 i = 0; i < FMath::Min(H.Num(), MaxElements); ++i) See(A->Inner, H.GetElementPtr(i), FString::Printf(TEXT("%s[%d]"), *Path, i), Depth + 1);
			}
			else if (const FMapProperty* M = CastField<FMapProperty>(P))
			{
				FScriptMapHelper H(M, At);
				int32 Left = MaxElements;
				for (FScriptMapHelper::FIterator It(H); It && Left-- > 0; ++It)
				{
					const FString Key = KeyText(M, H.GetKeyPtr(It));
					// 주소로 못 적는 키는 건너뛴다
					if (Key.Contains(TEXT("\""))) continue;
					const TCHAR* Quote = Key.IsNumeric() ? TEXT("") : TEXT("\"");
					See(M->ValueProp, H.GetValuePtr(It), FString::Printf(TEXT("%s[%s%s%s]"), *Path, Quote, *Key, Quote), Depth + 1);
				}
			}
			else if (const FStructProperty* S = CastField<FStructProperty>(P)) Fields(S->Struct, At, Path, Depth + 1);
			else if (const FObjectPropertyBase* O = CastField<FObjectPropertyBase>(P))
			{
				// 다른 Actor · 위젯은 트리에서 따로 본다
				const UObject* V = O->GetObjectPropertyValue(At);
				if (IsValid(V) && !V->IsA<AActor>() && !V->IsA<UWidget>() && !V->IsA<UActorComponent>()) Object(V, Path, Depth + 1);
			}
		}

		// get 이 읽는 값(Getter 가 있으면 그것)으로 본다. 고정 길이 배열은 원소마다
		void Field(const FProperty* P, const void* Container, const FString& Path, int32 Depth)
		{
			const FString Mine = Path + TEXT(".") + P->GetAuthoredName();
			P->PerformOperationWithGetter(const_cast<void*>(Container), nullptr, [&](const void* At)
			{
				if (P->ArrayDim == 1) See(P, At, Mine, Depth);
				else for (int32 i = 0; i < FMath::Min(P->ArrayDim, MaxElements); ++i) See(P, static_cast<const uint8*>(At) + i * P->GetElementSize(), FString::Printf(TEXT("%s[%d]"), *Mine, i), Depth + 1);
			});
		}

		void Fields(const UStruct* S, const void* Container, const FString& Path, int32 Depth)
		{
			for (TFieldIterator<FProperty> It(S); It; ++It) Field(*It, Container, Path, Depth);
		}

		// 게임이 선언한 칸만
		void Object(const UObject* O, const FString& Path, int32 Depth)
		{
			for (const UClass* C = O->GetClass(); C; C = C->GetSuperClass())
			{
				if (!IsGameClass(C)) continue;
				if (Depth == 0)
				{
					Part = O;
					Declared = C;
				}
				for (TFieldIterator<FProperty> It(C, EFieldIteratorFlags::ExcludeSuper); It; ++It) Field(*It, O, Path, Depth);
			}
		}
	};

	static void Scan(const FTrail& Trail, const FString& Want, FLevels& Known)
	{
		UObject* N = Trail.Last();
		FString Path;
		const auto Target = [&]
		{
			if (Path.IsEmpty()) Path = PathOf(Trail, false, &Known);
			return Path;
		};
		for (const UObject* P : PartsOf(N)) FSeeker{ Want, N, Target }.Object(P, FString(), 0);
		for (UObject* K : Children(N, false))
		{
			FTrail Next = Trail;
			Next.Add(K);
			Scan(Next, Want, Known);
		}
	}

	FJson Search(const FString& Value, bool bNext)
	{
		if (Value.IsEmpty()) return Fail(TEXT("search 에 value 가 필요합니다"));
		if (bNext)
		{
			if (!Hits) return Fail(TEXT("먼저 next 없이 search 로 처음 검색합니다"));
			Hits->RemoveAll([&Value](FHit& H)
			{
				if (!H.Target.IsEmpty() && !H.Object.IsValid()) return true;
				const FJson R = H.Target.IsEmpty() ? GetStatic(H.Prop) : GetProp(H.Object.Get(), H.Prop);
				if (!R->GetBoolField(TEXT("ok"))) return true;
				H.Value = R->TryGetField(TEXT("value"));
				return !Same(H.Value, Value);
			});
		}
		else
		{
			Hits.Emplace();
			FLevels Known;
			for (UObject* N : Roots(false)) Scan({ N }, Value, Known);
			// 트리에 안 나오는 게임 인스턴스 · 컨트롤러 · 서브시스템은 static 주소로
			for (UObject* X : Singles())
			{
				const AActor* A = Cast<AActor>(X);
				if (!A || A->IsHidden()) FSeeker{ Value, X, [] { return FString(); } }.Object(X, FString(), 0);
			}
		}
		TArray<TSharedPtr<FJsonValue>> Found;
		for (const FHit& H : *Hits)
		{
			if (Found.Num() == MaxShown) break;
			FJson F = MakeShared<FJsonObject>();
			if (!H.Target.IsEmpty()) F->SetStringField(TEXT("target"), H.Target);
			F->SetStringField(TEXT("prop"), H.Prop);
			F->SetField(TEXT("value"), H.Value);
			Found.Add(MakeShared<FJsonValueObject>(F));
		}
		FJson R = Ok();
		R->SetNumberField(TEXT("count"), Hits->Num());
		R->SetArrayField(TEXT("found"), Found);
		if (!bNext && Hits->Num() >= MaxHits) R->SetBoolField(TEXT("capped"), true);
		return R;
	}
}
