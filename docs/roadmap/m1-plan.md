# M1 멀티 플레이 조작 · 설계 · 구현 계획

할 일 체크는 [checklist.md](checklist.md) M1, 결정은 [context-notes.md](context-notes.md) "M1 설계".
요청은 test_platform fun QA 세션(2026-12-11, `~/.claude/plans/control-cli-multiplayer-request.md`). 사용자 범위는 "4인 P + 다중 디바이스 컨트롤 지원 · PC 뿐만 아니라 모바일도".

## 왜

fun QA 가 맵마다 1P~4P 클리어 작전을 실제 플레이로 재현해야 한다. 지금은 2인도 못 한다.
- 로컬 멀티(같은 PC 분할 화면). CAT 은 인원수를 정할 때 붙어 있는 게임패드(`Gamepad.all`)마다 자리를 하나씩 준다. 키보드는 1인일 때만 쓴다. 4인이면 패드 4개가 있어야 한다. 지금 SDK 가상 패드는 하나뿐이다
- 여러 디바이스(PC · 폰 · iPhone 을 섞어서). 온라인 멀티는 PC 1대가 호스트가 되고 폰 2대가 Relay 코드로 들어가는 식이다. 세션(`-s`)은 이미 여럿 둘 수 있는데, 할당 기록(`held` · `ticket` · `held-session`)이 하나뿐이라 둘째 `hold` 가 첫째 기록을 덮어쓴다

## 1. 가상 패드 4개

- `pad <종류> [--pad <1~4>]` 는 그 번호 자리에 패드를 만든다(다른 자리는 그대로). `pad off --pad 3` 은 3번만 없앤다. 번호가 없으면 지금처럼 1번이다
- `key` · `key-down` · `key-up` 의 `--pad <n>` 은 그 명령의 패드 키(`Pad.<이름>` · `JoystickButton*`)를 n번 패드로 보낸다. 키보드 키는 상관없다. 번호가 없으면 1번이다
- n번 패드에 아직 패드가 없으면 지금 1번처럼 generic 을 만든다
- `pad` 답의 `pad` 는 물은 번호의 패드다. 만든 패드 전부는 `pads`(`{pad, type, layout}` 목록), 게임이 보는 패드 장치는 지금처럼 `devices` 다
- 프로토콜 칸은 `pad`(1~4 정수)이고, 기능 이름 `multipad` 를 caps 에 싣는다. 옛 SDK 는 모르는 칸을 버리고 1번으로 보낸다. CLI 가 `--pad` 를 보기 전에 caps 를 보고 거절한다

### Unity

KeyCode 에 패드별 키가 이미 있다(`Joystick1Button0` ~ `Joystick8Button19`). 그 값을 그대로 자리 번호로 쓴다.
- 1번은 지금처럼 `JoystickButton0~19`, n번(2~4)은 `Joystick<n>Button0~19`. `FakeKeys` 는 바꾸지 않는다. 옛 Input `GetKey(Joystick2Button0)` 도 그대로 맞는다
- `FakePad` 의 `_device` · `Type` · `_sent` 를 4칸 배열로. `Publish` 는 자리마다 누른 키를 모아 보낸다
- `Joystick1Button*` 은 1번, `Joystick2~4Button*` 은 그 번호로 본다(이름으로 직접 써도 된다)
- 패드는 1번부터 차례로 만들면 `Gamepad.all` 차례가 번호와 같다. 중간을 끄고 다시 만들면 맨 뒤로 간다. 답의 `devices` 차례가 게임이 보는 차례다

### Godot

Godot 는 가상 장치를 만들 수 없고 `pad` 명령도 없다. 조이패드 이벤트의 `device` 를 번호로 나눈다.
- `--pad <n>` 이면 `JoystickButton*` 이벤트의 `device` 가 n−1 이다. `Joystick<n>Button*` 이름도 받는다
- `Input.get_connected_joypads()` 에는 안 보인다. 게임이 연결된 패드 목록으로 자리를 정하면 못 쓴다(README 에 적는다)

## 2. 여러 디바이스 동시 할당

- 할당 기록을 세션마다 둔다. 기본 세션(`default`)은 지금 파일 그대로(`held` · `ticket` · `held-session`), 다른 세션 `-s <이름>` 은 `held-<이름>` · `ticket-<이름>` · `recording-<이름>`
  - test_platform 은 `held` 와 `held-<글자>`(옆의 `ticket` · `ticket-<글자>`)를 남은 할당으로 보고 반납한다(`scripts/authoring-app-hold.ts`). 같은 형태라 거기서도 정리된다. 녹화 id 가 `held-` 로 시작하면 디바이스 기록으로 읽히니 `recording-` 을 쓴다
  - 세션 이름 `session` 은 `held-session` 과 겹쳐 hold 에서 거절한다
- `hold` · `open`(팜) · `release` · `ui-check` 가 그 세션 기록을 본다. 자기 기록이 없는 세션은 기본 세션 기록을 쓴다(기본으로 잡고 `-s=g open` 하는 옛 흐름)
- `release --all` 은 이 폴더의 할당 기록 전부를 반납한다. 하나가 실패해도 나머지를 놓고 실패를 모아 알린다
- 섞어 쓰기 예(README). 세션마다 입력 방식이 다르다. PC 는 key · pad, 폰은 click · drag · tap
  ```
  control-cli -s host hold --pc && control-cli -s host open --app CAT
  control-cli -s p2 hold && control-cli -s p2 open --app <APK>
  control-cli -s host text RelayCode            # 호스트가 띄운 코드 읽기
  control-cli -s p2 type JoinCodeInput <코드>   # 폰이 그 코드로 참가
  control-cli release --all
  ```
- 빈 폰을 고르는 `hold` 를 동시에 여러 개 부르면 같은 폰을 고를 수 있다. 하나씩 차례로 부른다(README)
- 한 VISION PC 에 게임 둘을 띄우는 것은 VISION PC 에이전트가 포트를 받아야 된다([l4-plan.md](l4-plan.md) 마지막 절). 이 맥(`open --pc --port`)에서는 L4 로 이미 된다

## 고칠 곳

1. Unity `FakePad.cs` · `ControlServer.cs`(Command `pad` 칸 · `Keys` · caps) · `FakeInputSystem.cs`. 판 0.21.0
2. Godot `fake_input.gd` · `control_cli.gd`(caps · key 명령). 판 0.8.0
3. `protocol/commands.json`(`pad` 칸 · 기능 `multipad`) · `npm run drivers`
4. CLI `cli.ts`(`--pad` · hold 기록 · `release --all`) · `game.ts` · `fake-game.ts` · 테스트 · README · 판 0.29.0

## 확인

- 테스트. 가짜 게임이 `--pad` 를 그 번호 패드로 받는지, 할당 기록이 세션마다 나뉘는지, `release --all` 이 전부 놓는지
- C# 컴파일 검사 · PR CI(sample · godot · cli · drivers)
- conform 줄. 패드 2번을 만들어 2번 키가 2번 장치로만 가는지(Unity 표준 화면 `PadProbe` 가 장치별로 본다)
- 이 맥. CI 가 구운 macOS 샘플(Input System)에서 `pad` 4개 → `devices` 4개
- VISION 실물(사용자 2026-12-11 "VISION 실물도"). PC 1대 + 폰 1대를 두 세션으로 잡아 조작하고 `release --all`
- CAT 에서 분할 화면 4개는 새 SDK 로 다시 구운 빌드가 있어야 해서 test_platform 몫이다
