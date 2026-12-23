// 가짜 입력 — 다음 프레임에 처리되니 프레임을 기다린 뒤 답한다. 손가락 번호는 10 + 터치 번호(0~9)
#include "Input.h"

#include "Commands.h"
#include "Components/EditableText.h"
#include "Components/EditableTextBox.h"
#include "Components/MultiLineEditableText.h"
#include "Components/MultiLineEditableTextBox.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/SlateUser.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "InputCoreTypes.h"
#include "Nodes.h"
#include "Script.h"

namespace ControlCli
{
	static constexpr double Longest = 8;
	static constexpr int32 FingerCount = 10;
	static const TCHAR* const AllDown = TEXT("손가락 10개가 다 눌려 있습니다 — touch-up · input-reset 으로 뗍니다");
	static const TCHAR* const PointsForm = TEXT("swipe 의 points 는 \"x,y\" 글자 둘 이상입니다 — [\"540,400\", \"540,900\"]");

	static double Num(const FJsonObject& C, const TCHAR* Key, double Fallback)
	{
		C.TryGetNumberField(Key, Fallback);
		return Fallback;
	}

	static TArray<FString> Many(const FJsonObject& C, const TCHAR* Key)
	{
		TArray<FString> Out;
		C.TryGetStringArrayField(Key, Out);
		return Out;
	}

	// 누름마다 2프레임 · 끌기 한 마디에 10프레임을 30fps 로 어림한다(Unity · Godot SDK 와 같은 셈)
	FString Limits(const FJsonObject& C)
	{
		const FString Cmd = Str(C, TEXT("cmd"));
		const double Count = Num(C, TEXT("count"), 1);
		if (Count < 1) return TEXT("count 는 1 이상입니다");
		if (FMath::Abs(Num(C, TEXT("power"), 1)) > 1) return TEXT("power 는 -1~1 입니다");
		double Frame = 0;
		if (Cmd == TEXT("tap") || Cmd == TEXT("click")) Frame = Count * 2;
		if (Cmd == TEXT("drag")) Frame = (Many(C, TEXT("via")).Num() + 1) * 10;
		if (Cmd == TEXT("swipe")) Frame = FMath::Max(Many(C, TEXT("points")).Num() - 1, 0) * 10;
		const double S = FMath::Max(Num(C, TEXT("duration"), 0), 0) + (Count - 1) * FMath::Max(Num(C, TEXT("interval"), 0.1), 0) + Frame / 30;
		return S <= Longest ? FString() : FString::Printf(TEXT("%s 은 %.0f초 안이어야 합니다 — 더 길게는 touch-down · key-down 뒤 touch-up · key-up"), *Cmd, Longest);
	}

	// ── 자리 ──

	// 누르기 · 끌기는 켜진 것만 짚는다. 꺼진 것을 누르면 그 자리의 다른 것이 눌린다
	static bool PointAt(const FString& Target, const UCameraComponent* Camera, FVector2D& Out, FString& Problem)
	{
		const FFound F = Find(Target, false);
		const TOptional<FVector2D> P = F.Trail.IsEmpty() ? TOptional<FVector2D>() : PointOf(F.Trail.Last(), Camera);
		if (P) Out = *P;
		else Problem = F.Trail.IsEmpty() ? F.Problem : FString::Printf(TEXT("%s 은 화면에 비친 자리가 없습니다(아직 그려지지 않은 위젯이거나 카메라 뒤)"), *Target);
		return P.IsSet();
	}

	// 한 점 명령의 자리 — target 이 있으면 그 가운데, 없으면 x · y
	static bool Where(const FJsonObject& C, FVector2D& Out, FString& Problem)
	{
		const UCameraComponent* Camera;
		Problem = CameraOf(C, Camera);
		if (!Problem.IsEmpty()) return false;
		const FString Target = Str(C, TEXT("target"));
		if (!Target.IsEmpty()) return PointAt(Target, Camera, Out, Problem);
		if (C.TryGetNumberField(TEXT("x"), Out.X) && C.TryGetNumberField(TEXT("y"), Out.Y)) return true;
		Problem = FString::Printf(TEXT("%s 에 target 또는 x · y 가 필요합니다"), *Str(C, TEXT("cmd")));
		return false;
	}

