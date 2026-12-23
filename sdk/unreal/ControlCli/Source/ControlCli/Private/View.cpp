// 화면 자리 — 위젯은 Slate 자리에서, Actor 는 카메라로 비춰서 센다. 화면 픽셀이고 왼쪽 아래가 0,0 이다
#include "Nodes.h"

#include "Blueprint/UserWidget.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PrimitiveComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/HitResult.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Layout/ArrangedChildren.h"
#include "SceneView.h"
#include "UObject/UObjectIterator.h"
#include "UnrealClient.h"
#include "Widgets/SViewport.h"
#include "Widgets/SWindow.h"
#if PLATFORM_MAC
#include "Mac/CocoaWindow.h"
#endif

namespace ControlCli
{
	static TSharedPtr<SViewport> GameScreen()
	{
		return GEngine->GameViewport ? GEngine->GameViewport->GetGameViewportWidget() : nullptr;
	}

	static const FGeometry& ViewportGeometry()
	{
		const TSharedPtr<SViewport> V = GameScreen();
		static const FGeometry None;
		return V ? V->GetTickSpaceGeometry() : None;
	}

	void KeepReachable()
	{
		if (FSlateApplication::IsInitialized()) FSlateApplication::Get().SetHandleDeviceInputWhenApplicationNotActive(true);
#if PLATFORM_MAC
		const TSharedPtr<SWindow> W = GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWindow() : nullptr;
		if (W && W->GetNativeWindow()) static_cast<FCocoaWindow*>(W->GetNativeWindow()->GetOSWindowHandle())->bIsOnActiveSpace = true;
#endif
	}

	bool InFront(bool bAsk)
	{
#if PLATFORM_MAC
		const TSharedPtr<SWindow> W = GEngine->GameViewport ? GEngine->GameViewport->GetWindow() : nullptr;
		const TSharedPtr<FGenericWindow> Native = W ? W->GetNativeWindow() : nullptr;
		if (Native && !Native->IsMinimized() && !(Native->IsForegroundWindow() && FSlateApplication::Get().IsActive()))
		{
			if (bAsk)
			{
				FPlatformApplicationMisc::ActivateApplication();
				W->BringToFront(true);
			}
			return false;
		}
#endif
		return true;
	}

	FIntPoint ScreenSize()
	{
		const FViewport* V = GEngine->GameViewport ? GEngine->GameViewport->Viewport : nullptr;
		return V ? V->GetSizeXY() : FIntPoint::ZeroValue;
	}

	FVector2D ToDesktop(const FVector2D& At)
	{
		const FGeometry& G = ViewportGeometry();
		const FVector2D Size(ScreenSize());
		return FVector2D(G.LocalToAbsolute(FVector2D(At.X / Size.X, 1 - At.Y / Size.Y) * FVector2D(G.GetLocalSize())));
	}

	static FVector2D FromDesktop(const FVector2D& Absolute)
	{
		const FGeometry& G = ViewportGeometry();
		const FVector2D Part = FVector2D(G.AbsoluteToLocal(Absolute)) / FVector2D(G.GetLocalSize());
		return FVector2D(Part.X, 1 - Part.Y) * FVector2D(ScreenSize());
	}

	// 주 카메라(또는 고른 카메라)로 비추는 셈
	static bool ViewOf(const UCameraComponent* Camera, FSceneViewProjectionData& Out)
	{
		const UWorld* W = GameWorld();
		const APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
		const ULocalPlayer* Player = PC ? PC->GetLocalPlayer() : nullptr;
		FViewport* Viewport = Player && Player->ViewportClient ? Player->ViewportClient->Viewport : nullptr;
		if (!Viewport) return false;
		if (!Camera) return Player->GetProjectionData(Viewport, Out);
		FMinimalViewInfo V;
		const_cast<UCameraComponent*>(Camera)->GetCameraView(0, V);
		Out.ViewOrigin = V.Location;
		// 엔진의 화면 축(오른쪽 X · 위 Y · 앞 Z)으로 돌린다
		Out.ViewRotationMatrix = FInverseRotationMatrix(V.Rotation) * FMatrix(FPlane(0, 0, 1, 0), FPlane(1, 0, 0, 0), FPlane(0, 1, 0, 0), FPlane(0, 0, 0, 1));
		Out.SetViewRectangle(FIntRect(FIntPoint::ZeroValue, Viewport->GetSizeXY()));
		FMinimalViewInfo::CalculateProjectionMatrixGivenView(V, Player->AspectRatioAxisConstraint, Viewport, Out);
		return true;
	}

