# L4 클라이언트마다 다른 포트 — 설계 · 구현 계획

로드맵은 [plan.md](plan.md) 6절, 할 일 체크는 [checklist.md](checklist.md) L4, 결정은 [context-notes.md](context-notes.md) "L4 설계".

## 왜

파티 · 혈맹 · 공성전은 여러 명이 필요하고, PC 한 대에 클라이언트를 여러 개 띄우는 방법이 가장 싸다.
지금 SDK 는 `127.0.0.1:13100` 만 연다(Unity `ControlServer.Port` · Godot `PORT`). 두 번째 클라이언트는 포트를 못 열어 CLI 가 붙을 수 없다.

## 실행 인자

- `--control-cli-port=<n>` 한 형태만 받는다. 없거나 1~65535 정수가 아니면 지금처럼 13100 이다
- Unity 는 `Environment.GetCommandLineArgs()`, Godot 는 `OS.get_cmdline_args()` 와 `--` 뒤 `OS.get_cmdline_user_args()` 를 둘 다 본다
- PC(Windows · macOS · Linux)에서만 뜻이 있다. 폰은 기기 하나에 클라이언트 하나라 인자가 필요 없다. 웹은 포트를 열지 않는다
- 13101 은 relay 기본 포트라 둘째 클라이언트는 13102 부터 쓰기를 권한다(README)

## 포트를 못 열 때

인자를 빼먹고 둘째 클라이언트를 띄우면 13100 이 이미 쓰이고 있다.
- Godot 는 지금도 경고만 남기고 relay 는 건다
- Unity 는 `TcpListener.Start()` 가 Awake 에서 예외를 던져 relay 까지 안 건다. Godot 처럼 경고(인자 안내 포함)만 남기고 relay 는 걸게 고친다

## relay key

relay 는 게임을 `<앱>@<기기 id 앞 8자>` 로 알아보고, 같은 key 가 다시 붙으면 옛 연결을 닫는다.
한 PC 의 클라이언트 둘은 key 가 같아서, relay 를 구운 빌드면 둘이 2초마다 서로를 밀어낸다.
- SDK hello 에 포트가 13100 이 아닐 때만 `port` 를 싣는다
- relay 는 `port` 가 있으면 key 뒤에 `:<포트>` 를 붙인다(`com.game@a1b2c3d4:13102`). 13100 인 게임의 key 는 그대로라 QA Hub 쪽 key 는 바뀌지 않는다

## CLI

- `open --pc --app <게임> --port <n>` 은 게임을 `--control-cli-port=<n>` 인자로 띄우고 그 포트에 붙는다. `--port` 가 없으면 인자 없이 띄운다(옛 동작 그대로)
- `launch(app, port?)` — QA Hub kit 도 같은 함수를 쓴다
- 세션 이름으로 나눈다. `-s a open --pc --app X` · `-s b open --pc --app X --port 13102`
- caps 기능 이름은 더하지 않는다. 옛 SDK 는 인자를 모르고 13100 을 열어 CLI 가 붙지 못하는 것으로 드러난다. README 에 SDK 판을 적는다

## 고칠 곳

1. Unity `ControlServer.cs` — `Port` 를 Awake 에서 인자로 정하고, 못 열면 경고. `Relay.cs` hello 의 `port`. 판 0.18.0
2. Godot `control_cli.gd` — `_port` · `_port_arg()` · `_hello` 의 `port`. 판 0.6.0
3. CLI — `launch.ts` 인자 · `cli.ts` open · 도움말 · `relay.ts` key · 테스트 · README · 판 0.23.0
4. CI — `conform-windows` 와 Godot `conform` 이 첫 클라이언트를 켠 채로 둘째를 `--port 13102` 로 띄워 conform 한다

## conform

conform 줄은 더하지 않는다. conform 은 게임 하나를 본다. 대신 CI · 이 맥에서 한 PC 에 클라이언트 둘을 띄워 둘째를 conform 하고, 첫째가 여전히 답하는지 본다.

## 확인

- `npm test` 중 launch · relay · cli 테스트
- C# 컴파일 검사
- PR CI — sample(Windows 클라이언트 둘) · godot(4.5.2 · 4.7.2 클라이언트 둘) · cli · drivers
- 이 맥 — CI 가 구운 macOS 샘플 둘을 13100 · 13102 로 띄워 conform. 인자 없이 둘째를 띄우면 경고가 남고 첫째는 그대로인지

## Device VISION PC 에이전트에 넘길 것 (다른 저장소 · 여기서는 고치지 않는다)

`Devicefarm` `packages/pc-agent` 는 지금 게임 하나를 켜고 `127.0.0.1:13100` 으로 명령을 넘긴다([../console/vision-pc-handoff.md](../console/vision-pc-handoff.md)).
- 켜기 요청에 포트(또는 클라이언트 번호)를 받아 게임을 `--control-cli-port=<n>` 인자로 띄운다
- 게임 목록 · 끄기 · 명령 넘기기를 포트(클라이언트)마다 따로 든다. 명령 `POST …/game` 은 어느 클라이언트인지 받는다
- 놓을 때 띄운 클라이언트를 모두 끈다

## 안 하는 것

- 빈 포트를 SDK 가 알아서 고르기. CLI 가 어느 포트에 붙을지 모르게 된다
- 환경 변수로 포트 받기. 실행 인자로 충분하고, 런처가 인자를 못 넘기는 게임이 나오면 그때 더한다
- `--control-cli-port 13102`(띄어 쓴 형태). Godot 이 엔진 인자로 오해할 수 있어 `=` 형태 하나만