	static FJson At(const FVector2D& P)
	{
		FJson R = Ok();
		R->SetNumberField(TEXT("x"), FMath::RoundToInt(P.X));
		R->SetNumberField(TEXT("y"), FMath::RoundToInt(P.Y));
		return R;
	}

	// ── 손가락 ──

	// 눌러 둔 터치 번호 → 화면 자리
	static TMap<int32, FVector2D> Fingers;

	static int32 FreeFinger()
	{
		for (int32 i = 0; i < FingerCount; ++i) if (!Fingers.Contains(i)) return i;
		return INDEX_NONE;
	}

	enum class ETouch { Down, Move, Up };

	static void Touch(int32 i, ETouch What, const FVector2D& P)
	{
		FSlateApplication& Slate = FSlateApplication::Get();
		const FPlatformUserId User = IPlatformInputDeviceMapper::Get().GetPrimaryPlatformUser();
		const FInputDeviceId Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
		if (What == ETouch::Down) Slate.OnTouchStarted(nullptr, ToDesktop(P), 1, i, User, Device);
		if (What == ETouch::Move) Slate.OnTouchMoved(ToDesktop(P), 1, i, User, Device);
		if (What == ETouch::Up) Slate.OnTouchEnded(ToDesktop(P), i, User, Device);
		if (What == ETouch::Up) Fingers.Remove(i);
		else Fingers.Add(i, P);
	}

	// 뒤에 있던 게임 창을 누르기 전에 앞으로 꺼낸다. macOS 에서는 단추를 뗄 때 창이 앞으로 나오면서 엔진이 방금 펼친 목록 · 메뉴를 닫기 때문이다.
	// 앞에 왔다는 알림이 두 번에 나눠 와서 온 뒤로도 0.1초를 더 둔다. 1초 안에 안 오면(화면이 잠김) 다음부터는 다시 올 때까지 기다리지 않는다
	struct FComing
	{
		double Asked = 0;
		double Came = 0;

		bool Waits()
		{
			static bool bGaveUp = false;
			const double Now = FPlatformTime::Seconds();
			const bool bFront = InFront(Asked == 0);
			if (bFront) bGaveUp = false;
			if (Asked == 0)
			{
				if (bFront || bGaveUp) return false;
				Asked = Now;
			}
			if (!bFront) Came = 0;
			else if (Came == 0) Came = Now;
			bGaveUp = !bFront && Now - Asked >= 1;
			return Now - Asked < 1 && (Came == 0 || Now - Came < 0.1);
		}
	};

	// 누르고 2프레임 · 떼고 2프레임 — 게임이 누름과 뗌을 다른 프레임에 본다
	static FScript Tap(int32 i, FVector2D P, int32 Count, double Interval)
	{
		for (FComing C; C.Waits();) co_await Frames(1);
		for (int32 k = 0; k < Count; ++k)
		{
			Touch(i, ETouch::Down, P);
			co_await Frames(2);
			Touch(i, ETouch::Up, P);
			co_await Frames(2);
			if (k < Count - 1) co_await Seconds(Interval);
		}
		co_return At(P);
	}

	static FScript Hold(int32 i, FVector2D P, double S)
	{
		Touch(i, ETouch::Down, P);
		co_await Seconds(S);
		Touch(i, ETouch::Up, P);
		co_await Frames(2);
		co_return At(P);
	}

	// 첫 점에서 눌러 마디마다 적어도 10프레임 · S 를 나눈 초 동안 옮기고 마지막 점에서 뗀다
	static FScript Path(int32 i, TArray<FVector2D> Points, double S)
	{
		Touch(i, ETouch::Down, Points[0]);
		co_await Frames(1);
		const double Each = S / (Points.Num() - 1);
		for (int32 k = 1; k < Points.Num(); ++k)
		{
			const double Start = FPlatformTime::Seconds();
			double T = 0;
			for (int32 f = 1; f <= 10 || T < 1; ++f)
			{
				T = FMath::Min(1.0, Each > 0 ? (FPlatformTime::Seconds() - Start) / Each : f / 10.0);
				Touch(i, ETouch::Move, FMath::Lerp(Points[k - 1], Points[k], T));
				co_await Frames(1);
			}
		}
		Touch(i, ETouch::Up, Points.Last());
		co_await Frames(2);
		co_return At(Points.Last());
	}

