// 엔진 성질 때문에 틀리기 쉬운 것들 — 표준 화면에는 없고 tools/unreal/edges.mjs 가 부를 때만 생긴다
#pragma once

#include "Blueprint/UserWidget.h"
#include "Components/WidgetComponent.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "SampleWidgets.h"
#include "SampleEdges.generated.h"

class UMenuAnchor;
class UStaticMesh;
class UStaticMeshComponent;

UCLASS()
class UEdgePart : public UActorComponent
{
	GENERATED_BODY()

public:
	UPROPERTY() int32 Value = 0;
};

// 버튼 하나와 누른 횟수
UCLASS()
class UEdgeSign : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	UFUNCTION() void OnPress();

	UPROPERTY() TObjectPtr<UTextBlock> Text;
	int32 Presses = 0;
};

// 월드에 놓여 진짜 입력을 받는 UI
UCLASS()
class UEdgeBoard : public UWidgetComponent
{
	GENERATED_BODY()

public:
	UEdgeBoard();
};

// 게임이 떼고 새로 만드는 HUD — 버튼 둘은 꺼진 패널 · 누름을 안 받는 패널 안에 있다
UCLASS()
class UEdgeHud : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY() int32 Hp = 0;

	virtual TSharedRef<SWidget> RebuildWidget() override;
};

// 펼친 메뉴 — 고르면 그 화면의 글자가 바뀐다
UCLASS()
class UEdgeMenu : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	UFUNCTION() void OnPick();
};

// 긴 목록 · 콤보박스 둘 · 메뉴를 여는 버튼이 있는 화면
UCLASS()
class UEdgePage : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual TSharedRef<SWidget> RebuildWidget() override;

	UPROPERTY() TObjectPtr<UTextBlock> Said;

private:
	UFUNCTION() void OnOpen();
	UFUNCTION() UWidget* KeyRow(FName Key);

	UPROPERTY() TObjectPtr<UMenuAnchor> Menu;
};

// 화면을 다 덮는 팝업
UCLASS()
class UEdgeCover : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual TSharedRef<SWidget> RebuildWidget() override;
};

// 충돌 설정을 안 바꾼 캐릭터. 엔진의 누름은 이 캐릭터를 지나 뒤의 것에 닿는다
UCLASS()
class AEdgeHero : public ACharacter
{
	GENERATED_BODY()

public:
	AEdgeHero();

private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Body;
};

// 화면 공간에 그리는 머리 위 UI
UCLASS()
class AEdgeTag : public AActor
{
	GENERATED_BODY()

public:
	AEdgeTag();

private:
	UPROPERTY() TObjectPtr<UWidgetComponent> Ui;
};

// 캐릭터 뒤에 놓여 누름을 받는 물건
UCLASS()
class AEdgeItem : public AStaticMeshActor
{
	GENERATED_BODY()

public:
	AEdgeItem();

	UPROPERTY() int32 Presses = 0;

private:
	UFUNCTION() void OnTouch(ETouchIndex::Type Finger, AActor* Touched) { ++Presses; }
};

// 큰 맵을 채우는 것
UCLASS()
class AEdgeOne : public AActor
{
	GENERATED_BODY()

public:
	UPROPERTY() int32 No = 0;
};

UCLASS()
class AEdge : public AActor
{
	GENERATED_BODY()

public:
	AEdge();

	UPROPERTY() TObjectPtr<AActor> Target;
	UPROPERTY() FName Word;
	UPROPERTY() int32 Ammo[4] = { 1, 2, 3, 4 };
	UPROPERTY() uint64 Big = MAX_uint64;
	UPROPERTY() int32 Gold = 7;
	UPROPERTY() uint8 Level = 7;
	UPROPERTY() float Rate = 7;
	UPROPERTY() int64 UserNo = 7;
	UPROPERTY() FIntPoint Cell = FIntPoint(7, 7);
	UPROPERTY() TArray<int32> Many = { 7, 7 };
	UPROPERTY() TMap<FIntPoint, int32> Cells = { { FIntPoint(1, 2), 10 }, { FIntPoint(3, 4), 20 } };
	// 아직 불러오지 않은 에셋
	UPROPERTY() TSoftObjectPtr<UStaticMesh> Later = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(TEXT("/Engine/BasicShapes/Cone.Cone")));
	// 저장된 값은 늘 비어 있고 Getter 가 다른 것을 준다
	UPROPERTY(Getter) TObjectPtr<UProbeData> Made;

	UProbeData* GetMade() const { return Real; }

	UFUNCTION() FString Aim(AActor* At) const { return GetNameSafe(At); }
	UFUNCTION() bool IsDrawn() const;
	UFUNCTION() FString UserNoText() const { return LexToString(UserNo); }
	UFUNCTION() static void Make(const UObject* WorldContextObject);
	UFUNCTION() static void Clear(const UObject* WorldContextObject);
	UFUNCTION() static void NewHud(const UObject* WorldContextObject, int32 Hp);
	UFUNCTION() static void Crowd(const UObject* WorldContextObject, int32 Count);
	// 캐릭터 · 물건 · 벽을 한 줄로 세우고 그 옆에 머리 위 UI 를 띄운다. 화면에서는 앞의 셋의 가운데가 모두 겹친다
	UFUNCTION() static void Stage(const UObject* WorldContextObject);
	UFUNCTION() static void Page(const UObject* WorldContextObject, bool bCover);
	// Blueprint 가 빈 참조를 읽었을 때 · 0 으로 나눴을 때, 그리고 오류가 아닌 경고
	UFUNCTION() static void Faults(const UObject* WorldContextObject);
	// BP 함수 라이브러리의 함수는 월드를 이 이름으로 받는다
	UFUNCTION() static int32 Cheat(const UObject* __WorldContext, int32 Add) { return __WorldContext ? Add : -1; }
	UFUNCTION() static int64 Frame() { return GFrameCounter; }

private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY() TObjectPtr<UEdgePart> First;
	UPROPERTY() TObjectPtr<UEdgePart> Second;
	UPROPERTY() TObjectPtr<UEdgeBoard> Board;
	UPROPERTY() TObjectPtr<UProbeData> Real;
};