	static TOptional<FVector2D> Project(const FSceneViewProjectionData& View, const FVector& At)
	{
		FVector2D P;
		if (!FSceneView::ProjectWorldToScreen(At, View.GetConstrainedViewRect(), View.ComputeViewProjectionMatrix(), P)) return {};
		return FVector2D(P.X, ScreenSize().Y - P.Y);
	}

	// 그려지는 컴포넌트의 상자 — 붙은 Actor 것까지
	static void Bounds(const AActor* A, TArray<FBox>& Out)
	{
		TInlineComponentArray<UPrimitiveComponent*> All(A);
		for (const UPrimitiveComponent* C : All) if (C->IsRegistered() && C->IsVisible() && !C->bHiddenInGame && C->Bounds.SphereRadius > 0) Out.Add(C->Bounds.GetBox());
		TArray<AActor*> Attached;
		A->GetAttachedActors(Attached);
		for (const AActor* K : Attached) if (!K->IsHidden()) Bounds(K, Out);
	}

	// 위젯의 지금 자리. 굴려 나간 줄처럼 그리지 않는 위젯은 엔진이 마지막으로 그린 자리를 그대로 들고 있어, 부모의 자리에서 다시 놓아 본다
	static FGeometry PlaceOf(const TSharedRef<SWidget>& S)
	{
		static TMap<const SWidget*, FGeometry> Known;
		static uint64 Frame = 0;
		if (Frame != GFrameCounter)
		{
			Frame = GFrameCounter;
			Known.Reset();
		}
		const TSharedPtr<SWidget> Up = S == GameScreen() ? nullptr : S->GetParentWidget();
		if (!Known.Contains(&S.Get()) && Up)
		{
			FArrangedChildren Kids(EVisibility::All);
			Up->ArrangeChildren(PlaceOf(Up.ToSharedRef()), Kids);
			for (int32 i = 0; i < Kids.Num(); ++i) Known.Add(&Kids[i].Widget.Get(), Kids[i].Geometry);
		}
		const FGeometry* G = Known.Find(&S.Get());
		return G ? *G : S->GetTickSpaceGeometry();
	}

	// 위젯의 점들(왼쪽 위 0,0 · 오른쪽 아래 1,1)을 화면 자리로. 못 옮기면 비어 있다
	static TArray<FVector2D> Spots(const TSharedPtr<SWidget>& S, const TArray<FVector2f>& Parts, const UCameraComponent* Camera)
	{
		TArray<FVector2D> Out;
		if (!S) return Out;
		const FGeometry Place = PlaceOf(S.ToSharedRef());
		for (const FVector2f& P : Parts) Out.Add(FVector2D(Place.GetAbsolutePositionAtCoordinates(P)));
		const TSharedPtr<SWindow> Window = FSlateApplication::Get().FindWidgetWindow(S.ToSharedRef());
		if (!Window || !Window->IsVirtualWindow())
		{
			for (FVector2D& P : Out) P = FromDesktop(P);
			return Out;
		}
		// 월드에 놓인 UI(WidgetComponent)는 제 그림판에 따로 그려진다. 그림판의 자리를 월드로 옮겨 카메라로 비춘다
		const UWidgetComponent* Board = nullptr;
		for (TObjectIterator<UWidgetComponent> It; It && !Board; ++It) if (It->GetSlateWindow() == Window) Board = *It;
		FSceneViewProjectionData View;
		// ponytail: 원통으로 휜 판은 자리를 주지 않는다. 그런 게임이 오면 엔진의 GetCylinderHitLocation 을 거꾸로 푼다
		if (!Board || Board->GetGeometryMode() != EWidgetGeometryMode::Plane || !ViewOf(Camera, View)) return {};
		// 엔진은 월드 → 그림판만 준다. 1cm 떨어진 두 점을 넣어 보고 거꾸로 푼다
		const FTransform& T = Board->GetComponentTransform();
		FVector2D Zero, One;
		Board->GetLocalHitLocation(T.GetLocation(), Zero);
		Board->GetLocalHitLocation(T.TransformPosition(FVector(0, -1, -1)), One);
		for (FVector2D& P : Out)
		{
			const FVector2D Cm = (P - Zero) / (One - Zero);
			const TOptional<FVector2D> At = Project(View, T.TransformPosition(FVector(0, -Cm.X, -Cm.Y)));
			if (!At) return {};
			P = *At;
		}
		return Out;
	}

