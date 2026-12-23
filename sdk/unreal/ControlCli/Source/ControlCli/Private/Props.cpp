// 칸 경로를 따라가며 읽고 쓴다. Getter · Setter 가 있으면 그쪽을 거친다(TextBlock.Text 를 쓰면 화면도 바뀐다)
#include "Props.h"

#include "Components/PanelWidget.h"
#include "Components/SceneComponent.h"
#include "Components/Widget.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/OutputDeviceNull.h"
#include "Misc/PackageName.h"
#include "Misc/ScopeExit.h"
#include "Nodes.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Subsystems/EngineSubsystem.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/EnumProperty.h"
#include "UObject/StructOnScope.h"
#include "UObject/TextProperty.h"
#include "UObject/UObjectIterator.h"

namespace ControlCli
{
	// ── 값 ↔ JSON ──

	// 0.1f 가 0.10000000149011612 로 보이지 않게 가장 짧은 글자로 바꾼 수
	static double Short(float V)
	{
		for (int32 Digits = 6; Digits < 9; ++Digits)
		{
			const FString S = FString::Printf(TEXT("%.*g"), Digits, V);
			if (FCString::Atof(*S) == V) return FCString::Atod(*S);
		}
		return V;
	}

	// 숫자 배열로 주고받는 엔진 구조체
	static bool IsVector(const UScriptStruct* S)
	{
		static const TSet<FName> Names = { TEXT("Vector"), TEXT("Vector2D"), TEXT("Vector4"), TEXT("Vector2f"), TEXT("Vector3f"), TEXT("Vector4f"), TEXT("Vector3d"), TEXT("Rotator"), TEXT("Rotator3f"),
			TEXT("Rotator3d"), TEXT("Quat"), TEXT("LinearColor"), TEXT("Color"), TEXT("IntPoint"), TEXT("IntVector"), TEXT("IntVector4") };
		return Names.Contains(S->GetFName());
	}

	// 선언한 차례의 숫자 칸. Color 만 B · G · R · A 로 선언돼 있어 바꾼다
	static TArray<const FNumericProperty*> Axes(const UScriptStruct* S)
	{
		TArray<const FNumericProperty*> Out;
		for (TFieldIterator<FNumericProperty> It(S); It; ++It) Out.Add(*It);
		if (S->GetFName() == TEXT("Color")) Swap(Out[0], Out[2]);
		return Out;
	}

	static const UEnum* EnumOf(const FProperty* P)
	{
		if (const FEnumProperty* E = CastField<FEnumProperty>(P)) return E->GetEnum();
		const FByteProperty* B = CastField<FByteProperty>(P);
		return B ? B->Enum.Get() : nullptr;
	}

	static const FNumericProperty* NumberOf(const FProperty* P)
	{
		if (const FEnumProperty* E = CastField<FEnumProperty>(P)) return E->GetUnderlyingProperty();
		return CastField<FNumericProperty>(P);
	}

	static const void* Nth(const FProperty* P, const void* At, int32 i)
	{
		return static_cast<const uint8*>(At) + i * P->GetElementSize();
	}

	TSharedPtr<FJsonValue> ToJson(const FProperty* P, const void* At, int32 Dim)
	{
		TArray<TSharedPtr<FJsonValue>> Many;
		if (Dim > 1)
		{
			for (int32 i = 0; i < Dim; ++i) Many.Add(ToJson(P, Nth(P, At, i)));
			return MakeShared<FJsonValueArray>(Many);
		}
		const auto Text = [](const FString& S) { return MakeShared<FJsonValueString>(S); };
		if (const FBoolProperty* B = CastField<FBoolProperty>(P)) return MakeShared<FJsonValueBoolean>(B->GetPropertyValue(At));
		if (const UEnum* E = EnumOf(P)) return Text(E->GetAuthoredNameStringByValue(NumberOf(P)->GetSignedIntPropertyValue(At)));
		if (const FNumericProperty* N = NumberOf(P))
		{
			if (N->IsA<FUInt64Property>()) return MakeShared<FJsonValueNumber>(double(N->GetUnsignedIntPropertyValue(At)));
			if (N->IsInteger()) return MakeShared<FJsonValueNumber>(double(N->GetSignedIntPropertyValue(At)));
			const double V = N->IsA<FFloatProperty>() ? Short(float(N->GetFloatingPointPropertyValue(At))) : N->GetFloatingPointPropertyValue(At);
			if (FMath::IsFinite(V)) return MakeShared<FJsonValueNumber>(V);
			return Text(LexToString(V));
		}
		if (const FStrProperty* S = CastField<FStrProperty>(P)) return Text(S->GetPropertyValue(At));
		if (const FNameProperty* S = CastField<FNameProperty>(P)) return Text(S->GetPropertyValue(At).ToString());
		if (const FTextProperty* S = CastField<FTextProperty>(P)) return Text(S->GetPropertyValue(At).ToString());
		if (const FObjectPropertyBase* O = CastField<FObjectPropertyBase>(P))
		{
			const UObject* V = O->GetObjectPropertyValue(At);
			// 아직 불러오지 않은 에셋(TSoftObjectPtr)은 비어 보인다. 적혀 있는 경로를 준다
			const FSoftObjectProperty* Soft = CastField<FSoftObjectProperty>(P);
			if (!V && Soft && !Soft->GetPropertyValue(At).IsNull()) return Text(Soft->GetPropertyValue(At).ToString());
			if (!IsValid(V)) return MakeShared<FJsonValueNull>();
			return Text(V->IsA<AActor>() || V->IsA<UWidget>() ? NameOf(V) : V->GetPathName());
		}
		if (const FStructProperty* S = CastField<FStructProperty>(P); S && IsVector(S->Struct))
		{
			for (const FNumericProperty* N : Axes(S->Struct)) Many.Add(ToJson(N, N->ContainerPtrToValuePtr<void>(At)));
			return MakeShared<FJsonValueArray>(Many);
		}
		if (const FArrayProperty* A = CastField<FArrayProperty>(P))
		{
			FScriptArrayHelper H(A, At);
			for (int32 i = 0; i < H.Num(); ++i) Many.Add(ToJson(A->Inner, H.GetElementPtr(i)));
			return MakeShared<FJsonValueArray>(Many);
		}
		if (const FSetProperty* A = CastField<FSetProperty>(P))
		{
			FScriptSetHelper H(A, At);
			for (FScriptSetHelper::FIterator It(H); It; ++It) Many.Add(ToJson(A->ElementProp, H.GetElementPtr(It)));
			return MakeShared<FJsonValueArray>(Many);
		}
		if (const FMapProperty* M = CastField<FMapProperty>(P))
		{
			FScriptMapHelper H(M, At);
			FJson Out = MakeShared<FJsonObject>();
			for (FScriptMapHelper::FIterator It(H); It; ++It) Out->SetField(KeyText(M, H.GetKeyPtr(It)), ToJson(M->ValueProp, H.GetValuePtr(It)));
			return MakeShared<FJsonValueObject>(Out);
		}
		FString S;
		P->ExportText_Direct(S, At, nullptr, nullptr, PPF_None);
		return Text(S);
	}

