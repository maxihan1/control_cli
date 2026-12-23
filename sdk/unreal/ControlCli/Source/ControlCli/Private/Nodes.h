// 게임 안에서 보이는 것의 트리 — Actor 와 UMG 위젯을 한 줄기로 묶고, 주소로 찾고, 화면 자리를 센다
#pragma once

#include "Answer.h"

class SWidget;
class UCameraComponent;
class UUserWidget;
class UWidget;

namespace ControlCli
{
	// 뿌리에서 그것까지의 줄. 하나하나가 AActor 또는 UWidget 이고 마지막이 가리키는 것이다
	using FTrail = TArray<UObject*>;

	// ── 트리와 이름(Nodes.cpp) ──

	UWorld* GameWorld();
	FString ClassNameOf(const UClass* C);
	// 엔진 것이 아니라 게임이 만든 클래스인가
	bool IsGameClass(const UClass* C);
	FString NameOf(const UObject* N);
	// 화면에 붙은 UserWidget 들. bAll 이면 꺼진 것 · 숨은 것까지
	TArray<UObject*> Screens(bool bAll);
	// 화면에 붙은 것과 부모 없는 Actor
	TArray<UObject*> Roots(bool bAll);
	TArray<UObject*> Children(UObject* N, bool bAll);
	bool IsActive(const FTrail& Trail);
	// Actor 에서 거슬러 올라간 줄. 보이지 않거나 트리에 없는 Actor 면 비어 있다
	FTrail TrailOf(AActor* A);
	// 월드에 떠 있는 UI 하나하나의 줄. 큰 맵의 Actor 를 다 훑지 않는다
	TArray<FTrail> Boards();
	// 컴포넌트처럼 딸린 것 — 자신이 먼저다. components · @component · 칸 주소의 앞 단어가 여기서 찾는다
	TArray<UObject*> PartsOf(UObject* N);
	TOptional<FString> TextOf(const UObject* N);
	// 글자 위젯의 글자를 바꾼다. 입력칸 · 글자가 없는 것은 실패
	FJson SetText(UObject* N, const FString& Target, const FString& Text);
	FString IdOf(const UObject* N);
	FJson Dump();
	FJson Layout(const FString& Target);
	// 층(부모)마다 이름 → 그 이름의 형제들. 경로를 여럿 적을 때 함께 넘기면 같은 층을 한 번만 센다
	struct FExactKeys : BaseKeyFuncs<TPair<FString, TArray<UObject*>>, FString>
	{
		static const FString& GetSetKey(const TPair<FString, TArray<UObject*>>& E) { return E.Key; }
		static bool Matches(const FString& A, const FString& B) { return A.Equals(B, ESearchCase::CaseSensitive); }
		static uint32 GetKeyHash(const FString& K) { return FCrc::StrCrc32(*K); }
	};
	using FLevels = TMap<const UObject*, TMap<FString, TArray<UObject*>, FDefaultSetAllocator, FExactKeys>>;

	// find · find-all · find-at 답 한 칸을 Into 에 채운다
	FJson Describe(const FTrail& Trail, bool bAll, const UCameraComponent* Camera, FJson Into, FLevels* Known = nullptr);

	// ── 주소(Select.cpp) — 규칙은 src/select.ts 와 같다 ──

	struct FFound
	{
		FTrail Trail;
		// 하나를 고르지 못한 이유
		FString Problem;
		// 아직 없을 뿐이다. 기다리기가 되풀이할 수 있다
		bool bMissing = false;
	};

	FFound Find(const FString& Target, bool bAll);
	// 주소의 형식이 틀리면 Problem 을 채우고 false
	bool FindAll(const FString& Target, bool bAll, TArray<FTrail>& Out, FString& Problem);
	FString PathOf(const FTrail& Trail, bool bAll, FLevels* Known = nullptr);

	// ── 화면 자리(View.cpp) — 화면 픽셀, 왼쪽 아래 0,0 ──

	FIntPoint ScreenSize();
	// 창이 앞에 없어도 입력이 닿게 프레임마다 둔다. macOS 는 지금 보는 데스크톱(Space)에 없는 창을 누를 수 없다고 본다
	void KeepReachable();
	// 뒤에 있던 게임 창을 누르기 전에 앞으로 꺼낸다. Waits 가 참인 동안 한 프레임씩 넘긴다. macOS 말고는 기다리지 않는다
	struct FComing
	{
		bool Waits();

	private:
		double Asked = 0;
		double Came = 0;
	};
	// 화면 자리를 Slate 가 쓰는 데스크톱 자리로
	FVector2D ToDesktop(const FVector2D& At);
	// 누를 자리. 카메라 뒤에 있거나 화면에 없으면 비어 있다
	TOptional<FVector2D> PointOf(const UObject* N, const UCameraComponent* Camera = nullptr);
	TOptional<FBox2D> BoxOf(const UObject* N, const UCameraComponent* Camera = nullptr);
	// 위젯에서 화면에 보이는 부분 — 넘친 것을 자르는 부모(목록)마다 깎는다. 다 잘렸으면 비어 있다
	TOptional<FBox2D> SeenOf(const UWidget* W);
	// 켜진 위젯마다 그것이 만든 Slate 위젯
	using FDrawn = TMap<const SWidget*, FTrail>;
	// 그 자리에서 누름을 받는 위젯. 자리를 여럿 볼 때 같은 Known 을 넘기면 트리를 한 번만 훑는다
	FTrail WidgetAt(const FVector2D& At, FDrawn& Known);
	// 맨 위 것이 먼저다. 그것이 누름을 지나치게 두면(기본 설정의 캐릭터) 그 뒤의 것이 누름을 막는 것까지 이어진다. 없으면 비어 있다.
	// bPasses 는 끝까지 막는 것이 없었다는 뜻이다
	TArray<FTrail> FindAt(const FVector2D& At, const UCameraComponent* Camera, bool& bPasses);
	TSharedPtr<FJsonValue> Pair(int64 A, int64 B);
	TSharedPtr<FJsonValue> Rect(const FBox2D& Box);
}
