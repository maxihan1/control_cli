// 명령의 답 — {ok:true, …} · {ok:false, error} 를 짧게 만들고, 여러 프레임 걸리는 명령은 끝날 때까지 프레임마다 묻는다
#pragma once

#include "CoreMinimal.h"
#include "Dom/JsonObject.h"

namespace ControlCli
{
	using FJson = TSharedPtr<FJsonObject>;

	inline FJson Ok()
	{
		FJson R = MakeShared<FJsonObject>();
		R->SetBoolField(TEXT("ok"), true);
		return R;
	}

	inline FJson Fail(const FString& Error)
	{
		FJson R = MakeShared<FJsonObject>();
		R->SetBoolField(TEXT("ok"), false);
		R->SetStringField(TEXT("error"), Error);
		return R;
	}

	// 답이 바로 있거나(Now), 프레임마다 불러 답이 나올 때까지 기다린다(Later)
	struct FAnswer
	{
		FJson Now;
		TFunction<FJson()> Later;

		FAnswer(FJson In) : Now(MoveTemp(In)) {}
		FAnswer(TFunction<FJson()> In) : Later(MoveTemp(In)) {}
	};
}