	// 사전의 키. 좌표나 구조체 키도 글자로 바꾼다([1,2])
	FString KeyText(const FMapProperty* M, const void* Key)
	{
		return ToText(ToJson(M->KeyProp, Key));
	}

	// 끝까지 십진수일 때만 받는다. 엔진은 앞의 숫자만 읽고 나머지를 버려 "1,000" 이 1 이 된다
	static bool ToNumber(const FString& Text, double& Out)
	{
		for (const TCHAR C : Text) if (!FChar::IsDigit(C) && !FCString::Strchr(TEXT("+-.eE"), C)) return false;
		const auto Plain = StringCast<ANSICHAR>(*Text);
		ANSICHAR* End = nullptr;
		Out = strtod(Plain.Get(), &End);
		return End != Plain.Get() && *End == 0 && FMath::IsFinite(Out);
	}

	// 칸에 그대로 들어갈 때만 넣는다. 엔진에 맡기면 정수 칸의 1.5 는 1, uint8 의 300 은 44 가 된다
	static bool Put(const FNumericProperty* N, void* At, double V, const FString& Text = FString())
	{
		if (!N->IsInteger())
		{
			if (N->IsA<FFloatProperty>() && !FMath::IsFinite(float(V))) return false;
			N->SetFloatingPointPropertyValue(At, V);
			return true;
		}
		if (V != FMath::TruncToDouble(V)) return false;
		// 2^53 부터는 실수가 끝자리를 잃어 적힌 글자를 그대로 쓴다. 따로 넣어 보고 도로 읽은 글자가 같을 때만 옮긴다
		const FString Whole = FMath::Abs(V) < 9007199254740992.0 ? LexToString(int64(V)) : Text;
		alignas(8) uint8 Made[8] = {};
		N->SetNumericPropertyValueFromString(Made, *Whole);
		if (N->GetNumericPropertyValueToString(Made) != Whole) return false;
		N->CopyCompleteValue(At, Made);
		return true;
	}

	static FString TypeOf(const FProperty* P)
	{
		if (!P) return TEXT("void");
		if (P->IsA<FStrProperty>()) return TEXT("String");
		if (P->IsA<FNameProperty>()) return TEXT("Name");
		if (P->IsA<FTextProperty>()) return TEXT("Text");
		if (const UEnum* E = EnumOf(P)) return E->GetName();
		if (const FObjectPropertyBase* O = CastField<FObjectPropertyBase>(P)) return ClassNameOf(O->PropertyClass);
		if (const FStructProperty* S = CastField<FStructProperty>(P)) return S->Struct->GetName();
		if (const FArrayProperty* A = CastField<FArrayProperty>(P)) return FString::Printf(TEXT("Array<%s>"), *TypeOf(A->Inner));
		if (const FSetProperty* A = CastField<FSetProperty>(P)) return FString::Printf(TEXT("Set<%s>"), *TypeOf(A->ElementProp));
		if (const FMapProperty* M = CastField<FMapProperty>(P)) return FString::Printf(TEXT("Map<%s, %s>"), *TypeOf(M->KeyProp), *TypeOf(M->ValueProp));
		return P->GetCPPType();
	}

