// 틀리기 쉬운 것들을 만들고 치운다. 자리는 표준 화면이 비워 둔 아래쪽(530~800)에서 WorldCube 를 피한다
#include "SampleEdges.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextBlock.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/TriggerBox.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"

namespace
{
	TWeakObjectPtr<UEdgeHud> Hud;

	void Place(UCanvasPanel* Root, UWidget* W, float X, float Y, float Width, float Height)
	{
		UCanvasPanelSlot* S = Root->AddChildToCanvas(W);
		S->SetPosition(FVector2D(X, Y));
		S->SetSize(FVector2D(Width, Height));
	}

	AStaticMeshActor* Door(UWorld* World, const FVector& At)
	{
		AStaticMeshActor* A = World->SpawnActor<AStaticMeshActor>(At, FRotator::ZeroRotator);
		A->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
		A->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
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
	E->Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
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
	if (Hud.IsValid()) Hud->RemoveFromParent();
	Hud = nullptr;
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