	FAnswer Gesture(const FJsonObject& C)
	{
		const FString Cmd = Str(C, TEXT("cmd"));
		TArray<FVector2D> Points;
		FString Problem;
		if (Cmd == TEXT("swipe"))
		{
			for (const FString& S : Many(C, TEXT("points")))
			{
				FString X, Y;
				if (!S.Split(TEXT(","), &X, &Y) || !X.TrimStartAndEnd().IsNumeric() || !Y.TrimStartAndEnd().IsNumeric()) return Fail(PointsForm);
				Points.Add({ FCString::Atod(*X), FCString::Atod(*Y) });
			}
			if (Points.Num() < 2) return Fail(PointsForm);
		}
		else if (Cmd == TEXT("drag"))
		{
			const UCameraComponent* Camera;
			Problem = CameraOf(C, Camera);
			if (!Problem.IsEmpty()) return Fail(Problem);
			TArray<FString> Stops = { Str(C, TEXT("target")) };
			Stops.Append(Many(C, TEXT("via")));
			Stops.Add(Str(C, TEXT("to")));
			for (const FString& S : Stops) if (!PointAt(S, Camera, Points.AddDefaulted_GetRef(), Problem)) return Fail(Problem);
		}
		else if (!Where(C, Points.AddDefaulted_GetRef(), Problem)) return Fail(Problem);
		const int32 i = FreeFinger();
		if (i == INDEX_NONE) return Fail(AllDown);
		if (Cmd == TEXT("long-press")) return Hold(i, Points[0], FMath::Max(Num(C, TEXT("duration"), 1), 0));
		if (Points.Num() > 1) return Path(i, Points, FMath::Max(Num(C, TEXT("duration"), 0), 0));
		return Tap(i, Points[0], int32(Num(C, TEXT("count"), 1)), FMath::Max(Num(C, TEXT("interval"), 0.1), 0));
	}

	static FScript Settle(FJson Reply)
	{
		co_await Frames(2);
		co_return Reply;
	}

	FAnswer TouchDown(const FJsonObject& C)
	{
		FVector2D P;
		FString Problem;
		if (!Where(C, P, Problem)) return Fail(Problem);
		const int32 i = FreeFinger();
		if (i == INDEX_NONE) return Fail(AllDown);
		Touch(i, ETouch::Down, P);
		FJson R = At(P);
		R->SetNumberField(TEXT("finger"), 10 + i);
		return Settle(R);
	}

	FAnswer TouchNext(const FJsonObject& C)
	{
		const int32 i = int32(Num(C, TEXT("finger"), -1)) - 10;
		const FVector2D* Last = Fingers.Find(i);
		if (!Last) return Fail(FString::Printf(TEXT("손가락 %d 은 눌려 있지 않습니다 — touch-down 이 준 번호를 씁니다"), i + 10));
		FVector2D P = *Last;
		if (Str(C, TEXT("cmd")) == TEXT("touch-up"))
		{
			Touch(i, ETouch::Up, P);
			return Settle(Ok());
		}
		FString Problem;
		if (!Where(C, P, Problem)) return Fail(Problem);
		Touch(i, ETouch::Move, P);
		return Settle(At(P));
	}

	// ── 키 · 마우스 단추 · 패드 ──

	// 눌러 둔 이름(작은 글자) → 누른 키와 패드 번호. 뗄 때 같은 것을 뗀다
	struct FPress
	{
		TArray<FKey> Keys;
		int32 Pad = 1;
	};
	static TMap<FString, FPress> Held;

	static FModifierKeysState Modifiers()
	{
		const auto Down = [](const FKey& K)
		{
			for (const TPair<FString, FPress>& H : Held) if (H.Value.Keys.Contains(K)) return true;
			return false;
		};
		return FModifierKeysState(Down(EKeys::LeftShift), Down(EKeys::RightShift), Down(EKeys::LeftControl), Down(EKeys::RightControl),
			Down(EKeys::LeftAlt), Down(EKeys::RightAlt), Down(EKeys::LeftCommand), Down(EKeys::RightCommand), false);
	}

