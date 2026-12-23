// 틀리기 쉬운 것들을 만들고 치운다. 자리는 표준 화면이 비워 둔 아래쪽(530~800)에서 WorldCube 를 피한다
#include "SampleEdges.h"

#include "Blueprint/BlueprintExceptionInfo.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ComboBoxKey.h"
#include "Components/ComboBoxString.h"
#include "Components/MenuAnchor.h"
#include "Components/ScrollBox.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextBlock.h"
#include "Engine/TriggerBox.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/KismetMathLibrary.h"
#include "UObject/Script.h"
#include "UObject/Stack.h"

DEFINE_LOG_CATEGORY_STATIC(LogEdge, Log, All);

namespace
{
	TWeakObjectPtr<UEdgeHud> Hud;
	TWeakObjectPtr<UEdgePage> Page;
	TWeakObjectPtr<UEdgeCover> Cover;

	// 콘솔 명령 둘 — 하나는 콘솔이 준 곳에, 하나는 게임 로그에 찍는다
	FAutoConsoleCommandWithWorldArgsAndOutputDevice Where(TEXT("Edge.Where"), TEXT("인자 수를 찍는다"), FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateLambda([](const TArray<FString>& Args, UWorld*, FOutputDevice& Ar)
	{
		Ar.Logf(TEXT("where %d"), Args.Num());
	}));
	FAutoConsoleCommand Note(TEXT("Edge.Note"), TEXT("로그에 두 줄 찍는다"), FConsoleCommandDelegate::CreateLambda([]
	{
		UE_LOG(LogEdge, Log, TEXT("note one"));
		UE_LOG(LogEdge, Warning, TEXT("note two"));
	}));

	void Place(UCanvasPanel* Root, UWidget* W, float X, float Y, float Width, float Height)
	{
		UCanvasPanelSlot* S = Root->AddChildToCanvas(W);
		S->SetPosition(FVector2D(X, Y));
		S->SetSize(FVector2D(Width, Height));
	}

	UStaticMesh* Cube()
	{
		return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	}

	UButton* TextButton(UWidgetTree* Tree, const FString& Name, const FString& Text)
	{
		UButton* B = Tree->ConstructWidget<UButton>(UButton::StaticClass(), *Name);
		UTextBlock* T = Tree->ConstructWidget<UTextBlock>();
		T->SetText(FText::FromString(Text));
		B->AddChild(T);
		return B;
	}

	void Backdrop(UWidgetTree* Tree, UCanvasPanel* Root, const FLinearColor& Color)
	{
		UBorder* B = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Backdrop"));
		B->SetBrushColor(Color);
		Place(Root, B, 0, 0, 540, 800);
	}

	AStaticMeshActor* Door(UWorld* World, const FVector& At)
	{
		AStaticMeshActor* A = World->SpawnActor<AStaticMeshActor>(At, FRotator::ZeroRotator);
		A->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
		A->GetStaticMeshComponent()->SetStaticMesh(Cube());
		return A;
	}
}

UEdgeBoard::UEdgeBoard()
{
	bReceiveHardwareInput = true;
	SetWidgetClass(UEdgeSign::StaticClass());
	SetDrawSize(FVector2D(300, 150));
}

TSharedRef<SWidget> UEdgeSign::RebuildWidget()
{
	if (!WidgetTree->RootWidget)
	{
		UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
		WidgetTree->RootWidget = Root;
		UButton* Press = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("SignButton"));
		Press->OnClicked.AddDynamic(this, &UEdgeSign::OnPress);
		// 가운데를 비켜 둔다. 판의 가운데만 맞고 나머지가 틀리면 드러나게
		Place(Root, Press, 180, 80, 100, 50);
		Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("SignText"));
		Text->SetText(FText::FromString(TEXT("sign 0")));
		Place(Root, Text, 10, 10, 200, 40);
	}
	return Super::RebuildWidget();
}

void UEdgeSign::OnPress()
{
	Text->SetText(FText::FromString(FString::Printf(TEXT("sign %d"), ++Presses)));
}

TSharedRef<SWidget> UEdgeHud::RebuildWidget()
{
	if (!WidgetTree->RootWidget)
	{
		UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
		WidgetTree->RootWidget = Root;
		UBorder* Off = WidgetTree->ConstructWidget<UBorder>();
		Off->SetIsEnabled(false);
		Off->AddChild(WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("OffButton")));
		Place(Root, Off, 20, 740, 100, 40);
		UBorder* Ghost = WidgetTree->ConstructWidget<UBorder>();
		Ghost->SetVisibility(ESlateVisibility::HitTestInvisible);
		Ghost->AddChild(WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("GhostButton")));
		Place(Root, Ghost, 140, 740, 100, 40);
	}
	return Super::RebuildWidget();
}

