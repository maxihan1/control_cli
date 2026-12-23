// 트리와 이름 — 뿌리는 화면에 붙은 UserWidget 과 부모 없는 Actor 다
#include "Nodes.h"

#include "Blueprint/UserWidget.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CheckBox.h"
#include "Components/ChildActorComponent.h"
#include "Components/ComboBoxKey.h"
#include "Components/ComboBoxString.h"
#include "Components/EditableText.h"
#include "Components/EditableTextBox.h"
#include "Components/Image.h"
#include "Components/MenuAnchor.h"
#include "Components/MultiLineEditableText.h"
#include "Components/MultiLineEditableTextBox.h"
#include "Components/PanelWidget.h"
#include "Components/PrimitiveComponent.h"
#include "Components/RichTextBlock.h"
#include "Components/Slider.h"
#include "Components/SpinBox.h"
#include "Components/TextBlock.h"
#include "Components/TextRenderComponent.h"
#include "Components/WidgetComponent.h"
#include "Components/WidgetSwitcher.h"
#include "ControlCliOption.h"
#include "Engine/Brush.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "Extensions/UserWidgetExtension.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Controller.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Info.h"
#include "Interfaces/IPluginManager.h"
#include "Modules/ModuleManager.h"
#include "State.h"
#include "UObject/ObjectKey.h"
#include "UObject/UObjectIterator.h"
#include "Widgets/SViewport.h"
#include "Widgets/Text/STextBlock.h"

namespace ControlCli
{
	UWorld* GameWorld()
	{
		for (const FWorldContext& C : GEngine->GetWorldContexts()) if ((C.WorldType == EWorldType::Game || C.WorldType == EWorldType::PIE) && C.World()) return C.World();
		return nullptr;
	}

	// BP 클래스 이름 뒤의 _C 를 뗀다
	FString ClassNameOf(const UClass* C)
	{
		if (C == UControlCliOption::StaticClass()) return TEXT("Option");
		FString Name = C->GetName();
		Name.RemoveFromEnd(TEXT("_C"), ESearchCase::CaseSensitive);
		return Name;
	}

	// 그 모듈이 든 플러그인. 엔진의 GetModuleOwnerPlugin 은 에디터 빌드에만 있다
	static TSharedPtr<IPlugin> PluginOf(const FName Module)
	{
		for (const TSharedRef<IPlugin>& P : IPluginManager::Get().GetEnabledPlugins()) if (P->GetDescriptor().Modules.ContainsByPredicate([Module](const FModuleDescriptor& M) { return M.Name == Module; })) return P;
		return nullptr;
	}

	// C++ 는 게임 모듈이거나 프로젝트 플러그인의 모듈, BP 는 /Game 이거나 프로젝트 플러그인의 콘텐츠면 게임 것이다. 이 SDK 는 뺀다
	bool IsGameClass(const UClass* C)
	{
		static TMap<FName, bool> Known;
		const FName Package = C->GetPackage()->GetFName();
		if (const bool* K = Known.Find(Package)) return *K;
		FString Owner = Package.ToString();
		bool bGame = Owner.StartsWith(TEXT("/Game/"));
		if (!bGame)
		{
			const bool bNative = Owner.RemoveFromStart(TEXT("/Script/"));
			const TSharedPtr<IPlugin> Plugin = bNative ? PluginOf(*Owner) : IPluginManager::Get().FindPlugin(Owner.Mid(1).Left(Owner.Mid(1).Find(TEXT("/"))));
			FModuleStatus Module;
			if (Plugin) bGame = Plugin->GetLoadedFrom() == EPluginLoadedFrom::Project && Plugin->GetName() != TEXT("ControlCli");
			else bGame = bNative && FModuleManager::Get().QueryModule(*Owner, Module) && Module.bIsGameModule;
		}
		return Known.Add(Package, bGame);
	}

