// 표준 화면의 월드와 입력 — 큐브 · 카메라 둘을 놓고, 게임 코드처럼 터치 · 키 · Enhanced Input 을 읽는다
#pragma once

#include "GameFramework/Actor.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SampleGame.generated.h"

class UInputAction;
class UInputMappingContext;
class USecondCanvas;
class UTouchProbe;

// 게임을 도는 동안 하나뿐이고 레벨을 바꿔도 남는다. conform 의 static-get · static-set 이 이 칸을 본다
UCLASS()
class USampleState : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UPROPERTY() FString Note;
};

UCLASS()
class ASampleGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASampleGameMode();

	// 콘솔에 치는 치트. 답은 콘솔 창에만 나온다(edges.mjs)
	UFUNCTION(Exec) void EdgeGold(int32 Add);
};

UCLASS()
class ASamplePC : public APlayerController
{
	GENERATED_BODY()

public:
	ASamplePC();

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float Delta) override;

private:
	void OnTouch(ETouchIndex::Type Finger, FVector At);
	void OnI();

	// 화면은 Sample 맵에서만 만든다. Second 를 하나로 열면 비어 있다
	UPROPERTY() TObjectPtr<UTouchProbe> Screen;
	UPROPERTY() TObjectPtr<UInputAction> Move;
	UPROPERTY() TObjectPtr<UInputAction> Fire;
	UPROPERTY() TObjectPtr<UInputMappingContext> Keys;
	int32 Cubes = 0;
	FString Tilt = TEXT("-");
};

// Second 맵에 저장된 것 — 열릴 때마다 SecondMarker 를 만들고, 이 맵이 바탕이면 화면도 띄운다
UCLASS()
class ASecondScreen : public AActor
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY() TObjectPtr<USecondCanvas> Screen;
};