TSharedRef<SWidget> UEdgeMenu::RebuildWidget()
{
	if (!WidgetTree->RootWidget)
	{
		UBorder* Root = WidgetTree->ConstructWidget<UBorder>();
		WidgetTree->RootWidget = Root;
		UButton* Pick = TextButton(WidgetTree, TEXT("MenuPick"), TEXT("Pick me"));
		Pick->OnClicked.AddDynamic(this, &UEdgeMenu::OnPick);
		Root->AddChild(Pick);
	}
	return Super::RebuildWidget();
}

void UEdgeMenu::OnPick()
{
	Page->Said->SetText(FText::FromString(TEXT("picked")));
}

TSharedRef<SWidget> UEdgePage::RebuildWidget()
{
	if (!WidgetTree->RootWidget)
	{
		UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
		WidgetTree->RootWidget = Root;
		Backdrop(WidgetTree, Root, FLinearColor(0.02f, 0.02f, 0.05f));
		Said = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("PageText"));
		Said->SetText(FText::FromString(TEXT("-")));
		Place(Root, Said, 20, 20, 200, 40);

		UComboBoxString* Quality = WidgetTree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass(), TEXT("Quality"));
		for (const TCHAR* O : { TEXT("Low"), TEXT("High"), TEXT("Ultra") }) Quality->AddOption(O);
		Quality->SetSelectedOption(TEXT("Low"));
		Place(Root, Quality, 20, 80, 200, 40);
		// 줄을 게임이 만든 위젯으로 채우는 콤보박스
		UComboBoxKey* Server = WidgetTree->ConstructWidget<UComboBoxKey>(UComboBoxKey::StaticClass(), TEXT("Server"));
		Server->OnGenerateItemWidget.BindDynamic(this, &UEdgePage::KeyRow);
		Server->OnGenerateContentWidget.BindDynamic(this, &UEdgePage::KeyRow);
		for (const TCHAR* O : { TEXT("Asia"), TEXT("Europe") }) Server->AddOption(O);
		Server->SetSelectedOption(TEXT("Asia"));
		Place(Root, Server, 300, 80, 200, 40);

		UButton* Open = TextButton(WidgetTree, TEXT("OpenMenu"), TEXT("Menu"));
		Open->OnClicked.AddDynamic(this, &UEdgePage::OnOpen);
		Menu = WidgetTree->ConstructWidget<UMenuAnchor>(UMenuAnchor::StaticClass(), TEXT("Menu"));
		Menu->MenuClass = UEdgeMenu::StaticClass();
		Menu->AddChild(Open);
		Place(Root, Menu, 300, 20, 200, 40);

		UScrollBox* Lines = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), TEXT("Lines"));
		for (int32 i = 0; i < 30; ++i) Lines->AddChild(TextButton(WidgetTree, FString::Printf(TEXT("Line%d"), i), FString::Printf(TEXT("line %d"), i)));
		Place(Root, Lines, 20, 300, 250, 150);

		// 펼친 줄이 목록 밖으로 나가는 콤보박스
		UComboBoxString* Nested = WidgetTree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass(), TEXT("Nested"));
		for (const TCHAR* O : { TEXT("On"), TEXT("Off") }) Nested->AddOption(O);
		UScrollBox* Settings = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass(), TEXT("Settings"));
		Settings->AddChild(Nested);
		Place(Root, Settings, 300, 300, 200, 30);
	}
	return Super::RebuildWidget();
}

void UEdgePage::OnOpen()
{
	Menu->Open(true);
}

UWidget* UEdgePage::KeyRow(FName Key)
{
	UTextBlock* T = NewObject<UTextBlock>(this);
	T->SetText(FText::FromName(Key));
	return T;
}

TSharedRef<SWidget> UEdgeCover::RebuildWidget()
{
	if (!WidgetTree->RootWidget)
	{
		UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
		WidgetTree->RootWidget = Root;
		Backdrop(WidgetTree, Root, FLinearColor(0, 0, 0, 0.6f));
		Place(Root, TextButton(WidgetTree, TEXT("CloseButton"), TEXT("X")), 220, 600, 100, 40);
	}
	return Super::RebuildWidget();
}

AEdgeHero::AEdgeHero()
{
	PrimaryActorTick.bCanEverTick = false;
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(RootComponent);
	Body->SetCollisionProfileName(TEXT("CharacterMesh"));
	Body->SetRelativeScale3D(FVector(0.6f, 0.6f, 1.5f));
}

AEdgeTag::AEdgeTag()
{
	Ui = CreateDefaultSubobject<UWidgetComponent>(TEXT("Ui"));
	RootComponent = Ui;
	Ui->SetWidgetSpace(EWidgetSpace::Screen);
	Ui->SetDrawSize(FVector2D(300, 150));
	Ui->SetWidgetClass(UEdgeSign::StaticClass());
}

AEdgeItem::AEdgeItem()
{
	GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
	OnInputTouchBegin.AddDynamic(this, &AEdgeItem::OnTouch);
}