	// Actor 는 에디터 라벨, 위젯은 디자이너에서 붙인 이름이다. 실행 중에 이름 없이 만든 것은 <클래스>_<숫자>(BP_Enemy_C_2147482345)라
	// 켤 때마다 달라서 클래스 이름(BP_Enemy)으로 부른다. 같은 이름은 주소에서 형제 순번이 갈라 준다
	FString NameOf(const UObject* N)
	{
		if (N->IsA<UControlCliOption>()) return ClassNameOf(N->GetClass());
		const AActor* A = Cast<AActor>(N);
		const FString Name = A ? A->GetActorNameOrLabel() : N->GetName();
		FString Number = Name;
		if (!Number.RemoveFromStart(N->GetClass()->GetName() + TEXT("_"), ESearchCase::CaseSensitive) || !Number.IsNumeric()) return Name;
		// 디자이너에서 이름을 안 바꾼 위젯(Button_45)은 저장된 이름이라 늘 같다. 실행 중에 만든 것은 숫자가 열 자리다
		if (!A && !N->IsA<UUserWidget>() && Number.Len() < 10) return Name;
		return ClassNameOf(N->GetClass());
	}

	// UserWidget 의 뿌리 패널 — 이름이 CanvasPanel_0 처럼 뜻이 없어 주소에서 뺀다. 그 자식이 UserWidget 의 자식이다
	static UPanelWidget* RootPanel(const UUserWidget* U)
	{
		return Cast<UPanelWidget>(U->GetRootWidget());
	}

	// 펼친 콤보박스의 줄을 감싼 것. 같은 줄이면 같은 것을 다시 써서 @id 가 그대로다
	static UObject* OptionOf(const TSharedRef<SWidget>& Row)
	{
		static TArray<UControlCliOption*> Made;
		for (int32 i = Made.Num() - 1; i >= 0; --i)
		{
			if (Made[i]->GetCachedWidget()) continue;
			Made[i]->RemoveFromRoot();
			Made.RemoveAtSwap(i);
		}
		if (UControlCliOption** O = Made.FindByPredicate([&Row](const UControlCliOption* X) { return X->GetCachedWidget() == Row; })) return *O;
		UControlCliOption* O = NewObject<UControlCliOption>();
		O->AddToRoot();
		O->Wrap(Row);
		Made.Add(O);
		return O;
	}

	// Slate 위젯 아래에서 처음 만나는 UserWidget 과 콤보박스의 줄 — 목록 항목(ListView) · CommonUI 스택 · 펼친 메뉴는 UMG 자식이 아니라 Slate 로만 이어져 있다.
	// First 는 볼 자식의 첫 번호
	static void Hosted(const TSharedRef<SWidget>& Under, TArray<UObject*>& Out, int32 First = 0)
	{
		static const FName Row = TEXT("SComboRow<OptionType>");
		static TMap<const SWidget*, UUserWidget*> Made;
		static uint64 Frame = 0;
		if (Frame != GFrameCounter)
		{
			Frame = GFrameCounter;
			Made.Reset();
			for (TObjectIterator<UUserWidget> It; It; ++It) if (const TSharedPtr<SWidget> S = It->GetCachedWidget()) Made.Add(S.Get(), *It);
		}
		FChildren* C = Under->GetAllChildren();
		for (int32 i = First; i < C->Num(); ++i)
		{
			const TSharedRef<SWidget> K = C->GetChildAt(i);
			if (UUserWidget* const* U = Made.Find(&K.Get())) Out.Add(*U);
			else if (K->GetType() == Row) Out.Add(OptionOf(K));
			else Hosted(K, Out);
		}
	}

	static bool IsShown(const UObject* Parent, const UObject* N)
	{
		if (const AActor* A = Cast<AActor>(N))
		{
			// 붙은 부모가 숨어도 보인다. ChildActorComponent 가 만든 것만 부모를 따라 숨는다
			const UChildActorComponent* Maker = A->GetParentComponent();
			return !A->IsHidden() && (!Maker || Maker->ShouldRender());
		}
		const auto Shown = [](const UWidget* W) { return W->GetVisibility() != ESlateVisibility::Collapsed && W->GetVisibility() != ESlateVisibility::Hidden; };
		if (!Shown(CastChecked<UWidget>(N))) return false;
		// 월드에 떠 있는 UI 는 그 컴포넌트가 숨으면 안 보인다
		if (const AActor* Holder = Cast<AActor>(Parent))
		{
			TInlineComponentArray<UWidgetComponent*> All(Holder);
			return All.ContainsByPredicate([N](const UWidgetComponent* C) { return C->GetUserWidgetObject() == N && C->IsVisible(); });
		}
		// 주소에 안 나오는 뿌리 패널이 숨었으면 그 위젯도 숨은 것이다
		if (const UUserWidget* U = Cast<UUserWidget>(N)) if (const UPanelWidget* P = RootPanel(U)) if (!Shown(P)) return false;
		// 탭 묶음은 지금 탭만 그린다
		const UUserWidget* Up = Cast<UUserWidget>(Parent);
		const UWidgetSwitcher* Tabs = Cast<UWidgetSwitcher>(Up ? RootPanel(Up) : Parent);
		return !Tabs || Tabs->GetActiveWidget() == N;
	}

