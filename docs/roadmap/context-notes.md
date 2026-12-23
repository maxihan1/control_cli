# AltTester 기능 전부 + 여러 엔진 — 결정 기록

일하면서 정한 것과 까닭을 붙여 쓴다. 지도는 [plan.md](plan.md), 할 일은 [checklist.md](checklist.md).

## 2026-11-03 — 범위 (사용자)

- 사용자 「alttester 에서 제공하는 기능 모두 넣고 추가로 앞서 얘기한 엔진이 적용되길 바래」 — 앞서 얘기한 엔진은 Unity 넓히기 범위 질문 때의 목록(Unreal · Unity · Godot · GameMaker · CryEngine · RPG Maker, [docs/unity/context-notes.md](../unity/context-notes.md) 「범위」)
- 그 전 질문 — 「alttester 대비 몇 프로」 → 명령 기준 22.5/68(약 33%), 핵심 QA 흐름(찾기 · 기다리기 · 누르기 · 끌기 · 글자 · 읽기 · 속성 · 키 · 스크린샷)은 약 90%. 셈은 plan.md 1절 표
- 한 설계로는 너무 크다(엔진 여섯 · 드라이버 넷 · GUI 도구). 로드맵 하나 + 단계(P0~P10)마다 설계 · 구현 계획 · PR 로 나눴다

## 2026-11-03 — 확인한 사실