AEdge::AEdge()
{
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	First = CreateDefaultSubobject<UEdgePart>(TEXT("First"));
	First->Value = 1001001;
	Second = CreateDefaultSubobject<UEdgePart>(TEXT("Second"));
	Second->Value = 1001002;
	Board = CreateDefaultSubobject<UEdgeBoard>(TEXT("Board"));
	Board->SetupAttachment(Mesh);
	Board->SetRelativeLocationAndRotation(FVector(0, -650, 10), FRotator(0, 180, 0));
	Real = CreateDefaultSubobject<UProbeData>(TEXT("Real"));
}

bool AEdge::IsDrawn() const
{
	return Mesh->SceneProxy != nullptr;
}

void AEdge::Make(const UObject* WorldContextObject)
{
	Clear(WorldContextObject);
	UWorld* World = WorldContextObject->GetWorld();
	AEdge* E = World->SpawnActor<AEdge>(FVector(1500, 270, -420), FRotator::ZeroRotator);
	E->Mesh->SetStaticMesh(Cube());
	// 상자는 엔진이 늘 숨기지만 거기 붙은 문은 화면에 보인다
	ATriggerBox* Box = World->SpawnActor<ATriggerBox>(FVector(1500, 440, -420), FRotator::ZeroRotator);
	Door(World, FVector(1500, 440, -420))->AttachToActor(Box, FAttachmentTransformRules::KeepWorldTransform);
}

void AEdge::Clear(const UObject* WorldContextObject)
{
	UWorld* World = WorldContextObject->GetWorld();
	for (TActorIterator<ATriggerBox> It(World); It; ++It)
	{
		TArray<AActor*> Attached;
		It->GetAttachedActors(Attached);
		for (AActor* A : Attached) A->Destroy();
		It->Destroy();
	}
	for (TActorIterator<AEdge> It(World); It; ++It) It->Destroy();
	for (TActorIterator<AEdgeOne> It(World); It; ++It) It->Destroy();
	for (TActorIterator<AEdgeHero> It(World); It; ++It) It->Destroy();
	for (TActorIterator<AEdgeItem> It(World); It; ++It) It->Destroy();
	for (TActorIterator<AEdgeTag> It(World); It; ++It) It->Destroy();
	for (UUserWidget* W : TArray<UUserWidget*>{ Hud.Get(), ::Page.Get(), Cover.Get() }) if (W) W->RemoveFromParent();
	Hud = nullptr;
	::Page = nullptr;
	Cover = nullptr;
}

void AEdge::NewHud(const UObject* WorldContextObject, int32 Hp)
{
	if (Hud.IsValid()) Hud->RemoveFromParent();
	Hud = CreateWidget<UEdgeHud>(WorldContextObject->GetWorld()->GetFirstPlayerController());
	Hud->Hp = Hp;
	Hud->AddToViewport();
}

void AEdge::Crowd(const UObject* WorldContextObject, int32 Count)
{
	for (int32 i = 1; i <= Count; ++i) WorldContextObject->GetWorld()->SpawnActor<AEdgeOne>()->No = i;
}

void AEdge::Stage(const UObject* WorldContextObject)
{
	Clear(WorldContextObject);
	UWorld* World = WorldContextObject->GetWorld();
	const FVector Way(1500, 274, -53);
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	World->SpawnActor<AEdgeHero>(Way, FRotator::ZeroRotator, P)->FindComponentByClass<UStaticMeshComponent>()->SetStaticMesh(Cube());
	World->SpawnActor<AEdgeItem>(Way * 1.15, FRotator::ZeroRotator)->GetStaticMeshComponent()->SetStaticMesh(Cube());
	AEdgeItem* Wall = World->SpawnActor<AEdgeItem>(Way * 1.3, FRotator::ZeroRotator);
	Wall->GetStaticMeshComponent()->SetStaticMesh(Cube());
	Wall->SetActorScale3D(FVector(0.1f, 3, 3));
	Wall->Tags.Add(TEXT("Wall"));
	World->SpawnActor<AEdgeTag>(FVector(1500, 0, -53), FRotator::ZeroRotator);
}

void AEdge::Page(const UObject* WorldContextObject, bool bCover)
{
	Clear(WorldContextObject);
	APlayerController* PC = WorldContextObject->GetWorld()->GetFirstPlayerController();
	::Page = CreateWidget<UEdgePage>(PC);
	::Page->AddToViewport(10);
	if (!bCover) return;
	Cover = CreateWidget<UEdgeCover>(PC);
	Cover->AddToViewport(20);
}

void AEdge::Faults(const UObject* WorldContextObject)
{
	FFrame Frame(const_cast<UObject*>(WorldContextObject), StaticClass()->FindFunctionByName(TEXT("Faults")), nullptr);
	FBlueprintCoreDelegates::ThrowScriptException(WorldContextObject, Frame, FBlueprintExceptionInfo(EBlueprintExceptionType::AccessViolation, FText::FromString(TEXT("Accessed None trying to read property Target"))));
	UKismetMathLibrary::Divide_IntInt(1, 0);
	UE_LOG(LogEdge, Warning, TEXT("only a warning"));
}