	// 엔진이 게임을 돌리려고 스스로 두는 것(게임 모드 · 컨트롤러 · 디버거 …). 게임이 만든 클래스면 보인다
	// ponytail: 엔진 플러그인의 Actor 를 게임이 BP 로 감싸지 않고 실행 중에 바로 띄우면 안 보인다. 그런 게임이 오면 가른다
	static bool IsHousekeeping(const AActor* A)
	{
		// 클래스마다 한 번만 정한다. Actor 마다 클래스 이름을 글자로 만들면 큰 맵에서 매 명령이 느려진다
		enum class EShow { Always, Never, IfPlaced };
		static TMap<FObjectKey, EShow> Known;
		static const FName Chaos = TEXT("ChaosDebugDrawActor");
		const UClass* Class = A->GetClass();
		EShow* Show = Known.Find(FObjectKey(Class));
		if (!Show)
		{
			const FString Path = Class->GetPathName();
			Show = &Known.Add(FObjectKey(Class), EShow::IfPlaced);
			if (IsGameClass(Class)) *Show = EShow::Always;
			else if (Path.StartsWith(TEXT("/Script/NavigationSystem."))) *Show = EShow::Never;
			else if (Path.StartsWith(TEXT("/Script/Engine."))) *Show = A->IsA<AInfo>() || A->IsA<AController>() || A->IsA<APlayerCameraManager>() || A->IsA<AHUD>() || A->IsA<ABrush>() ? EShow::Never : EShow::Always;
		}
		return *Show == EShow::Never || (*Show == EShow::IfPlaced && !A->HasAnyFlags(RF_WasLoaded)) || A->GetFName() == Chaos;
	}

	static bool IsSkipped(const AActor* A, bool bAll)
	{
		return IsHousekeeping(A) || (!bAll && !IsShown(nullptr, A));
	}

	// 트리에 안 나오는 Actor 면 거기 붙은 것을 대신 올린다. 숨은 상자에 붙은 문도 화면에는 보인다
	static void AddActor(AActor* A, bool bAll, TArray<UObject*>& Out)
	{
		if (!IsSkipped(A, bAll))
		{
			Out.Add(A);
			return;
		}
		TArray<AActor*> Attached;
		A->GetAttachedActors(Attached);
		for (AActor* K : Attached) AddActor(K, bAll, Out);
	}

	TArray<UObject*> Screens(bool bAll)
	{
		TArray<UObject*> Out;
		if (GEngine->GameViewport) if (const TSharedPtr<SViewport> V = GEngine->GameViewport->GetGameViewportWidget()) Hosted(V.ToSharedRef(), Out);
		if (!bAll) Out.RemoveAll([](const UObject* N) { return !IsShown(nullptr, N); });
		return Out;
	}

	TArray<UObject*> Roots(bool bAll)
	{
		TArray<UObject*> Out = Screens(bAll);
		const UWorld* W = GameWorld();
		if (!W) return Out;
		for (const ULevel* L : W->GetLevels())
		{
			if (!L || !L->bIsVisible) continue;
			for (AActor* A : L->Actors) if (IsValid(A) && !A->GetAttachParentActor()) AddActor(A, bAll, Out);
		}
		return Out;
	}

