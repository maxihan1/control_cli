# L1 화면 글자 기록 — 설계 · 구현 계획

로드맵은 [plan.md](plan.md) 6절, 할 일 체크는 [checklist.md](checklist.md) L1, 결정은 [context-notes.md](context-notes.md) "L1 설계".

## 왜

서버가 알려 준 결과는 대부분 화면 글자로 뜬다("아데나 7 을 획득했습니다" · 데미지 숫자). 지금 `text` · `wait --text` 는 물어본 순간에 떠 있는 글자만 읽어서 0.5초 떴다 사라지는 글자를 놓친다.
게임 로그를 `logs` 로 모아 두듯이 화면 글자도 SDK 가 모아 두고, 케이스는 시작할 때 받은 번호 뒤만 가져간다.

## 명령

`texts` — `{since?}` → `{ok, last, texts:[{seq, occurredAt, text, path}], dropped?, restarted?}`, 최근 500개.

- 처음 `texts` 를 받은 때부터 매 프레임 화면 글자를 훑는다. 그때 떠 있던 글자는 기준으로만 두고 적지 않는다. 훑기는 프레임마다 비용이 드는 일이라 안 쓰는 게임에서는 하지 않는다
- 적는 때는 둘이다. 지난 프레임에 없던 글자가 뜰 때(새로 만든 것 · 다시 켜진 것), 떠 있던 글자가 바뀔 때. 사라질 때 · 빈 글자는 적지 않는다
- `path` 는 `find` 가 주는 경로와 같다. 시스템 메시지 칸과 데미지 숫자를 경로로 가른다
- 40자 넘는 영숫자 토막은 `logs` 와 같이 `***`. 비밀번호 칸은 화면에 보이는 `***` 그대로
- 케이스 쓰는 법은 `logs` 와 같다. 시작할 때 `last` 를 받아 두고 끝날 때 `texts(last)`

## 무엇을 훑나

| 엔진 | 글자 | 떠 있다 |
|---|---|---|
| Unity | uGUI `Text` · `TMP_Text`(UI · 월드 TextMeshPro) · UI Toolkit 글자 요소(`Tree.ChildrenOf` 로 내려가 컨트롤 속은 안 본다) | 컴포넌트 `isActiveAndEnabled` · 요소는 보이는 것만 |
| Godot | `Nodes.text_of` 가 글자를 주는 노드(Label · RichTextLabel · Button · LineEdit …) | `CanvasItem` · `Node3D` 이고 `is_visible_in_tree()` |

글자는 `tree` · `find` 와 같은 함수(`Tree.TextOf` · `Nodes.text_of`)로 읽는다.

## 고칠 곳

1. `protocol/commands.json` 에 `texts`
2. Unity — `ScreenTexts.cs`(+ `.meta`) · `ControlServer.cs` Caps · `LateUpdate` · 명령 분기 · `SdkLog.cs` 조용한 명령 · 판 0.15.0
3. Godot — `game_state.gd` 에 통 · 훑기, `control_cli.gd` CAPS · `_process` · 명령 분기 · 조용한 명령 · 판 0.3.0
4. CLI — `game.ts` `texts()` · `cli.ts` `texts [번호]` · `fake-game.ts`(text-set 이 글자를 적는다) · `conform.ts` D 줄 · 테스트 · `npm run drivers` · README · 판 0.20.0

## conform 줄

`D 화면 글자` — `texts()` 로 번호를 받고, `text-set` 으로 표준 화면 글자 칸(Unity StatusText · TmpStatusText · UitkStatusText, Godot StatusText)에 `conform-<n> <이름> token=<x 48개>` 를 넣는다. `texts(번호)` 에 `find` 경로와 `conform-<n> <이름> token=***` 가 칸마다 하나씩 나와야 통과.

## 확인

- `npm test`(가짜 게임) · C# 컴파일 검사
- 이 맥 Unity 6000.3 macOS 샘플 conform
- PR CI — sample(Windows conform) · godot(4.5.2 · 4.7.2 conform) · drivers

## 안 하는 것

- 사라질 때 기록 · 글자 색 · 위치. 필요하면 그때 칸을 더한다
- 훑기 끄기 명령. 게임을 다시 켜면 꺼진다
- 매 프레임 바뀌는 글자(초시계 · 숫자가 올라가는 연출)는 500개를 빨리 채운다. `dropped` 로 알린다. 걸리면 경로로 거르는 칸을 더한다
- Unity 옛 `TextMesh` · NGUI `UILabel`. `tree` 도 안 읽는 것이라 같이 뺀다