	// Unity KeyCode 이름 → 엔진 키. 엔진 이름(Gamepad_DPad_Up)도 그대로 받는다. 모르는 이름이면 비어 있다
	static FPress KeysOf(const FString& Name, int32 Pad, float Power)
	{
		// 이름이 같은 것(A · Escape · F1 · LeftShift · Comma …)은 적지 않는다. FName 은 대소문자를 가리지 않는다
		static const TMap<FName, FKey> Renamed = {
			{ TEXT("Return"), EKeys::Enter }, { TEXT("KeypadEnter"), EKeys::Enter }, { TEXT("Space"), EKeys::SpaceBar },
			{ TEXT("UpArrow"), EKeys::Up }, { TEXT("DownArrow"), EKeys::Down }, { TEXT("LeftArrow"), EKeys::Left }, { TEXT("RightArrow"), EKeys::Right },
			{ TEXT("KeypadPeriod"), EKeys::Decimal }, { TEXT("KeypadDivide"), EKeys::Divide }, { TEXT("KeypadMultiply"), EKeys::Multiply }, { TEXT("KeypadMinus"), EKeys::Subtract }, { TEXT("KeypadPlus"), EKeys::Add },
			{ TEXT("Quote"), EKeys::Apostrophe }, { TEXT("Minus"), EKeys::Hyphen }, { TEXT("BackQuote"), EKeys::Tilde },
			{ TEXT("LeftMeta"), EKeys::LeftCommand }, { TEXT("LeftWindows"), EKeys::LeftCommand }, { TEXT("RightMeta"), EKeys::RightCommand }, { TEXT("RightWindows"), EKeys::RightCommand },
			{ TEXT("Mouse0"), EKeys::LeftMouseButton }, { TEXT("Mouse1"), EKeys::RightMouseButton }, { TEXT("Mouse2"), EKeys::MiddleMouseButton }, { TEXT("Mouse3"), EKeys::ThumbMouseButton }, { TEXT("Mouse4"), EKeys::ThumbMouseButton2 },
		};
		static const FKey Digits[] = { EKeys::Zero, EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine };
		static const FKey NumPad[] = { EKeys::NumPadZero, EKeys::NumPadOne, EKeys::NumPadTwo, EKeys::NumPadThree, EKeys::NumPadFour, EKeys::NumPadFive, EKeys::NumPadSix, EKeys::NumPadSeven, EKeys::NumPadEight, EKeys::NumPadNine };
		// JoystickButton0~15 의 차례는 README "입력" 절과 같다
		static const FKey Buttons[] = { EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Right, EKeys::Gamepad_FaceButton_Left, EKeys::Gamepad_FaceButton_Top, EKeys::Gamepad_LeftShoulder, EKeys::Gamepad_RightShoulder,
			EKeys::Gamepad_LeftTrigger, EKeys::Gamepad_RightTrigger, EKeys::Gamepad_Special_Left, EKeys::Gamepad_Special_Right, EKeys::Gamepad_LeftThumbstick, EKeys::Gamepad_RightThumbstick,
			EKeys::Gamepad_DPad_Up, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_DPad_Right };
		// 16~19 — 축, 그쪽으로 민 것(+ · −)
		static const FKey Sticks[][3] = {
			{ EKeys::Gamepad_LeftX, EKeys::Gamepad_LeftStick_Right, EKeys::Gamepad_LeftStick_Left }, { EKeys::Gamepad_LeftY, EKeys::Gamepad_LeftStick_Up, EKeys::Gamepad_LeftStick_Down },
			{ EKeys::Gamepad_RightX, EKeys::Gamepad_RightStick_Right, EKeys::Gamepad_RightStick_Left }, { EKeys::Gamepad_RightY, EKeys::Gamepad_RightStick_Up, EKeys::Gamepad_RightStick_Down } };

		FString Rest = Name;
		// Joystick<n>Button* 은 n번 패드 — Unity KeyCode 와 같은 이름
		if (Rest.StartsWith(TEXT("Joystick")) && Rest.Len() > 15 && Rest[8] >= '1' && Rest[8] <= '4' && Rest.Mid(9).StartsWith(TEXT("Button")))
		{
			Pad = Rest[8] - '0';
			Rest.RemoveAt(8);
		}
		const auto Number = [&Rest](const TCHAR* Head) { return Rest.StartsWith(Head) && Rest.Mid(FCString::Strlen(Head)).IsNumeric() ? FCString::Atoi(*Rest + FCString::Strlen(Head)) : INDEX_NONE; };
		if (const int32 n = Number(TEXT("Alpha")); n >= 0 && n < 10) return { { Digits[n] }, Pad };
		if (const int32 n = Number(TEXT("Keypad")); n >= 0 && n < 10) return { { NumPad[n] }, Pad };
		if (const int32 n = Number(TEXT("JoystickButton")); n >= 0 && n < 20)
		{
			// 진짜 패드처럼 축 값과 누름을 함께 보낸다
			if (n == 6) return { { EKeys::Gamepad_LeftTriggerAxis, Buttons[n] }, Pad };
			if (n == 7) return { { EKeys::Gamepad_RightTriggerAxis, Buttons[n] }, Pad };
			if (n < 16) return { { Buttons[n] }, Pad };
			return { { Sticks[n - 16][0], Sticks[n - 16][Power < 0 ? 2 : 1] }, Pad };
		}
		// 있는 이름만 찾는다. 글자를 그대로 엔진 이름으로 만들면 1023자가 넘을 때 게임이 죽는다
		const FName Known(*Rest, FNAME_Find);
		if (const FKey* K = Renamed.Find(Known)) return { { *K }, Pad };
		const FKey Same(Known);
		return Same.IsValid() ? FPress{ { Same }, Pad } : FPress();
	}

