// 칸 읽기 · 쓰기 · 메서드 부르기 — UPROPERTY · UFUNCTION 만 된다(엔진 reflection 의 한계)
#pragma once

#include "Answer.h"

namespace ControlCli
{
	// Path 는 [컴포넌트.]칸[.칸…]. 목록 원소는 칸[i], 사전은 칸["키"] · 칸[정수], 길이는 칸.Count
	FJson GetProp(UObject* N, const FString& Path);
	FJson SetProp(UObject* N, const FString& Path, const FString& Text);
	FJson CallOn(UObject* N, const FString& Method, const TArray<TSharedPtr<FJsonValue>>& Args);

	// Path 는 타입.칸. 하나뿐인 것(Subsystem · GameInstance · GameMode …)은 지금 살아 있는 것을 보고 없으면 실패한다. 그 밖(설정 객체 …)은 클래스 기본 객체를 본다
	FJson GetStatic(const FString& Path);
	FJson SetStatic(const FString& Path, const FString& Text);
	FJson CallStatic(const FString& Path, const TArray<TSharedPtr<FJsonValue>>& Args);

	FJson Components(UObject* N);
	FJson Members(UObject* N, const FString& Component);

	// 이름의 앞 단어가 고르는 것 — 딸린 것의 클래스 줄기나 컴포넌트 이름이면 그것이고 앞 단어를 뗀다. 아니면 자신이다
	UObject* PartOf(UObject* N, FString& Path);
	// Dim 은 고정 길이 배열(P->ArrayDim)을 통째로 읽을 때만 준다
	TSharedPtr<FJsonValue> ToJson(const FProperty* P, const void* At, int32 Dim = 1);
	FString KeyText(const FMapProperty* M, const void* Key);
	// ToJson 이 준 값을 set · call 이 받는 글자로
	FString ToText(const TSharedPtr<FJsonValue>& V);
	// 이름으로 칸을 찾는다. 없으면 nullptr
	const FProperty* FieldOf(const UStruct* S, const FString& Name);
	// 게임을 도는 동안 하나씩만 있는 것 — 게임 인스턴스 · 모드 · 상태 · 첫 플레이어의 것 · 서브시스템
	TArray<UObject*> Singles();
}
