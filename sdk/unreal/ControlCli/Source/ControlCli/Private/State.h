// 게임 상태 — 레벨 열기 · 닫기, 시간 배율, 저장 값(SaveGame), 스크린샷, 콘솔 명령
#pragma once

#include "Answer.h"

namespace ControlCli
{
	// 매 프레임 — 열리고 닫힌 레벨을 세고 알림을 남긴다. 게임이 스스로 바꾼 것도 센다
	void TickLevels();
	FJson Levels();
	// 바탕 레벨 이름. 아직 없으면 빈 글자
	FString ActiveLevel();
	// 바로 답하고 레벨은 뒤에 열린다. 답의 loads · unloads 는 하기 전 수라 CLI 가 그보다 커질 때까지 기다린다
	FJson LoadLevel(const FString& Name, const FString& Mode);
	FJson UnloadLevel(const FString& Name);

	FJson TimeScale();
	FJson SetTimeScale(const FJsonObject& C);

	// 키가 슬롯/칸 이면 게임이 저장한 그 슬롯의 칸이다. 슬롯이 없으면 SDK 전용 슬롯에 둔다
	FJson PrefGet(const FString& Key, const FString& Type);
	FJson PrefSet(const FString& Key, const FString& Text, const FString& Type);
	FJson PrefDelete(const FString& Key);
	FJson PrefClear();

	FJson Screenshot(const FString& Format);

	// 콘솔 창에 친 것처럼 실행하고 그동안 찍힌 글자를 준다(토큰은 로그처럼 ***). 없는 명령이면 실패
	FJson Console(const FString& Command);
}