	TArray<UObject*> Children(UObject* N, bool bAll)
	{
		TArray<UObject*> Out;
		if (AActor* A = Cast<AActor>(N))
		{
			TArray<AActor*> Attached;
			A->GetAttachedActors(Attached);
			for (AActor* K : Attached) AddActor(K, bAll, Out);
			// 월드에 떠 있는 UI
			TInlineComponentArray<UWidgetComponent*> Boards(A);
			for (const UWidgetComponent* C : Boards) Out.Add(C->GetUserWidgetObject());
		}
		else
		{
			UWidget* W = CastChecked<UWidget>(N);
			const UUserWidget* U = Cast<UUserWidget>(W);
			UPanelWidget* P = U ? RootPanel(U) : Cast<UPanelWidget>(W);
			if (P)
			{
				for (int32 i = 0; i < P->GetChildrenCount(); ++i) Out.Add(P->GetChildAt(i));
				// 펼친 메뉴는 Slate 의 둘째 자식이다. 첫째는 위에서 넣은 UMG 자식이다
				if (P->IsA<UMenuAnchor>()) if (const TSharedPtr<SWidget> S = P->GetCachedWidget()) Hosted(S.ToSharedRef(), Out, 1);
			}
			else if (U) Out.Add(U->GetRootWidget());
			else if (const TSharedPtr<SWidget> S = W->GetCachedWidget()) Hosted(S.ToSharedRef(), Out);
		}
		Out.RemoveAll([N, bAll](const UObject* K) { return !K || (!bAll && !IsShown(N, K)); });
		return Out;
	}

	// 위의 Actor 가 숨은 것은 아래 Actor 와 상관없다. 마지막 Actor 부터 본다
	bool IsActive(const FTrail& Trail)
	{
		for (int32 i = Trail.Num() - 1; i >= 0; --i)
		{
			if (!IsShown(i > 0 ? Trail[i - 1] : nullptr, Trail[i])) return false;
			if (Trail[i]->IsA<AActor>()) return true;
		}
		return true;
	}

	FTrail TrailOf(AActor* A)
	{
		FTrail Out;
		if (!A || IsSkipped(A, false)) return Out;
		for (; A; A = A->GetAttachParentActor()) if (!IsSkipped(A, false)) Out.Insert(A, 0);
		return Out;
	}

	TArray<FTrail> Boards()
	{
		TArray<FTrail> Out;
		for (TObjectIterator<UWidgetComponent> It; It; ++It)
		{
			if (It->GetWorld() != GameWorld() || !It->IsRegistered() || !It->GetUserWidgetObject()) continue;
			FTrail T = TrailOf(It->GetOwner());
			if (T.IsEmpty() || !IsShown(T.Last(), It->GetUserWidgetObject())) continue;
			T.Add(It->GetUserWidgetObject());
			Out.Add(MoveTemp(T));
		}
		return Out;
	}

	TArray<UObject*> PartsOf(UObject* N)
	{
		TArray<UObject*> Out = { N };
		if (const AActor* A = Cast<AActor>(N))
		{
			TInlineComponentArray<UActorComponent*> All(A);
			for (UActorComponent* C : All) Out.Add(C);
		}
		else if (const UUserWidget* U = Cast<UUserWidget>(N))
		{
			if (UPanelWidget* P = RootPanel(U)) Out.Add(P);
			for (UUserWidgetExtension* E : U->GetExtensions(UUserWidgetExtension::StaticClass())) Out.Add(E);
		}
		return Out;
	}

	// 처음 만나는 Slate 글자
	static FString SlateText(const TSharedRef<SWidget>& S)
	{
		static const FName Text = TEXT("STextBlock");
		if (S->GetType() == Text) return StaticCastSharedRef<STextBlock>(S)->GetText().ToString();
		FString Out;
		FChildren* C = S->GetAllChildren();
		for (int32 i = 0; i < C->Num() && Out.IsEmpty(); ++i) Out = SlateText(C->GetChildAt(i));
		return Out;
	}

	TOptional<FString> TextOf(const UObject* N)
	{
		const auto Secret = [](const FText& T, bool bHide) { return bHide && !T.IsEmpty() ? FString(TEXT("***")) : T.ToString(); };
		if (const UTextBlock* T = Cast<UTextBlock>(N)) return T->GetText().ToString();
		if (const URichTextBlock* T = Cast<URichTextBlock>(N)) return T->GetText().ToString();
		if (const UEditableTextBox* T = Cast<UEditableTextBox>(N)) return Secret(T->GetText(), T->GetIsPassword());
		if (const UEditableText* T = Cast<UEditableText>(N)) return Secret(T->GetText(), T->GetIsPassword());
		if (const UMultiLineEditableTextBox* T = Cast<UMultiLineEditableTextBox>(N)) return T->GetText().ToString();
		if (const UMultiLineEditableText* T = Cast<UMultiLineEditableText>(N)) return T->GetText().ToString();
		if (const UComboBoxString* T = Cast<UComboBoxString>(N)) return T->GetSelectedOption();
		if (const UControlCliOption* T = Cast<UControlCliOption>(N)) if (const TSharedPtr<SWidget> S = T->GetCachedWidget()) return SlateText(S.ToSharedRef());
		if (const AActor* A = Cast<AActor>(N)) if (const UTextRenderComponent* T = A->FindComponentByClass<UTextRenderComponent>()) return T->Text.ToString();
		return {};
	}

