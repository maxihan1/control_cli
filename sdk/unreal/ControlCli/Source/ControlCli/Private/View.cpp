// 화면 자리 — 위젯은 Slate 자리에서, Actor 는 카메라로 비춰서 센다. 화면 픽셀이고 왼쪽 아래가 0,0 이다
#include "Nodes.h"

#include "Blueprint/UserWidget.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/HitResult.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "SceneView.h"
#include "UnrealClient.h"
#include "Widgets/SViewport.h"
#include "Widgets/SWindow.h"
#if PLATFORM_MAC
#include "Mac/CocoaWindow.h"
#endif

namespace ControlCli
{
	static const FGeometry& ViewportGeometry()
	{
		const TSharedPtr<SViewport> V = GEngine->GameViewport ? GEngine->GameViewport->GetGameViewportWidget() : nullptr;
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

	TOptional<FVector2D> PointOf(const UObject* N, const UCameraComponent* Camera)
	{
		if (const UWidget* W = Cast<UWidget>(N))
		{
			if (!W->GetCachedWidget()) return {};
			return FromDesktop(FVector2D(W->GetCachedGeometry().GetAbsolutePositionAtCoordinates(FVector2f(0.5f, 0.5f))));
		}
		FSceneViewProjectionData View;
		if (!ViewOf(Camera, View)) return {};
		const AActor* A = CastChecked<AActor>(N);
		TArray<FBox> Boxes;
		Bounds(A, Boxes);
		return Project(View, Boxes.Num() > 0 ? Boxes[0].GetCenter() : A->GetActorLocation());
	}

	TOptional<FBox2D> BoxOf(const UObject* N, const UCameraComponent* Camera)
	{
		FBox2D Out(ForceInit);
		if (const UWidget* W = Cast<UWidget>(N))
		{
			if (!W->GetCachedWidget()) return {};
			const FGeometry& G = W->GetCachedGeometry();
			for (const FVector2f& C : { FVector2f(0, 0), FVector2f(1, 0), FVector2f(0, 1), FVector2f(1, 1) }) Out += FromDesktop(FVector2D(G.GetAbsolutePositionAtCoordinates(C)));
			return Out;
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

	// 켜진 위젯마다 그것이 만든 Slate 위젯
	static void SlateOf(const FTrail& Trail, TMap<const SWidget*, FTrail>& Out)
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

	// 맨 위 — 누름을 받는 위젯이 먼저, 없으면 카메라에서 쏜 줄에 처음 맞는 Actor
	FTrail FindAt(const FVector2D& At, const UCameraComponent* Camera)
	{
		FSlateApplication& Slate = FSlateApplication::Get();
		const FWidgetPath Path = Slate.LocateWindowUnderMouse(ToDesktop(At), Slate.GetInteractiveTopLevelWindows(), true);
		TMap<const SWidget*, FTrail> Made;
		for (UObject* N : Roots(false)) SlateOf({ N }, Made);
		for (int32 i = Path.Widgets.Num() - 1; i >= 0; --i) if (const FTrail* T = Made.Find(&Path.Widgets[i].Widget.Get())) return *T;

		FSceneViewProjectionData View;
		if (!ViewOf(Camera, View)) return {};
		FVector From, Along;
		FSceneView::DeprojectScreenToWorld(FVector2D(At.X, ScreenSize().Y - At.Y), View.GetConstrainedViewRect(), View.ComputeViewProjectionMatrix().InverseFast(), From, Along);
		FHitResult Hit;
		if (!GameWorld()->LineTraceSingleByChannel(Hit, From, From + Along * HALF_WORLD_MAX, ECC_Visibility)) return {};
		FTrail Out;
		for (AActor* A = Hit.GetActor(); A; A = A->GetAttachParentActor()) Out.Insert(A, 0);
		return Out.Num() > 0 && Roots(false).Contains(Out[0]) ? Out : FTrail();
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
