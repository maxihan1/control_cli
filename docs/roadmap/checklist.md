# AltTester 기능 전부 + 여러 엔진 — 체크리스트

## ▶ 다음 세션은 여기부터 (2026-11-14)

- **이어달리기**는 `/ccli <단계>` 로 간다. 단계 하나를 브랜치 · PR · 세션 하나로 merge 까지 끝내고 다음 단계를 띄운다. 차례 · 다음 단계 고르기 · 띄우지 않는 단계는 [.claude/skills/ccli/SKILL.md](../../.claude/skills/ccli/SKILL.md)
- **P4 드라이버 끝** — PR #27 합침 · `v0.11.0`(CLI 0.11.0 · SDK 0.10.0 그대로). `drivers/` 에 Python · C# · Java(파일 하나씩, `npm run drivers` 가 commands.json 에서 생성 칸을 다시 씀) · Robot(Python 드라이버를 라이브러리로). conform 은 `conform --driver '<다리 명령>'` — 이 맥 macOS 앱 Python · Java 52/0/1, C# · Robot 은 CI `drivers` 잡(가짜 표준 화면). C# · Robot 실기기도 닫음(2026-11-14 — 이 맥에 dotnet · robot 을 깔았다, `DOTNET_ROOT=/opt/homebrew/opt/dotnet/libexec` · robot 은 `~/.local/bin`). `protocol/commands.json` 에 명령을 더하면 `npm run drivers` 도 같이 — `drivers.test` 가 잡는다
- **P6 Godot 끝** — PR #28 합침 · `v0.12.0`(CLI 0.12.0 · Unity SDK 0.10.0 그대로 · Godot SDK 0.1.0). `sdk/godot/addons/control_cli` GDScript autoload, `instrument <Godot 프로젝트>` 가 실린 애드온을 넣는다. conform 은 `ping.engine` 으로 표준 화면 낱말 표(`src/conform.ts` 의 `UNITY` · `GODOT`)를 고른다. CI `godot` 잡 · 이 맥 macOS 앱 · 웹 모두 47/0/6. Android(USB 폰)도 47/0/6 — P6 칸 다 닫음. Godot 은 이 맥에 없다 — CI 결과물(`godot-sample-4.7.2`)을 받아 실측(README 「개발」)
- **P5 인스펙터 · Recorder 끝** — PR #29 합침 · `v0.13.0`(CLI 0.13.0 · Unity SDK 0.10.0 · Godot SDK 0.1.0 그대로). `control-cli inspect`(로컬 웹 화면 · 토큰) · Recorder(`src/recorder.ts` — 동작 셋 · 확인 둘 → TS · Python · C# · Java · Robot) · `replay` · `export` · 마지막 open 연결(`last-open.json`) · 세션이 `open --port` 를 기억. 이 맥 Unity · Godot macOS 앱으로 기록 → replay · TS · Python · Java 초록, C# · Robot 은 CI `drivers` 잡
- **콘솔별 가상 패드 · Windows 지원(2026-11-17 사용자 승인)** — 따로 선 줄기다. C1 · C2 끝(`v0.15.0`), C3 은 Windows PC 가 와야 해서 기다린다. 칸과 다음 걸음은 [docs/console/checklist.md](../console/checklist.md)
- **P7-A Unreal(macOS) 끝**(2026-12-23). `v0.31.0`(CLI 0.31.0 · Unreal SDK 0.1.0 · Unity · Godot SDK 그대로). `sdk/unreal/ControlCli` C++ 플러그인, 표준 화면 `sample-unreal/`, 확인은 CI 없이 이 맥에서 `tools/unreal/check.sh`(20초, `--package` 는 2~5분). 계획은 [p7-plan.md](p7-plan.md). 다음은 P7-B Android 이고, Android Studio 설치와 라이선스 동의(사용자)를 기다린다. P7-C Windows 는 UE 를 깐 PC 를 기다린다. 새 맥에 엔진을 깐 상태는 context-notes "새 맥 엔진 환경". P8 GameMaker · P9 RPG Maker 는 라이선스(Igor CLI · MZ 코어 스크립트)를 기다린다
- **P7-A 보강 끝**(2026-12-23). `v0.32.0`(CLI 0.32.0 · Unreal SDK 0.2.0 · Unity · Godot SDK 그대로). 다른 엔진과 비교해 Unreal 이 틀리게 답하던 다섯 가지를 고치고, Unreal 에만 있는 `console` 과 게임이 죽은 이유 알려주기를 더했다. 칸은 `### P7-A 보강`, 못 고친 것은 `### P7-A 에서 남은 것`
- **리니지 라이크 대비 L1~L5(2026-12-02 사용자 "하나씩 진행하자")**. L1 화면 글자 기록 → L2 값 변경 감시 → L3 딕셔너리 키 읽기 → L4 클라이언트마다 다른 포트 → L5 값 검색 차례로 이어 달린다. 이유 · 고칠 곳은 [plan.md](plan.md) 6절, 칸은 이 파일 맨 끝 `## L1` ~ `## L5`, 계획은 `lN-plan.md`
- **L1 화면 글자 끝** — PR #58 · `v0.20.0`(CLI 0.20.0 · Unity SDK 0.15.0 · Godot SDK 0.3.0). `texts [번호]` 는 처음 부른 때부터 SDK 가 매 프레임 화면 글자를 훑어 새로 뜨거나 바뀐 글자를 경로와 함께 남긴다(Unity `ScreenTexts.cs` · `LateUpdate`, Godot `game_state.gd` · `_process`).
- **L2 값 변경 감시 끝**. PR #59 · `v0.21.0`(CLI 0.21.0 · Unity SDK 0.16.0 · Godot SDK 0.4.0). `watch <ref|주소> <컴포넌트.칸>` · `watch <타입.칸>`(static)으로 등록하면 SDK 가 매 프레임 읽어 바뀐 프레임마다 `changes` 에 `before → value` 한 줄을 남긴다(Unity `Watches.cs` · `LateUpdate`, Godot `game_state.gd` · `_process`). 읽기는 `get` · `static-get` 함수를 그대로 부르므로 L3 딕셔너리 키는 칸 경로(Unity `Props.Walk` · Godot `props.gd` `_walk`)만 고치면 `watch` 에도 든다
- **L4 클라이언트마다 다른 포트 끝**. PR #61 · `v0.23.0`(CLI 0.23.0 · Unity SDK 0.18.0 · Godot SDK 0.6.0). SDK 는 실행 인자 `--control-cli-port=<n>` 으로 포트를 연다(Unity `ControlServer.PortArg` · Godot `control_cli.gd` `_port_arg`). `open --pc --app <게임> --port <n>` 이 그 인자로 띄운다. 포트를 못 열면 Unity 도 경고만 남긴다. relay key 는 13100 이 아닌 포트면 `:<포트>` 가 붙는다. Device VISION PC 에이전트에 넘길 것은 [l4-plan.md](l4-plan.md) 마지막 절.
- **L5 값 검색 끝 · L1~L5 다 닫음**. PR #62 · `v0.24.0`(CLI 0.24.0 · Unity SDK 0.19.0 · Godot SDK 0.7.0). `search <값>` 은 값이 같은 게임 스크립트 칸(Unity 는 게임 타입 static 칸도)을 후보로 들고 `search <다음 값> --next` 는 후보만 `get` · `static-get` 으로 다시 읽어 좁힌다(Unity `Search.cs` · Godot `search.gd`). 답의 `target` · `prop` 은 `get` · `watch` 주소 그대로다. 이 체크리스트에 번호 붙은 다음 단계는 없다. P7~P10 은 사용자 결정을 기다린다
- **CVR-F2-01 tree visible 끝**. PR #66 · `v0.28.0`(CLI 0.28.0 · Unity SDK 0.20.0). Unity `tree` 노드마다 `visible`(test_platform 호환성 결정 19). 칸은 맨 끝 `## 남은 일`. 게임은 새 SDK 로 다시 빌드해야 실린다
- **L3 사전 키 끝**. PR #60 · `v0.22.0`(CLI 0.22.0 · Unity SDK 0.17.0 · Godot SDK 0.5.0). 칸 경로에서 `칸["키"]` 는 글자 키(Unity 는 키 타입으로 바꿔 열거 이름도), 사전의 `칸[n]` 은 정수 키, 사전 `.Count` 는 키 수다(Unity `Props.Walk` · Godot `props.gd` `_walk`, caps 의 `keys`). 없는 키는 있는 키 앞 20개를 붙여 실패한다
- **CWX-F3-01 PC UI 점검 끝**. `v0.26.0`(CLI 0.26.0 · SDK 그대로). `ui-check on|off` 가 잡은 PC 의 게임 화면 UI 점검을 켜고 끈다. kit 은 `pcUiCheckOn(farm, serial)` 이 준 sessionId 를 쓴다(test_platform CWX-F4-01). Device VISION 쪽은 아직 배포 전이라 가짜 팜으로만 확인했다
- **창 훑기 화면만 적기 끝**. `v0.27.0`(CLI 0.27.0 · SDK 그대로). `crawl` 은 글자도 버튼도 없는 새 오브젝트(로직 · 강조 그림)를 창으로 적지 않고 닫히길 기다리지도 않는다(`snapshot.ts` `keeps`). 장면이 바뀌면 새 뿌리를 앞 장면의 창으로 적지 않고 `scene:<새 장면>` 한 줄로 남긴 뒤 되돌린다. test_platform 변환기는 `scene:` 줄마다 그 장면으로 키를 지어야 한다
- **M1 멀티 플레이 조작 끝**. PR #67 · `v0.29.0`(CLI 0.29.0 · Unity SDK 0.21.0 · Godot SDK 0.8.0). 가상 패드 번호 1~4(`pad` · `key` · `key-down` · `key-up` 의 `--pad`, caps `multipad`)로 로컬 멀티, 세션마다 hold 기록(`held-<세션>` · `ticket-<세션>`)과 `release --all` 로 PC · 폰 여러 대를 같이 쥔다. 칸은 이 파일 `## M1`, 계획은 [m1-plan.md](m1-plan.md). CAT(Mono · 6000.3)에 넣을 Runtime DLL 은 CAT 빌드 Managed 를 참조로 dotnet 으로 굽는다(context-notes "M1 확인")
- **전체 리뷰 끝**(2026-12-21). PR #70 · `v0.30.0`(CLI 0.30.0 · Unity SDK 0.22.0 · Godot SDK 0.9.0). 재현으로 확인한 결함을 고쳤다. relay 는 형태가 틀린 hello 에 죽지 않고, 토큰이 없으면 보낸 쪽 주소와 함께 `Origin` · `Host` 도 본다. SDK 포트는 `{` 로 시작하지 않는 줄에 끊는다(게임은 새 SDK 로 다시 빌드해야 실린다). conform 은 67줄이고 옛 SDK 는 HTTP 줄이 실패한다. `--help` · `--version` 이 생겼다. README 설치 예시의 tag 는 판을 올릴 때 같이 고친다(`cli.test` 가 본다). 항목은 이 파일 `## 전체 리뷰`, 결정이 필요해 남긴 것은 맨 끝 `## 남은 일`
- 진척 페이지(전체) — https://claude.ai/artifact/Y4ZUdJiXPeE4NGSx8oxNWK (db 의 `meta/state` · `phases`(U0~U8 · P0~P10 · 번외, `done`/`total` 은 체크리스트 칸 수) · `tasks`(지금 단계 Task) · `log`). 체크리스트 칸을 바꾸거나 Task 가 끝날 때마다 ArtifactData 로 고친다(`status` 는 done · partial · doing · blocked · todo) — 페이지는 다시 publish 하지 않는다
- 실기기 길 — 팜 토큰 길이 401(아래 「팜 연결」)이라 이 맥에 USB 로 꽂힌 폰에 adb 로 깔고 켠다(`open --relay` 는 깔기와 상관없이 붙는다). CI APK 는 잡마다 서명 키가 달라 다른 빌드로 바꿀 때 `adb uninstall` 이 먼저다 — 자동 권한이 막아 사용자가 `! ~/Library/Android/sdk/platform-tools/adb -s <serial> uninstall com.maxihan1.controlcli.sample` 로 지운다. `adb install` 출력은 자르지 말고 끝까지 본다(실패를 놓치면 옛 앱이 돈다)
- 밖 공개 relay 시험 — cloudflared quick tunnel(`cloudflared tunnel --url http://127.0.0.1:<토큰 relay 포트>`, 계정 없는 임시 `trycloudflare.com` 주소)이 `wss` 를 그대로 넘긴다. 토큰은 job tmp 에만, 시험 뒤 터널 · relay 를 끈다. `farm.maxihan.com` 은 Devicefarm 의 SSH 터널이라 손대지 않는다

