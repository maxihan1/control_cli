// 표준 화면의 위젯 — 이름과 반응은 Unity · Godot 표준 화면과 같다(src/conform.ts 의 UNREAL 표)
#pragma once

#include "Blueprint/UserWidget.h"
#include "Components/ScrollBox.h"
#include "SampleWidgets.generated.h"

class UButton;
class UCanvasPanel;
class UEditableTextBox;
class UOverlay;
class UTextBlock;

// Bag 의 칸 — Item 을 놓으면 이 칸으로 옮긴다(conform drag 줄). 넷을 이름 없이 만들어 주소가 Slot[0]~Slot[3] 이 된다
UCLASS()
class USlot : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual bool NativeOnDrop(const FGeometry& Geometry, const FDragDropEvent& Event, UDragDropOperation* Operation) override;
	void Put(UUserWidget* Item);

private:
	UPROPERTY() TObjectPtr<UOverlay> Box;
};

// 누른 채 끌면 따라오는 것
UCLASS()
class USampleItem : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual void NativeOnDragDetected(const FGeometry& Geometry, const FPointerEvent& Event, UDragDropOperation*& Out) override;
};

// 버튼이 아니면서 누름을 받는 칸 — 마지막 포인터 이벤트와 누른 초를 Output 에 적는다(conform pointer · long-press · mouse-move 줄)
UCLASS()
class UHoldBox : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY() TObjectPtr<UTextBlock> Output;

	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual void NativeOnMouseEnter(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& Event) override;

private:
	void Show(const TCHAR* Last);

	double DownAt = 0;
	FString Held = TEXT("-");
};

// 줄이 많은 스크롤 목록 — VerticalNormalized 는 Unity ScrollRect 처럼 맨 위 1 · 맨 아래 0
UCLASS()
class UScrollList : public UScrollBox
{
	GENERATED_BODY()

public:
	UPROPERTY(Getter) float VerticalNormalized = 1;
	UPROPERTY(Getter) float Offset = 0;

	float GetVerticalNormalized() const;
	float GetOffset() const { return GetScrollOffset(); }
	void Fill(const TCHAR* Prefix, int32 Count);
};

USTRUCT()
struct FProbeWave
{
	GENERATED_BODY()

	UPROPERTY() FString Name;
	UPROPERTY() TArray<int32> Counts;
};

UCLASS()
class UProbeData : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY() int32 MaxHP = 30;
};

// SampleCanvas 의 클래스 — 화면을 만들고, conform A · B 줄이 부르는 메서드와 읽는 칸을 든다
UCLASS()
class UTouchProbe : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY() TObjectPtr<UTextBlock> Output;
	UPROPERTY() TObjectPtr<UTextBlock> Input;
	UPROPERTY() FString Note;
	UPROPERTY() TArray<FProbeWave> Waves;
	UPROPERTY() TArray<float> Breaks = { 1.5f, 3.0f };
	UPROPERTY() TObjectPtr<UProbeData> Data;
	UPROPERTY() TMap<FString, int32> Stats = { { TEXT("STR"), 10 }, { TEXT("DEX"), 7 } };
	UPROPERTY() TMap<int32, FString> Items = { { 1001, TEXT("sword") } };
	UPROPERTY() int32 Gold = 507;

	UFUNCTION() FString Say(const FString& Word, int32 Times);
	UFUNCTION() static int32 Add(int32 A, int32 B) { return A + B; }
	UFUNCTION() static void Log(const FString& Text);

	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	UFUNCTION() void OnIdChanged(const FText& Text);
	UFUNCTION() void OnLogin();

	UPROPERTY() TObjectPtr<UEditableTextBox> Id;
	UPROPERTY() TObjectPtr<UTextBlock> Status;
	int32 Presses = 0;
};

// 둘째 장면의 화면 — 누름 · hover 를 SecondText 에 적는다
UCLASS()
class USecondCanvas : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	UFUNCTION() void OnPressed();
	UFUNCTION() void OnEnter();

	UPROPERTY() TObjectPtr<UTextBlock> Text;
	int32 Presses = 0;
};
