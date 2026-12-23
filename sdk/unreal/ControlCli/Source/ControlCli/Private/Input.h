// 가짜 입력 명령 — 플랫폼이 부르는 것과 같은 Slate 입구에 넣어 UMG · Enhanced Input · 옛 Input 이 다 같이 본다
#pragma once

#include "Answer.h"

namespace ControlCli
{
	// 명령 하나는 8초 안. 횟수 · 세기도 여기서 본다. 괜찮으면 빈 글자
	FString Limits(const FJsonObject& C);

	// click · tap · drag · swipe · long-press
	FAnswer Gesture(const FJsonObject& C);
	FAnswer TouchDown(const FJsonObject& C);
	// touch-move · touch-up
	FAnswer TouchNext(const FJsonObject& C);
	// mouse-move · scroll
	FAnswer Mouse(const FJsonObject& C);
	// key · key-down · key-up
	FAnswer Key(const FJsonObject& C);
	FAnswer Tilt(const FJsonObject& C);
	FAnswer Pointer(const FJsonObject& C);
	FAnswer Type(const FJsonObject& C);
	FAnswer ResetInput(const FJsonObject& C);
}