	// 가짜 커서의 화면 자리. 비어 있으면 진짜 커서를 쓰는 중이다
	static TOptional<FVector2D> Cursor;

	static FVector2D CursorAt()
	{
		return Cursor ? ToDesktop(*Cursor) : FVector2D(FSlateApplication::Get().GetCursorPos());
	}

	static void Send(const FKey& Key, int32 Pad, bool bDown, float Power)
	{
		FSlateApplication& Slate = FSlateApplication::Get();
		if (Key.IsMouseButton())
		{
			const EMouseButtons::Type Button = Key == EKeys::LeftMouseButton ? EMouseButtons::Left : Key == EKeys::RightMouseButton ? EMouseButtons::Right : Key == EKeys::MiddleMouseButton ? EMouseButtons::Middle
				: Key == EKeys::ThumbMouseButton ? EMouseButtons::Thumb01 : EMouseButtons::Thumb02;
			if (bDown) Slate.OnMouseDown(nullptr, Button, CursorAt());
			else Slate.OnMouseUp(Button, CursorAt());
			return;
		}
		// 글자는 초점이 있는 곳으로 간다. 창이 한 번도 앞에 온 적이 없으면 초점이 없어 게임 화면에 준다
		const int32 Keyboard = Slate.GetUserIndexForKeyboard();
		if (!Slate.GetUserFocusedWidget(Keyboard)) Slate.SetUserFocusToGameViewport(Keyboard);
		if (!Key.IsGamepadKey())
		{
			const FKeyEvent Event(Key, Modifiers(), Keyboard, false, 0, 0);
			if (bDown) Slate.ProcessKeyDownEvent(Event);
			else Slate.ProcessKeyUpEvent(Event);
			return;
		}
		IPlatformInputDeviceMapper& Devices = IPlatformInputDeviceMapper::Get();
		FPlatformUserId User = PLATFORMUSERID_NONE;
		FInputDeviceId Device = INPUTDEVICEID_NONE;
		Devices.RemapControllerIdToPlatformUserAndDevice(Pad - 1, User, Device);
		// 처음 쓰는 번호면 패드를 꽂은 것처럼 알린다
		if (Devices.GetInputDeviceConnectionState(Device) != EInputDeviceConnectionState::Connected) Devices.Internal_MapInputDeviceToUser(Device, User, EInputDeviceConnectionState::Connected);
		if (Key.IsAxis1D()) Slate.OnControllerAnalog(Key.GetFName(), User, Device, bDown ? Power : 0);
		else if (bDown) Slate.OnControllerButtonPressed(Key.GetFName(), User, Device, false);
		else Slate.OnControllerButtonReleased(Key.GetFName(), User, Device, false);
	}