- P0~P2 · U0~U8 모두 main 에 들어갔다 — PR #5~#21 합침(위에서부터 merge commit, main `b4bdb10` = 옛 `roadmap`), tag `v0.7.0`(SDK · CLI 0.7.0). 그 뒤 #23 find rect 로 main `6f6511a` · tag `v0.8.0`. AltTester 명령 목록 기준 68/68
- 다음은 P3~P10 병행 — 트랙마다 세션 하나 · worktree 하나 · **main 에서 뗀 브랜치** · 팜 폰 하나(plan.md 「순차와 병행」). 1차 묶음은 P3 연결 · 플랫폼(`relay` · WebGL · Linux · iOS 역방향) · P4 드라이버(Python · C# · Java · Robot — `protocol/commands.json` 에서) · P6 Godot. 트랙을 시작하는 세션은 이 파일의 그 단계 「설계 · 구현 계획」부터
- 병행 규칙 — 통신 꼴(`protocol/commands.json` · SDK 답 꼴)을 바꾸는 일은 작은 PR 로 main 에 먼저, 다른 트랙은 그 위로 다시 올린다. README 지원 표 · AltTester 표는 트랙 PR 마다 자기 칸만
- 판 · tag — instrument 는 `--ref` 가 없으면 `v<package.json 판>` 을 받는다(context-notes 「instrument 기본 ref」). 판을 올리는 PR 을 main 에 합치면 그 커밋에 같은 tag 를 바로 찍는다 — 안 찍으면 새 CLI 의 기본값이 SDK 를 못 받는다
- PR 만들기 — 자동 권한 판정이 PR 본문(다른 저장소 정책 문서 이름)을 「Data Exfiltration」으로 막은 적이 있다. 막히면 사용자가 `! gh pr create …` 로 만든다(P2-D)
- CI 빨간 줄 — sample 잡이 러너 사정(`no space left on device` · Unity 라이선스 `Access token is unavailable` · Maven `Could not resolve org.jetbrains.kotlin` · game-ci CLI `GitHub API returned 403`)으로 자주 떨어진다. 로그를 읽어 그거면 `gh run rerun <run> --failed`
- 팜 폰 — RF9R408GKRR 을 다시 써도 된다(사용자 「RF9R408GKRR 써도 됨」, 2026-11-04 P2-C 실기기 때). 세션마다 사용자가 정한 폰만 쓰고, 다 쓰면 `release`
- C# 컴파일 검사 — `.cache` 는 p2b worktree 에 받아 둔 것을 쓴다: `UNITY_REF_DIR=/Users/maxi.moff/Projects/control_cli/.claude/worktrees/p2b/tools/unity-compile-check/.cache python3 tools/unity-compile-check/check.py 6000.0`(없으면 `check.py fetch 6000.0`)
- 팜 연결 — 팜은 이 맥에서 돈다(`http://127.0.0.1:4723/wd/hub`, 밖에서는 `https://farm.maxihan.com/wd/hub`). **2026-11-04 토큰 정책이 바뀌어 사람 PAT 가 없어졌다** — Keychain `control-cli-farm` 의 PAT 는 401 이고, 사용자에게 PAT 를 달라고 하지 않는다. CLI 브라우저 로그인이 생기기 전까지 실기기는 USB(위 「실기기 길」)
- macOS 시험은 `caffeinate -d -u -t 900` — 잠금 화면은 `-d` 만으로는 13초 만에 화면을 꺼 Unity 가 멈춘다(context-notes 「P1 실기기」)
- Unity 넓히기 U0~U8 닫음(2026-11-11) — iPhone 실측 · `v0.2.0` tag · panel 직접은 「안 함」(사용자). test_platform 쪽 Ashveil 회귀 · 팜 안내 창은 그 저장소 다음 줄로 남는다 — [docs/unity/checklist.md](../unity/checklist.md)

단계마다 「설계 → 구현 계획 → 구현 → `conform` 초록(CI + 실기기) → README 지원 표 · AltTester 표 갱신 → test_platform kit 다음 줄」 차례다.

## P0. 바탕
- [x] 설계 · 구현 계획 — [p0-plan.md](p0-plan.md)(태스크 9개)
- [x] `ping` 이 `engine` · `engineVersion` · `protocol` · `caps` 를 준다 · CLI 가 `caps` 밖 명령을 미리 거절 — SDK 0.3.0 · protocol 2(453c351), 세션 파일에 caps(b6a6b64). 팜 `open` 줄 「· unity 6000.0.84f1 · SDK 0.3.0」
- [x] `protocol/commands.json` — 지금 SDK 명령 12개(56dacce) · `src/protocol.test.ts` 가 Unity `Caps` · `SdkVersion` 과 대조 · npm 패키지에 실림(07062ec)
- [x] `control-cli conform` — 표준 화면 차례 · 기대값 · 엔진 × 기능 결과 표 — 16줄(1c1f0ed) · 명령 · 실패면 종료 코드 1(d1a4ba5). 전체 `npm test` 32 통과
- [x] `sdk/` → `sdk/unity/` · instrument 경로 · 하네스 · sample 워크플로 — c6a60c1. sdk-compile run 41642344008 초록(meta · 2021.3 · 2022.3 · 6000.0), 워크플로 `paths` 는 `sdk/**` 라 그대로
- [x] Unity 샘플 `conform` 초록(팜 · 이 맥) — 팜 RF9R408GKRR 초록: sample run 41642343858(7개 초록, 6000.0 옛 Input 은 Maven 저장소 못 닿음으로 rerun 한 번)의 APK 넷(6000.0 옛 Input · 6000.0 Input System · 2022.3 둘 다 · 2021.3 옛 Input) 모두 「통과 16 · 실패 0 · 건너뜀 0」. 이 맥 macOS 앱(같은 run 의 StandaloneOSX · 세로 창 540×1200)도 「통과 16 · 실패 0 · 건너뜀 0」(2026-11-04 — 잠든 화면을 `caffeinate -u` 로 깨우고 `caffeinate -d` 를 건 채)

## P1. MCP
- [x] 설계 · 구현 계획 — [p1-plan.md](p1-plan.md)(태스크 6개)
- [x] `control-cli mcp` — stdio MCP 서버 · 도구 목록은 `protocol/commands.json` 에서 — 손으로 쓴 JSON-RPC(`src/mcp.ts` · 5c839ee), 게임 도구 12개 + 세션 도구 `hold` · `open` · `close` · `release`(da722f9). sdk-compile meta 잡이 `mcp.test` 도 돈다(58d4aeb)
- [x] Claude Desktop 설정 한 줄 · README — MCP 절 · 도구 표(f7719f6). 세션 파일은 `~/.control-cli/`
- [x] Unity 샘플 `conform` 차례를 MCP 도구로 돌려 초록 — 테스트(가짜 표준 화면 · `dist/main.js mcp` 를 띄워) 16/16, 이 맥 macOS 앱 · 팜 RF9R408GKRR(6000.0 Input System) 모두 「통과 16 · 실패 0 · 건너뜀 0」(run 41642343858 결과물). Claude Code headless · Claude Desktop(대화) 이 진짜 MCP 클라이언트로 붙어 open → … → close

## P2-A. Unity 게임 상태
- [x] 설계 · 구현 계획 — [p2a-plan.md](p2a-plan.md)(태스크 6개) · 명령 14개(b2ab0d5 · 7e114b6)
- [x] 컴포넌트 메서드 호출 · 속성 쓰기 · static 메서드 · static 속성 읽기/쓰기 — `call` · `set` · `static-call` · `static-get` · `static-set`(Props.cs · 8f022b5). 값 타입 칸(`Transform.position.y`)은 사본을 거꾸로 다시 써 넣는다
- [x] PlayerPrefs 읽기 · 쓰기 · 키 지우기 · 다 지우기 — `pref-get` · `pref-set` · `pref-delete` · `pref-clear`(`type` string · int · float, GameState.cs)
- [x] timeScale 읽기 · 쓰기 — `timescale-get` · `timescale-set`(0~100)
- [x] 장면 열기(하나 · 더하기) · 닫기 · 열린 목록 · 이 장면이 될 때까지 기다리기 — `scene-load [--add]` · `scene-unload` · `scenes` · CLI `scene-wait`(Game 이 `loads` · `unloads` 수로 기다림). CLI · MCP · Ran 줄 63522c1, sdk-compile run 41742741341 초록(meta · 2021.3 · 2022.3 · 6000.0)
- [x] 표준 화면 · `conform` A 줄 · 팜 초록 — 표준 화면에 `Second` 장면 · `SecondMarker` · `TouchProbe.Say` · `Add` · `Note`(94ea620), A 줄 7개 → 23줄. 팜 RF9R408GKRR(sample run 41742741513 · 6000.0 옛 Input · 2021.3 옛 Input · 둘 다 IL2CPP) · 이 맥 macOS 앱(Mono) 모두 「통과 23 · 실패 0 · 건너뜀 0」

## P2-B. Unity 찾기 · 설정
- [x] 설계 · 구현 계획 — [p2b-plan.md](p2b-plan.md)(태스크 9개). 선택자 = AltTester PATH 꼴 일부(`//` · `*` · `..` · `[@칸=값]` · `contains` · `[n]` · `[-1]`), 새 명령 5개 · 칸 셋(`inactive` · `camera` · `format`), conform B 10줄 → 33줄, 0.5.0
- [x] 선택자 — `src/select.ts`(가짜 SDK · 기준 · c3484be · 678f070 대괄호 이름) · `Select.cs`(ad7de28) · 옛 SDK 거절(4bed3c1)
- [x] 여러 개 찾기 · 좌표로 찾기 · 꺼진 오브젝트 · 카메라 고르기 — `find-all` · `find-at` · `inactive` · `camera`
- [x] 부모 · 화면 좌표 · 속성 값이 될 때까지 기다리기 — `parent` · find 답 `x,y` · `wait-prop`(CLI · 3644ffa)
- [x] 컴포넌트 · 필드 · 메서드 목록(인스펙터 바탕) — `components` · `members`
- [x] UI Toolkit 요소 속성 읽기 · 기다리기 — 요소에 `get` · `wait-prop`
- [x] 글자 컴포넌트에 글자 쓰기(입력칸 밖) — `text-set`
- [x] 기본 기다림 설정 · PNG 스크린샷 — `config --wait` · `screenshot {format: png}`. 명령 시간 초과 · 명령 뒤 쉼은 뺌(사용자 — 기다리기가 바깥 되풀이)
- [x] 영구 id — QA 빌드 훅(b523962)이 장면 오브젝트에 fileID. sample run 41759126839 로그 「Assets/Second.unity 오브젝트 1/1개에 영구 id」 · conform B 영구 id 줄 초록(다시 열어도 같은 id, SecondMarker 는 바뀜)
- [x] `conform` B 줄 초록(팜 · 33줄) — RF9R408GKRR · 6000.0 옛 Input · 6000.0 Input System · 2021.3 옛 Input(IL2CPP) · 이 맥 macOS 앱(Mono) 모두 「통과 33 · 실패 0 · 건너뜀 0」

## P2-C. Unity 입력
- [x] 설계 · 구현 계획 — [p2c-plan.md](p2c-plan.md)(태스크 10개). 입력 상태 한 벌(손가락 10 · 키 세기 · 가짜 마우스 · 기울기) + 프레임 일(iterator), 새 명령 12개 · 바뀐 칸(count · interval · via · duration · power · `A+B`), 옛 Input 축 표 빌드 훅, conform C 15줄 → 48줄, 0.6.0
- [x] 명령 정의 · Game · 가짜 SDK · conform C 줄 · CLI(Task 1~4) — b28a642 · 2f3ef3b · 3002024 · d7586b4, 검토 반영 3c5c72e · e2c87ec · 45131f8 · 9ae459b. 길게 누르기는 `long-press`(세션 `hold` 와 겹침 — context-notes 「P2-C 구현」)
- [x] `FakeTouches` 손가락 여럿 · 터치 누름/움직임/뗌 따로 · 여러 점 끌기 · 끌기 시간(Task 5 — 5a80ef1, 검토 반영 e1e418a)
- [x] 스크롤 · 길게 누르기 · 마우스 옮기기 · Pointer Down/Up/Enter/Exit(Task 5 · 7 — f25c826)
- [x] 키 누름 · 뗌 따로 · 여러 키 함께 · 누른 채 두기 · 옛 Input 축(Task 5 · 6 · 7 — 축 표 9791970)
- [x] 기울이기(가속도) · 조이스틱(Task 5 · 7)
- [x] 입력 거두기(ResetInput)(Task 5 · 7)
- [x] 표준 화면 C 칸 · macOS Input System 빌드(Task 8 — 0395d33) · README · AltTester 표(Task 9 — 54dae52 · 57031ac). 컴파일은 이 맥 6000.0 셋 초록, 2021.3 · 2022.3 · 장면은 PR #19 CI
- [x] 옛 Input · Input System · UI Toolkit 직접 길 모두 · `conform` C 줄 초록(Android · macOS)(Task 10) — sample run 41793375943(27feaef · 2021.3 Android 잡은 Docker 층 쓰기 실패로 한 번 다시)의 팜 RF9R408GKRR 6000.0 옛 Input · 6000.0 Input System · 2021.3 옛 Input · 2022.3 둘 다, 이 맥 macOS 6000.0 옛 Input · Input System 모두 「통과 48 · 실패 0 · 건너뜀 0」. 빌드 로그 「축 18개」. 샘플 SecondScroll 을 두 번 고침(테마 없는 panel — context-notes 「P2-C 실기기」)

## P2-D. Unity 알림
- [x] 설계 · 구현 계획 — [p2d-plan.md](p2d-plan.md). AltTester 셈 다시 — 명령 64 + 알림 4 = 68, P2-C 뒤 63/68. `logs` · `events` · `sdk-log` 셋, Issue Bunker 정책과 맞춤(알림 이름 `scene.loaded` 꼴 · `occurredAt` · 토큰 `***` · conform 「미실행」), conform D 4줄 → 52줄, 0.7.0
- [x] 장면 열림 · 닫힘 · 로그 · 일시정지 알림(번호 뒤만 가져가기) — `events` · `logs`, `errors` 에 `occurredAt` · 가리기(88140b5 · f1a5fef)
- [x] SDK 로그 켜고 끄기 — `sdk-log on|off`(팜 손 확인 — 비밀번호 `text=***` · 실패 글 속 값 `「***」은 int 가 아닙니다`)
- [x] `conform` D 줄 초록 — sample run 41806656652 의 팜 RF9R408GKRR APK 넷 「통과 52 · 실패 0 · 미실행 0」 · 이 맥 macOS 둘 「통과 51 · 실패 0 · 미실행 1」(PC 는 일시정지가 안 난다)

## P3. 연결 · 플랫폼

셋으로 나눔(사용자 2026-11-06) — P3-A relay → P3-B Unity WebGL → P3-C Linux. 설계 · 구현 계획은 [p3a-plan.md](p3a-plan.md).

### P3-A. relay (0.9.0 — 0.8.0 은 #23 find rect 가 먼저 씀)
- [x] 설계 · 구현 계획 — [p3a-plan.md](p3a-plan.md)(태스크 10개)
- [x] `control-cli relay` · `relay status` · `open --relay [주소] [--game]` · `relayLink` — 손으로 짠 WebSocket · 권한(루프백 · 토큰) · ping · 번호 붙은 명령, 로컬 relay 는 `open` 이 띄운다(2dd9e22 · 67c2b9c · c91cc72)
- [x] MCP `open {relay, game}` · `instrument --relay`(9617e24 · 9017863)
- [x] Unity SDK 0.9.0 `Relay.cs` · `Ask` · `PingReply`(2dc191f) · iOS `NSLocalNetworkUsageDescription` 훅(aa8206e) · sample 입력 `relay`(2ee984b)
- [x] README relay 절 · 연결 표 · relay 통신 꼴 · plan.md AltTester 연결 줄
- [x] CI — sdk-compile 초록(run 42978856970) · PR sample 9개 잡 초록(run 42978856957 — relay 없는 TCP 길 회귀 없음). relay 를 구운 sample — Wi-Fi run 42979434816 은 9/9(Maven 못 닿음으로 떨어진 6000.0 옛 Input Android 를 다시 돌려 초록), `wss` run 42979606389 은 8/9(같은 잡이 game-ci CLI API 403 — 러너 사정), relay 를 구운 iOS 빌드(로컬 네트워크 훅)까지 초록
- [x] 실기기 — 이 맥 macOS 앱 · RF9R408GKRR 같은 Wi-Fi · RF9R408GKRR 밖 공개 `wss`(토큰) 모두 「통과 52 · 실패 0 · 미실행 1」. 폰은 팜 토큰 길이 막혀 USB(adb)로 깔아 일시정지 줄이 미실행(53 대신 52) — 일시정지는 손으로 확인. 위험 셋 결과는 context-notes 「P3-A 실기기」
- [-] iOS 역방향(케이블 없는 iPhone → relay) 실측 — 안 함(iPhone 실측 못 함 · U7 과 같은 결정, 2026-11-11). 빌드 훅까지만

### P3-B. Unity WebGL
- [x] 설계 · 구현 계획 — [p3b-plan.md](p3b-plan.md). 브라우저 WebSocket(jslib) 으로 P3-A relay 에, 페이지 주소 `?controlcli=<주소>` 가 먼저 · C# 이 매 프레임 받은 줄을 꺼내 간다 · SDK 0.10.0
- [x] Unity WebGL 샘플 · 이 맥 브라우저에서 `conform` — sample run 43365234863 의 WebGL(6000.0 · 옛 Input) 을 이 맥 Chrome 157 에서 「통과 52 · 실패 0 · 미실행 1」(일시정지 — PC 와 같음), 고친 판 run 43376280037(fb87e43)도 52/0/1. 늦추기를 끈 Chrome 을 따로 띄워서(context-notes 「P3-B 실기기」)

### P3-C. Linux
- [x] 설계 · 구현 계획 — [p3c-plan.md](p3c-plan.md). SDK · CLI 는 그대로(PC 길), sample 에 `StandaloneLinux64` 잡. PR sample run 43387721549 11개 잡 초록(a4f15de)
- [x] Linux 샘플 빌드 · `conform` — sample run 43387721549(IL2CPP · a4f15de)을 이 맥 Docker `linux/amd64` 컨테이너(Xvfb · Mesa llvmpipe)에서 CLI 와 함께 돌려 「통과 52 · 실패 0 · 미실행 1」(일시정지 — PC 와 같음) 두 번. 첫 Mono 판(run 43381678078)은 Rosetta 위 Mono JIT 가 죽어 IL2CPP 로 바꿨다(context-notes 「P3-C 실기기」)

## P4. 드라이버
- [x] 설계 · 구현 계획(생성기) — [p4-plan.md](p4-plan.md). 언어마다 의존 없는 파일 하나, `npm run drivers` 가 「생성」 표시 줄 사이만 다시 쓴다. conform 은 다리(`conform --driver`)로 — 차례 · 기대값은 TS 한 벌, 명령은 그 언어 드라이버가 보낸다. CLI 0.11.0
- [x] Python · Java — 가짜 표준 화면(TCP · 토큰 relay) 52/0/1 · 이 맥 macOS 앱(sample run 43387721549 · 6000.0 옛 Input) `conform --driver` 「통과 52 · 실패 0 · 미실행 1」
- [x] C# · Robot — CI `drivers` 잡(run 43396730311): C# 다리 TCP · 토큰 relay 52/0/1 · Robot suite(Python 드라이버를 라이브러리로) 7줄 초록
- [x] C# · Robot 실기기 — 2026-11-14 사용자가 깔기를 맡겨 `brew install dotnet`(.NET 11 — csproj `RollForward Major` 로 net8.0 이 돈다) · `pipx install robotframework`(7.5.1). 이 맥 Unity 6000.0 macOS 앱 C# 다리 conform 「통과 52 · 실패 0 · 미실행 1」 · Robot 표준 suite 7/7, Godot 4.7.2 macOS 앱 C# 다리 47/0/6. Recorder 가 내보낸 C# · Robot 기록도 두 앱 다 통과

## P5. 인스펙터 · Recorder
- [x] 설계 · 구현 계획 — [p5-plan.md](p5-plan.md). 로컬 웹 화면 한 장 · 127.0.0.1 + 토큰 · 기록은 동작 셋 · 확인 둘(기다림 꼴) · 비밀번호 칸은 `SECRET_<칸>` 환경 변수 · CLI 0.13.0
- [x] `control-cli inspect` — 트리 · 상세(컴포넌트 → 칸 · 메서드 · 읽기) · 스크린샷(누르면 `find-at` 으로 고르기) · 누르기 · 글자 넣기 · 키. 이 맥 Unity 6000.0 · Godot 4.7.2 macOS 앱에 HTTP 길 · Chrome 손 확인(Godot)
- [x] Recorder — 단계 · assertion 기록 → TS · Python · C# · Java · Robot 테스트 — 가짜 표준 화면에 다섯 언어 다 초록(CI `drivers` run 43459774194 · 건너뜀 0), 이 맥 두 앱에 TS · Python · Java 초록
- [x] 기록 돌리기 · 마지막 연결 기억 — `replay <기록.json>`(인스펙터 「돌리기」와 같은 함수) · `open` 이 연결 칸을 `last-open.json` 에, 세션 없는 `inspect` 가 그것으로 다시 연다

## P6. Godot
- [x] 설계 · 구현 계획 — [p6-plan.md](p6-plan.md). Godot 4.5 이상(로그를 받는 `Logger` 가 4.5 부터) · 낱말 표(Node · group · 이름 붙인 layer · `[클래스.]칸` · ConfigFile · `.tscn` 이름) · conform 엔진 표
- [x] `sdk/godot/` 애드온 · instrument — GDScript autoload `ControlCli`(TCP 13100 · relay `WebSocketPeer`) · 46 명령 + rect · SDK 0.1.0. `instrument` 가 `project.godot` 를 알아보고 CLI 에 실린 애드온을 넣는다(`--ref` 없음) · CLI 0.12.0
- [x] 표준 화면 · CI export(PC · 웹) — `sample-godot/`(Unity 표준 화면과 같은 이름 · 같은 반응, Bag 칸은 `Slot0~3`). CI `godot.yml` 이 Godot 4.5.2 · 4.7.2 를 받아 xvfb 위에서 conform · 4.7.2 로 macOS 앱(ad-hoc 서명 universal) · 웹(스레드 없음) export
- [x] `conform` 초록 · 맞출 수 없는 칸 표에 적기 — CI 4.5.2 · 4.7.2(run 43402118931) · 이 맥 macOS 앱 · 이 맥 Chrome 웹(relay) 모두 「통과 47 · 실패 0 · 미실행 6」. 미실행 = TMP · UI Toolkit 줄 다섯(Godot UI 는 Control 한 벌) + 일시정지(PC · 웹은 앱을 뒤로 보낼 길 없음) — p6-plan.md 「맞출 수 없는 칸」 · README 지원 표
- [x] Android export · USB conform — CI export 잡이 미리 지은 템플릿 APK 로 디버그 APK(arm64 · 잡마다 새 debug keystore, 패키지 `com.maxihan1.controlcli.godot`)를 굽는다. run 43402867597 의 APK 를 RF9R408GKRR 에 adb 로 깔아 `open --usb` → 「통과 47 · 실패 0 · 미실행 6」(일시정지 줄은 Appium 없는 USB 라 미실행), adb 로 홈 → 다시 켜기에 `events` 가 `game.paused` · `game.resumed` 를 줬다(손 확인)

## P7. Unreal

셋으로 나눈다. P7-A macOS → P7-B Android → P7-C Windows · 러너. 설계 · 구현 계획은 [p7-plan.md](p7-plan.md).

### P7-A. macOS
- [x] 설계 · 구현 계획 — [p7-plan.md](p7-plan.md). 2026-12-23 사용자 승인
- [x] 이 맥 준비 — Xcode 27.3 · UE 5.9.0(`/Users/Shared/Epic Games/UE_5.9`, Android 옵션은 아직 없음) · Metal Toolchain
- [x] 0단계. 먼저 실측할 것 여섯 가지와 빌드 시간 — 여섯 가지 다 된다. p7-plan.md "0단계 결과"
- [x] 1단계. Server · ping · `instrument` · caps 테스트 — 이 맥 `-game` 에서 ping · 깨진 줄 · HTTP 줄 끊기 · 한 연결 300개 · 둘째 클라이언트 13102 · 끌 때 포트 닫기 확인
- [x] 2단계. 표준 화면 `sample-unreal/` · conform `UNREAL` 표 · `tools/unreal/check.sh` — 빌드 · 맵 만들기 · 화면(스크린샷) · Error 로그 없음까지 봤다. conform 은 `open` 이 `tree` 를 써서 3단계부터 돌린다
- [x] 3단계. 트리 · 찾기 · 선택자 · 화면 자리 · visible · layout — 이 맥 `-game` conform 통과 10 · 실패 0
- [x] 4단계. 칸 읽기 · 쓰기 · 호출 · static · members · search · watch · texts — 이 맥 `-game` conform 통과 24 · 실패 0. 틀린 이름 · 타입 · 경로와 구조체 안쪽 쓰기 · 엔진 함수 호출은 직접 물어 확인
- [x] 5단계. 입력 전부 — 이 맥 `-game` conform 통과 44 · 실패 0. 마우스 단추 · 패드 2번 · 스틱 음수 · 잠긴 입력칸 · 한도 넘는 값은 직접 물어 확인
- [x] 6단계. 레벨 · 시간 배율 · 저장 값 · 로그 · 알림 · 스크린샷 — 이 맥 `-game` conform 통과 56 · 실패 0 · 미실행 11(목표와 같다). `protocol.test` 는 `commands.json` 과 완전히 같은지 본다
- [x] 7단계. 패키징한 앱 `conform` "통과 56 · 실패 0 · 미실행 11" · 클라이언트 둘 · relay · 드라이버 · README — 둘째 클라이언트(13102)와 Python · Java 드라이버도 56/0/11, relay 는 55/0/12(직접 연결에서만 되는 HTTP 줄 하나 차이). Blueprint 만 쓴 프로젝트도 instrument → 패키징 → `open --pc` → `tree` 확인
- [x] PR 전 코드 리뷰 — 나온 19개를 엔진 소스로 확인해 고치고, conform 이 못 보는 Unreal 만의 경우 17개를 `tools/unreal/edges.mjs` 로 남겼다. 소스로 띄운 게임과 패키징한 앱에서 모두 통과(2026-12-23)

### P7-A 보강 (2026-12-23)
사용자가 "다른 엔진들 기능들도 모두 언리얼에 들어간거야?" · "언리얼에만 들어가야 하는 기능들은 없어?"라고 물어 비교했고, "진행해"로 시작했다. 정한 것과 확인은 context-notes "P7-A 보강"에 있다.
- [x] 칸에 안 들어가는 값을 거절한다. `set` 이 `1,000` 을 1 로, `1e3` 을 1 로, uint8 의 300 을 44 로 넣고 성공이라 답하던 것
- [x] 컴포넌트 · 위젯 클래스의 `static-get` 이 클래스 기본값을 주지 않고 실패한다
- [x] Blueprint 실행 오류(Accessed None · 0 으로 나누기)가 `errors` 에 나온다
- [x] 충돌 설정을 안 바꾼 캐릭터도, 그 캐릭터 뒤의 것도 `click` 이 된다(`find-at` 의 `under`)
- [x] 굴려 나간 줄 · 화면 밖 패널의 자리가 맞고 `visible` 이 false 다. `layout` 은 꺼진 것 · 굴려 나간 것 · 덮인 것을 세지 않는다(Unity 와 같다)
- [x] 펼친 콤보박스의 줄과 메뉴를 찾아 누른다. macOS 에서 게임 창이 뒤에 있어도 펼친 목록이 닫히지 않는다
- [x] `console`. 콘솔 명령을 실행하고 찍힌 글자를 답한다. 없는 명령은 실패
- [x] PC 게임이 죽으면 CLI 가 엔진 로그에서 이유를 찾아 알린다

### P7-A 에서 남은 것
시험용 화면으로 재현한 것이다. 쓰는 게임이 생기면 고친다.
- [ ] Actor 에 붙은 컴포넌트를 이름으로 못 짚는다(메시 여럿으로 만든 키패드 · 글자가 둘인 표지판). 화면 공간 WidgetComponent 의 버튼은 `find` 와 `find-at` 의 경로가 달라 `click` 이 실패한다. ExpandableArea 속 위젯과 볼륨 Actor 가 트리에 없다
- [ ] 게임이 멈춘 사이에 받은 명령을 버리지 않는다(10초 한도는 Unity 만). 여는 데 20초가 넘는 레벨은 `scene-load` 가 실패로 끝난다. CLI 가 `Second.umap` 처럼 적은 레벨 이름에서 `.umap` 을 떼지 못한다
- [ ] 입력. 더블클릭 이벤트가 없고, Shift 를 누른 채 `click` 에 Shift 가 안 실리고, `A+LeftShift` 는 적은 차례로 눌러 Shift 가 늦고, 여러 줄 입력의 줄바꿈이 빠지고, 스틱을 반대로 밀면 앞 방향이 남고, 커서를 숨긴 게임의 첫 `mouse-move` 가 시점을 튀게 하고, 꺼진 패널 안 입력칸에 `type` 이 된다
- [ ] `search` 가 PlayerController 에 붙은 컴포넌트를 안 본다. 스스로 누름을 받는 UserWidget 과 Event ActorOnClicked 에 `kind` · `interactable` 이 없다. CommonUI 의 `SetIsInteractionEnabled(false)` 를 못 본다. ComboBoxKey 의 고른 값이 글자로 안 나온다
- [ ] 값. `errors` 에 `time` 이 없고 ensure 하나가 여러 항목이다. 색 `[1,0,0]` 을 거절한다. 이름 없는 열거 조합은 빈 글자다. 2^53 을 넘는 정수는 반올림해 보인다. 바인딩한 ProgressBar 는 저장된 값을 준다
- [ ] 키 이름 몇 개(Exclaim · DoubleQuote · LeftParen · AltGr · LeftApple …)를 모르고, `MouseScrollUp` 이 옆 단추로 눌린다. 카메라에 걸친 물체의 `rect` 가 작다
- [ ] 에디터의 [Play] 로 돌린 게임 · 전용 서버에는 SDK 가 뜨지 않는다. 객체 안 객체의 함수(`LevelSequenceActor.SequencePlayer.GoToEndAndStop`)를 못 부른다
- [ ] `--control-cli-port=<n>` 을 엔진이 제 `port=` 인자로도 읽는다. 그렇게 띄운 클라이언트가 방을 열면(`open <맵>?listen`) 게임 접속 포트가 7777 이 아니라 n 이 되어, 다른 클라이언트가 주소만으로는 못 들어온다. SDK 가 포트를 읽은 뒤 명령줄에서 그 인자를 빼면 된다(2026-12-23 `-game` 에서 확인)

### P7-B. Android
- [ ] Android Studio · SDK 36 · NDK r27c(라이선스 동의는 사용자)
- [ ] arm64 APK → USB 폰 `conform` 실패 0

### P7-C. Windows · 러너
- [ ] UE 를 깐 Windows PC 가 정해지면 계획

## P8. GameMaker
- [ ] 설계 · 구현 계획(주소 꼴 · 라이선스 빌드)
- [ ] `sdk/gamemaker/` 확장 · instrument
- [ ] 표준 화면 · CI · HTML5 는 relay
- [ ] `conform` 초록

## P9. RPG Maker
- [ ] 설계 · 구현 계획(MZ 먼저)
- [ ] `sdk/rpgmaker/` 플러그인 · instrument
- [ ] 표준 화면 · NW.js(TCP) · 웹(relay)
- [ ] `conform` 초록

## P10. CryEngine
- [ ] 할지 말지 — 이 엔진으로 만든 실제 게임이 있나(사용자)
- [ ] 설계 · 구현 계획 · `sdk/cryengine/` · 표준 화면 · `conform`

### test_platform 다음 줄 (이 저장소에서는 고치지 않는다)
- L1 · L2 — `texts(since)` · `watch(target, prop)` · `watchStatic(prop)` · `changes(since)`(꼴은 control_cli `src/game.ts` 의 `GameTexts` · `GameChanges`). `watch` 는 Ran 줄이 있어 kit 에 없으면 케이스에서 안 돈다. 케이스 증적에 `game-changes.txt`(시작 때 `changes()` 의 `last` 뒤, 줄마다 `target prop before → value`)를 남기는 안
- 단계마다 새 명령의 `game.*` 함수를 kit(`packages/kit/src/runtime/game.ts`)에 같은 이름으로 더한다 — 안 그러면 `Ran:` 줄이 케이스에서 안 돈다
- P3-A — 팜 화면에 relay 연결 표시(`GET /games` 꼴 · key `<앱>@<기기 id 앞 8자>`). kit `game.*` 은 그대로(명령 꼴이 같다) — 라이브러리로 붙을 때는 `relayLink(url, headers, key)`
- P2-D — `logs(since)` · `events(since)` · `sdkLog(on)`(꼴은 control_cli `src/game.ts` 의 `GameLogs` · `GameEvents`). 게임 증적 `game-errors.txt` 는 `e.time` 대신 `e.occurredAt ?? e.time` 으로 옮긴다(SDK 0.7.0 이 둘 다 준다 — `time` 은 나중에 뗀다). 같은 자리에 `game-logs.txt`(`logs(since)` — Warning 까지, 케이스 실패 때 앞뒤 사정) · 알림 줄을 남기는 안. 증적 머리의 「들고 있는 수(200)」는 logs 면 500
- P2-C — `touchDown` · `touchMove` · `touchUp` · `swipe` · `longPress` · `mouseMove` · `scroll` · `keyDown` · `keyUp` · `tilt` · `pointer` · `resetInput`, `click` · `tap` 의 `{ count?, interval? }` · `drag` 의 `{ via?, duration? }` · `key` 의 `{ duration?, power? }` · `key` 의 `A+LeftShift`(꼴은 control_cli `src/game.ts`). `at` 은 주소 글자 또는 `{x, y}`, 시간은 초. 모두 SDK 한 명령이라 되풀이는 없다
- P2-B — `findAll` · `findAt` · `parent` · `waitForProp` · `components` · `members` · `setText`, `find` · `get` · `set` · `callMethod` · `click` · `drag` 의 마지막 옵션 `{ inactive?, camera? }`, `screenshot(format)`(꼴은 control_cli `src/game.ts`). `parent` · `waitForProp` 은 바깥 되풀이라 kit 에도 같은 되풀이가 든다. 선택자는 SDK 가 풀어 kit 은 글자를 그대로 넘긴다
- P2-A — `callMethod` · `set` · `callStatic` · `getStatic` · `setStatic` · `pref` · `setPref` · `deletePref` · `clearPrefs` · `timeScale` · `setTimeScale` · `scenes` · `loadScene` · `unloadScene` · `waitForScene`(꼴은 control_cli `src/game.ts`). `loadScene` · `unloadScene` · `waitForScene` 은 `scenes` 를 되풀이하는 바깥 기다리기라 kit 에도 같은 되풀이가 든다

## L1. 화면 글자 기록
- [x] 설계 · 구현 계획([l1-plan.md](l1-plan.md)). 글자가 뜨거나 바뀔 때마다 번호를 붙여 두고 번호 뒤만 준다(`logs` 형태)
- [x] Unity · Godot SDK · CLI · `protocol/commands.json`(드라이버는 `npm run drivers`) — 명령 `texts`, Unity SDK 0.15.0 · Godot SDK 0.3.0 · CLI 0.20.0
- [x] `conform` 초록(CI · 실기기) · README 지원 표 — CI Windows 60/0/1 · Godot 4.5.2 · 4.7.2 51/0/10 · sample 빌드 11개 · 이 맥 macOS 앱(CI 빌드 6000.0 · 옛 Input) 56/0/5. README 는 명령 표 셋(CLI · MCP · SDK 정본)

## L2. 값 변경 감시
- [x] 설계 · 구현 계획([l2-plan.md](l2-plan.md)). `watch` 로 등록한 칸(`get` · `static-get` 주소)을 매 프레임 읽고 바뀌면 `before → value` 한 줄씩 남긴다(`logs` 형태 · 명령 `changes`)
- [x] Unity · Godot SDK · CLI · `protocol/commands.json`(드라이버는 `npm run drivers`) — Unity SDK 0.16.0 · Godot SDK 0.4.0 · CLI 0.21.0
- [x] `conform` 초록(CI · 실기기) · README 지원 표 — CI Windows 61/0/1 · Godot 4.5.2 · 4.7.2 52/0/10 · sample 빌드 11개 · 이 맥 macOS 앱(6000.3 직접 빌드 · Input System) 61/0/1. README 는 명령 표 셋(CLI · MCP · SDK 정본)

## L3. 딕셔너리 키 읽기
- [x] 설계 · 구현 계획([l3-plan.md](l3-plan.md)). `stats["STR"]` 은 글자 키, 사전의 `[n]` 은 정수 키, 기능 이름 `keys`
- [x] Unity `Props.cs` · Godot 애드온 경로 해석 · `protocol/commands.json` caps — Unity SDK 0.17.0 · Godot SDK 0.5.0 · CLI 0.22.0
- [x] `conform` 초록(CI · 실기기) · README 지원 표 — CI Windows 62/0/1 · Godot 4.5.2 · 4.7.2 53/0/10 · sample 빌드 11개 · 이 맥 macOS 앱(CI 빌드 6000.0 · 옛 Input) 58/0/5. README 는 `get` 두 줄(CLI · SDK 정본) · `ping` caps

## L4. 클라이언트마다 다른 포트
- [x] 설계 · 구현 계획([l4-plan.md](l4-plan.md)). 실행 인자 `--control-cli-port=<n>` 으로 포트를 받는다. Device VISION PC 에이전트(`Devicefarm` `packages/pc-agent`)에 넘길 것은 l4-plan.md 마지막 절
- [x] Unity · Godot SDK · CLI 연결 주소. Unity SDK 0.18.0 · Godot SDK 0.6.0 · CLI 0.23.0. `open --pc --app --port` 가 게임을 그 인자로 띄우고, relay key 는 13100 이 아닌 포트면 `:<포트>` 가 붙는다
- [x] `conform` 초록(CI · 실기기 · 한 PC 에 클라이언트 둘) · README. CI Windows 첫째 · 둘째(13102) 모두 62/0/1 · Godot 4.5.2 · 4.7.2 첫째 · 둘째 모두 53/0/10 · 이 맥 macOS 앱(CI 빌드 6000.0 · 옛 Input) 13100 · 13102 둘 다 58/0/5. README 는 PC 절 "한 PC 에 클라이언트 여럿"

## L5. 값 검색
- [x] 설계 · 구현 계획([l5-plan.md](l5-plan.md)). 명령 `search {value, next?}`. 값으로 칸을 고르고 `next` 로 다음 값인 것만 남긴다(이름 난독화 대안)
- [x] Unity · Godot SDK · CLI · `protocol/commands.json`(드라이버는 `npm run drivers`). Unity SDK 0.19.0 · Godot SDK 0.7.0 · CLI 0.24.0
- [x] `conform` 초록(CI · 실기기) · README 지원 표. CI Windows 첫째 · 둘째 63/0/1 · Godot 4.5.2 · 4.7.2 첫째 · 둘째 54/0/10 · sample 빌드 11개 · 이 맥 macOS 앱(CI 빌드 6000.0 · 옛 Input) 59/0/5. README 는 명령 표 셋(CLI · MCP · SDK 정본)

## M1. 멀티 플레이 조작
2026-12-11 사용자 "4인 P + 다중 디바이스 컨트롤 지원 · PC 뿐만 아니라 모바일도". 요청은 test_platform fun QA(맵마다 1P~4P 클리어 작전을 실제 플레이로 재현).
- [x] 설계 · 구현 계획([m1-plan.md](m1-plan.md)). 가상 패드 번호 1~4(`pad` · `key` · `key-down` · `key-up` 의 `pad`, caps `multipad`) · hold 기록을 세션마다(`held-<세션>` · `ticket-<세션>`) · `release --all`
- [x] Unity · Godot SDK · CLI · `protocol/commands.json`(드라이버는 `npm run drivers`). Unity SDK 0.21.0 · Godot SDK 0.8.0 · CLI 0.29.0
- [x] `conform` 초록(CI · 이 맥) · README. CI Windows 첫째 · 둘째 65/0/1 · Godot 4.5.2 · 4.7.2 첫째 · 둘째 54/0/12(패드 번호 줄은 `pad` 가 없어 미실행) · sample 빌드 10개. 이 맥 macOS 앱(CI 빌드 6000.0 · Input System) 65/0/1, 패드 4개(xbox · ps5 · switch · generic)가 장치 4개로 보이고 패드마다 아래 단추가 1000 · 0010 · 0001 · 1111 로 갔다. README 는 "여러 디바이스" 절 · "가상 패드" 로컬 멀티 · 명령 표
- [x] VISION 실물(폰 한 대). `-s=p2 hold` 가 폰을 잡아 `held-p2` · `ticket-p2` 를 남기고, 그때 `-s=host hold --pc` 는 pc-pc1 사용 중이라 409 · 종료 코드 3 으로 거절되며 p2 기록은 그대로였다. `release --all` 이 p2 를 놓고 기록을 지웠다. PC + 폰 동시 확인은 test_platform 세션에 맡겼다(사용자 "확인은 메인세션에 맡기자", 맨 끝 남은 일)

## 전체 리뷰 (2026-12-21)
2026-12-21 사용자 "전체 코드 리뷰 먼저 하고 누락된 항목이나 추가 구현할 항목이 있는지 살펴보고 구현 진행하자". 번호 없는 머리라 다음 단계로 고르지 않는다. PR #70 · CLI 0.30.0 · Unity SDK 0.22.0 · Godot SDK 0.9.0. 재현으로 확인한 것만 고쳤고, 고른 이유와 확인은 context-notes "전체 리뷰"에 있다.
- [x] relay 가 형태가 틀린 hello(`hello null` · `deviceId` 가 숫자)에 죽지 않고 그 연결만 끊는다
- [x] 토큰 없는 relay 가 이 컴퓨터 브라우저에서 연 사이트의 요청을 받지 않는다(`Origin` 이 붙었거나 `Host` 가 `127.0.0.1` · `localhost` 가 아니면 거절)
- [x] SDK 포트가 `{` 로 시작하지 않는 줄에 답 없이 끊는다(Unity `ControlServer.Serve` · Godot `_poll_tcp`). 브라우저가 보낸 HTTP 요청의 본문 줄이 명령으로 읽히던 것이다. conform 에 이 컴퓨터 PC 세션에서 도는 줄 하나를 더해 표준 화면이 67줄이다
- [x] 장면을 경로(`Assets/Scenes/Shop.unity` · `res://shop.tscn`)로 열어도 `loadScene` · `waitForScene` 이 끝난다
- [x] `hold --pc` 가 환경값 `PLATFORM_DEVICE_UDID` 의 폰보다 먼저다
- [x] `crawl --exclude` 정규식의 g · y flag 를 뗀다(제외한 버튼이 번갈아 눌렸다)
- [x] `open --relay` 가 게임을 못 고른 채 남긴 세션은 명령을 거절한다(이 컴퓨터 13100 포트로 가던 것)
- [x] 세션 이름 `session` 이 `held-session`(기본 세션의 PC 녹화 기록)을 자기 할당 기록으로 읽지 않는다
- [x] `timescale-set` · `tap` · `find-at` · `click --at` 이 빈 글자를 0 으로 읽지 않는다
- [x] 팜 · relay 에 닿지 못하면 `fetch failed` 대신 주소를, 한도를 넘기면 몇 초였는지 알린다(`link.ts` `fetchError`)
- [x] `instrument` 가 프로젝트 안에 넣은 SDK 자신의 asmdef(`ControlCli.*`)는 건너뛴다
- [x] Python 드라이버가 Robot 의 글자 인자(`count=2` · `inactive=true`)를 수 · 참거짓으로 보낸다(`npm run drivers` 가 type hint 를 붙인다)
- [x] Recorder 내보내기가 CR(TS) · `#` · `=`(Robot)을 감싼다
- [x] Unity `Props.TypeNamed` 이 찾은 타입을 들고 있는다(짧은 이름 static `watch` 가 매 프레임 모든 어셈블리를 훑던 것)
- [x] `control-cli --help` · `-h` · `--version`, 라이브러리 입구의 타입 export, README 설치 tag(판과 같은지 `cli.test` 가 본다) · 지원 표, 올라가 있던 `.pyc` 추적 해제
- [x] `conform` 초록(CI · 이 맥). CI Windows 첫째 · 둘째 66/0/1 · Godot 4.5.2 · 4.7.2 첫째 · 둘째 55/0/12 · sample 빌드 10개(run 50718545517). 이 맥 macOS 앱은 Unity(CI 빌드 6000.0 · 옛 Input) 61/0/6 · Godot 4.7.2 55/0/12. 고치기 전 빌드는 HTTP 줄만 실패한다(Unity SDK 0.21.0 60/1/6 · Godot SDK 0.8.0 54/1/12)

## 남은 일
번호 없는 머리라 다음 단계로 고르지 않는다.
- [ ] 이 맥에서 Unity 6000.3.10f1 로 직접 구운 샘플(옛 Input)이 옛 Input 탐침 줄 8개(TouchText · InputText)에서 실패한다. main SDK 0.14.0 으로 구워도 같고, CI 가 구운 6000.0 빌드는 통과한다. 굽는 법(console checklist "이 맥에서 굽는 법")의 차이를 찾는다 (PR #58 남은 것). L2 때 같은 6000.3.10f1 로 Input System(`-activeInputHandler 1` · inputsystem 1.18.0)으로 구운 샘플은 이 8줄까지 61/0/1 통과했다. 옛 Input 빌드에서만 생긴다
- [ ] relay 를 구운 빌드로 한 PC 에 클라이언트 둘을 띄워 relay key 가 `<앱>@<id>` · `<앱>@<id>:13102` 로 나뉘는지 실측한다. 지금은 relay 테스트(가짜 게임 hello 의 `port`)로만 봤다 (PR #61 남은 것)
- [ ] 암호화 정수 타입(핵 방지용)을 쓰는 실제 빌드에서 `get` · `search` 가 값을 읽는지 확인한다. plan.md 6절 끝 "실제 빌드로 확인만" 이 L1~L5 어느 PR 에도 없었다 (PR #62 남은 것). 코드로 미리 본 것(2026-12-21 · PR #70). `get` 은 그 타입이 `ToString()` 으로 값을 돌려주면 글자로 읽힌다(`Props.Value` 는 모르는 타입을 `ToString()` 글자로 준다). `search` 는 struct 안의 필드(암호화된 값)만 훑고 struct 자체의 값과는 비교하지 않아 못 찾을 것이다(`Search.See`). 실제 빌드에서 그렇게 나오면 `See` 가 게임 타입 객체의 `Props.Value` 를 찾는 글자와 비교하게 고친다
- [ ] Godot class_name 스크립트의 static 변수는 `search` 가 보지 않는다(autoload 는 본다). 요청이 오면 더한다 (PR #62 남은 것)
- [x] CWX-F3-01 PC 게임 화면 UI 점검 켜기 · 끄기(test_platform 계획 `~/.claude/plans/compat-windows-plan.md` · Devicefarm 안내서 15절 · ADR-070). `src/vision.ts` `pcUiCheckOn` · `pcUiCheckOff` 와 CLI `ui-check on|off`, `v0.26.0`. 실물 PC 확인은 VISION 배포 뒤 test_platform CWX-F7-01 몫이다
- [x] 창 훑기가 화면이 아닌 것을 창으로 적던 것 두 가지(Cats Go! PC 커버리지 34화면 중 6화면, test_platform PR #1311 뒤). 글자도 버튼도 없는 새 오브젝트는 창이 아니고, 장면이 바뀌면 `scene:<새 장면>` 한 줄로 남긴다. `src/crawl.ts`, `v0.27.0`. test_platform 변환기(`scripts/authoring-game-crawl.ts` `창목록`)가 그 줄의 장면으로 키를 지어야 한다
- [ ] 창 훑기가 새 장면 안 버튼은 누르지 않는다. 장면이 여럿인 게임에서 둘째 장면의 창도 모아야 하면 그 장면에서 crawl 을 다시 부르거나 crawl 이 장면마다 한 단계 더 들어가게 한다 (v0.27.0 남은 것)
- [x] CVR-F2-01 게임 SDK `tree` 노드 `visible`(test_platform 진행판 `docs/wbs.md` · 정본 `docs/spec/도메인/호환성.md` §7 · §3.13 결정 19). Unity `Tree.cs` 가 노드마다 `visible` 을 싣고(CanvasGroup 투명도 곱 0.01 이하 · 그리는 Canvas 꺼짐 · 화면과 안 겹침 · 크기 0 이면 false) conform 이 샘플 `FadedPanel` · `AwayPanel` 로 본다. CI Windows 첫째 · 둘째 64/0/1 · Godot 4.5.2 · 4.7.2 · sample 빌드 10개 · 이 맥 macOS 앱(CI 빌드 6000.0 · 옛 Input) 60/0/5. PR #66 · `v0.28.0`(CLI 0.28.0 · Unity SDK 0.20.0). Device VISION 이 읽는 것은 CVR-F2-02 몫이다
- [x] VISION 에서 PC 1대 + 폰 1대를 두 세션으로 같이 잡아 조작하고 `release --all` 로 함께 놓는다 (PR #67 남은 것). 2026-12-11 test_platform FQS 세션이 control-cli 0.29.0 으로 확인했다. `-s=host hold --pc` 는 pc-pc1, `-s=p2 hold` 는 R3CR10TCVCD 를 잡아 기록이 `held-host` · `held-p2` · `ticket-host` · `ticket-p2` · `recording-host` 로 나뉘었다. `-s=host open --app "Cats Go"` 는 SDK 0.21.0(CAT 빌드 78, Runtime DLL 교체)이고 caps 에 `multipad`, 가상 패드 1~4 를 만들었다. `release --all` 은 "2개 놓음" 과 세션마다 한 줄을 내고 기록 파일을 다 지웠다
- [ ] Godot 가상 패드 번호는 조이패드 이벤트의 `device` 로만 나눈다. `Input.get_connected_joypads()` 로 자리를 정하는 Godot 게임은 못 나눈다. 요청이 오면 본다 (PR #67 남은 것)
- [ ] Godot SDK `tree` 에는 `visible` 이 없다. 명세 대상이 Unity 라서다. Godot PC 게임을 호환성 점검에 쓰게 되면 더한다 (PR #66 남은 것)
- [ ] 이미 디바이스를 잡은 세션에서 `hold` 를 다시 부르면 할당 기록 · 번호표를 새 디바이스 것으로 덮어써 앞 디바이스를 놓을 방법이 없어진다(`release --udid` 는 번호표 없이 보낸다). 잡은 시간이 끝날 때까지 팜에서 빠진다. 거절할지 앞 것을 먼저 놓을지는 test_platform 의 hold 흐름(끝난 기록을 남긴 채 다시 잡는지)을 보고 정한다 (PR #70 리뷰에서 나온 것)
- [ ] 세션 없이 `inspect` 를 부르면 다시 여는 `open` 이 환경값 `PLATFORM_APP` 을 읽어 팜 · USB 에서 앱을 다시 깐다. last-open 에 앱을 안 적는 취지(켜진 게임에 붙기만)와 다르다. 팜은 깔지 않고 붙을 방법이 없어 안내 문구부터 정해야 한다 (PR #70 리뷰에서 나온 것)
- [ ] 화면 전체를 덮는 터치 panel(raycastTarget 이 켜진 투명 Image)이 있는 게임에서는 `click` 이 "덮고 있습니다"로 실패해 월드 오브젝트를 못 누른다. 게임이 `Input` 과 자체 raycast 로 그 터치를 받아도 그렇다. 지금은 `touch-down` · `touch-up` 이나 `find` 의 x · y 로 `tap` 을 쓴다. `click` 에 확인을 건너뛰는 옵션을 둘지는 kit 의 `game.click` 과 같이 정한다 (PR #70 리뷰에서 나온 것)
- [ ] relay 가 받는 frame 길이에 상한이 없다. 게임 쪽 연결은 토큰 없이 받아서 큰 길이를 적은 frame 으로 relay 의 메모리를 채울 수 있다. 스크린샷 답(수 MB)보다 넉넉한 상한을 정해 넘으면 끊는다 (PR #70 리뷰에서 나온 것)