	TOptional<FVector2D> PointOf(const UObject* N, const UCameraComponent* Camera)
	{
		if (const UWidget* W = Cast<UWidget>(N))
		{
			const TArray<FVector2D> P = Spots(W->GetCachedWidget(), { FVector2f(0.5f, 0.5f) }, Camera);
			return P.IsEmpty() ? TOptional<FVector2D>() : P[0];
		}
		FSceneViewProjectionData View;
		if (!ViewOf(Camera, View)) return {};
		const AActor* A = CastChecked<AActor>(N);
		TArray<FBox> Boxes;
		Bounds(A, Boxes);
		return Project(View, Boxes.Num() > 0 ? Boxes[0].GetCenter() : A->GetActorLocation());
	}

	static FBox2D SlateBox(const TSharedPtr<SWidget>& S, const UCameraComponent* Camera)
	{
		FBox2D Out(ForceInit);
		for (const FVector2D& P : Spots(S, { FVector2f(0, 0), FVector2f(1, 0), FVector2f(0, 1), FVector2f(1, 1) }, Camera)) Out += P;
		return Out;
	}

	TOptional<FBox2D> SeenOf(const UWidget* W)
	{
		TSharedPtr<SWidget> S = W->GetCachedWidget();
		FBox2D Out = SlateBox(S, nullptr);
		while (Out.bIsValid && (S = S->GetParentWidget()))
		{
			const EWidgetClipping How = S->GetClipping();
			if (How != EWidgetClipping::Inherit && How != EWidgetClipping::OnDemand) Out = Out.Overlap(SlateBox(S, nullptr));
		}
		return Out.bIsValid && Out.GetSize().X >= 1 && Out.GetSize().Y >= 1 ? TOptional<FBox2D>(Out) : TOptional<FBox2D>();
	}

	TOptional<FBox2D> BoxOf(const UObject* N, const UCameraComponent* Camera)
	{
		FBox2D Out(ForceInit);
		if (const UWidget* W = Cast<UWidget>(N))
		{
			Out = SlateBox(W->GetCachedWidget(), Camera);
			return Out.bIsValid ? TOptional<FBox2D>(Out) : TOptional<FBox2D>();
		}
		FSceneViewProjectionData View;
		TArray<FBox> Boxes;
		if (ViewOf(Camera, View)) Bounds(CastChecked<AActor>(N), Boxes);
		for (const FBox& B : Boxes)
		{
			for (int32 i = 0; i < 8; ++i)
			{
				const FVector Corner(i & 1 ? B.Max.X : B.Min.X, i & 2 ? B.Max.Y : B.Min.Y, i & 4 ? B.Max.Z : B.Min.Z);
				if (const TOptional<FVector2D> P = Project(View, Corner)) Out += *P;
			}
		}
		return Out.bIsValid ? TOptional<FBox2D>(Out) : TOptional<FBox2D>();
	}