	static FString HeldName(const FString& Name, const FPress& P)
	{
		return FString::Printf(TEXT("%s#%d"), *Name.ToLower(), P.Pad);
	}

	static void Press(const FString& Name, const FPress& P, float Power)
	{
		Held.Add(HeldName(Name, P), P);
		for (const FKey& K : P.Keys) Send(K, P.Pad, true, Power);
	}

	static void Release(const FString& Name, FPress P)
	{
		Held.RemoveAndCopyValue(HeldName(Name, P), P);
		for (const FKey& K : P.Keys) Send(K, P.Pad, false, 0);
	}

	static FScript PressFor(TArray<FString> Names, TArray<FPress> Keys, float Power, double S)
	{
		if (Keys.ContainsByPredicate([](const FPress& P) { return P.Keys.Contains(EKeys::LeftMouseButton); })) for (FComing C; C.Waits();) co_await Frames(1);
		for (int32 i = 0; i < Names.Num(); ++i) Press(Names[i], Keys[i], Power);
		co_await Seconds(S);
		for (int32 i = 0; i < Names.Num(); ++i) Release(Names[i], Keys[i]);
		co_await Frames(2);
		FJson R = Ok();
		R->SetStringField(TEXT("key"), FString::Join(Names, TEXT("+")));
		co_return R;
	}

	FAnswer Key(const FJsonObject& C)
	{
		const FString Cmd = Str(C, TEXT("cmd"));
		const double Pad = Num(C, TEXT("pad"), 1);
		if (Pad < 1 || Pad > 4) return Fail(TEXT("pad 는 1~4 입니다"));
		const float Power = Num(C, TEXT("power"), 1);
		TArray<FString> Names;
		TArray<FPress> Keys;
		Str(C, TEXT("key")).ParseIntoArray(Names, TEXT("+"), false);
		if (Names.IsEmpty()) Names.Add({});
		for (FString& N : Names)
		{
			N.TrimStartAndEndInline();
			Keys.Add(KeysOf(N, int32(Pad), Power));
			if (Keys.Last().Keys.IsEmpty()) return Fail(FString::Printf(TEXT("모르는 키입니다: %s (KeyCode 이름 — Escape · Space · Return · A · Alpha1 · F1 · UpArrow · Mouse0 · JoystickButton0 …, 여럿은 A+LeftShift)"), *N));
		}
		if (Cmd == TEXT("key")) return PressFor(Names, Keys, Power, FMath::Max(Num(C, TEXT("duration"), 0), 0));
		for (int32 i = 0; i < Names.Num(); ++i)
		{
			if (Cmd == TEXT("key-down")) Press(Names[i], Keys[i], Power);
			else Release(Names[i], Keys[i]);
		}
		return Settle(Ok());
	}

	// ── 마우스 ──

	static void MoveCursor(const FVector2D& P)
	{
		FSlateApplication& Slate = FSlateApplication::Get();
		const FVector2D From = CursorAt(), To = ToDesktop(P);
		Slate.UsePlatformCursorForCursorUser(false);
		Slate.GetCursorUser()->SetCursorPosition(To);
		Cursor = P;
		Slate.ProcessMouseMoveEvent(FPointerEvent(FSlateApplicationBase::CursorUserIndex, FSlateApplicationBase::CursorPointerIndex, To, From, Slate.GetPressedMouseButtons(), EKeys::Invalid, 0, Modifiers()));
	}

	// 게임이 숨겨 둔 커서를 처음 옮기면 엔진이 앞 자리로 되돌리고, 진짜 마우스가 움직여도 커서를 빼앗긴다
	static bool CursorStays()
	{
		const FSlateApplication& Slate = FSlateApplication::Get();
		return !Slate.IsUsingPlatformCursorForCursorUser() && FVector2D(Slate.GetCursorPos()).Equals(CursorAt(), 1);
	}

