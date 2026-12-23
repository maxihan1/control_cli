// 표준 화면의 월드와 입력
#include "SampleGame.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextBlock.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Level.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedPlayerInput.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Kismet/GameplayStatics.h"
#include "Modules/ModuleManager.h"
#include "SampleWidgets.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, ControlCliSample, "ControlCliSample");

namespace
{
	template <typename T>
	T* Spawn(UWorld* World, const TCHAR* Name, const FVector& At, const FRotator& Turn = FRotator::ZeroRotator)
	{
		FActorSpawnParameters P;
		P.Name = Name;
		return World->SpawnActor<T>(At, Turn, P);
	}

	ACameraActor* AddCamera(UWorld* World, const TCHAR* Name, const FVector& At)
	{
		ACameraActor* C = Spawn<ACameraActor>(World, Name, At);
		C->GetCameraComponent()->bConstrainAspectRatio = false;
		return C;
	}
}

ASampleGameMode::ASampleGameMode()
{
	PlayerControllerClass = ASamplePC::StaticClass();
	DefaultPawnClass = nullptr;
}

void ASampleGameMode::EdgeGold(int32 Add)
{
	GetWorld()->GetFirstPlayerController()->ClientMessage(FString::Printf(TEXT("gold %d"), Add));
}

ASamplePC::ASamplePC()
{
	bShowMouseCursor = true;
	bEnableTouchEvents = true;
	bAutoManageActiveCameraTarget = false;
}

void ASamplePC::BeginPlay()
{
	Super::BeginPlay();
	SetInputMode(FInputModeGameAndUI());
	if (UGameplayStatics::GetCurrentLevelName(this) != TEXT("Sample")) return;

	UWorld* World = GetWorld();
	AStaticMeshActor* Cube = Spawn<AStaticMeshActor>(World, TEXT("WorldCube"), FVector(600, 0, -220));
	Cube->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
	Cube->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	Cube->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("Water"));
	Cube->Tags.Add(TEXT("Player"));
	Spawn<ADirectionalLight>(World, TEXT("Sun"), FVector::ZeroVector, FRotator(-40, 30, 0))->GetLightComponent()->SetMobility(EComponentMobility::Movable);
	AddCamera(World, TEXT("SideCamera"), FVector(0, 120, 0));
	SetViewTarget(AddCamera(World, TEXT("MainCamera"), FVector::ZeroVector));

	Screen = CreateWidget<UTouchProbe>(this, UTouchProbe::StaticClass(), TEXT("SampleCanvas"));
	Screen->AddToViewport();
}

void ASamplePC::SetupInputComponent()
{
	Super::SetupInputComponent();
	InputComponent->BindTouch(IE_Pressed, this, &ASamplePC::OnTouch);
	InputComponent->BindKey(EKeys::I, IE_Pressed, this, &ASamplePC::OnI);

	// Unity InputManager 기본 축과 같은 짝 — 가로 축은 화살표 · 왼 스틱 x, 발사는 왼쪽 Ctrl · 패드 아래 단추
	Move = NewObject<UInputAction>(this);
	Move->ValueType = EInputActionValueType::Axis1D;
	Fire = NewObject<UInputAction>(this);
	Keys = NewObject<UInputMappingContext>(this);
	Keys->MapKey(Move, EKeys::Right);
	Keys->MapKey(Move, EKeys::Left).Modifiers.Add(NewObject<UInputModifierNegate>(Keys));
	Keys->MapKey(Move, EKeys::Gamepad_LeftX);
	Keys->MapKey(Fire, EKeys::LeftControl);
	Keys->MapKey(Fire, EKeys::Gamepad_FaceButton_Bottom);
	GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>()->AddMappingContext(Keys, 0);
}

void ASamplePC::PlayerTick(float Delta)
{
	Super::PlayerTick(Delta);
	if (!Screen || !Screen->Input) return;
	int32 Fingers = 0;
	for (int32 i = 0; i < 10; ++i)
	{
		double X, Y;
		bool bDown;
		GetInputTouchState(ETouchIndex::Type(i), X, Y, bDown);
		Fingers += bDown;
	}
	FString Down;
	const TPair<FKey, const TCHAR*> Watched[] = { { EKeys::A, TEXT("A") }, { EKeys::LeftShift, TEXT("LeftShift") }, { EKeys::W, TEXT("W") } };
	for (const TPair<FKey, const TCHAR*>& K : Watched) if (IsInputKeyDown(K.Key)) Down += (Down.IsEmpty() ? TEXT("") : TEXT(" ")) + FString(K.Value);
	const UEnhancedPlayerInput* Actions = Cast<UEnhancedPlayerInput>(PlayerInput);
	FVector Attitude, Rate, Gravity, Acceleration;
	GetInputMotionState(Attitude, Rate, Gravity, Acceleration);
	// 진짜 기울기는 늘 흔들린다. 사람이 못 내는 큰 값(conform 은 20~49 g)만 남긴다
	if (FMath::Abs(Acceleration.Y) > 10) Tilt = FString::FromInt(FMath::RoundToInt(Acceleration.Y));
	const FString Text = FString::Printf(TEXT("fingers %d · keys %s · axis %d · fire %d · tilt %s"), Fingers, Down.IsEmpty() ? TEXT("-") : *Down,
		Actions ? FMath::RoundToInt(Actions->GetActionValue(Move).Get<float>()) : 0, Actions && Actions->GetActionValue(Fire).Get<bool>() ? 1 : 0, *Tilt);
	if (Screen->Input->GetText().ToString() != Text) Screen->Input->SetText(FText::FromString(Text));
}

void ASamplePC::OnTouch(ETouchIndex::Type, FVector At)
{
	if (!Screen) return;
	FHitResult Hit;
	const bool bCube = GetHitResultAtScreenPosition(FVector2D(At), ECC_Visibility, false, Hit) && Hit.GetActor() && Hit.GetActor()->GetFName() == TEXT("WorldCube");
	Screen->Output->SetText(FText::FromString(bCube ? FString::Printf(TEXT("cube %d"), ++Cubes) : FString::Printf(TEXT("touch %lld,%lld"), FMath::RoundToInt(At.X), FMath::RoundToInt(At.Y))));
}

void ASamplePC::OnI()
{
	if (Screen) Screen->Output->SetText(FText::FromString(TEXT("key I")));
}

void ASecondScreen::BeginPlay()
{
	Super::BeginPlay();
	FActorSpawnParameters P;
	P.Name = TEXT("SecondMarker");
	P.OverrideLevel = GetLevel();
	GetWorld()->SpawnActor<AStaticMeshActor>(P);
	if (!GetLevel()->IsPersistentLevel()) return;
	Screen = CreateWidget<USecondCanvas>(GetWorld()->GetFirstPlayerController(), USecondCanvas::StaticClass(), TEXT("SecondCanvas"));
	Screen->AddToViewport();
}
