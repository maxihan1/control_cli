// 명령 하나를 받아 답을 만든다 — 명령 표와 ping 은 Commands.cpp
#pragma once

#include "Answer.h"

class UCameraComponent;

DECLARE_LOG_CATEGORY_EXTERN(LogControlCli, Log, All);

namespace ControlCli
{
	// 명령의 칸 하나. 없으면 빈 글자
	FString Str(const FJsonObject& C, const TCHAR* Key);
	// camera 칸 — 비면 nullptr(주 카메라). 틀리면 이유를 돌려준다
	FString CameraOf(const FJsonObject& C, const UCameraComponent*& Out);

	FAnswer Handle(const FJsonObject& C);
	// sdk-log 를 켰으면 받은 명령과 결과를 게임 로그에 한 줄 남긴다. 넣은 값은 *** 로 가린다
	void LogCommand(const FJsonObject& C, const FJson& Reply);
	FJson Ping();
	// 답을 JSON 한 줄로
	FString Print(const FJson& R);
}