	static FScript MoveOrScroll(TOptional<FVector2D> To, double S, TOptional<double> Wheel)
	{
		if (To)
		{
			const FVector2D From = Cursor.Get(*To);
			const double Start = FPlatformTime::Seconds();
			while (!Wheel && FPlatformTime::Seconds() - Start < S)
			{
				MoveCursor(FMath::Lerp(From, *To, (FPlatformTime::Seconds() - Start) / S));
				co_await Frames(1);
			}
			for (int32 k = 0; k < 5; ++k)
			{
				MoveCursor(*To);
				co_await Frames(2);
				if (CursorStays()) break;
			}
		}
		if (!Wheel) co_return At(*To);
		const int32 Steps = FMath::Max(1, FMath::CeilToInt(S * 30));
		for (int32 k = 0; k < Steps; ++k)
		{
			FSlateApplication::Get().OnMouseWheel(*Wheel / Steps, CursorAt());
			co_await Frames(1);
		}
		co_await Frames(1);
		co_return Ok();
	}

	FAnswer Mouse(const FJsonObject& C)
	{
		const bool bScroll = Str(C, TEXT("cmd")) == TEXT("scroll");
		if (Num(C, TEXT("dx"), 0) != 0) return Fail(TEXT("Unreal 의 마우스 바퀴는 세로(dy)뿐입니다 — 가로 목록도 dy 로 굴러갑니다"));
		TOptional<FVector2D> To;
		if (!bScroll || !Str(C, TEXT("target")).IsEmpty() || C.HasField(TEXT("x")) || C.HasField(TEXT("y")))
		{
			FString Problem;
			if (!Where(C, To.Emplace(), Problem)) return Fail(Problem);
		}
		return MoveOrScroll(To, FMath::Max(Num(C, TEXT("duration"), 0), 0), bScroll ? Num(C, TEXT("dy"), 0) : TOptional<double>());
	}

	// ── 기울기 · pointer · type ──

	static void Motion(const FVector& G)
	{
		IPlatformInputDeviceMapper& Devices = IPlatformInputDeviceMapper::Get();
		FSlateApplication::Get().OnMotionDetected(FVector::ZeroVector, FVector::ZeroVector, G, G, Devices.GetPrimaryPlatformUser(), Devices.GetDefaultInputDevice());
	}

	// Gravity · Acceleration 에 같은 값(g)을 싣고, 끝나면 0 으로 되돌린다. 기기가 있으면 다음 센서 값이 바로 덮는다
	static FScript TiltFor(FVector G, double S)
	{
		const double End = FPlatformTime::Seconds() + S;
		do
		{
			Motion(G);
			co_await Frames(1);
		} while (FPlatformTime::Seconds() < End);
		Motion(FVector::ZeroVector);
		co_return Ok();
	}

	FAnswer Tilt(const FJsonObject& C)
	{
		FVector G;
		if (!C.TryGetNumberField(TEXT("x"), G.X) || !C.TryGetNumberField(TEXT("y"), G.Y) || !C.TryGetNumberField(TEXT("z"), G.Z)) return Fail(TEXT("tilt 에 x · y · z 가 필요합니다"));
		return TiltFor(G, FMath::Max(Num(C, TEXT("duration"), 0), 0));
	}

	// 그 위젯 하나에만 보낸다(부모로 안 올린다)
	FAnswer Pointer(const FJsonObject& C)
	{
		const FString Target = Str(C, TEXT("target")), Event = Str(C, TEXT("event"));
		const FFound F = Find(Target, false);
		if (F.Trail.IsEmpty()) return Fail(F.Problem);
		const UWidget* W = Cast<UWidget>(F.Trail.Last());
		const TSharedPtr<SWidget> S = W ? W->GetCachedWidget() : nullptr;
		if (!S) return Fail(FString::Printf(TEXT("%s 은 위젯이 아니라 pointer 를 못 보냅니다 — click · touch-down 으로"), *Target));
		const FGeometry G = W->GetCachedGeometry();
		const FVector2D P(G.GetAbsolutePositionAtCoordinates(FVector2f(0.5f, 0.5f)));
		const FPointerEvent E(FSlateApplicationBase::CursorUserIndex, FSlateApplicationBase::CursorPointerIndex, P, P, TSet<FKey>{ EKeys::LeftMouseButton }, EKeys::LeftMouseButton, 0, Modifiers());
		if (Event == TEXT("enter")) S->OnMouseEnter(G, E);
		else if (Event == TEXT("exit")) S->OnMouseLeave(E);
		else if (Event == TEXT("down")) S->OnMouseButtonDown(G, E);
		else if (Event == TEXT("up")) S->OnMouseButtonUp(G, E);
		else return Fail(TEXT("event 는 down · up · enter · exit 중 하나입니다"));
		return Ok();
	}

