// 표준 화면의 위젯 — 자리는 540×800 기준이고, 큐브가 보일 아래쪽(530~800)과 목록 오른쪽은 비워 둔다
#include "SampleWidgets.h"

#include "Blueprint/DragDropOperation.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/EditableTextBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/TextBlock.h"

DEFINE_LOG_CATEGORY_STATIC(LogSample, Log, All);

namespace
{
	UTextBlock* Label(UWidgetTree* Tree, const TCHAR* Name, const FString& Text, int32 Size = 13)
	{
		UTextBlock* T = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
		FSlateFontInfo Font = T->GetFont();
		Font.Size = Size;
		T->SetFont(Font);
		T->SetText(FText::FromString(Text));
		return T;
	}

	void Place(UCanvasPanel* Root, UWidget* W, float X, float Y, float Width, float Height)
	{
		UCanvasPanelSlot* S = Root->AddChildToCanvas(W);
		S->SetPosition(FVector2D(X, Y));
		S->SetSize(FVector2D(Width, Height));
	}

	// 바탕색 상자를 뿌리로 — UserWidget 이 스스로 누름을 받으려면 Visible 이어야 한다
	UBorder* Box(UUserWidget* Of, const FLinearColor& Color)
	{
		UBorder* B = Of->WidgetTree->ConstructWidget<UBorder>();
		B->SetBrushColor(Color);
		Of->WidgetTree->RootWidget = B;
		Of->SetVisibility(ESlateVisibility::Visible);
		return B;
	}
}

TSharedRef<SWidget> USlot::RebuildWidget()
{
	if (!Box)
	{
		Box = WidgetTree->ConstructWidget<UOverlay>();
		WidgetTree->RootWidget = Box;
		UBorder* Back = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Back"));
		Back->SetBrushColor(FLinearColor(0.08f, 0.08f, 0.1f));
		UOverlaySlot* S = Box->AddChildToOverlay(Back);
		S->SetHorizontalAlignment(HAlign_Fill);
		S->SetVerticalAlignment(VAlign_Fill);
	}
	return Super::RebuildWidget();
}

void USlot::Put(UUserWidget* Item)
{
	TakeWidget();
	Item->RemoveFromParent();
	UOverlaySlot* S = Box->AddChildToOverlay(Item);
	S->SetPadding(FMargin(12));
	S->SetHorizontalAlignment(HAlign_Fill);
	S->SetVerticalAlignment(VAlign_Fill);
}

bool USlot::NativeOnDrop(const FGeometry&, const FDragDropEvent&, UDragDropOperation* Operation)
{
	UUserWidget* Item = Operation ? Cast<UUserWidget>(Operation->Payload) : nullptr;
	if (!Item) return false;
	Put(Item);
	return true;
}

TSharedRef<SWidget> USampleItem::RebuildWidget()
{
	if (!WidgetTree->RootWidget) Box(this, FLinearColor(0.8f, 0.5f, 0.1f));
	return Super::RebuildWidget();
}

FReply USampleItem::NativeOnMouseButtonDown(const FGeometry&, const FPointerEvent& Event)
{
	return UWidgetBlueprintLibrary::DetectDragIfPressed(Event, this, EKeys::LeftMouseButton).NativeReply;
}

void USampleItem::NativeOnDragDetected(const FGeometry&, const FPointerEvent&, UDragDropOperation*& Out)
{
	Out = UWidgetBlueprintLibrary::CreateDragDropOperation(UDragDropOperation::StaticClass());
	Out->Payload = this;
}

TSharedRef<SWidget> UHoldBox::RebuildWidget()
{
	if (!WidgetTree->RootWidget)
	{
		Box(this, FLinearColor(0.1f, 0.3f, 0.5f));
		Show(TEXT("-"));
	}
	return Super::RebuildWidget();
}

FReply UHoldBox::NativeOnMouseButtonDown(const FGeometry&, const FPointerEvent&)
{
	DownAt = FPlatformTime::Seconds();
	Show(TEXT("down"));
	return FReply::Handled();
}

FReply UHoldBox::NativeOnMouseButtonUp(const FGeometry&, const FPointerEvent&)
{
	Held = FString::Printf(TEXT("%.1f"), FPlatformTime::Seconds() - DownAt);
	Show(TEXT("up"));
	return FReply::Handled();
}

void UHoldBox::NativeOnMouseEnter(const FGeometry&, const FPointerEvent&)
{
	Show(TEXT("enter"));
}

void UHoldBox::NativeOnMouseLeave(const FPointerEvent&)
{
	Show(TEXT("exit"));
}

void UHoldBox::Show(const TCHAR* Last)
{
	if (Output) Output->SetText(FText::FromString(FString::Printf(TEXT("last %s · held %s"), Last, *Held)));
}

float UScrollList::GetVerticalNormalized() const
{
	const float End = GetScrollOffsetOfEnd();
	return End <= 0 ? 1 : 1 - GetScrollOffset() / End;
}

void UScrollList::Fill(const TCHAR* Prefix, int32 Count)
{
	UWidgetTree* Tree = CastChecked<UWidgetTree>(GetOuter());
	for (int32 i = 1; i <= Count; ++i) AddChild(Label(Tree, nullptr, FString::Printf(TEXT("%s %d"), Prefix, i)));
}

FString UTouchProbe::Say(const FString& Word, int32 Times)
{
	const FString Text = FString::Printf(TEXT("%s %d"), *Word, Times);
	Output->SetText(FText::FromString(Text));
	return Text;
}

