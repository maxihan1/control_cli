# L5 값 검색 — 설계 · 구현 계획

로드맵은 [plan.md](plan.md) 6절, 할 일 체크는 [checklist.md](checklist.md) L5, 결정은 [context-notes.md](context-notes.md) "L5 설계".

## 왜

QA 빌드에서도 변수 이름을 난독화하면 `get Player PlayerData.adena` 처럼 이름으로 주소를 쓸 수 없다. 화면 아데나가 507 이면 507 을 든 칸을 모두 고르고, 아데나가 514 로 바뀐 뒤 514 인 것만 남기면 칸 하나가 남는다(치트 엔진의 "처음 검색 → 다음 검색"과 같은 방법).
남은 칸의 주소는 `get` · `watch` 가 그대로 받는 형태라, 찾은 뒤에는 L2 감시 · L3 사전 키와 같이 쓴다. 이름이 `a.b` 처럼 난독화돼 있어도 리플렉션 이름이라 주소는 맞다.

## 명령

`search` — `{value, next?}` → `{ok, count, found:[{target?, prop, value}], capped?}`.

- `next` 가 없으면 처음부터 훑는다. 값이 `value` 와 같은 칸을 모두 후보로 들고 있는다
- `next: true` 면 들고 있는 후보만 `get` · `static-get` 으로 다시 읽어 지금 값이 `value` 인 것만 남긴다. 읽히지 않는 후보(오브젝트가 없어짐)는 뺀다. 처음 검색 전이면 실패
- 같은 값: `value` 가 숫자 글자면 숫자 칸(정수 · 실수)이 그 수와 같을 때, 글자 칸은 글자가 같을 때. Unity 는 열거 이름도 글자로 본다. 참거짓은 보지 않는다(true 가 수천 개라 좁힐 수 없다)
- `found` 는 앞 100개, `count` 는 전체 수. 후보가 10000개를 넘으면 거기서 멈추고 `capped: true` 다. 더 드문 값으로 다시 처음 검색한다
- `target` 은 `find` 경로(`/SampleCanvas`), `prop` 은 `get` 의 `컴포넌트.칸[.칸…]`. static 은 `target` 이 없고 `prop` 이 `static-get` 주소다

## 어디를 훑나

Unity
- 켜진 게임 스크립트(`FindObjectsOfType<MonoBehaviour>`) 중 게임 어셈블리 타입만. 엔진 · UI 컴포넌트(Text 의 글자 등)는 빼서 화면 글자가 후보에 섞이지 않게 한다
- 게임 어셈블리 타입의 static 칸. 일반 C# 싱글턴(`UserData.Instance.Gold`)에 값이 있는 게임이 많다
- 칸은 필드만 읽는다(속성 getter 는 게임 코드를 돌린다). 자동 속성의 숨은 필드 `<Gold>k__BackingField` 는 속성 이름 `Gold` 로 적는다(`get` 이 속성으로 읽는다)
- 게임 타입 객체 · 구조체는 칸을 따라 4단까지 내려간다. 목록은 `[i]`, 사전은 글자 · 열거 키 `["키"]` · 정수 키 `[n]`(L3 주소)로 원소 100개까지
- 게임 어셈블리 = 이름이 `System` · `mscorlib` · `netstandard` · `Mono.` · `Unity` · `Microsoft` · `ControlCli` 로 시작하지 않는 것

Godot
- 켜진 노드 트리(`find` 와 같은 뿌리 · autoload 포함)의 스크립트 변수. 엔진 칸(Label.text)은 빼서 Unity 와 같다
- 사전 · 배열 · 스크립트가 붙은 객체(내부 클래스 · Resource)를 4단까지, 원소 100개까지
- `prop` 은 `<스크립트 이름>.<변수>`(`TouchProbe.Gold`) — Unity 와 같은 주소다

## 고칠 곳

1. `protocol/commands.json` — `search`
2. Unity — `Search.cs`(+ `.meta`) · `ControlServer.cs` Caps · `next` 칸 · 명령 분기 · 판 0.19.0
3. Godot — `search.gd` · `control_cli.gd` CAPS · 명령 분기 · 판 0.7.0
4. 샘플 — Unity · Godot `TouchProbe.Gold`(정수 · 507)
5. CLI — `game.ts` `search()` · `cli.ts` `search <값> [--next]` · `fake-game.ts` · `conform.ts` 줄 · 테스트 · `npm run drivers` · README · 판 0.24.0

## conform 줄

`L5 값 검색` — `set SampleCanvas TouchProbe.Gold <n>`(n 은 시각으로 만든 9자리 수) → `search n` 의 `found` 에 `/SampleCanvas` · `TouchProbe.Gold` 가 있다 → `set … n+1` → `search n+1 --next` 는 그 칸 하나만 남는다 → 그 주소로 `get` 하면 n+1.
caps 에 `search` 가 없으면 미실행.

## 확인

- `npm test`(가짜 게임) · C# 컴파일 검사
- 이 맥 Unity macOS 샘플 conform(CI 빌드)
- PR CI — sample(Windows conform) · godot(4.5.2 · 4.7.2 conform) · drivers

## 안 하는 것

- 바뀜 검색(늘었다 · 줄었다 · 그대로). 화면에 값이 보이는 경우가 대상이라 값으로 좁히면 된다
- 꺼진 오브젝트 · Godot class_name 스크립트의 static 변수. 값을 든 매니저는 보통 켜져 있고 autoload 는 노드라 훑는다
- 속성 getter 읽기. 게임 코드를 돌려 부작용이 날 수 있다. 자동 속성은 숨은 필드로 잡힌다
- 암호화 정수(핵 방지 타입). plan.md 6절대로 `get` 이 글자로 읽는지 실제 빌드로 확인만 한다
- 실수 반올림 비교. 화면 93 · 칸 93.4 처럼 다르면 안 잡힌다. 요청이 오면 그때 범위 비교를 더한다