- AltTester 명령 목록(설정 5개를 뺀 68개) — [commands](https://alttester.com/docs/sdk/latest/pages/commands.html). UI Toolkit 명령(`GetVisualElementProperty` 등)은 유료판(non-GPL)만
- AltTester Desktop — 인스펙터 · 메서드 보기 · 선택자 검색 · 장면 · 게임 속도 · 키보드/마우스/터치/조이스틱 입력 · Recorder(assertion) · C#/Python/Java/Robot 테스트 생성 · 기록 돌리기 · AltTester Server(로컬 · 원격) · AI 확장(CLI · skills · MCP) · batch mode. 엔진은 Unity · Unreal — [overview](https://alttester.com/docs/desktop/latest/pages/overview.html)
- CryEngine 공개판은 5.7.1 LTS(2022-05-19)에서 멈췄다. 라이선스 고객 지원은 이어진다고 Crytek 이 말했다 — P10 을 「실제 게임이 있을 때만」으로 둔 까닭
- GameMaker `network_create_server` 는 TCP · UDP · WebSocket 을 받지만 HTML5 는 서버를 못 연다(브라우저 제한) — [Networking](https://manual.gamemaker.io/lts/en/GameMaker_Language/GML_Reference/Networking/Networking.htm). 브라우저 빌드 전부(Unity WebGL · Godot 웹 · RPG Maker 웹)에 같은 문제라 게임이 밖으로 WebSocket 을 거는 중계(P3)를 엔진 공통으로 둔다

## 2026-11-03 — 구조 결정 (로드맵 초안, 사용자 검토 전)

- 통신 꼴은 엔진과 무관한 한 벌 — CLI · 드라이버 · test_platform kit 은 엔진을 모른다. 엔진이 못 하는 명령은 `ping` 의 `caps` 로 미리 알린다. 까닭 — 엔진 여섯 × 드라이버 다섯을 곱하지 않고 더하게 한다
- 명령 정의는 `protocol/commands.json` 한 곳 — 적합성 검사 · 드라이버 생성 · README 표가 같은 곳을 본다
- 「모든 엔진에 적용」의 증거는 엔진마다 같은 표준 화면 + `control-cli conform`. 이번 세션 손 실측(loop 스크립트)을 명령으로 굳힌다
- Unity 를 먼저 AltTester 와 똑같이(P2) — 고객 게임이 Unity 고, 다른 엔진이 따라올 기준 구현이 된다. 둘째 엔진은 Godot(열린 소스 · headless CI · 동적 reflection)

## 2026-11-03 — MCP · 인스펙터 모양 (사용자 확인)

- MCP 서버도 만든다(사용자 「mcp 도 추가해서 만든다는 말이지?」 → 예). `control-cli mcp` — stdio MCP 서버가 CLI 의 `Game` 위에 얇게 앉아 `click` · `type` · `snapshot` · `get` … 을 도구로 내준다. 셸이 없는 AI 클라이언트(Claude Desktop · claude.ai)도 게임을 조작하고, 도구 인자 꼴이 정해져 AI 가 덜 틀린다
- 인스펙터는 `control-cli inspect` — 로컬 웹 화면(설치 없음 · 스크린샷을 보이기 쉬움). 터미널 UI 는 스크린샷을 못 보이고 데스크톱 앱(Electron)은 무거워 뺐다
- MCP 도구 목록은 `protocol/commands.json` 에서 만든다 — 단계마다 늘어나는 명령이 MCP 에도 저절로 들어온다

## 2026-11-03 — 차례 바꿈 · 번호 다시 매김 (사용자)

- 사용자 「p3 에서 p7 일 가장 나중에 하는게 맞는거 같다」 — 엔진(Godot · Unreal · GameMaker · RPG Maker · CryEngine)을 맨 뒤로. 까닭 — 그때는 통신 꼴 · MCP · 드라이버 · 인스펙터가 다 서 있어 엔진 SDK 만 만들면 도구가 따라온다
- MCP 는 P5(인스펙터)에서 떼어 P0 바로 뒤 P1 로 — 1일로 싸고 도구 목록이 `protocol/commands.json` 에서 따라온다. 사용자가 이 칸은 따로 답하지 않아 제안대로 두었다(되돌리기 쉬움)
- 번호를 차례대로 다시 매겼다 — 옛 P1-A~D → P2-A~D · P2 → P3 · P8 → P4 · P9 → P5 · P3~P7 → P6~P10. 이 문서의 앞 절도 새 번호로 고쳤다

## 2026-11-03 — 순차와 병행 (사용자)

- 사용자 「p0 ~ p2 까지 순차 진행하고 나머지는 병행해서 작업 진행 할 수 있지?」 → 된다. P0~P2 가 통신 꼴 · `conform` · 표준 화면 · Unity 기준 구현을 굳히면 P3~P10 은 서로 거의 안 엮인다(엔진끼리 무관 · 엔진 웹 빌드만 P3 relay 뒤 · Recorder 의 TS 밖 출력만 P4 뒤)
- 조건 — P2 가 main 에 합쳐진 뒤 시작(그 전에 Unity U-stack #5~#13 도). 통신 꼴 바꿈은 작은 PR 로 main 에 먼저. 트랙마다 세션 · worktree · 팜 폰 하나
- 한꺼번에가 아니라 세 트랙씩 묶음을 권했다 — 병목이 코드가 아니라 PR 검토 · 팜 폰 둘 · Unreal 러너 · GameMaker/RPG Maker 라이선스라서

## 2026-11-03 — P0 끝 (팜 RF9R408GKRR · sample run 41642343858 · 커밋 07062ec)

- 경로 — Unity SDK 는 `sdk/unity/`(c6a60c1). UPM 주소는 `?path=/sdk/unity`, 엔진이 늘면 `sdk/<엔진>/`. 워크플로 `paths: ['sdk/**']` 는 그대로 받는다
- protocol 2 — `ping` 이 `engine` · `engineVersion` · `sdkVersion` · `protocol` · `caps` 를 준다(SDK · CLI 판 0.3.0). 명령 이름은 `protocol/commands.json` 한 곳, Unity 쪽 `Caps` 배열과 `SdkVersion` 은 `src/protocol.test.ts` 가 글로 읽어 대조한다(C# 을 돌리지 않고 잡는다). npm 패키지에 `protocol/` 을 싣는다
- caps 미리 거절 — `open` 이 받은 caps 를 세션 파일에 적고, `Game` 이 caps 밖 명령을 보내기 전에 「이 게임의 SDK 는 X 를 못 합니다」로 던진다. 옛 SDK(caps 없음)는 다 보낸다 — 0.2.0 게임도 그대로 쓴다
- conform 16줄 — tree · find · type 셋(uGUI · TMP · UI Toolkit) · 로그인 셋 · drag · 큐브 · 키 · get · tap · layout · screenshot · errors. 누른 횟수는 안 보고 글자가 들어 있는지만 봐 같은 세션에서 다시 돌려도 맞다. caps 에 없는 명령 줄은 「건너뜀」, 실패가 있으면 종료 코드 1
- 실기기 결과 — APK 넷(6000.0 옛 Input · 6000.0 Input System · 2022.3 둘 다 · 2021.3 옛 Input) 모두 「통과 16 · 실패 0 · 건너뜀 0」. `open` 줄에 「· unity <판> · SDK 0.3.0」이 나와 새 ping 이 실기기에서도 온다. uGUI `type` 이 이제 `qauser01`(2db810e 고침이 들어간 첫 conform). 전체 화면 안내 창은 안 떴다(패키지 이름으로 기억 — 「두 번째 실기기 시험」 그대로)
- CI 에서 새로 안 것 — 6000.0 옛 Input Android 잡이 Gradle 단계에서 Maven Central 의 POM(`commons-io:2.16.1` · `asm:9.8` · `kotlin-stdlib:2.2.10` …)을 「Could not find」로 4분 넘게 못 받아 빨강. 저장소 쪽 문제라 `gh run rerun --failed` 한 번에 초록. 같은 Unity 판 Input System 잡은 바로 다음 차례에 같은 run 에서 초록이었다
- 이 맥 macOS 앱도 「통과 16 · 실패 0 · 건너뜀 0」(2026-11-04 04:48, run 41642343858 의 StandaloneOSX · 세로 창 540×1200 · `close` 가 게임을 끔). 처음엔 pmset 마지막 기록이 「Display is turned off」(11-03 19:43)라 미뤘으나, 사용자는 맥이 켜져 있다고 했다 — `system_profiler SPDisplaysDataType` 은 두 화면 모두 「Display Asleep: Yes」. **`caffeinate -u -t 3`(사용자 활동 신호)로 화면을 깨우면 pmset 에 바로 「Display is turned on」이 찍히고, `caffeinate -d` 를 걸어 둔 채 돌리면 Metal 멈춤 없이 끝난다** — 화면이 잠들었다고 macOS 시험을 건너뛸 까닭이 없다
- 계획과 다르게 한 것 — ① Task 1 확인 때 앞 작업자가 남긴 Task 2 실패 테스트(`src/protocol.test.ts`)가 build 를 막아 잠깐 치우고 돌렸다 ② roadmap PR 본문은 `origin/roadmap` 의 plan.md 에 attribution 을 붙였다 ③ `package-lock.json` 판은 0.0.1 그대로(0.2.0 때도 안 올렸다 — 계획대로 package.json 둘만)

## 2026-11-04 — P0 코드 리뷰 (PR #15, /code-review · 후보 15개)

- 고침 — ① caps 는 ping 마다 새로 적는다(게임을 새 SDK 로 다시 띄워도 `ping` · `conform` 이 세션 caps 를 고친다) · 게임이 보낸 caps 가 글자 배열이 아니면 믿지 않고 다 보낸다(글자 하나면 `includes` 가 일부로 맞춘다) · `open` 이 caps 를 바로 저장(176f89d) ② conform 을 다시 돌리면 앞 판 상태 글자 · Item 자리가 남아 누르기 · 끌기가 안 먹어도 통과했다 — 누르기 전 글자와 달라져야 통과, Item 이 이미 Slot[3] 이면 Slot[2] 로 옮긴다. 줄마다 쓰는 명령 전부(`click` + `find` …)를 caps 와 견준다 · get 실패 글에 받은 값(7e39ba2). 이 맥 앱에서 한 세션 두 판 모두 16/16 ③ `protocol.test` 를 sdk-compile meta 잡에서 돌리고 SDK ping 의 `protocol` 숫자도 commands.json 과 대조, 테스트 안의 명령 목록 사본은 겹침 검사로 바꿈(d18a681) ④ `PingReply` 를 라이브러리 입구에서 export
- 안 고침 — errors 를 conform 시작 뒤만 보자는 안: 표준 화면이 켜질 때 낸 에러도 적합성 실패가 맞다. 팜 screenshot 을 Appium 으로 돌리자는 안: conform 은 SDK screenshot 명령 자체를 본다(팜 SM-A325N 에서 통과). 가짜 drag 의 `to` 없음 · 일부만 v2 인 ping 의 `undefined` 글: 그런 입력이 없다
- 미룸 — `instrument` 기본 ref `main` × `?path=/sdk/unity`. `roadmap` 에 합치는 데는 상관없고, main 에 합칠 때 옛 CLI(`?path=/sdk#main`)와 새 CLI 가 엇갈린다. 기본 ref 를 CLI 판 tag 로 두면 CLI 와 SDK 경로가 늘 맞는다(그 tag 를 먼저 찍어야 한다) — checklist 맨 위

## 2026-11-04 — P1 설계 ([p1-plan.md](p1-plan.md))

- 브랜치 — 체크리스트의 「`p1` 을 `p0` 위에 · PR 은 `p0` 로」는 P0 가 PR #15 로 `roadmap` 에 합쳐져(e1bdb6b) 낡았다. `p1` 은 `origin/roadmap` 에서, PR 은 `roadmap` 으로(사용자)
- MCP 를 손으로 쓴다 — 쓰는 메서드가 `initialize` · `ping` · `tools/list` · `tools/call` 넷이고 답은 글 · 그림뿐이다. `@modelcontextprotocol/sdk` 는 zod · express 를 끌고 온다(지금 런타임 dependency 0). 판은 2025-11-25 를 앞에 두고 2024-11-05 까지 받는다 — 쓰는 꼴이 그 사이 안 바뀌었다
- 도구 = commands.json 명령 12개 + 세션 도구 4개(`hold` · `open` · `close` · `release`). 세션 도구는 「셸이 없는 AI 클라이언트도 게임을 조작」(「MCP · 인스펙터 모양」)을 지키려고 넣었다 — 없으면 Desktop 사용자가 터미널에서 폰을 잡고 열어야 한다. 세션 도구는 CLI `run()` 을 그대로 부르고, 게임 도구는 세션 파일의 게임에 `{cmd, ...인자}` 를 `Game.call` 로 보낸다(새 명령이 도구로 저절로 들어온다)
- MCP 세션 파일은 `~/.control-cli/` — Claude Desktop 은 MCP 서버를 cwd `/`(macOS 에서 쓸 수 없다)에서 띄운다. 셸 CLI 의 `./.control-cli/` 와 따로 두는 값을 치렀다(README 에 적음)
- 뺀 것 — `snapshot` ref · `Ran:` 줄 · `wait` · `text` · `conform` · `crawl` · `instrument`. ref · Ran 은 셸 CLI 의 케이스 쓰기 몫이고 `wait` · `text` 는 `find` 로 된다
- 끝 기준을 재는 법 — MCP 클라이언트가 `conform` 의 `Game` 을 MCP 링크(`tools/call` 하나 = 명령 하나)로 돌린다. 「conform 차례를 MCP 도구로」가 같은 16줄 · 같은 통과 수로 잰다. 테스트는 `dist/main.js mcp` 를 진짜로 띄워 stdio 로 부른다
- CI — CLI 테스트는 지금 CI 에서 안 돈다. 도구 목록 ↔ commands.json 은 `protocol.test` 와 같은 계약이라 sdk-compile meta 잡에 `mcp.test` 를 더한다

## 2026-11-04 — P1 실기기 (MCP 도구로 conform · sample run 41642343858 · 커밋 f7719f6)

- 재는 법 — 저장소 밖 스크립트가 `dist/main.js -s p1mcp mcp` 를 AI 앱처럼 띄워 `initialize`(MCP 2025-06-18) → `tools/list`(16개) → 세션 도구 → `conform` 의 `Game` 을 MCP 링크(`tools/call` 하나 = 명령 하나)로 → `screenshot` → `close` → `release`. 세션 파일은 진짜 `~/.control-cli/`(시험 뒤 지움 — 처음엔 폴더가 없었다)
- 이 맥 macOS 앱(StandaloneOSX · 세로 창 540×1200) — `open {via: "pc", app}` 뒤 「통과 16 · 실패 0 · 건너뜀 0」(05:54). MCP 스크린샷은 진짜 화면(JPEG 그림 · 로그인 글 · 큐브 · touch 10,10)
- 팜 RF9R408GKRR(6000.0 Input System APK) — `hold {udid}` → `open {app: 로컬 APK 경로}` → 「통과 16 · 실패 0 · 건너뜀 0」 → `close` → `release`(05:56). 팜 기기 목록에서 그 폰은 「IDLE · ready」. P0 에서 APK 넷이 같은 SDK · 같은 conform 으로 초록이었고 MCP 층은 APK 를 가리지 않아 하나만 돌렸다
- 진짜 MCP 클라이언트 — Claude Code headless(`claude -p --strict-mcp-config --mcp-config …`)가 손으로 쓴 서버에 붙었다(`status: connected`, 도구 16개). 말로 시킨 open → tree → type → click → find → screenshot → close 를 다 부르고 스크린샷 그림을 읽어 「touch 135,815」라고 답했다. 같은 날 Claude Code headless 에 conform 8단계를 말로만 시키니 도구 27번 · 91초에 다 ✓(도구 설명만 보고 글자는 `get Text.text` 로 읽고 끌기 전 빈 칸을 `find` 로 찾았다)
- **잠금 화면은 `caffeinate -d` 를 무시한다** — 첫 macOS 시도에서 `-u -t 3` 으로 깨우고 `-d -t 900` 을 걸었는데 13초 뒤(05:52:33) 다시 꺼져 open 뒤 스크린샷 · ping 이 「게임이 10초 안에 답하지 않았습니다(멈췄거나 일시정지)」 — P0 의 Metal 멈춤과 같은 증상. `ioreg -n Root -d1 -a` 의 `CGSSessionScreenIsLocked` 가 true 였다. P0(04:48)에는 WindowServer 의 HID 신호(UserIsActive)가 화면을 잡아 줬다. `caffeinate -d -u -t 900`(시험 내내 「사용자 활동 중」)으로 바꾸니 끝까지 켜져 16/16. 그 caffeinate PID 만 껐다
- 계획과 다르게 한 것 — ① 인자 꼴 실패 글 「target 가 필요합니다」가 영어 칸 이름 뒤 조사를 못 고른다 → 「target 칸이 필요합니다」 ② 실기기 스크립트는 hold 가 성공한 폰만 release 한다(남이 잡은 폰을 놓지 않게)
- Claude Desktop(대화 화면) — 사용자 허락으로 `claude_desktop_config.json` 의 `mcpServers` 에 `"control-cli": {"command": "/usr/local/bin/node", "args": ["<worktree>/dist/main.js", "mcp"]}` 을 넣고(원본은 `.bak-p1`) 사용자가 앱을 다시 켜 말로 시켰다(07:26~07:27). Desktop 로그 — 「negotiated protocol version: 2025-11-25」 · 「Connected to control-cli (16 tools)」. 앱 답 — `type` 에 `qauser01`, StatusText 「login qauser01 1」, 스크린샷의 「touch 135,815」를 읽고 close 로 게임을 껐다. 세션 파일은 `~/.control-cli/` 에 생겼다 지워졌다(홈 폴더 결정이 Desktop 에서 맞다)
- Desktop 에서 새로 안 것 — 도구 호출 하나하나는 Desktop 로그(`mcp-server-control-cli.log`)에 안 남는다(initialize · tools/list 만). Desktop 은 서버를 띄울 때 셸 PATH(`/usr/local/bin` · `/opt/homebrew/bin` …)를 넘긴다고 로그에 찍었다 — README 의 짧은 꼴(`"command": "control-cli"`)도 될 듯하나 돌려 보지는 않았다. 설정은 대화 화면 몫이다(사용자가 대화 화면에서 썼다)

## 2026-11-04 — P2-A 설계 ([p2a-plan.md](p2a-plan.md))

- 브랜치 — PR #16(`p1`)이 `roadmap` 에 합쳐져(ed256c5) `p2a` 는 `origin/roadmap` 에서, PR 은 `roadmap` 으로
- 명령 14개를 칸이 정해진 명령으로 나눴다 — `call` · `set` · `static-call` · `static-get` · `static-set` · `pref-get` · `pref-set` · `pref-delete` · `pref-clear` · `timescale-get` · `timescale-set` · `scenes` · `scene-load` · `scene-unload`. static 을 `get` 의 빈 target 으로 합치는 안은 뺐다 — 옛 SDK(0.3.0)가 caps 로 못 걸러 엉뚱한 실패 글이 나오고, CLI 의 `call <주소> <메서드> [인자…]` 와 `call <타입.메서드> [인자…]` 가 갈리지 않는다
- 저장 값 · 시간 배율 · 장면은 reflection 위가 아니라 따로 명령 — plan.md 엔진 표의 공통 낱말이라 다른 엔진 SDK 가 같은 명령을 낸다
- 칸 꼴에 `array`(메서드 인자) · `enum`(`pref-*` 의 `type` · `scene-load` 의 `mode`)을 더했다. MCP 는 배열 칸에 숫자 · 참거짓도 받아 글자로 바꾼다 — AI 가 `args: [2, 3]` 으로 보낸다
- `timescale-get` · `timescale-set` 을 나눈 까닭 — 칸 하나(`value` 가 없으면 읽기)면 JsonUtility 는 「칸 없음」과 0(멈춤)을 가르지 못한다. `set` 의 `value`(글자)와 이름이 겹치지 않게 칸은 `scale`
- 장면 열기 · 닫기는 바로 답하고 CLI 가 `scenes` 를 되풀이한다 — 큰 장면은 SDK 10초 · 팜 15초를 넘는다. 「다 열림」은 `sceneLoaded` 수(`loads`)로 잰다 — 같은 장면을 한 장면으로 다시 열면 이름만으로는 열기 전 · 뒤가 같다
- `Game.call` 은 P1 부터 날 명령 보내기(MCP 길)라 메서드 부르기는 `Game.callMethod` — kit 에도 같은 이름
- 표준 화면은 `Second` 장면을 더하고, 샘플이 `Sample` 이 열릴 때마다 화면을 다시 만든다(`BeforeSceneLoad` 에서 `sceneLoaded` 를 건다). 한 장면 열기로 `Second` 에 갔다 돌아와도 다음 판 conform 이 돈다
- 공용 함수에서 고친 것 — `Tree.RootObjects` 가 열리는 중인(isLoaded 아닌) 장면을 건너뛴다. 장면을 비동기로 열면 그동안 `GetRootGameObjects` 가 던져 `tree` · `find` 가 실패한다
- 뺀 것 — 선택적 인자 채우기 · 제네릭 메서드 · `params` · 객체 참조 값 넣기 · 저장 값 타입 알아내기(`GetInt` 기본값 둘로 견주는 수는 Windows 레지스트리처럼 float 를 DWORD 로 두는 플랫폼에서 틀릴 수 있다)

## 2026-11-04 — P2-A 실기기 (팜 RF9R408GKRR · sample run 41742741513 · 커밋 94ea620)

- CI — sdk-compile run 41742741341 초록(meta 잡이 protocol · mcp · sdk-meta 테스트, 컴파일 2021.3 · 2022.3 · 6000.0). C# 은 이 맥에서 못 굽고 CI 가 처음 본 판이 그대로 통과했다
- 팜 — sample run 의 첫 잡(6000.0 · 옛 Input · Android IL2CPP ARM64) APK 로 `hold --udid RF9R408GKRR` → `open --app <APK>` → `conform` 「통과 23 · 실패 0 · 건너뜀 0」 → `close` → `release`. `open` 줄에 「· unity 6000.0.84f1 · SDK 0.4.0」. A 줄 7개(메서드 · 칸 쓰기 · static · 시간 배율 · 저장 값 · 장면 둘)가 다 초록이고 마지막 `errors` 줄도 비었다 — 장면을 바꾸고 돌아와도 Unity 에러 로그가 없다
- 가장 옛 판 — 같은 run 의 2021.3.45f1 옛 Input APK(IL2CPP)도 「통과 23 · 실패 0 · 건너뜀 0」(10:33). 2022.3 · 6000.0 Input System APK 는 게임 상태 명령이 입력 길과 무관해 돌리지 않았다
- 이 맥 macOS 앱 — 같은 run 의 StandaloneOSX(Mono · 세로 창 540×1200)도 `open --pc --app` → 「통과 23 · 실패 0 · 건너뜀 0」 → `close` 가 게임을 껐다(10:45). 화면은 깨어 있었고(「Display Asleep」 없음) memory 대로 `caffeinate -d -u -t 900` 을 건 채 돌리고 그 PID 만 껐다. sample run 41742741513 은 7개 잡(Android 넷 · macOS · Windows · iOS) 모두 초록
- IL2CPP 에서 확인된 것 — reflection 칸 쓰기(`Text.text` · 값 타입 `Transform.position.y` 의 거꾸로 써 넣기) · `[Preserve]` 를 붙인 샘플 메서드 · static 속성, `Application.CanStreamedLevelBeLoaded` · `LoadSceneAsync` · `UnloadSceneAsync`, 샘플의 `BeforeSceneLoad` 에서 건 `sceneLoaded` 가 첫 장면에도 와서 표준 화면이 한 번만 선다(겹치면 이름 겹침으로 `find` 가 실패했을 것)
- 팜 연결 — 팜은 이 맥(launchd)에서 돈다. `http://127.0.0.1:4723/wd/hub` 도 인증 켬이라 토큰을 묻는다. 토큰은 사용자의 QA Hub 통합계정(`https://auth.maxihan.com/account`) PAT 다(Devicefarm `docs/guides/test-platform.md` 4절 — 토큰 주인이 폰을 잡은 사람이어야 한다). docs/unity/checklist.md 의 `vision.maxihan.com` 도 401 로 살아 있었다
- 계획과 다르게 한 것 — ① cli.test 의 conform 줄 수(16)를 Task 2 커밋 뒤에 알아채 Task 3 커밋에 같이 고쳤다 ② conform.test 의 「다시 돌리기」 두 테스트는 caps 에서 `scene-load` 를 빼 앞 판 상태를 남긴다 — A 장면 줄이 표준 화면을 새로 세워 그 테스트의 뜻이 사라져서. 두 판 돌리기 자체는 새 A 테스트가 본다 ③ `protocol.test` 의 Caps 정규식이 한 줄 배열만 읽어 `\s*` 로 넓혔다(Caps 를 세 줄로 나눔) ④ `.gitignore` 에 `Second.unity*`

## 2026-11-04 — P2-B 설계 ([p2b-plan.md](p2b-plan.md))

- 브랜치 — PR #17(`p2a`)이 `roadmap` 에 합쳐져(43158ee) `p2b` 는 `origin/roadmap` 에서, PR 은 `roadmap` 으로
- 선택자는 AltTester PATH 꼴의 일부(사용자 — 접두어 `tag:x` · CSS `[tag=x]` 와 견줘 고름). AltTester 문서의 `[n]` 이 「같은 이름 형제 중 n번째(0부터)」(`//Button/Text[1]`)라 지금 `/a/b[n]` 이 그 꼴의 부분집합이다 — 문법이 하나로 이어지고 범위 좁히기 · 조건 겹치기 · `..` 부모가 된다. 1.6.3 판 소식 · SDK 문서로 `/` · `//` · `..` · `*` · `contains` · `@tag/@layer/@name/@component/@id/@text` · 조건 이어 붙이기 · `[-1]` 마지막을 확인했다
- 해석은 `src/select.ts` 한 곳을 기준으로 가짜 SDK 가 쓰고 `Select.cs` 가 같은 글로 옮긴다. 단계마다 뿌리에서의 줄(trail)을 들고 내려가 `..` 는 줄 끝을 뗀다(UI Toolkit 요소의 부모 사슬에는 트리에 없는 속 칸이 끼어 위로 오르기가 안 맞는다). 계획 속 기준 코드는 job tmp 에서 tsc strict · 제 테스트 3개 통과를 확인했다
- `/a/b/c` 는 이제 b 가 여럿이어도 c 가 하나면 맞는다(단계마다 모아 내려간다) — 옛 Tree.FindPath 는 b 에서 「순번을 붙입니다」로 멈췄다. 하나를 짚는 명령이 여럿을 만나면 고르지 않고 실패하는 규칙은 그대로
- 옛 SDK 에 선택자 · `inactive` · `camera` 를 보내면 Game 이 보내기 전에 거절 — 옛 Tree.Find 는 `//*[@tag=x]` 를 이름으로 찾아 「없음」으로 답해 `wait` 가 10초 내내 헛돈다. 판 가르기는 caps 의 `find-all`(같은 판에 들어옴)
- 설정 셋 중 기본 기다림만(사용자 「이게 왜 필요한거야?」 → 설명 뒤 고름). AltTester 는 `WaitForObject` 같은 기다리기를 게임 안 명령 하나로 오래 돌려 driver 의 답 한도가 필요하다. 우리는 CLI 가 짧은 명령을 되풀이해 명령 하나가 1초 안팎이고, 고정 쉼은 테스트를 느리고 흔들리게 한다 — 명령 시간 초과 · 명령 뒤 쉼은 AltTester 표에 「필요 없음」
- AltTester 와 견줘 뺀 것을 묻자(사용자 「alttester와 비교해사 제외한거 있어?」) 꺼진 오브젝트 찾기(`enabled: false`) · 카메라 고르기(`cameraBy`) · 영구 id(`AltId`)를 보였고 사용자가 셋 다 넣기로 했다. `[-1]` 은 그때 빠뜨린 것을 찾아 넣었다. 그대로 둔 차이 — `members` 의 상속 고르기 · `WaitForComponentProperty` 의 `interval` · `maxDepth` · AltObject 의 월드 좌표 · 부모 id 칸
- 영구 id 는 빌드 때 박기(사용자). AltTester 처럼 장면에 저장하면 SDK 가 빌드 잡에서만 드는 우리 구조(instrument)에서 보통 빌드 · 개발 중 Missing Script 가 된다. 샘플은 `CONTROL_CLI` 를 `extraScriptingDefines`(플레이어만)로 켜 Editor 는 `CONTROL_CLI` 어셈블리를 컴파일하지 않는다 — 그래서 `ControlCliId` 를 정의 제약 없는 `ControlCli.Id` 에, 빌드 훅을 Editor 전용 `ControlCli.Editor` 에 둔다. `GlobalObjectId` 가 장면을 굽는 중에도 번호를 주는지는 확인 못 했다 — sample 로그 줄로 보고, 안 되면 「장면 이름/형제 순번 줄」로 물러난다(Task 6 Step 3)
- `tools/unity-compile-check/check.py` 는 Android 플레이어 어셈블리만 굽는다(`included()` 가 Editor 전용을 뺀다) — Editor 훅 코드는 sample 빌드(진짜 Unity)에서만 컴파일 확인된다
- UI Toolkit `get` 의 예는 `layout.height` — `resolvedStyle` 은 `VisualElement` 가 `IResolvedStyle` 를 명시적으로 구현해 실제 타입에서 `height` 라는 이름으로 안 찾아진다
- 크기 — 사용자가 더한 셋(꺼진 것 · 카메라 · 영구 id)으로 로드맵의 1~2일이 2~3일

## 2026-11-04 — P2-B 구현 (PR #18 · 커밋 2055e4a~58d2412)

- 계획과 다르게 한 것 — ① 가짜 SDK 의 `screenshot` PNG 를 Task 3 이 아니라 Task 1 에서 넣었다(Task 1 의 MCP PNG 테스트가 기대서). MCP 테스트의 링크도 `image/png` 를 `png` 칸으로 되돌린다 ② 가짜 큐브 자리는 `[0, 0, 5]` 그대로 두고 `waitForProp` 테스트를 거기 맞췄다(계획은 `[0, -2.5, 0]` — 실제 샘플 자리지만 가짜는 P0 부터 달랐다) ③ 가짜 StatusText 에 `Text.text` 읽기 칸을 더했다(B text-set 줄의 `waitForProp`) ④ `wait-prop` · `find-at` 의 꼴 안내 글에 옵션까지 싣고 테스트 정규식을 그 글에 맞췄다 ⑤ 인자 없는 `call` 에 `--inactive` 를 주면 Ran 줄이 `callMethod('X', 'M', [], { inactive: true })` — kit 의 인자 차례 ⑥ `Select.At` 의 물리 raycast 한도를 카메라 `farClipPlane` 으로(안 보이는 것은 안 맞는다 · 물리 모듈이 하나뿐인 게임에서 상수 local 경고 CS0219 를 피한다) ⑦ `members` 값은 먼저 읽고 성공했을 때만 붙인다(getter 가 던지면 `"value":` 만 남아 JSON 이 깨진다)
- 고친 회귀 — 새 선택자 해석이 `[숫자]` 가 아닌 `[ ]` 를 조건으로 읽어 `/[DOTween]/x` · `Slot[A]` 같은 이름에서 꼴 오류를 냈다(옛 FindPath 는 끝의 `[숫자]` 만 순번으로 뗐다). 플러그인 싱글턴 이름(`[DOTween]` · `[Debug Updater]`)이 흔해 `@` · `contains(` · 숫자로 시작하지 않는 `[ ]` 가 있으면 단계 전체를 이름으로, 끝의 `[숫자]` 만 순번으로 본다(678f070 · Select.cs 같이)
- 이 맥에서 C# 컴파일 — Docker 가 있어 `tools/unity-compile-check/check.py fetch 6000.0`(Linux 에디터 tar.xz 를 흘려받아 Managed · 내장 패키지만 풀기, `.cache` 1.5GB) 뒤 `check.py 6000.0` 이 입력 설정 셋 모두 성공. CI 를 기다리지 않고 SDK 컴파일 오류를 잡을 수 있다(Editor 어셈블리는 여전히 빠진다)
- 팜 토큰을 Keychain 에서 — 사용자 「PAT를 왜 매번 넣어야하는건데」 · 「PAT 통합해서 사용하는걸 auth에 추가 했는데 그게 왜 반영이 안되는거냐」. 조사 결과 Auth S25 「PAT 공유」는 Test Commander 서버(client secret)의 3시간 「대신 PAT」뿐이고, CLI · MCP 가 PAT 를 받는 device flow 는 S25 「안 하는 것」(`Auth_platform/docs/superpowers/plans/2026-11-04-s25-pat-share.md:106`)이라 control_cli 에 반영될 길이 없었다. 그래서 `src/main.ts` 가 `--token` · `PLATFORM_APPIUM_TOKEN` 이 없으면 macOS Keychain `control-cli-farm` 을 읽는다(사용자가 한 번 넣는다 — CLI 와 Claude Desktop 이 띄우는 MCP 서버 둘 다). 테스트는 `CONTROL_CLI_KEYCHAIN=0` 으로 끈다. 이 맥 팜에서 끈 때 401 · 켠 때 409(없는 폰 — 인증 통과)로 확인. 붙여 넣기를 아예 없애려면 Auth 에 device flow 를 새로 만든다(이 저장소 밖)

## 2026-11-04 — P2-B 실기기 (팜 RF9R408GKRR · sample run 41759126839 · 커밋 b629a39)

- CI — sdk-compile run 41759126717 초록(meta · 2021.3 · 2022.3 · 6000.0). 2021.3 · 2022.3 은 이 맥에서 안 굽고 CI 가 처음 본 판이 그대로 통과
- 영구 id — sample run 의 6000.0 Android 두 잡 로그에 「[ControlCli] Assets/Sample.unity 오브젝트 0/0개에 영구 id」 · 「Assets/Second.unity 오브젝트 1/1개에 영구 id」. `IProcessSceneWithReport` 안에서 `GlobalObjectId.GetGlobalObjectIdSlow` 가 번호를 준다 — 계획의 물러설 길(장면 이름/형제 순번)은 안 썼다. Sample.unity 는 빈 장면(표준 화면은 코드로 선다)이라 0/0
- 팜 — run 이 다 끝나기 전에 끝난 잡의 결과물(`gh run download -n sample-6000.0.84f1-Android-input0`)을 받아 `hold --udid RF9R408GKRR` → `open --app <APK>` → `conform` 「통과 33 · 실패 0 · 건너뜀 0」 → `close`, 같은 잡기 안에서 Input System APK(`…-input1`)도 「통과 33 · 실패 0 · 건너뜀 0」 → `close` → `release`. 토큰은 Keychain 에서(env 없이). `open` 줄에 「· unity 6000.0.84f1 · SDK 0.5.0」
- IL2CPP 에서 확인된 것 — 선택자 해석(Regex 포함) · `find-at` 의 uGUI RaycastAll · UI Toolkit `panel.Pick` · 물리 raycast(꺼진 SideCamera 로도 `ScreenPointToRay`) · `inactive` 로 꺼진 HiddenText · `members` 의 reflection 목록(TouchProbe `Say(String, Int32)` · `Output`) · UI Toolkit 요소 `get`(`text` · `layout.height`) · TMP · UI Toolkit `text-set` · `EncodeToPNG`
- 가장 옛 판 · macOS — run 이 다 끝난 뒤(8개 잡 모두 초록) 2021.3.45f1 옛 Input APK 를 같은 폰에 다시 잡아 「통과 33 · 실패 0 · 건너뜀 0」 → `release`. 이 맥 macOS 앱(StandaloneOSX · Mono)도 `caffeinate -d -u -t 900` 을 건 채 `open --pc --app` → 「통과 33 · 실패 0 · 건너뜀 0」 → `close` 가 게임을 껐고, 건 caffeinate 만 껐다. `--url` 없이 기본 `http://127.0.0.1:4723` 으로도 팜이 받았다
- CI 에서 새로 안 것 — 문서 · TS 만 바꾼 push 에도 sample 워크플로가 떠(같은 Unity 내용) 두 run(41760691153 · 41762170550)을 취소했다. sample 의 `paths` 를 `sdk/**` · `sample/**` 로 좁히면 러너 시간을 아낀다(이번 PR 에서는 안 고침)

## 2026-11-04 — P2-C 설계 ([p2c-plan.md](p2c-plan.md))

- 브랜치 — PR #18(`p2b`)이 `roadmap` 에 합쳐져(d14f892) `p2c` 는 `origin/roadmap` 에서, PR 은 `roadmap` 으로
- AltTester 입력 명령에서 확인한 것(문서 + `AltTester-Unity-SDK` development 소스) — 시간은 모두 초이고 `Time.unscaledDeltaTime` 으로 센다. `PressKeys` 는 함께 누름, `KeysDown` · `KeysUp` 도 있다. `HoldButton` 은 같은 자리 `Swipe`, `MultipointSwipe` 는 한 손가락이 점 사이마다 같은 시간. `BeginTouch` 가 손가락 번호를 준다. `Tilt` 는 z 를 버린다. 옛 Input 조이스틱은 빌드 때 `InputManager.asset` 축을 `Resources` JSON 으로 굽고 `GetAxis` 가 가짜 키를 따른다(조이스틱 축 자체는 흉내 안 냄). Input System 은 가짜 Gamepad — `JoystickButton0~15` 단추, `16~19` 스틱(값 = power). `PointerDown/Up/Enter/Exit` 은 그 GameObject 하나에 `ExecuteEvents` 만. 가짜 입력 동안 진짜 장치를 끈다. `wait: false` 는 바로 답한다
- 사용자가 고른 셋 — ① 새 한 점 명령(`touch-down` · `touch-move` · `hold` · `mouse-move` · `scroll`)은 주소 또는 좌표(Ran 줄은 주소일 때만 — 「케이스는 좌표를 쓰지 않는다」를 지킨다) ② 옛 Input `GetAxis` · `GetButton` 이 가짜 키를 따르게 축 표를 굽는다 ③ sample 에 macOS Input System 빌드(StandaloneOSX · input 1)를 더한다 — PC Input System Mouse 길을 이 맥에서 실측
- 상태 한 벌 + 프레임 일 — 지금 큐(한 프레임에 한 터치)는 손가락 여럿 · 시간 · 명령 사이 눌림을 못 담는다. 명령이 iterator 하나를 걸고 드라이버가 프레임마다 `MoveNext`. Unity 코루틴이 아니라 안의 IEnumerator 를 `yield return` 하면 돌지 않는다 — 기다림 고리는 일 안에 바로 쓴다. 바쁨은 「도는 일 있음 · Input System 이 아직 안 받음」뿐이라 눌러 둔 손가락 · 키는 다음 명령을 막지 않는다
- 명령 하나 8초 — SDK 답 한도 10초 · 팜 15초. AltTester `wait: false` 대신 오래 누르기는 down/up 두 명령으로
- 손가락 10~19 — 진짜 0~9 와 안 겹치고 UI Toolkit 한도(0~19) 안. PC Input System 은 「마우스 손가락」(아무것도 Mouse 에 안 실렸을 때 처음 누른 것)만 Mouse, 나머지는 Touchscreen — 같은 손가락을 둘에 넣으면 UI 입력 모듈이 두 번 누른다(지금 PC 가 Mouse 만 쓰는 까닭)
- `key` 에 `A+LeftShift` — 명령을 따로 두지 않는다. KeyCode 이름에 `+` 가 없다(`KeyCode.Plus` 는 `Plus`)
- 축 표는 영구 id 처럼 장면에 굽는다(`[ControlCliAxes]` → `Awake` 에서 static 표로 옮기고 지움). AltTester 처럼 `Resources` 에 쓰면 게임 저장소에 파일이 생긴다. 장면마다 굽고 처음 것만 읽어 `IProcessSceneWithReport` 안의 `buildIndex` 에 기대지 않는다
- UI Toolkit 직접 길은 샘플에 한 번도 없었다(늘 EventSystem 이 있다 — docs/unity context-notes). `set EventSystem EventSystem.enabled false` 로 끄는 안은 UI Toolkit 이 실행 중에 기본 이벤트 시스템으로 바꿔 타는지 확실하지 않아, `Second` 를 한 장면으로 열 때만 EventSystem 없는 UI Toolkit 칸을 만든다(더해 열면 Sample 의 EventSystem 이 있다)
- 기울기 탐침은 절댓값 10 넘는 값만 남긴다 — 진짜 폰 가속도는 늘 흔들려 InputText 를 덮는다. conform 은 판마다 20~49 를 보낸다(다시 돌려도 이번 값을 본다)
- 진짜 입력은 지금처럼 섞는다 — 팜 폰은 아무도 안 만지고, 이 맥 PC 시험 중에는 마우스 · 키보드를 안 건드린다(Input System 은 진짜 장치에 상태를 넣는다)
- CLI 음수 — Node 22 `parseArgs` 가 `scroll ScrollList -10` · `tilt 0 -5 0` · `--power -1` 을 모두 거절한다(`-1` 을 짧은 옵션으로 읽음, job tmp 에서 확인). 음수 인자를 잠깐 다른 글자로 감쌌다 푼다
- 팜 폰 — 사용자 「RF9R408GKRR 폰 잠깐 쓰지마 써도 될때 얘기해줄게」(설계 중). 써도 된다는 말이 있을 때까지 그 폰을 잡지 않는다
- 크기 — 축 표 · macOS 빌드를 더해 로드맵의 3~4일이 4일쯤

## 2026-11-04 — P2-C 구현

- 길게 누르기 명령 이름은 `hold` 가 아니라 `long-press`(Game · kit `longPress`) — `hold` 는 이미 팜 폰을 잡는 세션 명령이다(`src/cli.ts` · MCP 세션 도구 · test_platform GAME-F2-15). MCP 도구 이름은 겹칠 수 없고 배포된 세션 `hold` 를 바꾸면 깨진다. 계획서도 같이 고쳤다(세션 `hold --udid` 줄만 그대로). 표준 화면 오브젝트 `HoldBox` · `CONFORM.holdS` 는 그대로
- conform C 줄 검토 반영(계획과 다르게 한 것) — 가짜 SDK 가 가린 실기기 문제 넷. ① swipe 는 ScrollList 가운데에서 시작한다 — 목록이 140 높이라 가운데 ± 150 은 목록 밖이고 uGUI 는 누른 자리로 끌 대상을 정한다(가짜 SDK 도 첫 점으로 고르게 바꿈). ② mouse-move · UI Toolkit 줄은 대상에 올리기 전에 다른 곳으로 뺀다 — PC Input System(이번에 더하는 macOS input 1)은 앞 줄 손가락이 Mouse 라 마우스가 이미 그 위에 있어 enter 가 안 난다. ③ `dragS` 2 · `keyS` 1.5 — via 끌기는 duration 을 무시해도 마디 둘 × 10프레임(30fps 0.67초) + 왕복이라 0.5 로는 못 가른다. ④ long-press 는 먼저 `pointer down` · `up` 을 바로 이어 held 를 작게 둔다 — pointer 줄이 poll 사이에 남긴 held 가 팜에서는 0.95 를 넘을 수 있다. 테스트의 `holdS` 는 0 → 0.1(다시 둔 held 0 이 기준 밑이어야 해서)
- SDK 검토 반영(e1e418a — 계획 밖) — ① `FakeMouse.Reset` 은 2 Tick 뒤에 끈다(뗀 단추가 나가는 프레임에 마우스가 꺼져 있으면 uGUI `StandaloneInputModule` · UI Toolkit 이 뗌을 못 본다) ② UI Toolkit 마우스는 뗀 프레임의 Move · Up 도 붙잡은 panel 로, 마지막 Up 에서만 놓는다 ③ 가짜 마우스도 마우스 손가락도 없을 때 단추 · 바퀴는 지금 `Mouse.current` 자리에(폰에 Mouse 가 없으면 안 보냄) ④ 시간 초과로 거둔 프레임에는 다음 명령을 꺼내지 않는다(PC Mouse 에서 Canceled 와 새 Began 이 한 상태로 섞여 끌기가 된다) ⑤ `Waiting` 은 10프레임 뒤 받은 셈(FixedUpdate 처리 · timeScale 0 이면 모든 명령이 막힌다) ⑥ 손가락이 Mouse 를 새로 잡으면 delta 0 ⑦ 기울이는 동안 Accelerometer 를 프레임마다 다시 넣는다 ⑧ 8초 셈에 프레임 바닥(누르기 2 · 마디 10프레임, 30fps — TS 가짜 SDK 와 같은 식) ⑨ 입력 칸 확인 — tap · find-at 의 NaN, y 만 준 scroll, tilt 의 z, swipe 의 NaN · Infinity, 숫자 · 쉼표 키 이름(`Enum.TryParse` 는 `8` → Backspace, `A,B` → OR), TS 는 count 정수만
- 남긴 한계(검토가 찾았지만 안 고침) — UI Toolkit 에서 마우스가 요소 없는 곳 · 다른 panel 로 가면 떠난 panel 에 PointerLeave 가 안 간다 · 옛 Input 마우스 손가락은 가장 작은 번호, Input System 은 처음 누른 손가락(계획이 고름) · 옛 uGUI 에서 손가락과 가짜 마우스 단추를 함께 눌러 둔 채 Reset 하면 그 프레임은 터치가 이겨 마우스 뗌을 못 본다 · `key X` 는 key-down 으로 눌러 둔 X 도 뗀다 · `pointer` 는 처리기가 없어도 ok(AltTester 와 같음)
- plan.md 1절 셈 — 어림 셈(22.5 → 37.5 → 52.5)에 입력 16개를 더하면 68.5/68 로 넘는다. 앞 셈이 겹쳤다 — P2-D 설계 때 AltTester 명령 목록으로 다시 센다(checklist P2-D 첫 줄)

## 2026-11-04 — P2-C 실기기 (이 맥 · sample run 41780970119 · 커밋 e1e418a)

- CI — sdk-compile run 41780969965 초록(meta · 2021.3 · 2022.3 · 6000.0) · sample run 41780970119 9개 잡 초록(새 6000.0 StandaloneOSX input 1 포함). 축 표 — 9개 잡 모두 「[ControlCli] Assets/Sample.unity 축 18개」 · 「Assets/Second.unity 축 18개」(InputManager 기본 축 수) — 빌드 중에도 `AssetDatabase.LoadAllAssetsAtPath("ProjectSettings/InputManager.asset")` 가 읽힌다
- 이 맥 macOS 앱 둘(`caffeinate -d -u -t 900` 을 건 채 `open --pc --app`) — 옛 Input(input0) · Input System(input1) 모두 「통과 47 · 실패 1 · 건너뜀 0」. PC Input System 의 hover · swipe · long-press · drag/key 시간 · 축 · 기울기 줄이 검토 반영 그대로 초록
- 실패 한 줄 — C UI Toolkit 직접의 바퀴(`SecondScroll` 의 `scrollOffset` [0,0]). click · hover 는 통과. 살펴보니 바퀴가 아니라 굴릴 거리가 0 — `contentContainer.layout.height` 200(= 보이는 높이) · `verticalScroller.highValue` 0 · 줄 Label 높이 10(60 을 줬다) · `resolvedStyle.flexShrink` 1. 샘플 panel 은 테마(.tss) 없이 만들어 테마가 주던 내용 칸 `flex-shrink: 0` 이 없다 → 내용 칸이 보이는 높이로 줄고 줄들이 쪼그라든다. 진짜 게임은 테마가 있어 SDK 문제가 아니다 — 샘플에 `scroll.contentContainer.style.flexShrink = 0`. UI Toolkit 요소에는 `set` 이 없어(P2-B — `get` 만) 앱에서 바로 고쳐 보지 못하고 다음 sample run 으로 확인한다
- 레이아웃 수정 빌드(sample run 41786634961 · c08963d) — 팜 RF9R408GKRR(사용자 「RF9R408GKRR 써도 됨」) 2021.3 옛 Input · 2022.3 둘 다 APK 는 「통과 48 · 실패 0 · 건너뜀 0」(UI Toolkit 직접 바퀴까지 굴렀다). 6000.0 옛 Input · Input System APK 와 이 맥 6000.0 앱은 46/48 — 바퀴 줄 + `errors` 의 NullReferenceException. 앱에서 줄마다 보내 보니 바퀴는 닿는다(stack `WheelEvent.Dispatch` → `DispatchToElementUnderPointerOrPanelRoot` → `ScrollView.OnScrollWheel`) — SDK 의 UI Toolkit 직접 바퀴 길은 맞다
- 6000.0 NRE 의 까닭(UnityCsReference 6000.0 `ScrollView.cs`) — `OnScrollWheel` 이 줄 높이를 `ReadSingleLineHeight` 로 읽는다. 테마가 없으면 `--unity-metrics-single_line-height` 를 못 찾고, `isRootVisualContainer` 인 조상도 없어 `updatedRoot` 가 null 인데 붙을 때 넣어 둔 `panel.visualTree` 와 달라 null 에 `RegisterCallback` 을 부른다. 샘플에 `mouseWheelScrollSize = 30`(기본 18 과 달라야 inline — 그 함수를 건너뛴다). 2021.3 소스에도 같은 칸 · inline 표시가 있다. 진짜 게임은 테마가 있어 안 걸린다
- 팜 conform 은 APK 하나에 1~2분(48줄)
- 끝(sample run 41793375943 · 27feaef) — 2021.3 Android 잡이 러너 Docker 층 쓰기 실패(`failed to register layer: write …/NDK/…`)로 한 번 떨어져 그 잡만 다시 돌려 초록. 팜 RF9R408GKRR 의 6000.0 옛 Input · 6000.0 Input System · 2021.3 옛 Input · 2022.3 둘 다 APK, 이 맥 macOS 6000.0 옛 Input · Input System 앱 모두 「통과 48 · 실패 0 · 건너뜀 0」. 팜 폰은 기다리는 동안 놓았다가 다시 잡았고 끝에 `release`, 이 맥 caffeinate 는 건 것만 껐다
- 사용자가 취소한 중복 CI 를 「다시 돌려봐」라 해 다시 돌렸다 — PR 의 마지막 commit 에 CI 가 초록으로 남기를 바란다고 보고, 문서만 바꾼 push 의 run 도 취소하지 않는다

## 2026-11-04 — P2-D 설계 ([p2d-plan.md](p2d-plan.md))

- 브랜치 — PR #19(`p2c`)가 아직 `roadmap` 에 안 합쳐져 `p2d` 는 `origin/p2c` 위, PR 은 `roadmap` 으로
- plan.md 1절 셈을 AltTester [명령 목록](https://alttester.com/docs/sdk/latest/pages/commands.html)으로 다시 셌다 — 설정(AltDriver) 5개 · `PlayerPrefKeyType`(꼴 이름)을 빼면 명령 64(찾기 9 · 입력 16 · 스크린샷 1 · Unity 15 · Other 1 · 오브젝트 19 · 역방향 포트 3) + 알림 4 = 68. P2-C 뒤 63/68(역방향 포트 셋은 게임이 서버라 adb forward 로 대신), 남은 다섯이 알림 넷과 `SetServerLogging`. 앞 셈(22.5 → 37.5 → 52.5 + 16)은 반 개 셈과 겹침으로 68.5 가 됐다
- 알림은 가져가기(사용자 — `logs` + `events` 둘). 우리 통신은 요청-답 한 줄이라 AltTester 처럼 밀어 줄 길이 없다. 로그를 따로 둔 까닭 — 게임이 로그를 쏟아내도 드문 장면 · 일시정지 알림이 고리에서 밀려나지 않는다
- `SetServerLogging` 은 `sdk-log on|off` 로(사용자). 우리 SDK 는 켤 때 한 줄만 적어 끌 것이 없어, 켜면 받은 명령마다 한 줄을 Unity 로그에 적는 것으로 뜻을 옮겼다 — 게임 예외 바로 앞에 무슨 명령이 왔는지 logcat · Player.log · `logs` 에서 보인다
- Issue Bunker 정책과 통일(사용자 「bunker에서의 정책까지 다 읽고 최대한 통일하자」) — `~/projects/bts` 의 알림(notification-policy · inapp-channel · transition-event-outbox · webhook · subscription · Slack), cursor envelope(FR-API-01), 로그(frontend-logging · auth-audit-log · nginx 토큰 가리기 · DEVELOPMENT.md · code-checklists), QA Hub 공통 UI 정책 §8 을 읽었다
  - 맞춘 것 — 알림 종류 `scene.loaded` · `scene.unloaded` · `game.paused` · `game.resumed`(Bunker `issue.<과거분사>`, 사실 하나에 이벤트 하나) · 시각 칸 `occurredAt`(UTC ms 3자리) · `logs` · `errors` 의 40자 넘는 `[A-Za-z0-9_-]` 토막을 `***` 로(nginx 규칙 — SDK 안에서) · `sdk-log` 줄 「[ControlCli] type IdInput text=*** — 성공」(프론트 `[모듈] 설명 — 결과 key=값`, 값은 `passwordHash=***` 꼴) · conform 「건너뜀」 → 「미실행」(공통 UI §8 QA 표준 용어)
  - `errors` 는 `occurredAt` 을 더하고 `time` 을 남긴다(사용자 — Bunker 의 「nullable 칸을 더해 하위호환」). test_platform kit 증적 `game-errors.txt` 가 `e.time` 을 읽는다. 가리기도 `errors` 에 같이 건다
  - 안 맞춘 것 — 껍데기 `{ok, last, logs|events, restarted?, dropped?}` · `since` · `seq`. Bunker `{data, meta.page.next}` 는 최신순 페이지 넘기기라 오래된 것부터 따라가는 우리 쓰임과 다르다. `dropped` 는 Bunker 의 「조용히 잘라내지 않는다」와 같은 뜻. 목록 키 `items` 도 안 바꿨다(Bunker 안에서도 `data` · `items` 가 섞임, `errors` 와 같은 꼴을 지킴). 로그 `type` 은 Unity LogType 그대로(Bunker 에 로그 항목 스키마가 없다). `sdk-log` 의 실행 중 켜고 끄기는 Bunker 선례(빌드 때 DEV 가드)와 다르지만 사용자가 고른 것
- 일시정지 conform 줄 — 팜 · USB 는 Appium `mobile: backgroundApp {seconds: 2}`(팜 Appium 3.8 · UiAutomator2 8.7, `execute/sync` 를 넘긴다 — Devicefarm `scripts/device-check/used-apps-check.ts` 가 `mobile: startActivity` 를 같은 길로). PC 는 SDK 가 `runInBackground = true` 로 켜 일시정지가 아예 안 나 「미실행」, iPhone 도 길이 없어 「미실행」. 그래서 끝 기준이 팜 52/0/0 · macOS 51/0/1
- 듣기 시작은 `SubsystemRegistration` — 지금 `GameState.Watch`(AfterSceneLoad)는 첫 장면의 `sceneLoaded` 를 놓친다. `loads` 셈은 건드리지 않고 알림만 일찍 듣는다

## 2026-11-04 — P2-D 실기기 (팜 RF9R408GKRR · sample run 41806656652 · 커밋 4a86b0d)

- CI — sdk-compile run 41806656486 초록(meta · 2021.3 · 2022.3 · 6000.0). sample run 9개 잡 중 macOS 옛 Input · Windows 가 러너 Docker 층 쓰기 실패(`docker: failed to register layer: write /opt/unity/…/libcache/…` — P2-C 2021.3 잡과 같은 러너 문제)로 떨어져 그 둘만 다시 돌려 초록(attempt 2)
- 팜 — 잡이 하나씩 끝날 때마다 결과물을 받아 `hold --udid RF9R408GKRR` → `open --app <APK>` → `conform` → `close` → `release`(기다리는 동안은 놓았다). 6000.0 옛 Input · 6000.0 Input System · 2022.3 둘 다 · 2021.3 옛 Input 모두 「통과 52 · 실패 0 · 미실행 0」, `open` 줄 「SDK 0.7.0」. 일시정지 줄은 팜 Appium(3.8 · UiAutomator2 8.7)의 `mobile: backgroundApp {seconds: 2}` 가 `execute/sync` 로 넘어가 `game.paused` · `game.resumed` 둘이 잡혔다 — IL2CPP · 2021.3 에서도 `OnApplicationPause` 가 온다
- 이 맥 — `caffeinate -d -u -t 900` 을 건 채 macOS 앱 둘(Input System · 옛 Input) 「통과 51 · 실패 0 · 미실행 1」(일시정지 줄 미실행 — PC 는 SDK 가 `runInBackground` 를 켜 일시정지가 안 난다). 띄운 caffeinate 는 PID 로만 껐다
- 켤 때 알림 — `SubsystemRegistration` 에서 들어 첫 장면 `scene.loaded Sample single` 과 SDK 시작 줄 「[ControlCli] 127.0.0.1:13100 에서 명령을 받습니다」가 `events` · `logs` 1번부터 있다. 새로 안 것 — Unity 가 켤 때 이름 없는 빈 장면을 닫아 `scene.unloaded`(`scene: ""`)가 첫 장면보다 먼저 하나 온다. Unity 가 부른 그대로라 거르지 않고 README 에 적었다(AltTester 도 `sceneUnloaded` 를 그대로 넘긴다)
- 손 확인(팜 6000.0 옛 Input) — `sdk-log on` 뒤 `click LoginButton` · `type PasswordInput` · 틀린 `pref-set` 이 「[ControlCli] click LoginButton — 성공」 · 「[ControlCli] type PasswordInput text=*** — 성공」 · 「[ControlCli] pref-set lv value=*** — 실패: 「***」은 int 가 아닙니다」. CLI 가 액션 뒤 찍는 `tree` 도 명령이라 「[ControlCli] tree — 성공」이 함께 적힌다
- PR — `gh pr create` 를 자동 권한 판정이 「Data Exfiltration」으로 막았다(본문에 Issue Bunker 정책 문서 이름). control_cli · BTS 둘 다 공개 저장소이고 비밀값은 없었다 — 사용자가 「제가 직접 PR 만들기」를 골라 `! gh pr create` 로 #20 을 만들었다. #19 가 아직 안 합쳐져 base 는 `p2c`

## 2026-11-06 — instrument 기본 ref (브랜치 `p2-ref`)

- 정함(사용자 「instrument 기본 ref 결정(v0.3.0 tag 안)을 진행」) — `--ref` 가 없으면 `v${package.json 판}`. P0 때 적은 `v0.3.0` 은 그때 판이었을 뿐이라 숫자를 박지 않고 판에서 읽는다(지금 `v0.7.0`). 판은 `src/mcp.ts` 가 이미 읽던 `VERSION` 을 내보내 같이 쓴다
- 까닭 — 기본 `main` 이면 CLI 가 아는 SDK 경로(`?path=/sdk/unity`)와 main 의 SDK 자리가 어긋나는 때가 생긴다(옛 CLI `?path=/sdk#main`). tag 면 CLI 판과 SDK 판 · 경로가 늘 같은 커밋이다
- 대가 — tag 를 찍기 전의 CLI(손으로 받은 개발판)는 기본값이 아직 없는 tag 를 가리켜 UPM 이 못 받는다. 그때는 `--ref <커밋>`. CI(`sample.yml`)는 늘 `--ref <커밋>` 을 넘겨 상관없다
- 할 일 — P2 묶음을 main 에 합친 뒤 그 커밋에 `v0.7.0` tag. 판을 올릴 때마다 tag 도 같이 찍는다

## 2026-11-06 — P3-A 설계 ([p3a-plan.md](p3a-plan.md))

- P3 을 셋으로 — P3-A relay → P3-B Unity WebGL → P3-C Linux(사용자 「A → B → C 순서」). WebGL 은 relay 위에 서고, Linux 는 작아서 맨 뒤
- relay 범위 — 로컬 기본 + `--token` 이면 밖 공개(사용자). 같은 프로그램 하나
- 주소 전달 — 빌드 때 굽기(`instrument --relay`), WebGL 은 URL `?controlcli=` 가 먼저(사용자). 실행 때 인자(intent extra · devicectl 인자)는 플랫폼마다 길이 달라 뺐다
- 게임 → relay 는 모두 WebSocket(사용자 「A」) — 밖 공개를 고른 순간 HTTP 터널(cloudflared 꼴)을 지나야 해서 TCP 는 안 된다. 대가는 IL2CPP `wss` TLS 를 실기기로 확인할 것
- relay 켜기 — 사용자 「사용자가 키는거면 너무 불편」 · 「mcp없이 자동으로 여는걸로」. `open --relay` 가 없으면 따로 도는 백그라운드 프로세스로 띄우고, 게임이 2초마다 다시 걸어 누가 먼저 켜져도 된다. MCP 서버 안에서 돌리면 AI 앱을 닫을 때 relay 가 같이 죽어 뺐다
- 권한 — 토큰 없는 relay 는 명령 입구를 루프백만, `--token` relay 는 늘 토큰(터널은 요청을 127.0.0.1 로 넘겨 루프백 규칙이 뚫린다). 게임 쪽엔 토큰을 굽지 않는다 — APK 에서 다 보인다
- 팜 화면 relay 표시 — 사용자 「다음에 하자」. `GET /games` · `relay status` 는 `open` 이 게임을 고르는 데 어차피 필요해 P3-A 에
- iPhone 「USB 없이」는 사용자 실측 항목(팜에 iPhone 없음, U7 과 같음)

## 2026-11-11 — P3-A 구현 (브랜치 `p3a`)

계획과 다르게 한 것.
- 판 0.9.0 — #23 find rect 가 0.8.0 을 먼저 썼다. `p3a` 를 main `6f6511a` 위로 rebase(충돌 없음 — #23 이 고친 `ControlServer.cs` 자리는 `Caps` · `SdkVersion` · `Found` 라 Task 5 의 `Serve` · `ping` 과 안 겹친다)
- conform 숫자 — #23 이 rect 줄을 더해 한 줄 늘었다. relay 로 연 맥 게임 「통과 52 · 미실행 1」, 팜 폰 「통과 53」(계획 · 끝 기준 · cli.test 를 고침)
- `open` 이 띄운 로컬 relay 도 `main.ts` 를 지나 Keychain `control-cli-relay` 를 읽어 토큰 relay 가 될 수 있었다 — 띄울 때 `CONTROL_CLI_KEYCHAIN=0` 을 넘겨 설계대로 늘 토큰 없이(c91cc72)
- sample.yml 의 `relay` 입력은 `${{ inputs.relay }}` 를 명령줄에 바로 넣지 않고 환경 변수 `RELAY` 로 넘긴다 — 입력 글자가 shell 로 풀리지 않게. 두 잡 다 ubuntu 라 `${RELAY:+…}` 가 돈다
- `LocalNetwork.cs`(Editor 어셈블리)는 `tools/unity-compile-check` 가 보지 않는다(플레이어 어셈블리만) — sample CI 의 iOS 빌드가 컴파일을 확인한다. 기존 `BakeAxes` · `StampIds` 와 같다
- README 의 명령 표는 게임 명령 + Ran 줄 표라 `open --relay` · `relay` 는 「루프 — relay」 절과 연결 표에 두었다. AltTester 비교 표는 README 가 아니라 plan.md 1절에 있다

## 2026-11-11 — P3-A 실기기 (RF9R408GKRR · 이 맥 · sample run 42979434816 · 42979606389 · 커밋 c11b77d)

- 길 — 팜 토큰 길이 401(2026-11-04 토큰 정책)이라 계획의 「팜 폰」 대신 이 맥에 USB 로 꽂힌 RF9R408GKRR 에 adb 로 깔고 켰다(사용자 「응 진행해」). Appium 이 없어 conform 일시정지 줄은 미실행 — 폰도 맥처럼 「통과 52 · 미실행 1」이 기준이 됐다
- 같은 Wi-Fi — 폰 172.25.28.72 · 맥 172.25.28.64(`kg_guest`, /23). 게스트 Wi-Fi 가 기기끼리 막지 않았다. 6000.0 Input System APK(relay `ws://172.25.28.64:13101`) → `open --relay` → conform 「통과 52 · 실패 0 · 미실행 1」
- 이 맥 macOS 앱(6000.0 옛 Input, 같은 Wi-Fi 주소를 구운 빌드) — 폰 게임이 붙어 있는 채로 `open --relay --pc --app` → 켠 뒤 붙은 맥 게임을 골랐다. 「통과 52 · 실패 0 · 미실행 1」
- 밖 공개 — cloudflared quick tunnel(임시 `trycloudflare.com`) → 이 맥 토큰 relay(13102). `wss://…/game` 에 IL2CPP 게임이 붙었다. 토큰 없이 `open` 은 「relay 토큰이 맞지 않습니다」, 토큰이면 「통과 52 · 실패 0 · 미실행 1」. 시험 뒤 터널 · relay 를 끄고 토큰을 지웠다
- 위험 셋 — ① IL2CPP `ClientWebSocket` 의 `wss` TLS: 6000.0 · Android 13 에서 됨(2021.3 · 2022.3 은 안 봄) ② Android cleartext 막기: Unity 소켓의 `ws://` 에 안 걸림(Android 13) ③ 일시정지: 홈 키로 5초 뒤로 보내도 WebSocket 은 안 끊긴다 — 그동안 명령은 게임 10초 한도로 「멈췄거나 일시정지」, 돌아오면 같은 연결로 바로 답하고 `events` 에 `game.paused` · `game.resumed`
- 걸린 것 — 폰에 다른 서명의 옛 샘플 앱이 있어 `adb install -r` 이 `INSTALL_FAILED_UPDATE_INCOMPATIBLE` 로 거절됐는데 출력을 잘라 놓쳤다 → 옛 앱(SDK 0.8.0)이 돌아 relay 줄이 안 나왔다. CI APK 는 잡마다 서명 키가 달라 빌드를 바꿀 때마다 `adb uninstall` 이 먼저(자동 권한이 막아 사용자가 두 번 지웠다). 고칠 수 있는 것 — sample 빌드에 고정 디버그 keystore


## 2026-11-13 — P3-B 설계 ([p3b-plan.md](p3b-plan.md))

- 이어달리기 — 사용자 「남은 작업 이어서 진행하고 이어달리기로 … test_platform 의 방식으로」. 단계 하나(`### P3-B`) = 브랜치 하나 · PR 하나 · 세션 하나, 끝나면 이 세션이 병합하고 다음 단계(P3-C)를 `claude --bg` 로 띄운다. 설계는 사용자에게 묻지 않고 여기 적는다
- jslib → C# 은 콜백 없이 **C# 이 매 프레임 꺼내 간다**(`ControlCliRelayNext`). `dynCall` 문법은 Unity 판(emscripten)마다 다르고, `MonoPInvokeCallback` 은 compile-check 의 참조에 없을 수 있고, `SendMessage` 는 jslib 안에서 보이는지가 판마다 흐리다. 꺼내 가기는 Unity 문서의 「string 돌려주기」 예(`_malloc` + `stringToUTF8`)만 쓴다. 처리가 늘 `Update` 차례 안에 들어 TCP 와 같은 순서를 지킨다
- 답 기다리기 — TCP · 데스크톱 relay 의 `Ask` 는 스레드가 `Done` 을 막고 기다린다. WebGL 은 스레드가 없어 요청에 `Answer` 콜백을 달고(`ControlServer.Post`), `Update` 가 답을 정하는 두 곳을 `Finish` 하나로 모았다. 10초 규칙은 꺼낼 때 센다(10초 넘게 묵은 요청은 돌리지 않고 시간 초과). 답을 미룬 명령이 멈춘 경우는 relay 15초 504 + 번호 거르기에 맡긴다
- 기기 id — `SystemInfo.deviceUniqueIdentifier` 대신 탭마다 하나(`sessionStorage`). 같은 브라우저의 탭 둘이 같은 key 면 relay 가 「같은 key 가 다시 붙으면 옛 연결을 닫는다」로 2초마다 서로를 밀어낸다
- WebGL 에서도 `Relay.cs` 한 파일 — hello · 플랫폼 이름 · 구운 주소 읽기를 같이 쓰고, 스레드 쪽과 브라우저 쪽만 `#if` 로 가른다. 0.9.0 은 파일 전체가 `#if !UNITY_WEBGL` 이었다
- jslib `.meta` 에 `defineConstraints: CONTROL_CLI` 를 걸지 않았다 — Release 빌드에서 jslib 가 빠지는데 C# 의 `DllImport` 도 빠지니 걸어도 되지만, `extraScriptingDefines` 로 켠 정의를 plugin 판정이 보는지 확인할 길이 CI 뿐이라 위험을 안 산다. 안 불리는 함수 몇 개라 Release 크기에 거의 안 든다
- compile-check 에 `webgl` 구성(판마다 `UNITY_WEBGL` · 옛 Input, `UNITY_ANDROID` 를 뺌) — 이 맥 6000.0 네 구성 초록
- sample WebGL — 6000.0 · 옛 Input 하나. 압축 끔(`python3 -m http.server` 로 열리게) · 캔버스 405×900(폰 · PC 와 같은 세로, 노트북 화면에 들게)

## 2026-11-13 — P3-B 실기기 (이 맥 Chrome 157 · sample run 43365234863 · 커밋 3ae9719)

- 결과 — WebGL(6000.0 · 옛 Input · IL2CPP) 을 `python3 -m http.server` 로 열고 `?controlcli=ws://127.0.0.1:13101` → `open --relay --game <key>` → conform 「통과 52 · 실패 0 · 미실행 1」(일시정지 줄 — 게임 밖 길 없음). 위험 셋 — ① `WaitForEndOfFrame` 뒤 `ReadPixels` 스크린샷 · PNG 줄 초록(검은 화면 아님) ② 손으로 짠 relay WebSocket 이 Chrome 클라이언트(마스크 · deflate 제안 · Origin)를 그대로 받음 ③ 뒤로 간 탭 — 아래
- 걸린 것 — 처음 두 번은 「C drag Item via … duration」부터 줄줄이 15초 시간 초과(통과 35 · 33). 게임 안에서 재 보니 5초에 frameCount 8 · `unscaledDeltaTime` 1.0 — Chrome 이 가려진 창(이 맥은 사람이 없어 다른 창 · 잠금 화면 뒤)의 timer 를 초당 1번으로 늦췄다. `runInBackground` 가 켜져 있어 rAF 대신 setTimeout 으로 돌다가 그 1초 늦추기에 걸린다. 1초 끌기가 24초 걸려 답을 미룬 채 다음 명령이 다 막혔다. Chrome 확장 도구가 탭을 건드리면 120fps 로 돌아와 「멈췄다 풀린」 것처럼 보였다
- 해결 — 사용자 Chrome 대신 `--user-data-dir=<job tmp>` · `--disable-background-timer-throttling --disable-backgrounding-occluded-windows --disable-renderer-backgrounding` 로 따로 띄운 Chrome 에서 60fps · 52/0/1. README WebGL 절에 같은 명령을 적었다
- 그래서 고친 SDK(7500c42) — ① WebGL 은 답을 미룬 명령을 거둘 스레드가 없어(TCP 는 `Ask` 가 10초 뒤 State 3) 미룬 명령 하나가 멈추면 뒤가 끝없이 막혔다 → `Update` 가 `Answer` 요청의 나이를 보고 10초 넘으면 남은 가짜 입력을 거두고 시간 초과로 답한다 ② WebGL `Application.identifier` 가 비어 relay key 가 `@<id>` · conform 머리가 「 1.0」이었다 → 비면 `productName`. 고친 판(sample run 43376280037 · fb87e43)도 같은 Chrome 에서 52/0/1, conform 머리가 「control_cli sample 1.0」

## 2026-11-13 — P3-C 설계 ([p3c-plan.md](p3c-plan.md))

- SDK · CLI 는 그대로 — Linux 플레이어는 데스크톱 길(`TcpListener` · 스레드 · `ClientWebSocket`)이고 `Relay.cs` 가 이미 `LinuxPlayer` 를 「Linux」로 부른다. 없던 것은 Linux 빌드와 그 빌드로 돈 conform 뿐이라 판을 올리지 않는다(tag 없음)
- 실측 자리 — 이 맥엔 리눅스 기계가 없다. Docker Desktop 의 `--platform linux/amd64` 컨테이너(Apple Silicon 위 Rosetta 흉내, `uname -m` 이 `x86_64`) + Xvfb + Mesa llvmpipe(OpenGL 4.5 Core)
- CLI 도 같은 컨테이너에서 — SDK 가 `127.0.0.1` 에만 열어 `docker -p` 로는 못 닿는다. CLI 는 JS 라 컨테이너 안 node 22 로 `open --pc --app` 이 그대로 돈다. Linux 의 `launch` · `stop` 도 함께 본다
- sample 잡은 6000.0 · 옛 Input 하나 — PC Input System 길은 macOS 잡이 실측했고 C# 이 같다

## 2026-11-13 — P3-C 실기기 (이 맥 Docker · sample run 43381678078 → 43387721549)

- 첫 빌드(Mono)는 Docker 에서 못 뜬다 — 그래픽(Mesa llvmpipe · OpenGL 4.5 Core)까지 뜬 뒤 `MonoManager ReloadAssembly` 에서 `x86-codegen.h:410 offset == (gint32)offset` 으로 죽는다. Rosetta 가 mmap 을 실제 x86-64 리눅스와 다른 자리에 줘 Mono JIT 의 32비트 상대 호출이 안 닿는 것으로 보인다. `MONO_ENV_OPTIONS=--interpreter` · `--aot=full` 은 Unity 플레이어가 안 먹는다. Docker 설정을 Rosetta → QEMU 로 바꾸는 길은 이 맥의 다른 컨테이너까지 다시 띄워 쓰지 않았다
- 그래서 Linux sample 은 IL2CPP — JIT 가 없고, game-ci 의 Linux 이미지가 이미 `ubuntu-6000.0.84f1-linux-il2cpp-3` 라 그대로 굽는다. 폰 QA 빌드와 같은 백엔드라 실제 게임에도 가깝다. mac · Windows 는 리눅스 CI 가 그 IL2CPP 를 못 구워 Mono 그대로
- 결과 — IL2CPP 판(run 43387721549 · a4f15de)을 같은 컨테이너에서 `open --pc --app /game/control-cli-sample.x86_64` → conform 「통과 52 · 실패 0 · 미실행 1」, 두 번 돌려 두 번 같다(일시정지 — PC 와 같음). 그래픽은 Vulkan 이 아니라 OpenGL 4.5 Core(llvmpipe)로 떴다
- 위험 셋 — ① Rosetta 위 프레임: llvmpipe 소프트웨어 그리기로도 끌기 · 길게 누르기 duration 줄이 시간 한도 안 ② 스크린샷 · PNG 는 검지 않다(540×1200 세로 창 그대로) ③ Xvfb 에 창 관리자가 없어도 초점 · 마우스 좌표 줄이 다 초록. CLI 의 Linux `launch` · `close`(SIGTERM) 도 됐다
- 남은 흠 — Mesa GL 에서 WorldCube 가 분홍(셰이더 변형 없음)으로 그려진다. 누르기 · 찾기와는 상관없어 그대로 둔다. 소리 장치가 없어 FMOD 오류가 개발 콘솔에 뜨지만 `errors`(예외)에는 안 든다

## 2026-11-13 — P4 설계 ([p4-plan.md](p4-plan.md))

- 드라이버 = 언어마다 의존 없는 파일 하나 — 손으로 쓴 연결(주소 · TCP · relay · JSON · 오류)과 생성 칸(명령마다 메서드)이 한 파일. 생성기(`src/drivers.ts`, `npm run drivers`)는 「생성」 표시 줄 사이만 다시 쓴다. 템플릿을 TS 글자로 감싸면 손 부분을 그 언어로 고치기 어렵고, 템플릿 · 결과 두 벌이 생긴다
- conform 은 다리로 — 52줄을 넷에 옮기면 1,500줄이 넘고 엔진이 늘 때마다(P6~) 넷을 같이 고쳐야 한다. 다리(stdin 명령 한 줄 → 그 언어 드라이버 메서드 → stdout 답 한 줄)를 두고 `conform --driver` 가 같은 차례를 보낸다. 명령 이름 → 메서드, 칸 → 인자, 연결, JSON 이 모두 그 언어 코드라 드라이버의 모든 층을 지난다. Python 은 `getattr` + 키워드라 메서드 꼴을 그대로 지나고, C# · Java 는 dispatch 도 생성한다
- Robot 은 따로 안 만든다 — Robot 이 Python 클래스를 라이브러리로 받아 메서드가 키워드가 된다(`find_all` → `Find All`, 고를 칸 `inactive=${True}`). 명령 층은 Python conform 이 덮고, `drivers/robot/standard.robot` 7줄이 키워드 이름 · 인자 · 실패 꼴을 본다
- 고를 칸 — Python 키워드 전용(`*`), C# 이름 있는 기본값 null, Java `Map<String, ?>`(모르는 이름은 `IllegalArgumentException` — 틀린 칸 이름을 조용히 버리지 않게). 낮은 길은 `send(cmd, args)` — `call` 은 명령 이름이라 피했다
- 연결 주소 하나 — `tcp://host:port` 또는 relay `http(s)://<relay>/games/<key>`, 토큰은 CLI 와 같은 `CONTROL_CLI_RELAY_TOKEN`. 명령마다 새로 잇는다(TS `tcpLink` 와 같은 길). 팜 · usbmuxd 는 넣지 않았다(팜 토큰 길 401 · iPhone 은 TS 만)
- Java JSON 은 손으로 — 표준 JSON 이 없고 Maven 없이 `java ControlCli.java` 로 돌게 하려고. 정수인 double 은 `2` 로 쓴다(SDK `JsonUtility` 의 int 칸)
- Java `HttpClient` 는 HTTP/1.1 로 고정 — 기본값이 `http://` 에 `Upgrade: h2c` 를 붙이고, relay(Node `http`)는 Upgrade 머리가 있는 요청을 `upgrade` 로 넘겨 WebSocket 이 아니면 끊는다(「header parser received no bytes」)
- 판 — CLI 만 0.11.0(`conform --driver`), SDK 는 0.10.0 그대로. instrument 기본 ref 가 `v<CLI 판>` 이라 합친 main 에 `v0.11.0` tag 를 찍는다(그 커밋의 SDK 는 0.10.0)

## 2026-11-13 — P4 실측

- 가짜 표준 화면(`npm test` · CI `drivers` 잡) — Python · Java · C# 다리가 TCP · 토큰 relay 둘 다 「통과 52 · 실패 0 · 미실행 1」(일시정지 — 앱을 뒤로 보낼 길 없음), 틀린 토큰은 relay 거절 글로 실패. Robot suite 7줄 초록
- 이 맥 macOS 앱(sample run 43387721549 · 6000.0 옛 Input · Mono · SDK 0.10.0) `open --pc --app` → Python 다리 두 판 · Java 다리 모두 「통과 52 · 실패 0 · 미실행 1」. 화면이 잠들고 잠겨 `caffeinate -d -u -t 900` 을 걸고 돌렸다
- C# · Robot 실기기는 못 했다 — 이 맥에 dotnet · robot 이 없고, `brew install dotnet` · venv `pip install robotframework` · 이미 받아 둔 `mcr.microsoft.com/dotnet/sdk:8.0` 컨테이너로 띄우기를 모두 자동 권한이 막았다. 사용자가 깔아 주면 README 「드라이버」 명령 그대로 돌린다

## 2026-11-13 — P6 설계 ([p6-plan.md](p6-plan.md))

- 판 — Godot 4.5 이상. plan.md 는 4.3+ 였지만 스크립트가 엔진 로그를 받는 길(`Logger` · `OS.add_logger`)이 4.5 에 생겼다 — 없으면 logs · errors 가 빠진다. 4.5 는 2025-09 판이라 바닥으로 삼고 CI 는 4.5.2 · 4.7.2(지금 최신) 둘
- SDK = GDScript 애드온 하나(`sdk/godot/addons/control_cli`) — autoload 가 매 프레임 TCP 를 훑고(스레드 없음) 명령을 받은 차례로 하나씩 돌린다. 누르기 · 끌기 · 키 · 스크린샷은 코루틴(`await process_frame`)으로 끝난 뒤 답한다. relay 는 `WebSocketPeer` 한 벌이 PC · 폰 · 웹 모두(Unity 는 ClientWebSocket · jslib 둘)
- instrument — Unity 는 UPM git 주소(`--ref`)지만 Godot 는 패키지 관리자가 없다. CLI npm 패키지에 `sdk/godot` 을 싣고 그대로 복사한다 — CLI 판 = SDK 판이라 `--ref` 를 받지 않는다. CI 는 체크아웃한 CLI 로 돌려 PR 의 SDK 가 들어간다. relay 주소는 `project.godot` 의 `[control_cli] relay` — 내보낸 빌드는 .txt 를 안 싣지만 프로젝트 설정은 실린다
- conform 엔진 표 — 차례 · 기대값은 한 벌로 두고 이름 꼴만 `Sample`(`UNITY` · `GODOT`)에서. Godot 는 같은 이름 형제를 못 둬(자동으로 이름을 바꾼다) Bag 칸이 `Slot0~3` · 선택자 `//Bag/*`. Unity 에만 있는 UI(TMP · UI Toolkit) 줄은 `ui` 표시로 「godot 표준 화면에 없음」 미실행. 옛 SDK(engine 없음)는 Unity
- 칸 주소 `[클래스.]칸` — Unity 꼴 `컴포넌트.칸` 을 그대로 받으려고 앞 낱말이 노드의 클래스 줄기 · 스크립트 이름이면 뗀다(`TouchProbe.Say` · `Label.text`). 나머지는 `get_indexed`(`position.y` → `position:y`)라 값 타입 칸 되써 넣기를 Godot 가 한다
- 영구 id — Godot 는 장면 파일에 노드 id 가 없다(판마다 다름). 「열린 장면 파일 경로 :: 뿌리부터 경로」의 hash 로 — 다시 열어도 같고, 실행 중 만든 노드(owner 없음) · 실행 중 instantiate 한 장면은 instance id 라 conform 의 SecondSaved · SecondMarker 기대와 같다
- 입력 — 손가락은 `InputEventScreenTouch` · `ScreenDrag` 로 넣고 단추 · Control 은 Godot 의 「터치로 마우스 흉내」로 눌리게 둔다(진짜 폰과 같은 길). 저장 값은 Godot 표준이 없어 `ConfigFile` 하나(`control_cli/prefs_file`)

## 2026-11-13 — P6 실측 (CI run 43401271272 → 43402118931 · 이 맥)

- 첫 CI(43401271272) — 25 통과. GDScript 파싱 오류 하나(`var bit := 1 << (e.button_index - 1)` — 타입 없는 값에서 `:=` 로 타입을 못 정함)로 `fake_input.gd` 가 통째로 안 실려 입력 줄이 다 「처리하다 멈춤」. 이 맥에 Godot 가 없어 문법은 CI `--import` 로 본다 — `:=` 는 오른쪽 타입이 정해질 때만, 하위 클래스 칸을 읽는 인자는 타입을 비운다(GDScript 는 `is` 뒤에도 타입을 좁히지 않을 수 있다)
- type 거르기 — LineEdit 는 `text_changed` 를 프레임 끝으로 미룬다. 글자를 한 프레임에 다 밀면 거르기가 끝에 한 번만 돌아 「qa_user0」. 글자마다 한 프레임을 넘겨 사람이 칠 때 차례로 「qauser01」
- pointer enter · exit — 4.5 는 `NOTIFICATION_MOUSE_ENTER` 가 `mouse_entered` 를 내지만 4.7 은 안 낸다. 알림을 보내고 신호가 안 났을 때만 직접 낸다(두 번 나지 않게)
- 웹 hover — 진짜 마우스가 캔버스 밖이면 Godot 루트 창(`mouse_in_window`)이 가짜 마우스의 hover 를 세지 않는다(PC · xvfb 는 셌다). 옮긴 뒤 `gui_get_hovered_control()` 이 그 자리 Control 이 아니면 SDK 가 enter · exit 신호를 낸다 — Godot 가 잡은 곳(PC)은 손대지 않는다
- 결과 — CI 4.5.2 · 4.7.2 xvfb(Mesa llvmpipe · gl_compatibility), 이 맥 macOS 앱(Linux 러너가 구운 ad-hoc 서명 universal 이 그대로 떴다), 이 맥 Chrome 웹(`python3 -m http.server` + `?controlcli=ws://127.0.0.1:13101` + 늦추기 끈 Chrome) 모두 「통과 47 · 실패 0 · 미실행 6」
- relay 에 같은 앱 탭이 둘이면(옛 탭이 끊긴 채 남음) `--game` 이 못 고른다 — 신호가 끊긴 쪽은 잠시 뒤 빠진다
- Android — 미리 지은 템플릿 APK(`android_debug.apk`, gradle 빌드 없음)에 잡마다 `keytool` 로 만든 debug keystore(`GODOT_ANDROID_KEYSTORE_DEBUG_*` 환경 변수)로 서명. TCP 서버에 `permissions/internet` 이 필요하다. RF9R408GKRR 에 adb 로 깔고 `monkey` 로 켜 `open --usb` → 47/0/6. 일시정지는 adb 홈 → 다시 켜기로 `game.paused` · `game.resumed` 손 확인(Unity 는 팜 Appium 길이 conform 줄로 본다)
- 기다림은 벽시계로 — `create_timer` 는 프레임 delta(다듬기)로 세어 xvfb 의 느린 프레임에서 1.5초 키가 1.5초 전에 끝났다(run 43403244582, 4.7.2 하나만 46/1). `Time.get_ticks_msec` 가 끝날 때까지 프레임을 넘긴다

## 2026-11-14 — P5 설계 ([p5-plan.md](p5-plan.md))

- 인스펙터 = CLI 가 띄우는 로컬 HTTP 서버 + HTML 한 장(`src/inspect.ts` 안 글자 — tsc 가 HTML 파일을 dist 로 옮기지 않아서). 명령은 통신 꼴(`tree` · `find-at` · `components` · `members` · `get` · `click` · `type` · `key` · `screenshot`)만 써 Unity · Godot 를 가리지 않는다
- 보안 — `127.0.0.1` 만 듣고 띄울 때마다 새 토큰(32자). POST 는 `X-Inspect` 머리(남의 사이트는 머리를 붙이면 CORS preflight 에 막힌다), 스크린샷은 `<img>` 라 `?t=`. 다른 사이트가 localhost 로 게임 명령을 쏘는 길(CSRF · DNS rebinding)을 막는다
- 기록 단계는 동작 셋(click · type · key) · 확인 둘(글자 「들어 있다」 · 칸 값 「같다」)만 — 좌표 · 끌기는 주소가 없어 케이스에 못 쓴다(Ran 줄 규칙). 확인은 기다림 꼴(TS 는 `waitFor` · `waitForProp`, 다른 언어는 생성 파일 안 `until` 10초 · 0.3초) — 누른 뒤 화면이 바로 안 바뀐다
- 내보내기는 언어마다 손으로 쓴 줄 표(`recorder.ts` 의 `EXPORT`) — 드라이버 생성기(`drivers.ts`)처럼 commands.json 에서 뽑지 않았다. 기록할 수 있는 명령이 셋뿐이고 TS `Game` 메서드 꼴이 commands.json 과 달라서(click 의 옵션 묶음 · waitFor). 기록 명령을 늘리면 그때 생성으로
- 칸 값 견주기 — Python `== json.loads(…)`, Java 는 두 쪽을 드라이버 `Json.write` 로 맞춰 글자 비교(수는 Double 로 읽혀도 정수면 `2`), C# `JsonNode.DeepEquals`(.NET 8+), Robot `${{json.loads($want)}}`
- 비밀번호 칸 — `type` 답이 `***` 면 글자 대신 `secret: 'SECRET_<칸 이름>'` 를 적고 내보낸 파일 · replay 는 그 환경 변수에서 읽는다. 기록 파일의 secret 은 `SECRET_` 로 시작해야 한다 — 남이 고친 기록이 `PLATFORM_APPIUM_TOKEN` 같은 변수를 게임 칸에 넣지 못하게
- 마지막 연결 — `open` 이 연결 칸(`--usb` · `--pc` · `--ios` · `--relay [주소]` · `--game` · `--udid` · `--port` · `--url`)을 `last-open.json` 에, `--app` · 토큰은 안 적는다. `inspect` 는 세션이 없으면 그것으로 `open` 을 다시 부른다(이미 켜진 게임에 붙기)
- 세션이 `open --port` 를 기억한다(`Session.port`) — 전에는 명령마다 `--port` 를 줘야 했고, 빠뜨리면 기본 13100 으로 갔다. inspect 가 다시 연 세션이 13100(그때 USB 폰 adb forward)으로 명령을 보낸 것을 테스트가 잡았다

## 2026-11-14 — P5 실측 (PR #29 · CI run 43459774194 · 이 맥)

- 내보낸 TS 시험 — 저장소 안 임시 폴더(`.recorder-*`)에 써야 `import 'control-cli'` 가 package 자기 참조로 dist 를 찾는다. `node --test` 안에서 `node --test` 를 띄우면 물려받은 `NODE_TEST_CONTEXT` 때문에 안쪽 결과가 바깥으로 가고 종료 코드가 0 — 띄울 때 그 변수를 지운다(`fake-game.ts` 의 `exec`)
- CI `drivers` 잡 — Python · Java · C# · Robot 내보낸 파일이 가짜 표준 화면에 초록(건너뜀 0). C# 는 드라이버 csproj · ControlCli.cs 옆에 Recorded.cs(최상위 문장)를 두고 `dotnet run`
- 이 맥 — 13100 을 P6 이 남긴 `adb forward`(RF9R408GKRR · Godot 샘플)가 잡고 있어 지웠다(`adb -s RF9R408GKRR forward --remove tcp:13100`, `open --usb` 가 다시 건다)
- Unity 6000.0 macOS 앱(P4 의 sample run 43387721549 · SDK 0.10.0) · Godot 4.7.2 macOS 앱(P6 run 43402867597 · SDK 0.1.0) 둘 다 — `inspect --headless` 의 HTTP 길로 트리(56 · 52개) · 스크린샷 · `find-at` · components 를 받고 5단계(type · click · 글자 확인 · key · 칸 값 확인)를 기록 → 앱을 새로 켜 `replay` 통과, 언어마다 앱을 새로 켜 내보낸 TS(`node --test`) · Python · Java 통과. Godot 칸은 `Node3D.position`
- Chrome 손 확인(Godot) — 스크린샷을 눌러 LoginButton 고르기 → 누르기(게임 글자 「login qauser01 2」) → Button 칸 목록 → `Button.text` 값 확인 → TS 내보내기가 화면에 떴다. 칸 목록이 길어 Recorder 를 밀어내 목록을 32vh 상자로
- 글자 확인은 「지금 글자」를 적어 누른 횟수(`login qauser01 1`)까지 들어간다 — 앱을 새로 켜야 다시 맞는다. 기록을 고쳐 앞부분만 남기면 된다(들어 있다 비교)
- 판 — CLI 0.13.0(inspect · replay · export · `linkTo`), Unity SDK 0.10.0 · Godot SDK 0.1.0 그대로

## 2026-11-14 — P4 C# · Robot 실기기

- 사용자 「내가 원격이니깐 네가 해」로 깔기를 맡겼다 — `brew install dotnet` 은 .NET 11.0.100 이 왔다. 드라이버 csproj 가 net8.0 · `RollForward Major` 라 그대로 빌드 · 실행. brew dotnet 은 `DOTNET_ROOT=/opt/homebrew/opt/dotnet/libexec` 를 줘야 한다. robot 은 `pipx install robotframework`(7.5.1 · `~/.local/bin`)
- 이 맥 `npm test` 의 drivers.test 가 건너뜀 0 으로 15/15
- Unity 6000.0 macOS 앱(SDK 0.10.0) — `conform --driver 'dotnet run --project drivers/csharp'` 「통과 52 · 실패 0 · 미실행 1」, Robot `standard.robot` 7/7. Godot 4.7.2 macOS 앱(SDK 0.1.0) — C# 다리 「통과 47 · 실패 0 · 미실행 6」(Godot 기준값). Robot 표준 suite 는 Unity 이름(`//Bag/Slot`)이라 Godot 엔 안 돌렸다
- P5 Recorder 가 내보낸 C#(`Recorded.cs` 를 드라이버 csproj 옆에 두고 `dotnet run`) · Robot 기록 — 두 앱 다 통과. 이로써 다섯 언어 모두 이 맥 실기기 초록

## 2026-12-02 — L1 설계

- 명령 이름은 `texts`. 번호 뒤만 주는 명령(`errors` · `logs` · `events`)이 모두 복수 명사라 맞췄다
- 훑기는 처음 `texts` 를 받을 때 시작한다. 늘 켜 두면 SDK 를 넣은 QA 빌드가 모두 매 프레임 비용을 낸다(성능 시험에도). 시작할 때 떠 있던 글자를 적지 않으니 첫 답의 `last` 는 0 이다
- 바뀜을 알리는 이벤트를 쓰지 않고 매 프레임 훑는다. uGUI `Text` 는 엔진 전체 이벤트가 없고 Godot Label 도 글자 바뀜 시그널이 없다. TMP 이벤트만 쓰면 엔진 · UI 마다 다르게 된다
- Unity 는 트리 전체(`Tree.ChildrenOf`)를 매 프레임 내려가지 않고 `FindObjectsOfType<Text>` · `<TMP_Text>` 로 찾는다. 트리를 내려가면 노드마다 List 를 만들어 매 프레임 GC 쓰레기가 수백 KB 생긴다. UI Toolkit 만 문서 트리를 내려간다(컨트롤 속 비밀번호 글자를 안 보려고)
- 경로는 적을 때만 센다(`Tree.PathOf` · `Nodes.path_of`). 트리를 처음부터 찾아 내려가 비싸지만 바뀐 글자에만 든다
- Unity 는 `LateUpdate` 에서 훑는다. 게임이 `Update` 에서 바꾼 글자를 그 프레임에 본다. Godot 은 SDK autoload `_process` 가 장면 노드보다 먼저 돌아 한 프레임 늦게 보지만 놓치지는 않는다

## 2026-12-02 — L1 확인

- 이 맥 — CI 가 구운 macOS 샘플(sample run 46793957195 · Unity 6000.0.84f1 · 옛 Input · SDK 0.15.0) conform "통과 56 · 실패 0 · 미실행 5"(미실행은 패드 넷 · 일시정지). L1 줄 통과
- 이 맥에서 Unity 6000.3.10f1 로 직접 구운 샘플(옛 Input)은 L1 줄은 통과하지만 옛 Input 탐침 줄 8개(TouchText · InputText)가 실패했다. main SDK 0.14.0 으로 같은 방법으로 구워도 같은 8개가 실패해서 이번 변경과 관계없다. 체크리스트 "남은 일"로 옮겼다
- 장면을 바꾸면 새로 뜬 글자가 모두 기록된다(Second 를 열자 21개 · `/SecondDocument/SecondPanel/SecondScroll/Label[0]` 같은 UI Toolkit 경로). 첫 `texts` 의 `last` 는 0
- Godot CI 4.5.2 · 4.7.2 conform "통과 51 · 실패 0 · 미실행 10"(nested 때 50 에서 L1 줄 하나가 늘었다)
- CI — sample 빌드 11개(Android · iOS · WebGL · Linux · macOS · Windows) 통과, `conform-windows` "통과 60 · 실패 0 · 미실행 1"(미실행은 PC 일시정지), sdk-compile 3판 · cli(ubuntu · windows) · drivers 통과

## 2026-12-02 — L2 설계 ([l2-plan.md](l2-plan.md))

- 명령은 둘이다. 등록하는 `watch` 와 기록을 받는 `changes`. 번호 뒤만 주는 명령이 모두 복수 명사(`errors` · `logs` · `events` · `texts`)라 `changes` 로 맞췄다
- `watch` 하나가 `get` 과 `static-get` 을 함께 받는다. `target` 이 없으면 static 주소다. 리니지 라이크 값(아데나 · 경험치)은 싱글턴 매니저에 있는 일이 많아 static 감시가 꼭 있어야 한다
- 기록 줄에 `before` 를 넣었다. 케이스가 경로마다 앞 값을 들고 있지 않아도 되고, `dropped` 로 앞 줄이 밀려나도 줄 하나로 "얼마에서 얼마로" 를 안다
- 등록할 때 찾은 오브젝트를 들고 있다가 없어지면 주소로 다시 찾는다. 매 프레임 주소로 찾으면 트리를 내려가며 GC 쓰레기가 생긴다(L1 과 같은 이유)
- 값은 가리지 않는다. 케이스가 직접 고른 칸이고 `get` 도 가리지 않는다
- 값 비교는 `get` 답의 JSON 글자로 한다. Unity 는 `Props.Get` 답 `{"ok":true,"value":…}` 에서 값만 떼고, Godot 는 `JSON.stringify` 로 견준다(GDScript `==` 는 타입이 다르면 오류가 날 수 있다)

## 2026-12-02 — L2 확인

- 이 맥 — 6000.3.10f1 로 직접 구운 macOS 샘플(Input System · `-activeInputHandler 1` · SDK 0.16.0 `file:`) conform "통과 61 · 실패 0 · 미실행 1"(미실행은 PC 일시정지). L1 때 옛 Input 으로 구워 실패하던 탐침 줄 8개도 Input System 빌드에서는 통과했다
- 같은 앱에서 static 칸을 연달아 세 번 바꾸면 세 줄(`watch-… → rapid-a → rapid-b → rapid-c`)이 남는다. `scene-load Sample` 로 StatusText 를 새로 만든 뒤 바꾼 값도 `target: StatusText` 로 남았다(없어진 오브젝트를 주소로 다시 찾음). conform 의 장면 줄(Sample 을 다시 연다)이 지난 뒤에도 감시가 이어졌다
- Godot CI 4.5.2 · 4.7.2 conform "통과 52 · 실패 0 · 미실행 10"(L1 때 51 에서 L2 줄 하나가 늘었다)
- CI(sample run 46804841378) — `conform-windows` "통과 61 · 실패 0 · 미실행 1"(미실행은 PC 일시정지), 빌드 9개 통과. 6000.0 Android(옛 Input) · StandaloneOSX(Input System) 두 빌드는 game-ci CLI `GitHub API returned 403`(러너 사정)이라 실패한 잡만 다시 돌려 11개 모두 통과했다. cli · drivers · sdk-compile · godot 통과

## 2026-12-02 — L3 설계 ([l3-plan.md](l3-plan.md))

- 글자 키는 따옴표를 붙인다(`Stats["STR"]`). 따옴표 없는 `[n]` 은 목록 순번과 같은 글자라, 사전이면 정수 키로 읽는다. 따옴표 없는 글자 키(`Stats[STR]`)를 받으면 정수와 글자가 섞여 사전의 키 타입마다 뜻이 달라진다
- Unity 는 키 글자를 사전의 키 타입(`IDictionary<K,V>` 의 K)으로 바꾼다. `set` 이 값 글자를 칸 타입으로 바꾸는 `Parse` 를 그대로 쓴다. 그래서 열거 키 사전(`Dictionary<Stat, int>`)도 `["STR"]` 로 읽는다. 샘플 `Stats` 를 열거 키로 둔 것도 이 길을 conform 이 지나게 하려고다
- Godot 는 String 키를 먼저 찾고 없으면 StringName 키를 찾는다. 판마다 두 키를 같게 보는지 확실하지 않아 둘 다 본다. GDScript 열거는 정수라 Unity 처럼 이름으로 바꾸지 않는다
- 기능 이름은 `keys`. 옛 SDK 에 `["` 가 든 경로를 보내면 "원소 번호는 정수로" 라고 답해 무엇을 올릴지 모른다. CLI 가 보내기 전에 판을 알린다
- 없는 키의 실패 글은 있는 키를 앞 20개만 붙인다. 인벤토리 사전은 수백 개라 다 붙이면 실패 글이 화면을 덮는다

## 2026-12-02 — L3 확인

- 이 맥 — CI 가 구운 macOS 샘플(sample run 46814719992 · Unity 6000.0.84f1 · 옛 Input · SDK 0.17.0) conform "통과 58 · 실패 0 · 미실행 5"(미실행은 패드 넷 · 일시정지). L3 줄 통과
- 같은 앱 손 확인 — `Stats["STR"]` 10 · `Stats[1]`(열거 정수) 7 · `Stats.Count` 2 · `Items[1001]` "sword" · `watch … Stats["DEX"]` 7. `Items["abc"]` 는 "Int32 로 바꿀 수 없습니다", `Waves["x"]` 는 "사전이 아니라(List<Wave>)", `Stats[STR]` 은 따옴표로 쓰라는 글, `set … Stats["STR"]` 은 읽기만이라는 글. `members TouchProbe.Stats` 는 `count` 2 · `items` `["[STR, 10]","[DEX, 7]"]`
- 열거 키 사전에 없는 이름(`Stats["LUK"]`)은 키 타입으로 바꾸다 실패해 있는 키가 안 붙었다. 바꾸기 실패에도 있는 키를 붙이게 고쳤고, 다시 구운 앱(sample run 46820155608)에서 "— 있는 키: STR · DEX" 를 확인했다
- Godot CI 4.5.2 · 4.7.2 conform "통과 53 · 실패 0 · 미실행 10"(L2 때 52 에서 L3 줄 하나가 늘었다)
- CI(sample run 46820155608) — 빌드 11개 통과, `conform-windows` "통과 62 · 실패 0 · 미실행 1"(미실행은 PC 일시정지). 앞 run 46814719992 에서는 6000.0 StandaloneOSX(Input System) 빌드가 game-ci CLI `GitHub API returned 403`(러너 사정)으로 떨어졌고, 고친 커밋의 새 run 에서 통과했다. cli · drivers · sdk-compile · godot 통과

## 2026-12-02 — L4 설계 ([l4-plan.md](l4-plan.md))

- 인자는 `--control-cli-port=<n>` 한 형태다. Godot 문서가 엔진이 모르는 인자를 바꾸거나 버릴 수 있다고 해서, 띄어 쓴 두 토큰보다 한 토큰이 안전하다. Godot 는 `--` 뒤 사용자 인자도 같이 본다
- 빈 포트를 SDK 가 알아서 고르지 않는다. 그러면 CLI · PC 에이전트가 어느 포트에 붙을지 알 수 없다
- relay key 에 포트를 붙인다(13100 이 아닐 때만). 한 PC 의 클라이언트 둘은 기기 id 가 같아 relay 를 구운 빌드면 서로를 밀어낸다. 13100 게임의 key 는 그대로라 QA Hub 가 쓰는 key 는 바뀌지 않는다
- Unity 가 포트를 못 열면 예외 대신 경고만 남긴다. Godot 는 이미 그렇고, 인자를 빼먹은 둘째 클라이언트가 relay 까지 못 거는 일을 막는다

## 2026-12-02 — L4 확인

- 이 맥 — CI 가 구운 macOS 샘플(sample run 46829369617 · Unity 6000.0.84f1 · 옛 Input · SDK 0.18.0)을 `-s a open --pc --app` · `-s b open --pc --app … --port 13102` 로 둘 띄웠다. `lsof` 에 13100 · 13102 가 프로세스마다 하나씩 열렸고, 둘째 · 첫째 차례로 conform 해 둘 다 "통과 58 · 실패 0 · 미실행 5"(L3 과 같다)
- 같은 앱을 인자 없이 하나 더 띄우면 "127.0.0.1:13100 를 열지 못했습니다(AddressAlreadyInUse)" 경고만 남고 첫째는 그대로 답했다
- CI Windows(run 46829369617) — 첫째 · 둘째(13102) 모두 "통과 62 · 실패 0 · 미실행 1". Godot 4.5.2 · 4.7.2 — 엔진 인자 앞에 `--control-cli-port=13102` 를 그대로 붙여도 둘째가 13102 를 열었고 둘 다 "통과 53 · 실패 0 · 미실행 10"
- CLI Windows 테스트의 PC 가짜 게임은 node 라 `--control-cli-port` 를 모르는 옵션으로 보고 바로 꺼진다(종료 코드 9). Windows 에서만 가짜 게임을 13100 에 열고 `--port` 를 뺐다. 인자 넘기기는 launch 테스트가 셸 스크립트로 본다
- 첫 CI 에서 6000.0 WebGL 은 il2cpp 가 Segmentation fault 로, StandaloneOSX(Input System)는 game-ci CLI `GitHub API returned 403` 으로 떨어졌다. 둘 다 러너 사정이라 떨어진 잡만 다시 돌렸다
- relay key 의 `:<포트>` 는 relay 테스트로만 봤다. relay 를 구운 빌드 실측은 체크리스트 "남은 일"로 옮겼다

## 2026-12-02 — L5 설계 ([l5-plan.md](l5-plan.md))

- 명령은 `search` 하나에 `next` 칸을 둔다. 처음 검색과 다음 검색은 같은 값 비교를 쓰고, 다음 검색은 후보만 다시 읽는 차이뿐이다
- 다음 검색은 후보를 `get` · `static-get` 함수로 다시 읽는다. 찾은 주소가 `get` · `watch` 에 그대로 쓰이는지 매번 확인하는 셈이다
- 값 비교는 Unity 는 `get` 답 JSON 글자로 한다(`507` 은 int 507 · float 507 · double 507.0 이 모두 같은 글자). 숫자 글자면 숫자 칸, 아니면 글자 칸(열거 이름 포함). 참거짓은 보지 않는다. true 가 수천 개라 좁힐 수 없다
- 게임 스크립트 칸만 본다. Unity 는 엔진 · UI 어셈블리 컴포넌트(Text.text), Godot 는 엔진 칸(Label.text)을 빼서 화면 글자가 후보에 섞이지 않게 했다. 화면 글자는 L1 `texts` 가 맡는다
- Unity 는 필드만 읽는다. 속성 getter 는 게임 코드를 돌려 부작용이 날 수 있다. 자동 속성은 숨은 필드 `<Gold>k__BackingField` 를 속성 이름으로 적어 `get` 이 속성으로 읽게 했다
- Unity 는 게임 타입의 static 필드도 본다. 서버 값을 일반 C# 싱글턴에 두는 게임이 많다. static 필드를 읽으면 아직 안 돈 static 생성자가 돈다(ponytail 주석). Godot 는 class_name 스크립트 static 변수를 안 본다. autoload 는 노드라 훑는다
- 4단 · 원소 100개 · 후보 10000개에서 멈춘다. 처음 검색은 `1` 같은 흔한 값이면 수만 개가 될 수 있어 `capped` 로 알리고 더 드문 값을 쓰게 한다
- conform 은 샘플에 정수 칸 `Gold` 를 더해 시각으로 만든 9자리 수를 넣고 찾는다. 다른 칸과 겹치지 않고 판마다 바뀐다

## 2026-12-02 — L5 확인

- 이 맥 — CI 가 구운 macOS 샘플(sample run 46849557246 · Unity 6000.0.84f1 · 옛 Input · SDK 0.19.0) conform "통과 59 · 실패 0 · 미실행 5"(미실행은 패드 넷 · 일시정지). L5 줄 통과
- 같은 앱 손 확인 — `search 10` 은 `/SampleCanvas TouchProbe.Stats["STR"]`(열거 키 사전) 하나, `search sword` 는 `TouchProbe.Items[1001]`, `static-set Sample.TouchProbe.Note 7123` 뒤 `search 7123` 은 static 자동 속성을 `Sample.TouchProbe.Note`(target 없음)로 찾았다. `search 1` 은 `TouchProbe.Waves[1].Counts[0]` 하나다. 찾은 주소는 `get` 으로 그대로 읽힌다
- `search STR` 은 0개다. 사전 키는 값이 아니라 주소의 일부라 후보가 아니다
- Godot CI 4.5.2 · 4.7.2 conform 첫째 · 둘째 모두 "통과 54 · 실패 0 · 미실행 10"(L4 때 53 에서 L5 줄 하나가 늘었다)
- CI(sample run 46849557246) — 빌드 11개 통과, `conform-windows` 첫째 · 둘째 "통과 63 · 실패 0 · 미실행 1". cli · drivers · sdk-compile · godot 통과

## 2026-12-11 — M1 설계 ([m1-plan.md](m1-plan.md))

- 한 단계로 묶었다. 패드 번호(SDK)와 여러 디바이스(CLI)는 서로 안 닿지만, 요청이 하나("4인 P + 다중 디바이스")고 test_platform 이 둘을 같이 받는다
- 사용자가 정한 것(질문 창 한 번). VISION 실물 확인도 한다 · Godot 도 패드 번호를 넣는다
- Unity 2~4번 패드 키는 `Joystick<n>Button0~19` 다. KeyCode 에 이미 있어 `FakeKeys` 를 안 바꾸고, 옛 Input `GetKey(Joystick2Button0)` 도 그대로 맞는다. 1번은 하위 호환으로 `JoystickButton*` 그대로
- 프로토콜 칸 `pad` 는 SDK 가 모르면 버리고 1번으로 보낸다. 틀린 패드를 조용히 누르지 않게 caps 기능 `multipad` 를 두고 CLI(`Game.call`)가 미리 거절한다
- 할당 기록 이름은 test_platform `scripts/authoring-app-hold.ts` 가 읽는 형태(`held` · `held-<글자>` 와 옆의 `ticket` · `ticket-<글자>`)에 맞췄다. 거기서도 남은 할당으로 반납된다. 녹화 id 는 `held-` 로 시작하면 디바이스 기록으로 읽혀서 `recording-<세션>` 이다
- 자기 할당 기록이 없는 세션은 기본 세션 기록을 쓴다. 처음에는 세션마다만 보게 했다가 cli.test 가 기본으로 hold 하고 `-s=b open` 하는 흐름에서 실패했다. test_platform 도 `.control-cli/held` 를 쥔 채 `-s=g` 로 쓴다
- 빈 폰을 고르는 hold 를 동시에 부르면 같은 폰을 고를 수 있다. 고치지 않고 README 에 "차례로 · `--udid`" 로 적었다(두 번째가 409 로 거절되니 잘못 쥐지는 않는다)
- 샘플 InputText 에 `pads`(Gamepad.all 차례로 패드마다 아래 단추 1 · 0)를 더했다. conform 은 1 · 2번을 만들고 `--pad 2` 누름이 `01` 로만 보이는지 본다

## 2026-12-11 — M1 확인

- CI(sample run 48739504352). 빌드 10개 통과, `conform-windows` 첫째 · 둘째 "통과 65 · 실패 0 · 미실행 1"(패드 번호 줄 통과). Godot 4.5.2 · 4.7.2 첫째 · 둘째 "통과 54 · 실패 0 · 미실행 12". cli · drivers · sdk-compile · godot 통과
- 이 맥. CI 가 구운 macOS 샘플(6000.0.84f1 · Input System 1.11.2 · SDK 0.21.0) 새로 연 앱에서 conform 두 번 다 "통과 65 · 실패 0 · 미실행 1"(미실행은 일시정지). 패드 4개(xbox · ps5 · switch · generic)를 만들면 `devices` 가 가상 4개, 패드마다 아래 단추가 InputText `pads` 에 1000 · 0010 · 0001 · 1111 로 갔다. Switch 의 `Pad.A` 는 오른쪽 단추라 아래 단추 줄에 안 잡히는 게 맞다
- 손으로 패드 4개를 만들고 끈 앱에 conform 을 돌렸을 때 한 번 "UI Toolkit 직접" 줄이 두 번 실패했다(SecondText 가 빈 채). 새 앱 · 패드 4개가 있을 때 · 누른 뒤 · 다 끈 뒤 모두 다시 안 났다. main 빌드(PR #66 · SDK 0.20.0)도 같은 맥에서 "via 끌기" 줄이 한 번 실패했다. 둘 다 이번 변경과 닿는 곳을 못 찾아 기록만 남긴다
- VISION 은 이 맥 4723 이 안 떠 있어 `https://vision.maxihan.com/wd/hub` 로 붙었다. Commander 서버는 `49.50.143.197`(옛 101.79.19.193 은 22번이 닫혔다)
- CAT 에 넣는 DLL. CAT 빌드 67 의 ControlCli.Runtime.dll 은 SDK 0.20.0 이고 instrument 폴더 이름만 `Packages\QAHubSDK` 다(코드는 main 과 같다 · `[ControlCli]` · `--control-cli-port`). 옛 Input 길(`get_touchCount`)이 들어 있어 Input 설정은 both 다. CAT `Managed` 의 UnityEngine*.dll · Unity.InputSystem · Unity.TextMeshPro · ControlCli.Id · netstandard · mscorlib · System · System.Core 를 참조로, 정의는 CONTROL_CLI · _TMP · _INPUTSYSTEM · _IMAGECONVERSION · _UITK · _PHYSICS · _PHYSICS2D · ENABLE_INPUT_SYSTEM · ENABLE_LEGACY_INPUT_MANAGER · UNITY_6000_3_OR_NEWER 까지로 dotnet 이 굽는다. 0.20.0 소스를 같은 방법으로 구워 견주면 Unity 가 붙이는 MonoScript 정보(UnitySourceGeneratedAssemblyMonoScriptTypes_v1) 말고 이름이 모두 같다. 스크립트는 `~/.claude/plans/cat-build67/sdk-0.21.0/make-controlcli-runtime.sh`


## 2026-12-21 — 전체 리뷰 (PR #70)

- 방법. `src` 는 직접 읽고, SDK · 드라이버 · CI 는 code-review 가 13건을 냈다. 보고받은 것도 내가 찾은 것도 재현하거나 코드로 확인된 것만 고쳤다. 결함마다 실패하는 테스트를 먼저 썼다
- relay hello. 게임 쪽 연결(`/game`)은 토큰 없이 받는다(APK 를 풀면 구운 값이 다 보여서 P3-A 때 그렇게 정했다). 그래서 hello 형태 확인이 그 자리의 방어다. 객체인지, 글자 필드(app · version · platform · model · device · deviceId · engine · engineVersion · sdkVersion)가 글자인지, port 가 정수인지 본다. 두 SDK 가 보내는 형태 그대로다
- relay 의 `Origin` · `Host`. 토큰 없는 relay 는 보낸 쪽 주소만 봤는데, 이 컴퓨터 브라우저에서 연 사이트의 요청도 127.0.0.1 에서 온다. 사이트가 보낸 POST 는 `Origin` 이 붙고, DNS rebinding 은 `Host` 가 그 사이트 이름이라 둘 다 본다. 인스펙터가 같은 위협을 토큰으로 막고 있어서 맞췄다. 토큰 relay 는 터널 뒤에서 `Host` 가 밖 이름이라 토큰만 본다. CLI · 드라이버는 `Origin` 을 안 붙이고 `Host` 가 `127.0.0.1` · `localhost` 라 그대로 된다
- SDK 포트. 첫 줄만이 아니라 줄마다 `{` 로 시작하는지 본다. 명령은 늘 JSON 객체 한 줄이라 걸릴 클라이언트가 없고, 조건이 하나라 단순하다. 답하지 않고 끊는 이유는 브라우저가 응답을 읽을 수 없어도 요청은 이미 실행되기 때문이다
- conform 의 HTTP 줄. 게임 포트에 글자를 그대로 써야 해서 hook(`raw`)으로 받고, 이 컴퓨터 PC 세션(`open --pc`, relay 아님)만 준다. 팜 · relay · iPhone · 드라이버 다리는 미실행이다. 옛 SDK 는 미실행이 아니라 실패로 뒀다. 그 빌드에 실제로 구멍이 있다는 뜻이라서다. caps 기능 이름을 새로 만들지 않은 이유도 같다
- 장면 경로. SDK 에 보내는 이름은 그대로 두고 CLI 가 기다릴 때만 파일 이름으로 줄여 비교한다(`sceneName`). SDK 답을 바꾸면 옛 SDK 와 어긋난다
- `hold --pc`. `--pc` 가 있으면 환경값만 안 본다. `--udid` 로 폰을 주면서 `--pc` 를 같이 쓴 경우는 거절하지 않고 그 디바이스를 잡는다("폰 … 잡음"이 찍혀 알 수 있다)
- `fetchError`. `relayGames` 안에서는 감싸지 않았다. `ensureRelay` 가 "닿지 못함"을 `TypeError` 로 가려 relay 를 띄우기 때문이다. `relay status` 가 부르는 자리에서만 감싼다. relay 게임 명령의 기존 안내("relay 가 꺼졌으면 close 뒤 open --relay")는 그대로 뒀다
- Robot 숫자 인자. Robot 은 type hint 가 없으면 인자를 글자로 넘긴다. 생성기가 number 는 `float`, boolean 은 `bool` 을 붙인다. Robot 이 `count=2` 를 2.0 으로 바꾸므로 `send` 가 정수인 float 은 정수로 보낸다(SDK 의 정수 필드가 2.0 을 어떻게 읽는지에 기대지 않는다). Unity `JsonUtility` 가 글자 숫자를 어떻게 읽는지는 확인하지 못했다. Godot 는 `_num` 이 기본값으로 바꾼다
- `Props.TypeNamed`. 찾은 타입만 들고 있는다. 못 찾은 이름은 들지 않는다. 뒤에 로드되는 어셈블리에 그 이름이 생길 수 있다
- 세션 이름 `session`. `hold` 가 이 이름을 거절하므로 자기 할당 기록이 있을 수 없다. 그래서 `held-session` 이 있어도 기본 세션 기록을 쓴다
- README 지원 표. 표 아래 설명이 "샘플을 CI 가 구워 실기기에서 돌려 봐야 실기기로 확인으로 옮긴다"인데, 이 체크리스트 P0 · P2-C 에 팜 폰 RF9R408GKRR 로 2021.3 · 2022.3 · Input System · 둘 다 · TMP · UI Toolkit 줄까지 conform 이 통과한 기록이 있다. 위 세 줄(Unity 판 · UI · 입력)이 U8 때 그대로여서 옮겼다
- README 설치 tag. `v0.8.0` · `v0.9.0` 에 머물러 있었다. 판을 올리는 PR 이 `package.json` 을 바꾸면 `cli` 잡이 돌고, `cli.test` 가 README 의 tag 가 판과 같은지 본다
- 고치지 않은 것(체크리스트 "남은 일"). `hold` 두 번은 거절하면 끝난 기록을 남긴 채 다시 잡는 흐름이 깨질 수 있어 test_platform 쪽을 보고 정한다. `inspect` 재설치는 팜이 깔지 않고 붙을 방법이 없어 안내부터 정해야 한다. 덮인 월드 오브젝트 `click` 은 "누르기 전 입력이 닿나"(console context-notes)에서 정한 동작이라 옵션 추가는 kit 과 같이 정한다. relay frame 상한은 스크린샷 답 크기를 재고 정한다
- 요청이 오면 하기로 한 것(MCP `hold` 의 PC · Godot `tree.visible` · Godot static `search` · Godot 패드 자리 · crawl 의 새 장면)은 그대로 뒀다
- 암호화 정수 타입. 실제 빌드는 없어서 코드로만 봤다. `get` 은 `ToString()` 을 값으로 돌려주는 타입이면 글자로 읽히고, `search` 는 struct 안 필드만 훑어 못 찾을 것이다. 고치는 방법은 체크리스트 그 항목에 적었다. plan.md 6절이 "기능을 더하지 않는다"로 정한 것이라 이번에는 고치지 않았다

## 2026-12-21 — 전체 리뷰 확인

- 고치기 전 SDK 를 실물로. main 의 godot run 48751147943 이 구운 macOS 앱(Godot 4.7.2 · SDK 0.8.0)을 이 맥에서 `open --pc --app … --port 13177` 로 띄웠다. `static-set TouchProbe.Note before-http` 뒤 게임 포트에 `POST / HTTP/1.1` 요청 글자(본문이 `static-set … from http`)를 그대로 썼더니 SDK 가 요청 줄 · 머리 줄마다 "명령은 JSON 한 줄이어야 합니다"로 답하고 연결을 둔 채 본문을 실행했다. `static-get` 이 "from http"였다. 같은 앱에 새 CLI 의 conform 은 HTTP 줄만 실패해 "통과 54 · 실패 1 · 미실행 12"다
- 고친 SDK. Godot CI(run 50718545492 · 4.5.2 · 4.7.2 첫째 · 둘째 클라이언트) conform 이 모두 "통과 55 · 실패 0 · 미실행 12"이고 HTTP 줄이 통과한다
- 고친 SDK 를 이 맥에서. godot run 50719669493(커밋 60aa24b)이 구운 macOS 앱(Godot 4.7.2 · SDK 0.9.0)에 같은 요청을 쓰면 답 없이 바로 끊고 Note 가 "before-http" 그대로다. conform 은 "통과 55 · 실패 0 · 미실행 12"다
- Unity 도 이 맥에서 같은 방법으로. 고치기 전(sample run 48739504352 의 macOS 앱 · 6000.0.84f1 · 옛 Input · SDK 0.21.0)은 본문을 실행해 Note 가 "from http"가 됐고 conform 이 "통과 60 · 실패 1 · 미실행 6"이다. 고친 것(sample run 50718545517 · SDK 0.22.0)은 답 없이 끊고 Note 가 그대로이며 conform 이 "통과 61 · 실패 0 · 미실행 6"이다(미실행은 패드 다섯 · 일시정지). 짧은 이름 `TouchProbe.Note` 로 static 을 읽고 써서 `TypeNamed` 이 들고 있는 타입으로도 답한다
- 이 맥. `npm test` 135개 중 통과 134 · 건너뜀 1(Windows 전용). C# 컴파일 검사 6000.0 · 입력 설정 넷(legacy · both · new · webgl) 통과. Robot 7.5.1 로 `\=` · `\#` 가 "Wait Until Keyword Succeeds" 를 거쳐도 원래 글자로 가는 것을 따로 돌려 봤다
- CI. sdk-compile(2021.3 · 2022.3 · 6000.0 · meta) · cli(ubuntu · windows) · drivers · godot export 통과. sample run 50718545517 은 빌드 10개가 모두 통과했고 `conform-windows`(Unity 6000.0.84f1 · Input System · SDK 0.22.0) 첫째 · 둘째 클라이언트가 "통과 66 · 실패 0 · 미실행 1"이며 HTTP 줄이 통과한다
- relay 의 잘못된 hello 는 고치기 전 `dist/relay.js` 에 `hello null` · `hello {"deviceId":123}` 을 보내 uncaughtException 으로 죽는 것을 먼저 봤다. `hello 7` 은 key `?@` 로 목록에 들었다
- 진척 페이지(https://claude.ai/artifact/Y4ZUdJiXPeE4NGSx8oxNWK)는 이 세션의 artifact 도구에서 찾지 못해 고치지 못했다

## 2026-12-23 — 새 맥 엔진 환경

- 사용자 "먼저 언리얼 설치하고 작업 계획 세워줘" · "맥을 교체해서 다른 엔진들도 환경 세팅은 해줘야겠다". 옛 맥에 있던 엔진은 Unity 6000.3.10f1 하나였고 Godot 은 없이 CI 결과물로 확인했다. 새 맥에는 둘 다 깔았다. GameMaker · RPG Maker · CryEngine 은 시작 전이라 넣지 않았다
- Unity 는 Hub 4.0.4 와 에디터 6000.3.10f1(macOS · Linux 모듈). Hub 4 부터 명령줄 설치가 따로 나온 Unity CLI(`~/.local/bin/unity`)로 옮겨져 그것으로 깔았다. Android 모듈은 SDK 라이선스 동의가 필요해 사용자에게 남겼다
- Godot 은 `/Applications/Godot.app` 4.7.2(CI 와 같은 판)와 export 템플릿. 이 맥에서 `sample-godot` 을 instrument → export → conform 해서 "통과 55 · 실패 0 · 미실행 12"로 옛 기록과 같다
- 같은 앱을 내장 화면에 띄우면 "통과 54 · 실패 1"이다(SideCamera find-at 이 ScrollList 를 집는다). 샘플 창 540×960 이 내장 화면(쓸 수 있는 높이 863pt)에 안 들어가 540×616 으로 잘려서다. 외부 모니터(1080)에 띄우면(`--screen 1`) 통과한다. 고친 것은 없다
- Xcode 를 깔면 `xcode-select` 가 Xcode 로 바뀌어, 라이선스에 동의하기 전까지 이 맥의 git · clang · python3 이 모두 멈춘다. 그동안은 `DEVELOPER_DIR=/Library/Developer/CommandLineTools` 를 앞에 붙이면 된다

## 2026-12-23 — P7 설계 ([p7-plan.md](p7-plan.md))

- 버전은 5.9.0 을 제안한다. 2026-12-10 에 나온 UE5 의 마지막 큰 버전이다. macOS 27 + Xcode 27 에서 게임 패키징이 "Touch UBT generated tiles" 로 깨지던 결함(UE-396802)은 5.8.4 에서 고쳤다고 Epic 이 답했다(https://forums.unrealengine.com/t/ue5-8-unable-to-build-game-on-macos-27/2746676). 5.9.0 소스에서도 확인했다. `Utils.RunLocalProcess(LocalProcess, bProvideEmptyStandardInput: true)` 가 xcodebuild 를 띄운다. 실제로 굽는 것은 0단계 첫 항목이다
- 로드맵의 "5.4 이상"은 코드를 그 버전에서도 컴파일되게 쓴다는 뜻으로 남기고, 지원한다고 적는 것은 conform 까지 돌린 버전만으로 한다. 옛 버전은 Xcode 도 옛것이 필요해 버전마다 드는 비용이 크다
- 이름을 에디터 라벨 · 클래스 이름 + 순번으로 한 것은 AltTester 가 1.3.0 에서 바꾼 규칙과 같다(FAQ "widgets no longer have a _C_<number> suffix, and actors use their label from the editor"). 처음부터 이렇게 하면 나중에 케이스 주소를 다 바꾸는 일이 없다
- 라벨을 cook 때 따로 구워 넣는 editor 모듈을 생각했다가 뺐다. 엔진이 Development 빌드에 이미 싣는다
- 저장 값은 SaveGame 슬롯이다(plan.md 엔진 표 그대로). GameUserSettings.ini 도 봤지만 `pref-clear` 가 해상도 · 품질 설정까지 지운다. 게임 진행도 대부분 SaveGame 에 있다
- `visible` 은 처음부터 넣는다. Godot 은 명세 대상이 아니라 뺐지만 Unreal 은 PC 호환성 점검에 쓸 가능성이 높고, 위젯 투명도와 자리만 보면 된다
- 가상 패드(`pad`)는 뺐다. Unreal 에서 콘솔별 버튼 그림을 바꾸는 방법이 게임마다 다르다(CommonUI 를 쓰는지에 따라). 패드 버튼 키는 되므로 조작은 막히지 않는다

## 2026-12-23 — P7 0단계 실측

- 쓰고 버리는 플러그인과 게임으로 쟀다. 저장소에는 넣지 않았다. 결과 표와 걸린 시간은 p7-plan.md "0단계 결과"
- `FSlateUser::OverrideCursor` 를 public 으로 적었던 것이 틀렸다(protected). 소스를 grep 으로만 보고 접근 제한자를 확인하지 않았다. 엔진이 같은 일을 하는 `UsePlatformCursorForCursorUser` 를 public 으로 주고 있어 커서 클래스를 따로 만들지 않아도 된다
- 첫 hover 가 풀리는 이유. `FSceneViewport` 가 게임 시작 때 숨긴 커서를 첫 이동에서 `SetMousePos(MousePosBeforeHiddenDueToCapture)` 로 화면 가운데에 되돌린다. 창이 뒤에 있는 것과는 상관없다. 처음에는 뒤에 있어서 풀리는 줄 알았다가 `-LogCmds="LogSlate VeryVerbose"` 로 커서가 옮겨진 줄을 보고 알았다
- 터치가 창을 앞으로 꺼내는 곳은 `FSlateApplication::RoutePointerDownEvent` 의 `PLATFORM_MAC` 부분이다. 끄는 설정이 없다
- 새로 구운 앱의 첫 실행이 21~23초 뒤에 꺼지는 이유. `FEngineLoop::Exit` 이 `TPrecachePipelineCacheBase::WaitTasksComplete` 에서 기다린다. 그 앱의 Metal 캐시(`$(getconf DARWIN_USER_CACHE_DIR)<번들 id>`)를 지우면 21.3초로 다시 재현되고, 그다음부터는 바로 꺼진다
- 로그 위치. 패키징한 앱은 샌드박스라 `~/Library/Containers/<번들 id>/Data/Library/Logs/<프로젝트>/<프로젝트>.log`, `-game` 은 `~/Library/Logs/<프로젝트>/<프로젝트>.log`
- 맵은 Python commandlet 으로 만든다. `spawn_actor_from_object` 는 commandlet 에서 None 을 준다. `spawn_actor_from_class` 로 만들고 mesh 를 따로 넣는다. 같은 이름의 맵이 있으면 `new_level` 이 실패하니 먼저 지운다
- Epic Games Launcher(20.3.3 · 20.3.13)가 이 맥에서 두 번 스스로 꺼졌다. 설치는 [Unreal Engine] 탭의 설치 버튼으로 시작해 16분 걸렸다(44GB)

## 2026-12-23 — P7 4단계

- 게임 창이 지금 보는 데스크톱(Space)에 없으면 `find-at` 이 아무것도 못 찾았다. 3단계에서 통과한 줄이 11분 뒤 실패해서 알았다. 맥의 `FMacWindow::IsPointInWindow` 가 `bIsOnActiveSpace` 가 거짓이면 창 밖이라고 답한다. 입력도 같은 함수를 거치므로 그대로 두면 다른 데스크톱으로 옮겨 가는 순간 모든 입력이 안 먹는다. 이 값을 읽는 곳이 엔진에 이 함수 하나뿐이라 SDK 가 프레임마다 참으로 되돌린다(`KeepReachable`)
- `ImportText_Direct` 는 없는 에셋 경로를 넣으면 실패하지 않고 null 을 넣는다. 객체 칸은 `StaticLoadObject` 로 직접 찾아 없으면 실패로 답한다
- `Hidden` 인 위젯은 꺼진 것으로 센다. `set TextBlock.Visibility Hidden` 뒤에는 `--inactive` 로 찾아 되돌린다

## 2026-12-23 — P7 5단계

- 여러 프레임에 걸친 명령은 C++20 coroutine(`Script.h`)으로 쓴다. 단계 목록을 손으로 만드는 것보다 Godot SDK 의 `await` 와 같은 차례로 읽힌다
- macOS 에서 창이 앞으로 나오는 곳은 `RoutePointerUpEvent` 다. 손가락이나 왼쪽 단추를 뗄 때마다 엔진이 앱을 앞으로 꺼낸다. 끄는 설정이 없다. 창이 다른 데스크톱(Space)에 있으면 화면이 그쪽으로 넘어간다. AppKit 함수를 가로채면 막을 수 있지만 맥에서만 나는 일이라 하지 않았다
- 진짜 마우스를 움직이면 엔진이 커서를 다시 가져간다(`FSlateApplication::OnMouseMove`, 네 번째 이동부터). `mouse-move` 뒤에 사람이 마우스를 건드리면 hover 가 풀린다
- Unreal 의 마우스 바퀴는 세로뿐이다. `scroll --dx` 는 조용히 넘기지 않고 실패로 답한다
- `JoystickButton16~19` 와 6 · 7 은 진짜 패드처럼 축 값과 누름을 함께 보낸다. 게임이 어느 쪽을 묶었든 닿는다
- 패드 2~4번은 처음 쓸 때 장치를 꽂은 것으로 등록한다. 1번 플레이어의 입력에는 섞이지 않는다
- `pointer` 의 down · up 만으로는 UMG 버튼이 눌리지 않는다. 버튼은 hover 와 capture 까지 본다. 누르기는 `click` 이다

## 2026-12-23 — P7 6단계

- 레벨 이름은 에셋 목록(`IAssetRegistry`)에서 `UWorld` 만 골라 찾는다. `SearchForPackageOnDisk` 는 패키징하면 맵이 파일로 없어 못 찾고, `GetFirstPackageByName` 은 이름이 같은 다른 에셋을 집을 수 있다
- 더해 여는 레벨은 이름을 `<레벨>_ControlCli` 로 고정한다. 그래야 다시 열어도 저장된 Actor 의 `@id` 가 같다. 닫히는 중인 레벨은 다 치워질 때까지 열린 것으로 센다. 바로 다시 열 때 치우다 만 레벨을 되살리지 않기 위해서다
- 로그의 `stack` 에는 로그 카테고리를 싣는다. Unreal 로그에는 호출 자리가 없고, 어디서 온 줄인지는 카테고리가 알려 준다
- 시간 배율은 레벨을 하나로 바꾸면 1 로 돌아간다. Unreal 은 배율이 레벨 설정에 있어서다. 0 배로 두어도 입력과 명령은 받는다
- `TargetPoint` 는 엔진이 게임에서 늘 숨기는 Actor 라 꺼진 것으로 센다. 샘플의 `SecondSaved` · `SecondMarker` 는 `StaticMeshActor` 로 바꿨다
- 맵을 다시 만들 때 Python commandlet 안의 `delete_asset` 은 먹히지 않는다. `check.sh` 가 파일을 지우고 부른다

## 2026-12-23 — P7 7단계

- 패키징은 `-game` 에서 안 드러난 것을 하나 잡았다. `IPluginManager::GetModuleOwnerPlugin` 은 에디터 빌드에만 있어 앱에서는 컴파일이 안 된다. SDK 를 고치면 PR 전에 한 번은 `check.sh --package` 를 돌린다
- relay 에 한 PC 의 클라이언트 둘이 붙으면 첫째를 고를 수 없던 것은 엔진과 상관없는 CLI 결함이었다. 둘째의 key 가 첫째의 key 뒤에 `:13102` 를 붙인 것이라 `--game` 에 첫째 key 를 주면 늘 둘이 맞았다. key 가 그대로 맞으면 먼저 고른다
- relay 의 기기 id 는 `GetDeviceId()` 이고, 그것이 비어 있는 PC 는 `GetLoginId()`(그 컴퓨터의 로그인 id)다
- 드라이버 실측은 Python · Java 로 했다(둘 다 56/0/11). 이 맥에 dotnet · Robot 이 없어 C# · Robot 은 CI `drivers` 잡이 가짜 표준 화면으로 본다

## 2026-12-23 — P7-A 코드 리뷰

- PR 전 리뷰에서 나온 19개를 엔진 소스로 확인해 모두 고쳤다. conform 은 표준 화면만 봐서 하나도 못 잡았다. 그래서 Unreal 만의 경우를 샘플에 넣고(`SampleEdges.h`, `static-call Edge.Make` 로 부를 때만 생긴다) `tools/unreal/edges.mjs` 17개로 남겼다. 고치기 전 코드에서 모두 실패하는 것을 먼저 봤다
- 게임을 죽이던 것 셋. 에셋 경로 형식이 아닌 글자를 `StaticLoadObject` 에 넘기면(`//BP_Enemy`) 엔진이 Fatal 을 낸다. 1024자 이상을 `FName` 으로 만들어도 죽는다. 찾기만 할 때는 `FNAME_Find` 로 만든다. 저장된 값이 빈 Getter 객체 칸을 지나 `set` 할 때는 경로를 두 번 따라가던 것을 한 번으로 합쳤다
- 게임이 `[Online.HttpManager https]` 허용 목록을 두면 `IWebSocket::Connect` 안에서 바로 실패 알림이 온다. 그때 소켓을 놓으면 엔진이 해제된 메모리를 만진다. 이 맥에서는 되풀이해도 죽지 않았지만 `Connect` 가 끝날 때까지 들고 있게 고쳤다
- Getter · Setter 는 참거짓을 첫 바이트에 주고받는다. 비트로 저장하는 칸(`uint8 bIsEnabled:1`)은 자리가 달라 옮겨 적어야 한다. 그대로 읽으면 `bIsEnabled` 가 늘 false 다
- 월드에 놓인 `WidgetComponent` 의 위젯은 제 그림판(가상 창) 기준 좌표를 갖는다. 엔진의 `GetLocalHitLocation` 을 거꾸로 풀어 카메라로 비춘다. 게임이 `bReceiveHardwareInput` 을 켜 둔 판은 `click` 도 된다. 원통으로 휜 판은 자리를 주지 않는다
- 화면에서 뗀 위젯은 다음 GC(기본 60초)까지 살아 있다. `watch` 는 그려지지 않는 위젯을 없어진 것으로 보고 다시 찾는다. 찾는 데 든 시간의 20배를 쉬어 큰 맵에서도 프레임을 5% 넘게 쓰지 않는다
- 엔진은 에디터 바이너리로 띄운 게임이 죽으면 로그를 Epic 으로 보낸다(기본값이 켜짐). 로그에 컴퓨터 이름과 경로가 든다. `check.sh` 는 `bSendUnattendedBugReports=False` 로 끈다. 게임을 일부러 죽이는 시험은 그 인자를 붙여 띄운다

## 2026-12-23 — P7-A 보강

- 다른 엔진과 비교한 것은 시험용 화면을 샘플에 넣어 실제 게임에서 재현한 것만 셌다. 명령은 51개 중 50개가 있었지만 동작이 다른 것이 30개 넘게 나왔다. conform 의 표준 화면에는 캐릭터 · 펼친 목록 · 굴려 나간 줄이 없어 하나도 못 잡았다. 그래서 고친 것마다 `tools/unreal/edges.mjs` 에 경우를 더했고, 고치기 전 SDK 에서 새 경우 8개가 모두 실패하는 것을 먼저 봤다
- `find-at` 은 맨 위 하나에 `under` 를 더해 답한다. 캐릭터의 기본 충돌 설정은 엔진이 누름에 쓰는 Visibility 채널을 지나치게 둔다. 캐릭터를 맨 위로만 답하면 그 뒤의 물건이 덮인 것이 되고, 엔진처럼 지나치면 캐릭터 자신이 뒤의 벽에 덮인 것이 된다. 그래서 누름을 막는 것이 나올 때까지를 모두 주고, 어느 쪽을 누르는지 아는 CLI 가 판단한다
- 그리지 않는 위젯은 엔진이 마지막 자리를 그대로 들고 있다. 굴려 나간 줄은 옛 자리에 보인다고 나왔고, 한 번도 안 그린 줄은 모니터 왼쪽 위에 크기 0 으로 나왔다. 부모의 자리에서 `ArrangeChildren` 으로 다시 놓아 센다. 이전 SDK 와 같은 화면을 나란히 띄워 비교했고, 그려진 요소의 자리와 화면 270곳의 `find-at` 은 모두 같았다
- 콤보박스의 줄은 UMG 위젯이 아니라 Slate 위젯(`SComboRow`)이다. `UWidget` 을 물려받은 `UControlCliOption` 으로 감싸면 찾기 · 자리 · 누르기를 고치지 않고 그대로 쓴다. 펼친 메뉴는 `SMenuAnchor` 의 둘째 자식이다
- macOS 에서는 단추를 뗄 때 게임 창이 앞으로 나오고, 창이 앞으로 나오면 엔진이 펼친 목록을 닫는다. 그래서 다른 프로그램이 앞에 있으면 콤보박스를 `click` 해도 목록이 6번 중 6번 바로 닫혔다. 누르기 전에 창을 먼저 꺼내고 앞에 왔다는 알림이 다 올 때까지(온 뒤로 0.1초) 기다리게 고쳐 20번 중 0번이 됐다. 잠긴 화면처럼 창이 1초 안에 안 나오면, 다시 앞에 온 것을 볼 때까지는 기다리지 않는다
- `console` 은 `ExecuteConsoleCommand` 를 쓰지 않는다. 그 함수는 답을 버리고 없는 명령도 성공으로 답한다. `APlayerController::ConsoleCommand` 의 답에서 없는 명령을 가리고, 찍힌 글자는 두 곳에서 모은다. 게임 로그는 `GLog` 에 잠깐 붙은 장치로, 치트가 `ClientMessage` 로 답한 글은 콘솔 창에만 쌓여 거기서 읽는다
- 게임이 죽은 이유는 네 곳을 비교했다. 엔진 로그가 먼저다. `check` · Fatal 은 `appError called` 줄이 이유이고, macOS 는 그 뒤의 `Critical error` 에 뜻 없는 주소(0x3)만 적는다. 패키징한 macOS 앱은 CrashReportClient 를 함께 넣지 않으면 엔진이 signal 을 잡지 않아(`MacPlatformMisc.cpp` `SetCrashHandler`) 빈 포인터 오류가 로그에 없다. 그때는 macOS 의 오류 보고서(`~/Library/Logs/DiagnosticReports/*.ips`)를 프로세스 번호로 찾는다. 죽고 8초쯤 뒤에 생기고 함수 이름이 들어 있다
- 패키징한 macOS 앱의 엔진 로그는 앱 전용 폴더(`~/Library/Containers`)에 있다. 다른 프로그램이 읽으면 macOS 가 사용자에게 창을 띄워 묻고 그동안 멈춘다. 그래서 CLI 는 그 자리를 읽지 않고, `open --pc --app` 으로 띄울 때 `-stdout -FullStdOutLogOutput` 으로 같은 로그를 `.control-cli/<세션>.log` 에 받아 둔다
- SDK 가 죽는 순간 소켓으로 이유를 보내는 방법은 넣지 않았다. 명령이 도는 중에 죽었을 때만 되고, 게임이 쓰는 다른 오류 수집 도구와 signal 처리를 다투게 된다. 폰에서도 이유가 필요해지면(P7-B) 다시 본다
- `static-get` 이 위젯 클래스를 거절하게 되면서 샘플의 `TouchProbe.Note` 를 `GameInstanceSubsystem`(`SampleState.Note`)으로 옮겼다. Unreal 에는 static 칸이 없고, 위젯 클래스의 기본 객체에 써 두던 것은 실제 게임에 없는 쓰임이다
- PR 전 코드 리뷰에서 나온 것은 엔진 소스로 확인하고, 실패하는 경우를 먼저 쓴 뒤 고쳤다. `layout` 이 화면 가장자리에 걸친 버튼을 못 알리던 것(게임 화면 자신도 넘친 것을 자른다), 여러 값 중 하나가 틀리면 앞의 것만 바뀐 채 남던 것, 아랍어처럼 오른쪽부터 놓는 화면의 자리, 카메라 뒤로 간 머리 위 UI 가 보인다고 하던 것, 목록 안 콤보박스의 펼친 줄, 1인칭의 제 몸, Windows 의 죽은 이유(`Fatal error!` 줄이 먼저 온다)다. Windows 는 로그 형태를 엔진 소스에서 옮긴 것이라 P7-C 때 진짜 로그로 다시 본다
- 새 명령 이름이 드라이버 언어의 이름과 겹칠 수 있다. `console` 은 C# 드라이버 안의 `Console.OpenStandardOutput` 을 가려 컴파일이 깨졌다. 이 맥에는 dotnet 이 없어 `drivers.test` 가 건너뛰니, 명령을 더하면 CI `drivers` 잡까지 본다