	// 입력칸 넷은 같은 함수를 갖지만 부모 클래스가 다르다. 맞으면 비운다(잠겨 있으면 그대로 둔다)
	template <typename T>
	static bool ClearField(UWidget* W, bool& bLocked)
	{
		T* Field = Cast<T>(W);
		if (!Field) return false;
		bLocked = Field->GetIsReadOnly() || !Field->GetIsEnabled();
		if (!bLocked) Field->SetText(FText::GetEmpty());
		return true;
	}

	// 글자마다 문자 이벤트를 넣고 한 프레임을 넘긴다. 글자 수 제한과 OnTextChanged 거르기가 사람이 칠 때 차례로 돈다
	static FScript TypeInto(TWeakObjectPtr<UWidget> W, FString Text)
	{
		FSlateApplication& Slate = FSlateApplication::Get();
		const TSharedPtr<SWidget> Before = Slate.GetKeyboardFocusedWidget();
		Slate.SetKeyboardFocus(W->GetCachedWidget());
		const TSharedPtr<SWidget> Field = Slate.GetKeyboardFocusedWidget();
		co_await Frames(1);
		for (const TCHAR Letter : Text)
		{
			Slate.ProcessKeyCharEvent(FCharacterEvent(Letter, FModifierKeysState(), Slate.GetUserIndexForKeyboard(), false));
			co_await Frames(1);
		}
		// 초점을 돌려주면 다 쓴 것으로 끝난다(OnTextCommitted)
		if (Before && Before != Field) Slate.SetKeyboardFocus(Before);
		else Slate.SetUserFocusToGameViewport(Slate.GetUserIndexForKeyboard());
		co_await Frames(1);
		if (!W.IsValid()) co_return Fail(TEXT("글자를 넣는 동안 입력칸이 없어졌습니다"));
		FJson R = Ok();
		R->SetStringField(TEXT("text"), TextOf(W.Get()).Get(FString()));
		co_return R;
	}

	FAnswer Type(const FJsonObject& C)
	{
		const FString Target = Str(C, TEXT("target"));
		const FFound F = Find(Target, false);
		if (F.Trail.IsEmpty()) return Fail(F.Problem);
		UWidget* W = Cast<UWidget>(F.Trail.Last());
		bool bLocked = false;
		if (!W || !(ClearField<UEditableTextBox>(W, bLocked) || ClearField<UEditableText>(W, bLocked) || ClearField<UMultiLineEditableTextBox>(W, bLocked) || ClearField<UMultiLineEditableText>(W, bLocked)))
			return Fail(FString::Printf(TEXT("%s 은 입력칸(EditableText · EditableTextBox · MultiLineEditableText · MultiLineEditableTextBox)이 아닙니다"), *Target));
		if (bLocked) return Fail(FString::Printf(TEXT("%s 은 잠겨 있어 글자를 넣을 수 없습니다"), *Target));
		return TypeInto(W, Str(C, TEXT("text")));
	}

	// 가짜 입력을 다 거둔다 — 눌러 둔 손가락 · 키(마우스 단추 · 패드 포함) · 기울기 · 커서
	FAnswer ResetInput(const FJsonObject&)
	{
		for (const TPair<int32, FVector2D>& F : TMap<int32, FVector2D>(Fingers)) Touch(F.Key, ETouch::Up, F.Value);
		for (const TPair<FString, FPress>& H : TMap<FString, FPress>(Held)) for (const FKey& K : H.Value.Keys) Send(K, H.Value.Pad, false, 0);
		Held.Reset();
		if (Cursor) FSlateApplication::Get().UsePlatformCursorForCursorUser(true);
		Cursor.Reset();
		return Settle(Ok());
	}
}