	FJson SetText(UObject* N, const FString& Target, const FString& Text)
	{
		const FText T = FText::FromString(Text);
		UTextRenderComponent* InWorld = N->IsA<AActor>() ? CastChecked<AActor>(N)->FindComponentByClass<UTextRenderComponent>() : nullptr;
		if (UTextBlock* W = Cast<UTextBlock>(N)) W->SetText(T);
		else if (URichTextBlock* R = Cast<URichTextBlock>(N)) R->SetText(T);
		else if (InWorld) InWorld->SetText(T);
		else if (TextOf(N) && !N->IsA<UComboBoxString>() && !N->IsA<UControlCliOption>()) return Fail(FString::Printf(TEXT("%s 은 입력칸이라 type 으로 넣습니다"), *Target));
		else return Fail(FString::Printf(TEXT("%s 에 글자 위젯(TextBlock · RichTextBlock)이 없습니다"), *Target));
		FJson Reply = Ok();
		Reply->SetStringField(TEXT("text"), *TextOf(N));
		return Reply;
	}

	static bool TakesPress(const UObject* N)
	{
		if (const AActor* A = Cast<AActor>(N))
		{
			if (A->OnClicked.IsBound() || A->OnInputTouchBegin.IsBound()) return true;
			TInlineComponentArray<UPrimitiveComponent*> All(A);
			return All.ContainsByPredicate([](const UPrimitiveComponent* C) { return C->OnClicked.IsBound() || C->OnInputTouchBegin.IsBound(); });
		}
		if (N->IsA<UButton>() || N->IsA<UCheckBox>() || N->IsA<USlider>() || N->IsA<USpinBox>() || N->IsA<UComboBoxString>() || N->IsA<UComboBoxKey>() || N->IsA<UControlCliOption>()) return true;
		if (N->IsA<UEditableTextBox>() || N->IsA<UEditableText>() || N->IsA<UMultiLineEditableTextBox>() || N->IsA<UMultiLineEditableText>()) return true;
		if (const UBorder* B = Cast<UBorder>(N)) return B->OnMouseButtonDownEvent.IsBound();
		if (const UImage* I = Cast<UImage>(N)) return I->OnMouseButtonDownEvent.IsBound();
		// UserWidget 은 스스로 Visible 일 때만 누름을 받는다(기본은 SelfHitTestInvisible). 뿌리가 버튼이면(CommonUI 버튼) 그것이 버튼이다
		const UUserWidget* U = Cast<UUserWidget>(N);
		return U && (U->GetVisibility() == ESlateVisibility::Visible || Cast<UButton>(RootPanel(U)));
	}

	static bool IsEnabled(const UObject* N)
	{
		const UWidget* W = Cast<UWidget>(N);
		if (!W) return true;
		if (!W->GetIsEnabled() || W->GetVisibility() == ESlateVisibility::HitTestInvisible) return false;
		// 위의 것이 꺼졌거나 누름을 안 받으면 엔진이 여기까지 안 보낸다
		for (TSharedPtr<SWidget> S = W->GetCachedWidget(); S; S = S->GetParentWidget()) if (!S->IsEnabled() || !S->GetVisibility().AreChildrenHitTestVisible()) return false;
		if (const UEditableTextBox* T = Cast<UEditableTextBox>(N)) return !T->GetIsReadOnly();
		if (const UEditableText* T = Cast<UEditableText>(N)) return !T->GetIsReadOnly();
		if (const UMultiLineEditableTextBox* T = Cast<UMultiLineEditableTextBox>(N)) return !T->GetIsReadOnly();
		if (const UMultiLineEditableText* T = Cast<UMultiLineEditableText>(N)) return !T->GetIsReadOnly();
		const UUserWidget* U = Cast<UUserWidget>(N);
		const UPanelWidget* P = U ? RootPanel(U) : nullptr;
		return !P || P->GetIsEnabled();
	}

