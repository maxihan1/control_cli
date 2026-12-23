// 기록 — 번호를 붙여 최근 것만 들고 있다가 "이 번호 뒤"를 돌려준다(logs · errors · events · texts · changes)
#pragma once

#include "Answer.h"

namespace ControlCli
{
	class FFeed
	{
	public:
		FFeed(const TCHAR* InKey, int32 InKeep) : Key(InKey), Keep(InKeep) {}

		// 로그는 다른 thread 에서도 온다
		void Add(FJson Item);
		FJson Since(int64 N);

	private:
		const TCHAR* Key;
		int32 Keep;
		int64 Last = 0;
		TArray<FJson> Items;
		FCriticalSection Gate;
	};

	// 영숫자 · _ · - 가 40자 넘게 이어진 토막(토큰 · 키)을 *** 로 가린다. Issue Bunker 로그 규칙과 같다
	FString Mask(const FString& Text);
	// UTC, ms 3자리
	FString Stamp();

	// 엔진 로그와 앱이 뒤로 갈 때의 알림을 받기 시작한다 · 그만 받는다
	void StartRecords();
	void StopRecords();
	// type 은 Log · Warning · Error · Exception(Fatal), stack 에는 로그 카테고리가 온다
	FJson LogsSince(int64 N);
	FJson ErrorsSince(int64 N);
	FJson EventsSince(int64 N);
	void AddEvent(const TCHAR* Type, const TMap<FString, FString>& Fields = {});

	// 화면 글자. 처음 부른 때부터 매 프레임 훑고, 그때 떠 있던 글자는 적지 않는다
	FJson TextsSince(int64 N);
	// 값 감시. Target 이 비면 Prop 은 static 주소다
	FJson Watch(const FString& Target, const FString& Prop);
	FJson ChangesSince(int64 N);
	// 매 프레임 — 화면 글자와 감시하는 값을 훑는다
	void TickRecords();

	FJson Search(const FString& Value, bool bNext);
}
