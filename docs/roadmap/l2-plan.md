# L2 값 변경 감시 — 설계 · 구현 계획

로드맵은 [plan.md](plan.md) 6절, 할 일 체크는 [checklist.md](checklist.md) L2, 결정은 [context-notes.md](context-notes.md) "L2 설계".

## 왜

경험치 · 아데나 · HP 가 바뀔 때마다 한 줄씩 남기면 서버 로그와 거의 같은 기록이 생긴다. 지금은 바깥(Commander)이 0.5초마다 `get` 으로 다시 읽어서, 몬스터 두 마리가 0.3초 간격으로 죽으면 두 번의 변화가 하나로 합쳐 보인다.
SDK 가 매 프레임 읽고 바뀐 순간마다 번호를 붙여 두면, 케이스는 L1 `texts` 처럼 시작할 때 받은 번호 뒤만 가져간다.

## 명령

`watch` — `{target?, prop}` → `{ok, value}`. `get` · `static-get` 과 같은 주소 · 같은 답이다.

- `target` 이 있으면 `get` 처럼 그 오브젝트의 `컴포넌트.칸`, 없으면 `static-get` 처럼 `타입.칸`
- 처음 읽기가 실패하면 등록하지 않고 그 실패를 준다. 틀린 이름을 바로 안다
- 같은 `target` · `prop` 을 다시 보내면 지금 값만 주고 두 번 등록하지 않는다

`changes` — `{since?}` → `{ok, last, changes:[{seq, occurredAt, target?, prop, value, before}], dropped?, restarted?}`, 최근 500개.

- 등록한 뒤부터 매 프레임 읽는다(Unity `LateUpdate` · Godot `_process`, L1 `texts` 훑기와 같은 자리). 등록한 것이 없으면 아무 일도 하지 않는다
- 값이 지난 프레임과 다르면 한 줄. `before` 는 바로 앞 값이라 줄 하나만 봐도 "100 → 93" 을 안다. 첫 줄의 `before` 는 `watch` 가 준 값이다
- 읽히지 않는 프레임(오브젝트가 없어짐 · 칸 길 중간이 null)은 적지 않고 앞 값을 그대로 둔다. 다시 읽혔을 때 값이 다르면 그때 적는다
- `target` 은 보낸 주소 글자 그대로다(케이스가 등록한 것과 맞춰 본다). static 은 `target` 이 없다
- 값은 `get` 과 같은 JSON(수 · 글자 · 배열). `get` 처럼 가리지 않는다. 케이스가 직접 고른 칸이라 `logs` · `texts` 처럼 모르는 사이에 모이는 글이 아니다

## 오브젝트 찾기

`watch` 때 찾은 오브젝트를 들고 매 프레임 그것을 읽는다. 매 프레임 주소로 다시 찾으면 트리를 내려가며 목록을 만들어 GC 쓰레기가 생긴다(L1 설계와 같은 이유).
그 오브젝트가 없어지면(Unity 는 Destroy, Godot 는 free) 주소로 다시 찾는다. 다시 만든 플레이어 · 장면을 다시 연 HUD 를 따라간다.

## 고칠 곳

1. `protocol/commands.json` 에 `watch` · `changes`
2. Unity — `Watches.cs`(+ `.meta`) · `ControlServer.cs` Caps · `LateUpdate` · 명령 분기 · `SdkLog.cs` 조용한 명령(`changes`) · 판 0.16.0
3. Godot — `game_state.gd` 에 감시 목록 · 통 · 매 프레임 읽기, `control_cli.gd` CAPS · `_process` · 명령 분기 · 조용한 명령 · 판 0.4.0
4. CLI — `game.ts` `watch()` · `watchStatic()` · `changes()` · `cli.ts` `watch <ref|주소> <컴포넌트.칸>` · `watch <타입.칸>` · `changes [번호]` · `fake-game.ts`(명령마다 다시 읽는다) · `conform.ts` 줄 · 테스트 · `npm run drivers` · README · 판 0.21.0

## conform 줄

`L2 값 감시` — `watch` 로 `<probe>.Note`(static)와 `StatusText <글자 칸>` 을 등록하고 `changes()` 로 번호를 받는다. `static-set` · `set` 으로 둘을 번갈아 두 번씩 `watch-<n>-<k>` 로 바꾼다. 한 프레임에 두 번 바뀌면 마지막 값만 보이므로 한 번 바꿀 때마다 그 줄이 올 때까지 기다린다.
`changes(번호)` 의 `watch-<n>` 줄 넷이 바꾼 차례대로 `target` · `prop` · `before` · `value` 가 맞아야 통과. 첫 `before` 는 `watch` 가 준 값이다.

## 확인

- `npm test`(가짜 게임) · C# 컴파일 검사
- 이 맥 Unity macOS 샘플 conform(CI 빌드)
- PR CI — sample(Windows conform) · godot(4.5.2 · 4.7.2 conform) · drivers

## 안 하는 것

- 감시 끄기(`unwatch`). 게임을 다시 켜면 꺼진다. 매 프레임 바뀌는 칸(위치 · 시간)을 잘못 걸면 500개를 빨리 채우고 `dropped` 로 알린다. 걸리면 그때 더한다
- 꺼진 오브젝트 찾기(`inactive`). 값을 든 매니저는 보통 켜져 있다
- 얼마나 바뀌었는지(차이) 칸. `before` · `value` 로 케이스가 센다
- 등록 수 제한. 칸 하나 읽기는 `get` 한 번 값이라 수십 개까지는 프레임에 티가 안 난다