	// 누를 것에 제 글자가 없으면 보이는 자식 중 첫 글자. 안쪽의 다른 누를 것은 건너뛴다(find 답에만 쓴다. 트리와 @text 는 제 글자만)
	static TOptional<FString> LabelOf(UObject* N)
	{
		for (UObject* K : Children(N, false))
		{
			if (TakesPress(K)) continue;
			TOptional<FString> T = TextOf(K);
			if (T.IsSet() && !T->IsEmpty()) return T;
			T = LabelOf(K);
			if (T.IsSet()) return T;
		}
		return {};
	}

	// 맵에 저장된 Actor 는 경로의 hash 라 다시 열어도 같다. 실행 중에 만든 것은 처음 본 차례로 번호를 준다(UniqueID 는 지워진 것의 번호를 다시 쓴다)
	FString IdOf(const UObject* N)
	{
		if (N->IsA<AActor>() && N->HasAnyFlags(RF_WasLoaded)) return LexToString(FCrc::StrCrc32(*N->GetPathName()));
		static TMap<FObjectKey, int64> Seen;
		static int64 Last = 0;
		int64& Id = Seen.FindOrAdd(FObjectKey(N));
		if (Id == 0) Id = ++Last;
		return LexToString(Id);
	}

	// 켜졌지만 안 보이는 것 — 투명도 곱이 0.01 이하이거나, 화면 밖이거나 목록에서 굴려 나갔거나, 크기가 0 이다. Actor 는 크기만 본다
	static FJson DumpNode(UObject* N, float Opacity)
	{
		FJson R = MakeShared<FJsonObject>();
		R->SetStringField(TEXT("name"), NameOf(N));
		if (const TOptional<FString> T = TextOf(N)) R->SetStringField(TEXT("text"), *T);
		if (TakesPress(N))
		{
			R->SetStringField(TEXT("kind"), ClassNameOf(N->GetClass()));
			R->SetBoolField(TEXT("interactable"), IsEnabled(N));
		}
		bool bVisible = true;
		if (const UWidget* W = Cast<UWidget>(N))
		{
			Opacity *= W->GetRenderOpacity();
			if (const UUserWidget* U = Cast<UUserWidget>(N))
			{
				Opacity *= U->GetColorAndOpacity().A;
				if (const UPanelWidget* P = RootPanel(U)) Opacity *= P->GetRenderOpacity();
			}
			const TOptional<FBox2D> B = SeenOf(W);
			bVisible = Opacity > 0.01f && B && B->Intersect(FBox2D(FVector2D::ZeroVector, FVector2D(ScreenSize())));
		}
		else bVisible = !CastChecked<AActor>(N)->GetActorScale3D().IsNearlyZero();
		R->SetBoolField(TEXT("visible"), bVisible);
		TArray<TSharedPtr<FJsonValue>> Kids;
		for (UObject* K : Children(N, false)) Kids.Add(MakeShared<FJsonValueObject>(DumpNode(K, Opacity)));
		if (Kids.Num() > 0) R->SetArrayField(TEXT("children"), Kids);
		return R;
	}

	FJson Dump()
	{
		FJson R = Ok();
		R->SetStringField(TEXT("scene"), ActiveLevel());
		R->SetField(TEXT("screen"), Pair(ScreenSize().X, ScreenSize().Y));
		TArray<TSharedPtr<FJsonValue>> Tree;
		for (UObject* N : Roots(false)) Tree.Add(MakeShared<FJsonValueObject>(DumpNode(N, 1)));
		R->SetArrayField(TEXT("tree"), Tree);
		return R;
	}

	FJson Describe(const FTrail& Trail, bool bAll, const UCameraComponent* Camera, FJson R, FLevels* Known)
	{
		UObject* N = Trail.Last();
		R->SetStringField(TEXT("path"), PathOf(Trail, bAll, Known));
		const bool bPress = TakesPress(N);
		TOptional<FString> Text = TextOf(N);
		if (!Text && bPress) Text = LabelOf(N);
		if (Text) R->SetStringField(TEXT("text"), *Text);
		if (bPress) R->SetBoolField(TEXT("interactable"), IsEnabled(N));
		R->SetStringField(TEXT("id"), IdOf(N));
		if (IsActive(Trail))
		{
			if (const TOptional<FVector2D> P = PointOf(N, Camera))
			{
				R->SetNumberField(TEXT("x"), FMath::RoundToInt(P->X));
				R->SetNumberField(TEXT("y"), FMath::RoundToInt(P->Y));
			}
			if (const TOptional<FBox2D> B = BoxOf(N, Camera)) R->SetField(TEXT("rect"), Rect(*B));
		}
		else R->SetBoolField(TEXT("active"), false);
		R->SetField(TEXT("screen"), Pair(ScreenSize().X, ScreenSize().Y));
		return R;
	}