void UTouchProbe::Log(const FString& Text)
{
	UE_LOG(LogSample, Log, TEXT("%s"), *Text);
}

TSharedRef<SWidget> UTouchProbe::RebuildWidget()
{
	if (!WidgetTree->RootWidget)
	{
		FProbeWave First, Boss;
		First.Name = TEXT("first");
		First.Counts = { 3, 5 };
		Boss.Name = TEXT("boss");
		Boss.Counts = { 1 };
		Waves = { First, Boss };
		Data = NewObject<UProbeData>(this);

		UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
		WidgetTree->RootWidget = Root;
		Status = Label(WidgetTree, TEXT("StatusText"), TEXT("ready"));
		Output = Label(WidgetTree, TEXT("TouchText"), TEXT("-"));
		Input = Label(WidgetTree, TEXT("InputText"), TEXT("-"), 11);
		UTextBlock* Pointer = Label(WidgetTree, TEXT("PointerText"), TEXT("-"), 11);
		Place(Root, Status, 20, 14, 500, 24);
		Place(Root, Output, 20, 42, 500, 24);
		Place(Root, Input, 20, 70, 500, 20);
		Place(Root, Pointer, 20, 94, 500, 20);

		Id = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(), TEXT("IdInput"));
		Id->OnTextChanged.AddDynamic(this, &UTouchProbe::OnIdChanged);
		Place(Root, Id, 20, 122, 240, 44);
		UEditableTextBox* Password = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(), TEXT("PasswordInput"));
		Password->SetIsPassword(true);
		Place(Root, Password, 280, 122, 240, 44);

		UButton* Login = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("LoginButton"));
		Login->AddChild(Label(WidgetTree, TEXT("LoginLabel"), TEXT("Login")));
		Login->OnClicked.AddDynamic(this, &UTouchProbe::OnLogin);
		Place(Root, Login, 20, 178, 240, 50);
		UHoldBox* Hold = CreateWidget<UHoldBox>(this, UHoldBox::StaticClass(), TEXT("HoldBox"));
		Hold->Output = Pointer;
		Place(Root, Hold, 280, 178, 240, 50);

		UHorizontalBox* Bag = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("Bag"));
		Place(Root, Bag, 20, 242, 500, 90);
		for (int32 i = 0; i < 4; ++i)
		{
			USlot* Cell = CreateWidget<USlot>(this, USlot::StaticClass());
			UHorizontalBoxSlot* S = Bag->AddChildToHorizontalBox(Cell);
			S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			S->SetPadding(FMargin(0, 0, i < 3 ? 10 : 0, 0));
			if (i == 0) Cell->Put(CreateWidget<USampleItem>(this, USampleItem::StaticClass(), TEXT("Item")));
		}

		UScrollList* List = WidgetTree->ConstructWidget<UScrollList>(UScrollList::StaticClass(), TEXT("ScrollList"));
		List->Fill(TEXT("Row"), 30);
		Place(Root, List, 20, 348, 240, 160);

		UTextBlock* Hidden = Label(WidgetTree, TEXT("HiddenText"), TEXT("hidden"));
		Hidden->SetVisibility(ESlateVisibility::Collapsed);
		Place(Root, Hidden, 280, 348, 240, 24);
		// 켜져 있지만 안 보이는 창 둘 — tree 의 visible 이 false 여야 한다
		UBorder* Faded = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("FadedPanel"));
		Faded->SetRenderOpacity(0);
		Faded->SetVisibility(ESlateVisibility::HitTestInvisible);
		Place(Root, Faded, 280, 380, 100, 40);
		UBorder* Away = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("AwayPanel"));
		Place(Root, Away, -2000, 380, 100, 40);
	}
	return Super::RebuildWidget();
}

// 영숫자만 여덟 글자 — 사람이 칠 때처럼 글자마다 걸러진다(conform type 줄)
void UTouchProbe::OnIdChanged(const FText& Text)
{
	FString Kept;
	for (const TCHAR C : Text.ToString()) if (FChar::IsAlnum(C) && Kept.Len() < 8) Kept.AppendChar(C);
	if (Kept != Text.ToString()) Id->SetText(FText::FromString(Kept));
}

void UTouchProbe::OnLogin()
{
	Status->SetText(FText::FromString(FString::Printf(TEXT("login %s %d"), *Id->GetText().ToString(), ++Presses)));
}

TSharedRef<SWidget> USecondCanvas::RebuildWidget()
{
	if (!WidgetTree->RootWidget)
	{
		UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
		WidgetTree->RootWidget = Root;
		UButton* Press = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("SecondButton"));
		Press->OnClicked.AddDynamic(this, &USecondCanvas::OnPressed);
		Press->OnHovered.AddDynamic(this, &USecondCanvas::OnEnter);
		Place(Root, Press, 20, 100, 240, 60);
		Text = Label(WidgetTree, TEXT("SecondText"), TEXT("-"));
		Place(Root, Text, 20, 40, 500, 30);
		UScrollList* List = WidgetTree->ConstructWidget<UScrollList>(UScrollList::StaticClass(), TEXT("SecondScroll"));
		List->Fill(TEXT("Second row"), 40);
		Place(Root, List, 20, 200, 240, 200);
	}
	return Super::RebuildWidget();
}

void USecondCanvas::OnPressed()
{
	Text->SetText(FText::FromString(FString::Printf(TEXT("second %d"), ++Presses)));
}

void USecondCanvas::OnEnter()
{
	Text->SetText(FText::FromString(TEXT("enter")));
}