	static void SlateOf(const FTrail& Trail, FDrawn& Out)
	{
		const UWidget* W = Cast<UWidget>(Trail.Last());
		if (!W) return;
		if (const TSharedPtr<SWidget> S = W->GetCachedWidget()) Out.Add(S.Get(), Trail);
		for (UObject* K : Children(Trail.Last(), false))
		{
			FTrail T = Trail;
			T.Add(K);
			SlateOf(T, Out);
		}
	}

	FTrail WidgetAt(const FVector2D& At, FDrawn& Known)
	{
		if (Known.IsEmpty())
		{
			for (UObject* N : Screens(false)) SlateOf({ N }, Known);
			for (const FTrail& T : Boards()) SlateOf(T, Known);
		}
		FSlateApplication& Slate = FSlateApplication::Get();
		const FWidgetPath Path = Slate.LocateWindowUnderMouse(ToDesktop(At), Slate.GetInteractiveTopLevelWindows(), true);
		for (int32 i = Path.Widgets.Num() - 1; i >= 0; --i) if (const FTrail* T = Known.Find(&Path.Widgets[i].Widget.Get())) return *T;
		return {};
	}

	// 누름을 받는 위젯이 먼저, 없으면 카메라에서 쏜 줄에 맞는 Actor
	TArray<FTrail> FindAt(const FVector2D& At, const UCameraComponent* Camera)
	{
		FDrawn Drawn;
		if (const FTrail T = WidgetAt(At, Drawn); T.Num() > 0) return { T };

		FSceneViewProjectionData View;
		if (!ViewOf(Camera, View)) return {};
		FVector From, Along;
		FSceneView::DeprojectScreenToWorld(FVector2D(At.X, ScreenSize().Y - At.Y), View.GetConstrainedViewRect(), View.ComputeViewProjectionMatrix().InverseFast(), From, Along);
		// 엔진의 누름은 Visibility 채널을 막는 것에 닿는데, 캐릭터는 기본 설정이 그 채널을 지나치게 둔다. 그런 것도 보이면 답에 넣고 막는 것에서 멈춘다
		TArray<FHitResult> Hits;
		GameWorld()->LineTraceMultiByObjectType(Hits, From, From + Along * HALF_WORLD_MAX, FCollisionObjectQueryParams::AllObjects);
		TArray<FTrail> Out;
		for (const FHitResult& H : Hits)
		{
			const UPrimitiveComponent* C = H.GetComponent();
			if (!C) continue;
			const bool bStops = C->GetCollisionResponseToChannel(ECC_Visibility) == ECR_Block;
			// 캐릭터의 몸통(뿌리 캡슐)은 그려지지 않아도 그 캐릭터의 자리다. 카메라를 품은 것(1인칭 몸)은 안 보인다
			const bool bShown = !H.bStartPenetrating && ((C->IsVisible() && !C->bHiddenInGame) || (C->GetOwner()->IsA<APawn>() && C == C->GetOwner()->GetRootComponent()));
			if (bStops || bShown) if (const FTrail T = TrailOf(C->GetOwner()); T.Num() > 0) Out.AddUnique(T);
			if (bStops) break;
		}
		return Out;
	}

	TSharedPtr<FJsonValue> Pair(int64 A, int64 B)
	{
		return MakeShared<FJsonValueArray>(TArray<TSharedPtr<FJsonValue>>{ MakeShared<FJsonValueNumber>(A), MakeShared<FJsonValueNumber>(B) });
	}

	TSharedPtr<FJsonValue> Rect(const FBox2D& Box)
	{
		const int64 X = FMath::RoundToInt(Box.Min.X), Y = FMath::RoundToInt(Box.Min.Y);
		TArray<TSharedPtr<FJsonValue>> Out;
		for (const int64 V : { X, Y, int64(FMath::RoundToInt(Box.Max.X)) - X, int64(FMath::RoundToInt(Box.Max.Y)) - Y }) Out.Add(MakeShared<FJsonValueNumber>(V));
		return MakeShared<FJsonValueArray>(Out);
	}
}
