// 명령 하나를 받아 답을 만든다 — 명령 표와 ping 은 Commands.cpp
#pragma once

#include "Answer.h"

namespace ControlCli
{
	FAnswer Handle(const FJsonObject& C);
	FJson Ping();
}
