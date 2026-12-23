// 여러 프레임에 걸친 명령을 위에서 아래로 쓴다(C++20 coroutine) — co_await Frames(2) 로 프레임을 넘기고 co_return 으로 답한다
#pragma once

#include <coroutine>

#include "Answer.h"
#include "HAL/PlatformTime.h"

namespace ControlCli
{
	// 인자는 값으로 받는다. 첫 co_await 뒤에는 부른 쪽의 것이 이미 없다
	struct FScript
	{
		struct promise_type
		{
			FJson Reply;
			int32 Frames = 0;
			double Until = 0;

			FScript get_return_object() { return { std::coroutine_handle<promise_type>::from_promise(*this) }; }
			std::suspend_never initial_suspend() noexcept { return {}; }
			std::suspend_always final_suspend() noexcept { return {}; }
			void return_value(FJson R) { Reply = MoveTemp(R); }
			void unhandled_exception() {}
		};
		using FHandle = std::coroutine_handle<promise_type>;

		FHandle Handle;

		operator FAnswer() const
		{
			// 끝나기 전에 서버가 닫혀도 남은 것이 풀린다
			const TSharedPtr<void> Owner(Handle.address(), [](void* At) { FHandle::from_address(At).destroy(); });
			return TFunction<FJson()>([H = Handle, Owner]() -> FJson
			{
				promise_type& P = H.promise();
				if (!H.done() && --P.Frames <= 0 && FPlatformTime::Seconds() >= P.Until) H.resume();
				return H.done() ? P.Reply : nullptr;
			});
		}
	};

	struct FWait
	{
		int32 Frames;
		double Seconds;

		bool await_ready() const noexcept { return false; }
		void await_suspend(FScript::FHandle H) const noexcept
		{
			H.promise().Frames = Frames;
			H.promise().Until = FPlatformTime::Seconds() + Seconds;
		}
		void await_resume() const noexcept {}
	};

	inline FWait Frames(int32 N) { return { N, 0 }; }
	// 적어도 한 프레임
	inline FWait Seconds(double S) { return { 1, S }; }
}
