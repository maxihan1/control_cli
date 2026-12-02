# L3 딕셔너리 키 읽기 — 설계 · 구현 계획

로드맵은 [plan.md](plan.md) 6절, 할 일 체크는 [checklist.md](checklist.md) L3, 결정은 [context-notes.md](context-notes.md) "L3 설계".

## 왜

스탯 · 재화 · 인벤토리를 `Dictionary<Stat, int>` · `{"STR": 10}` 같은 사전으로 들고 있는 게임이 많다. 지금 칸 경로의 `[i]` 는 목록(배열 · List)만 받아서 `get Player PlayerStats.Stats["STR"]` 을 못 읽는다.
`watch` · `wait-prop` · `members` 가 모두 같은 칸 경로를 쓰므로 경로 해석만 고치면 넷 다 사전을 읽는다.

## 주소

- `칸["키"]` — 글자 키. Unity 는 키 글자를 사전의 키 타입으로 바꾼다(글자 · 열거 이름 · 숫자). Godot 는 String 키, 없으면 StringName 키
- `칸[n]` — 목록이면 지금처럼 n번 원소(`[-1]` 은 마지막), 사전이면 정수 키 n. 사전의 `[-1]` 은 키 -1 이다
- `칸.Count` — 사전도 키 수. Unity 는 이미 되고(ICollection), Godot 는 사전에 `Count` 키가 없을 때 키 수
- 여러 번 이어 쓴다 — `Bag.Slots[2]["sword"].Count`
- 키가 없으면 있는 키를 붙여 실패한다(앞 20개 · "외 n개"). 칸이 없을 때 있는 칸을 붙이는 것과 같은 이유다
- `set` · `static-set` 경로의 `[` 는 지금처럼 거절한다(읽기만)
- 키 안에 `.` 이 있으면 못 쓴다. 경로를 `.` 으로 먼저 자르기 때문이다

## 기능 이름

`keys` — `protocol/commands.json` `features` 에 더하고 Unity · Godot `Caps` 끝에 싣는다.
CLI 는 caps 에 `keys` 가 없는 게임에 `["` 가 든 경로를 보내지 않고 올릴 SDK 판을 알린다. `[n]` 은 목록 원소와 구별할 수 없어 보낸다. 옛 SDK 는 "목록이 아니라 [n] 을 읽을 수 없습니다" 로 답한다.

## 고칠 곳

1. `protocol/commands.json` — `features` 에 `keys`, `get` · `members` 인자 설명
2. Unity `Props.cs` — `Indexed` 가 `["키"]` 를 읽고, `Walk` 가 `IDictionary` 를 키로 찾는다. `ControlServer.cs` Caps · 판 0.17.0
3. Godot `props.gd` — `_indexed` · `_walk` 같은 형태, `_known` 이 사전이면 "있는 키". `control_cli.gd` CAPS · 판 0.5.0
4. 샘플 — Unity `TouchProbe.Stats`(`Dictionary<Stat, int>` · 열거 키) · `Items`(`Dictionary<int, string>`), Godot 같은 이름(`{"STR": 10, "DEX": 7}` · `{1001: "sword"}`)
5. CLI — `game.ts` 옛 SDK 거절 · `cli.ts` 도움말 · `fake-game.ts` 답표 · `conform.ts` 줄 · 테스트 · `npm run drivers` · README · 판 0.22.0

## conform 줄

`L3 딕셔너리 키` — `get SampleCanvas TouchProbe.Stats["STR"]` = 10 · `Stats.Count` = 2 · `Items[1001]` = "sword". caps 에 `keys` 가 없으면 미실행.

## 확인

- `npm test`(가짜 게임) · C# 컴파일 검사
- 이 맥 Unity macOS 샘플 conform · 없는 키 실패 글 손 확인
- PR CI — sample(Windows conform) · godot(4.5.2 · 4.7.2 conform) · drivers

## 안 하는 것

- 사전 값 쓰기(`set Stats["STR"] 99`). 목록 원소처럼 읽기만 한다. QA 치트가 필요하면 그때 `set` 경로에 같은 해석을 붙인다
- `members` 로 사전을 펼칠 때 Unity 는 지금처럼 `count` · `items`(`[STR, 10]` 글자)다. Godot 처럼 키마다 칸으로 펼치는 것은 요청이 오면
- 키 안의 `.` · 작은따옴표 키(`['STR']`)