	static void AllUnder(const FTrail& Trail, TArray<FTrail>& Out)
	{
		Out.Add(Trail);
		for (UObject* K : Children(Trail.Last(), false))
		{
			FTrail T = Trail;
			T.Add(K);
			AllUnder(T, Out);
		}
	}

	// 누를 수 있는 UI 가 안전 영역 밖이거나 서로 겹치는지. 부모 · 자식 사이는 겹침으로 안 본다.
	// 꺼진 것 · 목록에서 굴려 나간 것 · 다른 것이 가운데를 덮은 것은 지금 누를 수 없어 뺀다(Unity 와 같다)
	FJson Layout(const FString& Target)
	{
		TArray<FTrail> All;
		if (Target.IsEmpty())
		{
			for (UObject* N : Roots(false)) AllUnder({ N }, All);
		}
		else
		{
			const FFound F = Find(Target, false);
			if (F.Trail.IsEmpty()) return Fail(F.Problem);
			AllUnder(F.Trail, All);
		}
		const FVector2D Size(ScreenSize());
		TArray<TPair<FTrail, FBox2D>> Items;
		FDrawn Drawn;
		for (const FTrail& T : All)
		{
			const UWidget* W = Cast<UWidget>(T.Last());
			if (!W || !TakesPress(W) || !IsEnabled(W)) continue;
			// 화면 가장자리에 걸친 것은 화면 안에 남은 부분의 가운데를 본다
			const TOptional<FBox2D> B = SeenOf(W);
			const FBox2D In = B ? B->Overlap(FBox2D(FVector2D::ZeroVector, Size)) : FBox2D(ForceInit);
			if (In.bIsValid && In.GetArea() > 0 && WidgetAt(In.GetCenter(), Drawn).Contains(W)) Items.Add({ T, *B });
		}
		FMargin Cut;
		FSlateApplication::Get().GetSafeZoneSize(Cut, Size);
		const FBox2D Safe(FVector2D(Cut.Left, Cut.Bottom), FVector2D(Size.X - Cut.Right, Size.Y - Cut.Top));
		TArray<TSharedPtr<FJsonValue>> Problems;
		FLevels Known;
		const auto Problem = [&](const TCHAR* Kind, const FTrail& T)
		{
			FJson P = MakeShared<FJsonObject>();
			P->SetStringField(TEXT("kind"), Kind);
			P->SetStringField(TEXT("name"), NameOf(T.Last()));
			P->SetStringField(TEXT("path"), PathOf(T, false, &Known));
			Problems.Add(MakeShared<FJsonValueObject>(P));
			return P;
		};
		for (int32 i = 0; i < Items.Num(); ++i)
		{
			const auto& [A, BoxA] = Items[i];
			// 반올림한 1픽셀은 밖으로 보지 않는다
			if (!Safe.ExpandBy(1).IsInside(BoxA)) Problem(TEXT("outside"), A)->SetField(TEXT("rect"), Rect(BoxA));
			for (int32 j = i + 1; j < Items.Num(); ++j)
			{
				const auto& [B, BoxB] = Items[j];
				if (A.Contains(B.Last()) || B.Contains(A.Last()) || !BoxA.ExpandBy(-1).Intersect(BoxB)) continue;
				FJson P = Problem(TEXT("overlap"), A);
				P->SetStringField(TEXT("other"), NameOf(B.Last()));
				P->SetStringField(TEXT("otherPath"), PathOf(B, false, &Known));
			}
		}
		FJson R = Ok();
		R->SetField(TEXT("screen"), Pair(ScreenSize().X, ScreenSize().Y));
		R->SetField(TEXT("safeArea"), Rect(Safe));
		R->SetNumberField(TEXT("checked"), Items.Num());
		R->SetArrayField(TEXT("problems"), Problems);
		return R;
	}
}