	// 글자를 그 칸의 타입으로 바꿔 넣는다. get 이 주는 형태를 그대로 받는다. 못 넣으면 이유를 돌려준다
	static FString FromText(const FProperty* P, void* At, const FString& Text)
	{
		const FString Bad = FString::Printf(TEXT("\"%s\"은 %s 가 아닙니다"), *Text, *TypeOf(P));
		if (const FBoolProperty* B = CastField<FBoolProperty>(P))
		{
			const bool bTrue = Text.Equals(TEXT("true"), ESearchCase::IgnoreCase);
			if (!bTrue && !Text.Equals(TEXT("false"), ESearchCase::IgnoreCase)) return Bad;
			B->SetPropertyValue(At, bTrue);
			return {};
		}
		if (const UEnum* E = EnumOf(P))
		{
			for (int32 i = 0; i < E->NumEnums(); ++i)
			{
				if (!E->GetAuthoredNameStringByIndex(i).Equals(Text, ESearchCase::IgnoreCase) && !E->GetNameStringByIndex(i).Equals(Text, ESearchCase::IgnoreCase)) continue;
				NumberOf(P)->SetIntPropertyValue(At, E->GetValueByIndex(i));
				return {};
			}
			return Bad;
		}
		if (const FNumericProperty* N = NumberOf(P))
		{
			double V;
			return ToNumber(Text, V) && Put(N, At, V, Text) ? FString() : Bad;
		}
		if (const FStrProperty* S = CastField<FStrProperty>(P)) return S->SetPropertyValue(At, Text), FString();
		if (const FNameProperty* S = CastField<FNameProperty>(P))
		{
			// 더 긴 이름을 만들면 엔진이 게임을 끝낸다
			if (Text.Len() >= NAME_SIZE) return FString::Printf(TEXT("Name 은 %d자까지입니다(받은 것 %d자)"), NAME_SIZE - 1, Text.Len());
			return S->SetPropertyValue(At, FName(*Text)), FString();
		}
		if (const FTextProperty* S = CastField<FTextProperty>(P)) return S->SetPropertyValue(At, FText::FromString(Text)), FString();
		if (const FObjectPropertyBase* O = CastField<FObjectPropertyBase>(P))
		{
			if (Text.IsEmpty() || Text == TEXT("null")) return O->SetObjectPropertyValue(At, nullptr), FString();
			// 트리의 주소로 고른 것이거나 에셋 경로. ImportText 는 없는 경로를 조용히 null 로 넣어 쓰지 않는다
			const FFound F = Find(Text, true);
			UObject* V = nullptr;
			if (F.Trail.Num() > 0) V = F.Trail.Last();
			// 에셋 경로 형식이 아닌 것(//BP_Enemy)을 불러오라고 하면 엔진이 게임을 끝낸다
			else if (Text.Len() < NAME_SIZE && FPackageName::IsValidObjectPath(Text)) V = StaticLoadObject(O->PropertyClass, nullptr, *Text, nullptr, LOAD_NoWarn | LOAD_Quiet);
			else return F.Problem;
			if (!V || !V->IsA(O->PropertyClass)) return Bad;
			return O->SetObjectPropertyValue(At, V), FString();
		}
		// 값이 여럿인 칸은 사본에 넣고 다 맞을 때만 옮긴다. 바로 넣으면 중간에 틀렸을 때 앞의 것만 바뀐 채 남는다
		void* Made = P->AllocateAndInitializeValue();
		ON_SCOPE_EXIT { P->DestroyAndFreeValue(Made); };
		P->CopyCompleteValue(Made, At);
		if (const FStructProperty* S = CastField<FStructProperty>(P); S && IsVector(S->Struct) && Text.StartsWith(TEXT("[")))
		{
			TArray<TSharedPtr<FJsonValue>> Many;
			const TArray<const FNumericProperty*> Into = Axes(S->Struct);
			if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Many) || Many.Num() != Into.Num()) return Bad;
			for (int32 i = 0; i < Into.Num(); ++i)
			{
				double V;
				if (!Many[i]->TryGetNumber(V) || !Put(Into[i], Into[i]->ContainerPtrToValuePtr<void>(Made), V)) return Bad;
			}
		}
		else
		{
			FOutputDeviceNull Quiet;
			if (!P->ImportText_Direct(*Text, Made, nullptr, PPF_None, &Quiet)) return Bad;
		}
		P->CopyCompleteValue(At, Made);
		return {};
	}

	static TOptional<int32> LengthOf(const FProperty* P, const void* At, int32 Dim)
	{
		if (Dim > 1) return Dim;
		if (const FArrayProperty* A = CastField<FArrayProperty>(P)) return FScriptArrayHelper(A, At).Num();
		if (const FSetProperty* A = CastField<FSetProperty>(P)) return FScriptSetHelper(A, At).Num();
		if (const FMapProperty* M = CastField<FMapProperty>(P)) return FScriptMapHelper(M, At).Num();
		return {};
	}

	// ── 칸 경로 ──

	struct FPart
	{
		FString Name;
		// 대괄호 안 — 정수이거나 따옴표로 감싼 글자
		TArray<FString> At;
	};

	static FString Split(const FString& Path, TArray<FPart>& Out)
	{
		int32 i = 0;
		while (i <= Path.Len())
		{
			FPart P;
			const int32 Start = i;
			while (i < Path.Len() && Path[i] != '.' && Path[i] != '[') P.Name.AppendChar(Path[i++]);
			while (i < Path.Len() && Path[i] == '[')
			{
				const bool bKey = Path.Mid(i, 2) == TEXT("[\"");
				const int32 End = Path.Find(bKey ? TEXT("\"]") : TEXT("]"), ESearchCase::CaseSensitive, ESearchDir::FromStart, i + 2);
				const FString Inside = End < 0 ? FString() : Path.Mid(i + 1, End - i - (bKey ? 0 : 1));
				if (End < 0 || (!bKey && !Inside.IsNumeric())) return FString::Printf(TEXT("%s — 원소 번호는 [0] · [-1] 처럼 정수로, 사전 키는 [\"STR\"] 처럼 따옴표로 씁니다"), *Path.Mid(Start));
				P.At.Add(Inside);
				i = End + (bKey ? 2 : 1);
			}
			if (P.Name.IsEmpty() || (i < Path.Len() && Path[i] != '.')) return FString::Printf(TEXT("칸 경로 %s 의 꼴이 틀렸습니다 — 컴포넌트.칸[.칸…]"), *Path);
			Out.Add(MoveTemp(P));
			++i;
		}
		return {};
	}

	// BP 구조체의 칸은 속성 이름 뒤에 번호가 붙어 있어 만든 사람이 적은 이름으로 견준다
	const FProperty* FieldOf(const UStruct* S, const FString& Name)
	{
		for (TFieldIterator<FProperty> It(S); It; ++It) if (It->GetAuthoredName().Equals(Name, ESearchCase::IgnoreCase)) return *It;
		return nullptr;
	}

	// 이름을 짐작하지 않게 있는 칸을 붙인다 — 게임이 선언한 것이 있으면 그것만, 앞 20개
	static FString Known(const UStruct* S)
	{
		TArray<FString> Own, All;
		for (TFieldIterator<FProperty> It(S); It; ++It)
		{
			const UClass* C = It->GetOwnerClass();
			(C && IsGameClass(C) ? Own : All).Add(It->GetAuthoredName());
		}
		TArray<FString>& Names = Own.Num() > 0 ? Own : All;
		if (Names.IsEmpty()) return {};
		const int32 More = Names.Num() - 20;
		if (More > 0) Names.SetNum(20);
		return TEXT(" — 있는 칸: ") + FString::Join(Names, TEXT(" · ")) + (More > 0 ? FString::Printf(TEXT(" 외 %d개"), More) : FString());
	}

	// 경로를 따라 읽은 자리. Getter 로 읽은 것은 사본이라 끝날 때까지 들고 있는다
	struct FWalk
	{
		const FProperty* Type = nullptr;
		const void* At = nullptr;
		// 고정 길이 배열(int32 Ammo[4])을 통째로 짚고 있으면 그 길이, 아니면 1
		int32 Dim = 1;
		// .Count
		TOptional<int32> Count;
		FString Problem;
		TArray<TSharedPtr<void>> Copies;
		// 지나온 마지막 객체와 그 칸, 그 칸 안의 구조체 칸들. 쓸 때 쓴다
		UObject* Owner = nullptr;
		const FProperty* Head = nullptr;
		TArray<const FProperty*> Inner;

		void Read(const FProperty* P, const void* Container)
		{
			Type = P;
			Dim = P->ArrayDim;
			if (!P->HasGetter())
			{
				At = P->ContainerPtrToValuePtr<void>(Container);
				return;
			}
			void* Copy = P->AllocateAndInitializeValue();
			P->GetValue_InContainer(Container, Copy);
			// Getter 는 참거짓을 첫 바이트에 적는다. 비트로 저장하는 칸(bIsEnabled)이면 제 비트로 옮긴다
			if (const FBoolProperty* B = CastField<FBoolProperty>(P)) B->SetPropertyValue(Copy, *static_cast<const bool*>(Copy));
			Copies.Add(TSharedPtr<void>(Copy, [P](void* X) { P->DestroyAndFreeValue(X); }));
			At = Copy;
		}

		bool Element(const FString& Inside, const FString& Shown)
		{
			const bool bKey = Inside.StartsWith(TEXT("\""));
			const FString Key = bKey ? Inside.Mid(1, Inside.Len() - 2) : Inside;
			if (const FMapProperty* M = CastField<FMapProperty>(Type))
			{
				FScriptMapHelper H(M, At);
				TArray<FString> Keys;
				for (FScriptMapHelper::FIterator It(H); It; ++It)
				{
					const FString K = KeyText(M, H.GetKeyPtr(It));
					Keys.Add(K);
					if (!K.Equals(Key, ESearchCase::CaseSensitive)) continue;
					Type = M->ValueProp;
					At = H.GetValuePtr(It);
					return true;
				}
				const int32 More = Keys.Num() - 20;
				if (More > 0) Keys.SetNum(20);
				Problem = FString::Printf(TEXT("%s 에 [%s] 키가 없습니다 — %s%s"), *Shown, *Inside, Keys.IsEmpty() ? TEXT("비어 있습니다") : *(TEXT("있는 키: ") + FString::Join(Keys, TEXT(" · "))),
					More > 0 ? *FString::Printf(TEXT(" 외 %d개"), More) : TEXT(""));
				return false;
			}
			const FArrayProperty* A = CastField<FArrayProperty>(Type);
			if ((!A && Dim == 1) || bKey)
			{
				Problem = FString::Printf(TEXT("%s 은 %s 아니라 [%s] 을 읽을 수 없습니다"), *Shown, bKey ? TEXT("사전이") : TEXT("배열 · 사전이"), *Inside);
				return false;
			}
			const int32 Num = *LengthOf(Type, At, Dim);
			const int32 i = FCString::Atoi(*Key) + (Key.StartsWith(TEXT("-")) ? Num : 0);
			if (i < 0 || i >= Num)
			{
				Problem = FString::Printf(TEXT("%s 은 %d개라 [%s] 이 없습니다"), *Shown, Num, *Inside);
				return false;
			}
			At = A ? FScriptArrayHelper(A, At).GetElementPtr(i) : Nth(Type, At, i);
			if (A) Type = A->Inner;
			Dim = 1;
			return true;
		}

		bool Go(UObject* From, const TArray<FPart>& Parts)
		{
			const UStruct* In = From->GetClass();
			const void* Container = Owner = From;
			FString Shown = NameOf(From);
			for (int32 k = 0; k < Parts.Num(); ++k)
			{
				const FPart& P = Parts[k];
				if (k > 0)
				{
					if (P.Name == TEXT("Count") && P.At.IsEmpty() && (Count = LengthOf(Type, At, Dim))) continue;
					In = nullptr;
					const FObjectPropertyBase* O = Dim == 1 ? CastField<FObjectPropertyBase>(Type) : nullptr;
					if (const FStructProperty* S = CastField<FStructProperty>(Type); S && Dim == 1)
					{
						In = S->Struct;
						Container = At;
					}
					else if (O)
					{
						UObject* V = O->GetObjectPropertyValue(At);
						if (!IsValid(V))
						{
							Problem = FString::Printf(TEXT("%s 이 비어 있어(null) %s 을 읽을 수 없습니다"), *Shown, *P.Name);
							return false;
						}
						In = V->GetClass();
						Container = Owner = V;
						Head = nullptr;
						Inner.Reset();
					}
				}
				const FProperty* Field = In ? FieldOf(In, P.Name) : nullptr;
				if (!Field)
				{
					Problem = FString::Printf(TEXT("%s 에 %s 칸이 없습니다%s"), *Shown, *P.Name, In ? *Known(In) : TEXT(""));
					return false;
				}
				Read(Field, Container);
				if (Head) Inner.Add(Field);
				else Head = Field;
				Shown += (k == 0 ? TEXT(" 의 ") : TEXT(".")) + P.Name;
				for (const FString& Inside : P.At)
				{
					if (!Element(Inside, Shown)) return false;
					Shown += TEXT("[") + Inside + TEXT("]");
				}
			}
			return true;
		}
	};

	UObject* PartOf(UObject* N, FString& Path)
	{
		FString First, Rest;
		if (!Path.Split(TEXT("."), &First, &Rest) || Rest.IsEmpty()) return N;
		for (UObject* P : PartsOf(N))
		{
			bool bMine = P != N && P->GetName().Equals(First, ESearchCase::CaseSensitive);
			for (const UClass* C = P->GetClass(); C && !bMine; C = C->GetSuperClass()) bMine = ClassNameOf(C).Equals(First, ESearchCase::CaseSensitive);
			if (!bMine) continue;
			Path = Rest;
			return P;
		}
		return N;
	}

	static FJson Value(const TSharedPtr<FJsonValue>& V)
	{
		FJson R = Ok();
		R->SetField(TEXT("value"), V);
		return R;
	}

	FJson GetProp(UObject* N, const FString& Path)
	{
		FString Rest = Path;
		UObject* On = PartOf(N, Rest);
		TArray<FPart> Parts;
		const FString Problem = Split(Rest, Parts);
		if (!Problem.IsEmpty()) return Fail(Problem);
		FWalk W;
		if (!W.Go(On, Parts)) return Fail(W.Problem);
		return Value(W.Count ? TSharedPtr<FJsonValue>(MakeShared<FJsonValueNumber>(*W.Count)) : ToJson(W.Type, W.At, W.Dim));
	}

	// 값을 바로 써 넣은 뒤 화면에 비치게 한다
	static void Refresh(UObject* On)
	{
		if (USceneComponent* C = Cast<USceneComponent>(On)) C->UpdateComponentToWorld(EUpdateTransformFlags::None, ETeleportType::TeleportPhysics);
		if (UActorComponent* C = Cast<UActorComponent>(On)) C->MarkRenderStateDirty();
		if (AActor* A = Cast<AActor>(On)) A->UpdateComponentVisibility();
		if (UWidget* W = Cast<UWidget>(On)) W->SynchronizeProperties();
	}

	FJson SetProp(UObject* N, const FString& Path, const FString& Text)
	{
		if (Path.Contains(TEXT("["))) return Fail(FString::Printf(TEXT("%s — 목록 원소 · 사전 키([i] · [\"키\"])는 읽기만 합니다"), *Path));
		FString Rest = Path;
		UObject* On = PartOf(N, Rest);
		TArray<FPart> Parts;
		const FString Problem = Split(Rest, Parts);
		if (!Problem.IsEmpty()) return Fail(Problem);
		FWalk W;
		if (!W.Go(On, Parts)) return Fail(W.Problem);
		if (W.Count || W.Dim > 1) return Fail(FString::Printf(TEXT("%s 는 읽기만 합니다"), *Path));
		// 마지막 객체의 칸 하나(Head)를 고친다. 그 안의 구조체 칸(Location.Y)이면 구조체째 읽어 고친 뒤 다시 넣는다
		FString Bad;
		W.Head->PerformOperationWithSetter(W.Owner, W.Head->ContainerPtrToValuePtr<void>(W.Owner), [&](void* Whole)
		{
			void* At = Whole;
			for (const FProperty* I : W.Inner) At = I->ContainerPtrToValuePtr<void>(At);
			Bad = FromText(W.Type, At, Text);
			// Setter 도 참거짓을 첫 바이트에서 읽는다
			const FBoolProperty* B = CastField<FBoolProperty>(W.Head);
			if (B && B->HasSetter() && Bad.IsEmpty()) *static_cast<bool*>(Whole) = B->GetPropertyValue(Whole);
		});
		if (!Bad.IsEmpty()) return Fail(Bad);
		if (!W.Head->HasSetter()) Refresh(W.Owner);
		return GetProp(N, Path);
	}

	// ── 메서드 ──

	FString ToText(const TSharedPtr<FJsonValue>& V)
	{
		if (V->Type == EJson::String) return V->AsString();
		if (V->Type == EJson::Boolean) return V->AsBool() ? TEXT("true") : TEXT("false");
		if (V->Type == EJson::Number)
		{
			const double D = V->AsNumber();
			return D == FMath::TruncToDouble(D) ? LexToString(int64(D)) : FString::SanitizeFloat(D);
		}
		FString Out;
		const auto Writer = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Out);
		if (V->Type == EJson::Array) FJsonSerializer::Serialize(V->AsArray(), Writer);
		if (V->Type == EJson::Object) FJsonSerializer::Serialize(V->AsObject().ToSharedRef(), Writer);
		return Out;
	}

	static bool IsInput(const FProperty* P)
	{
		return !P->HasAnyPropertyFlags(CPF_ReturnParm) && (!P->HasAnyPropertyFlags(CPF_OutParm) || P->HasAnyPropertyFlags(CPF_ReferenceParm));
	}

	// 엔진의 static 함수가 어느 월드인지 받는 칸 — SDK 가 채운다. BP 함수 라이브러리의 함수에는 __WorldContext 가 숨어 있다
	static bool IsWorldContext(const FProperty* P)
	{
		static const TSet<FName> Names = { TEXT("WorldContextObject"), TEXT("WorldContext"), TEXT("__WorldContext") };
		return P->IsA<FObjectPropertyBase>() && Names.Contains(P->GetFName());
	}

	// 있는 이름만 찾는다. 글자를 그대로 엔진 이름으로 만들면 1023자가 넘을 때 게임이 죽는다
	static UFunction* FunctionOf(const UObject* On, const FString& Name)
	{
		return On->FindFunction(FName(*Name, FNAME_Find));
	}

	static FJson Invoke(UObject* On, UFunction* F, const TArray<TSharedPtr<FJsonValue>>& Args)
	{
		FStructOnScope Memory(F);
		TArray<const FProperty*> Inputs, Outputs;
		for (TFieldIterator<FProperty> It(F); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
		{
			if (!IsInput(*It)) Outputs.Add(*It);
			else if (IsWorldContext(*It)) CastFieldChecked<FObjectPropertyBase>(*It)->SetObjectPropertyValue(It->ContainerPtrToValuePtr<void>(Memory.GetStructMemory()), GameWorld());
			else Inputs.Add(*It);
		}
		if (Inputs.Num() != Args.Num())
		{
			TArray<FString> Types;
			for (const FProperty* P : Inputs) Types.Add(P->GetName() + TEXT(" ") + TypeOf(P));
			return Fail(FString::Printf(TEXT("%s 은 인자 %d개를 받습니다(받은 것 %d개) — (%s)"), *F->GetName(), Inputs.Num(), Args.Num(), *FString::Join(Types, TEXT(", "))));
		}
		for (int32 i = 0; i < Args.Num(); ++i)
		{
			const FString Bad = FromText(Inputs[i], Inputs[i]->ContainerPtrToValuePtr<void>(Memory.GetStructMemory()), ToText(Args[i]));
			if (!Bad.IsEmpty()) return Fail(Bad);
		}
		On->ProcessEvent(F, Memory.GetStructMemory());
		// BP 함수는 나가는 칸이 여럿일 수 있다 — 하나면 그 값, 여럿이면 이름마다
		if (Outputs.IsEmpty()) return Value(MakeShared<FJsonValueNull>());
		if (Outputs.Num() == 1) return Value(ToJson(Outputs[0], Outputs[0]->ContainerPtrToValuePtr<void>(Memory.GetStructMemory())));
		FJson Many = MakeShared<FJsonObject>();
		for (const FProperty* P : Outputs) Many->SetField(P->GetName(), ToJson(P, P->ContainerPtrToValuePtr<void>(Memory.GetStructMemory())));
		return Value(MakeShared<FJsonValueObject>(Many));
	}

	FJson CallOn(UObject* N, const FString& Method, const TArray<TSharedPtr<FJsonValue>>& Args)
	{
		FString Name = Method;
		UObject* On = PartOf(N, Name);
		UFunction* F = FunctionOf(On, Name);
		if (F) return Invoke(On, F, Args);
		TArray<FString> Classes;
		for (const UObject* P : PartsOf(N)) Classes.AddUnique(ClassNameOf(P->GetClass()));
		return Fail(FString::Printf(TEXT("%s 에 메서드 %s 이 없습니다 — UFUNCTION 이나 BP 함수만 부릅니다(%s)"), *NameOf(N), *Method, *FString::Join(Classes, TEXT(" · "))));
	}

	// ── static ──

	TArray<UObject*> Singles()
	{
		TArray<UObject*> Out;
		const UWorld* W = GameWorld();
		if (!W) return Out;
		UGameInstance* Game = W->GetGameInstance();
		APlayerController* PC = W->GetFirstPlayerController();
		ULocalPlayer* Player = PC ? PC->GetLocalPlayer() : nullptr;
		Out = { Game, W->GetAuthGameMode(), W->GetGameState(), PC, Player, W->GetWorldSettings(), GEngine->GameViewport, GEngine->GetGameUserSettings() };
		if (PC) Out.Append(TArray<UObject*>{ PC->PlayerState.Get(), PC->GetPawn(), PC->GetHUD() });
		if (Game) for (UGameInstanceSubsystem* S : Game->GetSubsystemArrayCopy<UGameInstanceSubsystem>()) Out.Add(S);
		if (Player) for (ULocalPlayerSubsystem* S : Player->GetSubsystemArrayCopy<ULocalPlayerSubsystem>()) Out.Add(S);
		for (UWorldSubsystem* S : W->GetSubsystemArrayCopy<UWorldSubsystem>()) Out.Add(S);
		for (UEngineSubsystem* S : GEngine->GetEngineSubsystemArrayCopy<UEngineSubsystem>()) Out.Add(S);
		Out.RemoveAll([](const UObject* X) { return !IsValid(X); });
		return Out;
	}

	static UClass* ClassByName(const FString& Name, FString& Problem)
	{
		TArray<UClass*> Found;
		for (TObjectIterator<UClass> It; It; ++It)
		{
			if (!It->HasAnyClassFlags(CLASS_NewerVersionExists) && (Name.StartsWith(TEXT("/")) ? It->GetPathName() : ClassNameOf(*It)).Equals(Name, ESearchCase::CaseSensitive)) Found.Add(*It);
		}
		if (Found.Num() > 1 && Found.ContainsByPredicate([](const UClass* C) { return IsGameClass(C); })) Found.RemoveAll([](const UClass* C) { return !IsGameClass(C); });
		if (Found.Num() == 1) return Found[0];
		if (Found.IsEmpty()) Problem = FString::Printf(TEXT("타입 %s 이 없습니다 — C++ 클래스는 앞의 A · U 를 뺀 이름이고, BP 는 게임이 불러온 것만 찾습니다"), *Name);
		else Problem = FString::Printf(TEXT("타입 %s 이 %d개입니다 — 전체 이름(%s)으로 씁니다"), *Name, Found.Num(), *Found[0]->GetPathName());
		return nullptr;
	}

	// 타입.칸 → 볼 객체. Path 에는 칸만 남긴다. bCall 이면 static 함수를 부를 것이라 클래스만 있으면 된다
	static UObject* OwnerOf(FString& Path, UClass*& Class, FString& Problem, bool bCall = false)
	{
		// 전체 이름은 /Script/Game.Cheats.AddGold 처럼 점이 하나 더 있다
		const int32 From = Path.StartsWith(TEXT("/")) ? Path.Find(TEXT(".")) + 1 : 0;
		const int32 Dot = Path.Find(TEXT("."), ESearchCase::CaseSensitive, ESearchDir::FromStart, From);
		if (Dot <= 0)
		{
			Problem = FString::Printf(TEXT("%s 은 타입.칸 꼴이어야 합니다 — BP_GameInstance.Gold · KismetSystemLibrary.ExecuteConsoleCommand"), *Path);
			return nullptr;
		}
		const FString Type = Path.Left(Dot);
		Path.RightChopInline(Dot + 1);
		static TMap<FString, TWeakObjectPtr<UClass>> Known;
		TWeakObjectPtr<UClass>& Held = Known.FindOrAdd(Type);
		if (!Held.IsValid()) Held = ClassByName(Type, Problem);
		Class = Held.Get();
		if (!Class) return nullptr;
		for (UObject* X : Singles()) if (X->IsA(Class)) return X;
		// 게임이 그때그때 만드는 것이다. 기본 객체의 값은 지금 값이 아니고, 거기 쓰면 다음에 만들 것이 바뀐다
		if (!bCall && (Class->IsChildOf<AActor>() || Class->IsChildOf<UActorComponent>() || Class->IsChildOf<UWidget>() || Class->IsChildOf<USubsystem>() || Class->IsChildOf<UGameInstance>()))
		{
			Problem = FString::Printf(TEXT("%s 은 지금 살아 있지 않거나 하나뿐인 것이 아닙니다 — 트리에 있으면 그 주소로 get · set 합니다"), *Type);
			return nullptr;
		}
		return Class->GetDefaultObject();
	}

	FJson GetStatic(const FString& Path)
	{
		FString Rest = Path, Problem;
		UClass* Class;
		UObject* On = OwnerOf(Rest, Class, Problem);
		return On ? GetProp(On, Rest) : Fail(Problem);
	}

	FJson SetStatic(const FString& Path, const FString& Text)
	{
		FString Rest = Path, Problem;
		UClass* Class;
		UObject* On = OwnerOf(Rest, Class, Problem);
		return On ? SetProp(On, Rest, Text) : Fail(Problem);
	}

	FJson CallStatic(const FString& Path, const TArray<TSharedPtr<FJsonValue>>& Args)
	{
		FString Name = Path, Problem;
		UClass* Class = nullptr;
		UObject* On = OwnerOf(Name, Class, Problem, true);
		if (!On) return Fail(Problem);
		UFunction* F = FunctionOf(On, Name);
		if (!F) return Fail(FString::Printf(TEXT("%s 에 메서드 %s 이 없습니다 — UFUNCTION 이나 BP 함수만 부릅니다"), *ClassNameOf(Class), *Name));
		if (!F->HasAnyFunctionFlags(FUNC_Static) && On->HasAnyFlags(RF_ClassDefaultObject)) return Fail(FString::Printf(TEXT("%s 는 static 이 아닙니다 — 오브젝트에 call 로 부릅니다"), *Path));
		return Invoke(On, F, Args);
	}

	// ── 목록 ──

	FJson Components(UObject* N)
	{
		TArray<TSharedPtr<FJsonValue>> Out;
		for (const UObject* P : PartsOf(N))
		{
			FJson C = MakeShared<FJsonObject>();
			C->SetStringField(TEXT("name"), ClassNameOf(P->GetClass()));
			C->SetStringField(TEXT("type"), P->GetClass()->GetPathName());
			// 같은 클래스가 여럿일 때 칸 주소의 앞 단어로 쓴다
			if (P != N) C->SetStringField(TEXT("instance"), P->GetName());
			Out.Add(MakeShared<FJsonValueObject>(C));
		}
		FJson R = Ok();
		R->SetArrayField(TEXT("components"), Out);
		return R;
	}

	// 목록 · 사전은 값 대신 길이만 싣는다. 펼칠지 정할 때 본다
	static TSharedPtr<FJsonValue> Entry(const FProperty* P, const void* Container)
	{
		FWalk W;
		W.Read(P, Container);
		FJson E = MakeShared<FJsonObject>();
		E->SetStringField(TEXT("name"), P->GetAuthoredName());
		E->SetStringField(TEXT("type"), W.Dim > 1 ? FString::Printf(TEXT("Array<%s>"), *TypeOf(P)) : TypeOf(P));
		if (const TOptional<int32> Length = LengthOf(P, W.At, W.Dim)) E->SetNumberField(TEXT("count"), *Length);
		else E->SetField(TEXT("value"), ToJson(P, W.At));
		return MakeShared<FJsonValueObject>(E);
	}

	// 게임이 선언한 칸과 메서드. 엔진 클래스를 짚었으면 그 클래스가 선언한 것만
	static FJson DescribeObject(const UObject* O, const UClass* Class)
	{
		TArray<TSharedPtr<FJsonValue>> Fields, Methods;
		const auto Mine = [Class](const UClass* C) { return C == Class || (IsGameClass(Class) && IsGameClass(C)); };
		for (const UClass* C = Class; C && Mine(C); C = C->GetSuperClass())
		{
			for (TFieldIterator<FProperty> It(C, EFieldIteratorFlags::ExcludeSuper); It; ++It) Fields.Add(Entry(*It, O));
			for (TFieldIterator<UFunction> It(C, EFieldIteratorFlags::ExcludeSuper); It; ++It)
			{
				// BP 가 이벤트마다 스스로 만든 함수
				if (It->GetName().StartsWith(TEXT("ExecuteUbergraph")) || It->GetName().Contains(TEXT("__"))) continue;
				FJson M = MakeShared<FJsonObject>();
				TArray<TSharedPtr<FJsonValue>> Args;
				TArray<FString> Returns;
				for (TFieldIterator<FProperty> P(*It); P && P->HasAnyPropertyFlags(CPF_Parm); ++P)
				{
					if (!IsInput(*P)) Returns.Add(TypeOf(*P));
					else if (!IsWorldContext(*P)) Args.Add(MakeShared<FJsonValueString>(TypeOf(*P)));
				}
				M->SetStringField(TEXT("name"), It->GetName());
				M->SetArrayField(TEXT("args"), Args);
				M->SetStringField(TEXT("returns"), Returns.IsEmpty() ? TEXT("void") : FString::Join(Returns, TEXT(", ")));
				if (It->HasAnyFunctionFlags(FUNC_Static)) M->SetBoolField(TEXT("static"), true);
				Methods.Add(MakeShared<FJsonValueObject>(M));
			}
		}
		FJson R = Ok();
		R->SetArrayField(TEXT("fields"), Fields);
		R->SetArrayField(TEXT("properties"), {});
		R->SetArrayField(TEXT("methods"), Methods);
		return R;
	}

	FJson Members(UObject* N, const FString& Component)
	{
		TArray<FString> Names;
		for (const UObject* P : PartsOf(N))
		{
			for (const UClass* C = P->GetClass(); C && C != UObject::StaticClass(); C = C->GetSuperClass())
			{
				if (ClassNameOf(C) == Component || C->GetPathName() == Component) return DescribeObject(P, C);
			}
			Names.AddUnique(ClassNameOf(P->GetClass()));
		}
		// 컴포넌트.칸[i]… 는 그 칸이 가리키는 것을 펼친다
		FString Rest = Component;
		UObject* On = PartOf(N, Rest);
		if (Rest == Component) return Fail(FString::Printf(TEXT("%s 에 컴포넌트 %s 이 없습니다(%s)"), *NameOf(N), *Component, *FString::Join(Names, TEXT(" · "))));
		TArray<FPart> Parts;
		const FString Problem = Split(Rest, Parts);
		if (!Problem.IsEmpty()) return Fail(Problem);
		FWalk W;
		if (!W.Go(On, Parts)) return Fail(W.Problem);
		FJson R = Ok();
		TArray<TSharedPtr<FJsonValue>> Fields;
		if (const FObjectPropertyBase* O = CastField<FObjectPropertyBase>(W.Type); O && W.Dim == 1)
		{
			const UObject* V = O->GetObjectPropertyValue(W.At);
			return IsValid(V) ? DescribeObject(V, V->GetClass()) : Fail(FString::Printf(TEXT("%s 이 비어 있습니다(null)"), *Component));
		}
		if (const FMapProperty* M = CastField<FMapProperty>(W.Type))
		{
			FScriptMapHelper H(M, W.At);
			for (FScriptMapHelper::FIterator It(H); It; ++It)
			{
				FJson E = MakeShared<FJsonObject>();
				E->SetStringField(TEXT("name"), KeyText(M, H.GetKeyPtr(It)));
				E->SetStringField(TEXT("type"), TypeOf(M->ValueProp));
				E->SetField(TEXT("value"), ToJson(M->ValueProp, H.GetValuePtr(It)));
				Fields.Add(MakeShared<FJsonValueObject>(E));
			}
		}
		else if (const TOptional<int32> Length = LengthOf(W.Type, W.At, W.Dim))
		{
			R->SetNumberField(TEXT("count"), *Length);
			R->SetField(TEXT("items"), ToJson(W.Type, W.At, W.Dim));
		}
		else if (const FStructProperty* S = CastField<FStructProperty>(W.Type))
		{
			for (TFieldIterator<FProperty> It(S->Struct); It; ++It) Fields.Add(Entry(*It, W.At));
		}
		else return Fail(FString::Printf(TEXT("%s 은 값이라 펼칠 칸이 없습니다 — get 으로 읽습니다"), *Component));
		R->SetArrayField(TEXT("fields"), Fields);
		R->SetArrayField(TEXT("properties"), {});
		R->SetArrayField(TEXT("methods"), {});
		return R;
	}
}
