// 슬롯을 적지 않은 pref 키를 두는 SDK 전용 저장 슬롯 — Unreal 에는 PlayerPrefs 처럼 키만으로 쓰는 저장소가 없다
#pragma once

#include "GameFramework/SaveGame.h"
#include "ControlCliPrefs.generated.h"

UCLASS()
class UControlCliPrefs : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY() TMap<FString, FString> Values;
};
