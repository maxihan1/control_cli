// 펼친 콤보박스의 한 줄 — 엔진이 Slate 로만 만들어 UMG 위젯이 없다. 위젯으로 감싸 트리 · 찾기 · 자리 셈이 그대로 쓰게 한다
#pragma once

#include "Components/Widget.h"
#include "ControlCliOption.generated.h"

UCLASS()
class UControlCliOption : public UWidget
{
	GENERATED_BODY()

public:
	void Wrap(const TSharedRef<SWidget>& Row) { MyWidget = Row; }
};
