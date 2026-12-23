// 명령줄 하나를 받아 세션 파일을 읽고 게임 · 디바이스 팜 · Appium 에 보낸 뒤 찍을 글을 돌려준다
import { spawn } from 'node:child_process';
import { randomUUID } from 'node:crypto';
import { closeSync, existsSync, openSync } from 'node:fs';
import type { Server } from 'node:http';
import { mkdir, readdir, readFile, rm, writeFile } from 'node:fs/promises';
import { homedir } from 'node:os';
import { join } from 'node:path';
import { parseArgs } from 'node:util';

import { back, backgroundApp, call, connect, farmOf, openSession, screenshot, type Conn } from './appium.js';
import { conform, report } from './conform.js';
import { crawl, CRAWL } from './crawl.js';
import { installAndLaunch, terminate } from './devicectl.js';
import { Game, settled, WAIT, type At, type FindOptions, type PadType, type PingReply, type PrefType, type WaitOptions } from './game.js';
import { inspect, INSPECT_PORT } from './inspect.js';
import { instrument, instrumentGodot, instrumentUnreal, uproject } from './instrument.js';
import { alive, crashReport, launch, stop, whyDied } from './launch.js';
import { driverLink, farmLink, fetchError, GAME_PORT, iosLink, rawTcp, relayLink, tcpLink, usbLink, type Command, type Link, type Reply } from './link.js';
import { serve, VERSION } from './mcp.js';
import { exportTest, FILES, LANGS, replay, steps, type Lang } from './recorder.js';
import { relay, RELAY_PORT, type GameInfo } from './relay.js';
import { snapshot } from './snapshot.js';
import { phone } from './usbmux.js';
import { isPc, pcInstall, pcLaunch, pcStop, pcUiCheckOff, pcUiCheckOn } from './vision.js';

interface Session {
  /** pc 는 내 컴퓨터에서 도는 게임(Windows · macOS 빌드), ios 는 USB iPhone(usbmuxd)에 바로 붙는다, relay 는 이미 켜진 게임이 relay 에 걸어 왔다 */
  via: 'farm' | 'usb' | 'pc' | 'ios' | 'relay';
  /** USB 는 비면 adb 에 꽂힌 하나뿐인 폰. iPhone 은 열 때 찾은 UDID */
  udid?: string;
  /** Appium 세션 번호 — 없으면(PC · iPhone · USB 로 이미 켠 게임) 스크린샷 · 뒤로 키를 SDK 가 한다 */
  appium?: string;
  /** open --pc · --ios --app 으로 띄운 게임 — close 가 끈다 */
  pid?: number;
  /** 디바이스 팜의 윈도우 PC(pc-<이름>)에 VISION 이 켠 게임 이름 — close 가 끈다 */
  pcGame?: string;
  /** 내 컴퓨터 게임의 프로세스 번호와 엔진 로그(Unreal) — 게임이 답하지 않으면 여기서 죽은 이유를 찾는다. close 가 끄는 것은 pid 다 */
  process?: { pid?: number; log?: string };
  /** open --port 로 연 게임 포트(USB · PC · iPhone) — 뒤 명령이 --port 를 안 주면 이 포트 */
  port?: number;
  /** open 때 ping 으로 받은 게임 SDK 의 명령 목록 — 밖의 명령은 보내기 전에 거절한다 */
  caps?: string[];
  /** config --wait — wait · wait-prop 의 기본 한도 */
  waitMs?: number;
  refs: Record<string, string>;
  /** open --relay — 명령은 이 relay 의 이 게임으로(깔고 켜기는 via 길 그대로) */
  relay?: { url: string; key: string };
}

export interface Options {
  env: Record<string, string | undefined>;
  /** 세션 파일 · 화면 파일을 두는 폴더 */
  dir: string;
  /** inspect 가 띄운 서버를 받는다 — 테스트가 닫는다 */
  onServer?: (server: Server) => void;
}

// 테스트가 줄일 수 있게 묶어 둔다
// 놓은 폰은 팜이 정리하는 동안(실측 2~4초 — GAME-F1-14) 빈 폰이 아니다. 기다림은 QA Hub 폰 잡기(test_platform farm.ts)와 같은 20초다
export const TIMING = { openWaitMs: 60_000, openStepMs: 1000, cleanWaitMs: 20_000, cleanStepMs: 1000 };

export const HELP = `control-cli [-s=<세션>] <명령>

  hold [--udid <serial>] [--minutes 30|60|120]   디바이스 팜 폰을 잡는다 (udid 가 없으면 빈 폰 하나)
  hold --pc [--minutes 30|60|120]                 디바이스 팜의 윈도우 PC 하나를 잡는다(pc-<이름>)
  open --app <QA APK 주소>                        잡은 폰에 깔고 켠 뒤 첫 화면을 찍는다
  open --app <빌드 zip | 게임 이름>                잡은 PC 에 zip 을 깔고(또는 깔린 게임을) 켠다 — close 가 끈다
  open --usb [--app <APK>] [--udid <serial>]      USB 폰 — app 이 있으면 내 컴퓨터 Appium 이 깔고 켠다
  open --pc [--app <실행 파일 · .app>] [--port <n>]   내 컴퓨터의 PC 게임 — app 이 있으면 띄우고 close 가 끈다. --port 는 한 PC 의 둘째 클라이언트(13102 · 13103 …)
  open --ios [--app <서명된 .app>] [--udid <UDID>]  USB iPhone(usbmuxd) — app 이 있으면 devicectl 로 깔고 켠다(Xcode 15+ · iOS 17+)
  open --relay [주소] [--game <이름>] [--app …]   relay 에 걸어 온 게임 — 주소가 없으면 이 컴퓨터 relay(없으면 띄운다). --app 이면 깔고 켜기는 팜 · --pc · --ios 길
  relay [--port 13101] [--token <비밀값>] · relay status [주소]   게임이 거는 중계를 띄운다 · 붙은 게임을 본다
  snapshot [--png]                                 줄인 오브젝트 목록 + 스크린샷 파일(--png 은 게임이 PNG 로)
  click <ref|주소> [--count <n>] [--interval <초>] [--at <x,y>]  Ran: await game.click('LoginButton') — --at 은 사각형 안 비율(왼쪽 아래 0,0)
  drag <ref|주소> <ref|주소> [--via <주소>]… [--duration <초>]
  type <ref|주소> <글자>
  text <ref|주소>                                  글자 읽기
  get <ref|주소> <컴포넌트.칸>                     속성 읽기 (PlayerController.moveSpeed) — 배열 · List 는 칸[i] · 칸.Count (Spawner.Waves[5].MaxHP), 사전은 칸["키"] (Player.Stats["STR"])
  find <ref|주소> [--inactive] [--camera <주소>]     답의 x · y 는 화면 가운데 · inactive 는 꺼진 것도
  find-all <주소> [--inactive] [--camera <주소>]    맞는 것 전부
  find-at <x> <y> [--camera <주소>]                 좌표의 맨 위(살펴볼 때만 — Ran 줄 없음)
  parent <ref|주소> · components <ref|주소> · members <ref|주소> <컴포넌트>   부모 · 컴포넌트 목록 · 칸 · 메서드 목록
  members <ref|주소> <컴포넌트.칸[i]…>              칸이 가리키는 객체(ScriptableObject · 클래스)를 펼친다 — 목록이면 count · items (MonsterAI.TypeData)
  text-set <ref|주소> <글자>                        글자 컴포넌트(Text · TMP · UI Toolkit Label/Button)에 글자 — 입력칸은 type
  wait-prop <ref|주소> <컴포넌트.칸> <값> [--timeout <초>]   칸 값이 될 때까지
  config [--wait <초>]                              wait · wait-prop 의 기본 한도(세션에 적는다)
  call <ref|주소> <컴포넌트.메서드> [인자…]        메서드 부르기 — 인자는 글자로, 게임이 칸 타입으로 바꾼다
  set <ref|주소> <컴포넌트.칸> <값>                칸 쓰기 — 값은 get 꼴(2.5 · true · [0,1,0] · 열거 이름)
  static-call <타입.메서드> [인자…] · static-get <타입.칸> · static-set <타입.칸> <값>
  console <명령…>                                  콘솔 명령(Unreal 만) — 게임 치트 · 엔진 명령을 콘솔 창에 치는 그대로. 찍힌 글자를 보이고 없는 명령은 실패
  pref-get <키> · pref-set <키> <값> · pref-delete <키> · pref-clear   저장 값(PlayerPrefs) — --type string|int|float(기본 string)
  timescale-get · timescale-set <배율>              시간 배율(1 보통 · 0 멈춤)
  scenes · scene-load <장면> [--add] · scene-unload <장면> · scene-wait <장면> [--timeout <초>]   장면 — 다 열리고 닫힐 때까지 기다린다(기본 30초)
  wait <ref|주소> [--text <글자>] [--gone] [--timeout <초>]
  layout [ref|주소]                                안전 영역 밖 · 겹침
  errors [번호] · logs [번호] · events [번호]       게임 예외 · 로그 전부 · 알림(장면 열림 · 닫힘 · 일시정지) — 이 번호 뒤만
  texts [번호]                                     화면 글자 기록 — 처음 부른 때부터 새로 뜨거나 바뀐 글자 · 경로, 이 번호 뒤만
  watch <ref|주소> <컴포넌트.칸> · watch <타입.칸>   값 변경 감시 등록 — SDK 가 매 프레임 읽어 바뀔 때마다 changes 에 남긴다(타입.칸 하나면 static)
  changes [번호]                                   값 변경 기록 — watch 한 칸의 before → value, 이 번호 뒤만
  search <값> [--next]                             값 검색 — 값이 같은 게임 스크립트 칸의 get 주소, --next 는 앞 후보만 다시 읽어 좁힌다
  sdk-log on|off                                   SDK 가 받은 명령마다 게임 로그에 한 줄(입력 글자 · 값은 ***)
  key <키[+키…]> [--duration <초>] [--power <-1~1>]   키(KeyCode 이름 — Escape · Space · Return · I · Alpha1 · Mouse0). Escape 는 폰 뒤로 키와 같다
  tap <x> <y> [--count <n>] [--interval <초>]      좌표 누르기(살펴볼 때만 — Ran 줄 없음)
  touch-down <ref|주소>|<x> <y> · touch-move <번호> <ref|주소>|<x> <y> · touch-up <번호>   손가락 눌러 두기 · 옮기기 · 떼기(번호 10~19)
  swipe <x,y> <x,y>… [--duration <초>]             좌표로 끌기(살펴볼 때만 — 케이스는 drag)
  long-press <ref|주소>|<x> <y> [--duration <초>]  길게 누르기(기본 1초)
  mouse-move <ref|주소>|<x> <y> [--duration <초>]  가짜 마우스 — hover. 단추는 key Mouse0
  scroll [<ref|주소>|<x> <y>] <dy> [--dx <칸>] [--duration <초>]   마우스 바퀴(위가 +)
  key-down <키[+키…]> [--power <-1~1>] · key-up <키[+키…]>   키 눌러 두기 · 떼기(JoystickButton16~19 는 스틱 — power 가 값)
  pad [xbox|ps5|ps4|switch|generic|off] [--pad <1~4>]   가상 패드 종류 — 그 번호(기본 1) 패드를 그 콘솔 패드로 바꾼다(없으면 지금 상태 · 붙은 패드 장치). 그 뒤 key Pad.Cross · Pad.A · Pad.Up · Pad.LX 처럼 그 패드의 글자로
                                                   key · key-down · key-up 의 --pad <n> 은 패드 키를 n번 패드로(로컬 멀티 — 패드는 1번부터 차례로 만든다)
  tilt <x> <y> <z> [--duration <초>]               기울이기(가속도 g)
  pointer <ref|주소> <down|up|enter|exit>          GameObject 하나에 Pointer 이벤트
  input-reset                                      눌러 둔 손가락 · 키 · 가짜 마우스 · 기울기를 다 거둔다
  ping · tree
  conform                                          표준 화면(샘플)에 명령을 차례로 보내 기대값과 견준다 — open 바로 뒤에
  conform --driver '<다리 명령>'                    같은 차례를 다른 언어 드라이버(drivers/)가 보낸다 — PC · relay 세션
  mcp                                              stdio MCP 서버 — AI 앱(Claude Desktop · Claude Code)이 띄운다. 세션 파일은 ~/.control-cli
  inspect [--listen ${INSPECT_PORT}] [--headless]      로컬 웹 인스펙터 — 트리 · 스크린샷 · 상세 · 누르기 · Recorder. 세션이 없으면 마지막 open 연결로 연다
  replay <기록.json>                               Recorder 기록을 지금 세션에 다시 돌린다 — 실패면 종료 코드 1
  export <기록.json> --lang ${LANGS.join('|')} [--out <파일>]   기록을 그 언어 테스트로(게임 주소는 CONTROL_CLI_GAME)
  crawl [--max ${CRAWL.maxWindows}] [--minutes ${CRAWL.minutes}] [--exclude <정규식>]… [--out <폴더>]   창 훑기
  close                                            Appium 세션을 닫는다
  release [--udid <serial>]                        폰 · PC 를 놓는다 — 팜이 깐 게임 · 데이터를 지운다(PC 는 녹화 받는 주소도)
  release --all                                    세션마다 잡은 폰 · PC 를 모두 놓는다(여러 디바이스 — 세션 하나에 디바이스 하나, -s=<세션> hold)
  ui-check on|off [--udid <serial>]                잡은 PC 의 게임 화면 UI 점검 — 켜진 동안 누르기 · 키 · 포인터 · 스크롤 직전에 VISION 이 찍고, 끝나면 AI 가 ui-check.json 에 의심을 적는다
  instrument <Unity · Godot · Unreal 프로젝트 폴더> [--ref <커밋>] [--relay <주소>]  QA 빌드에 SDK 를 넣는다 — relay 주소를 주면 게임이 그리로 건다(Godot · Unreal 은 이 CLI 에 실린 SDK · --ref 없음)
  help · --version                                 이 목록 · CLI 판(instrument 가 기본으로 받는 SDK tag v<판> 과 같다)

주소는 오브젝트 이름(하나뿐일 때) · /Canvas/Panel/Slot[2] 경로 · //*[@tag=Player] · //*[contains(@name,Slot)] · //*[@text=OK]/.. 선택자(AltTester PATH 꼴).
읽기 · 쓰기 명령(get · set · call · text-set …)은 --inactive 로 꺼진 것도, 누르기 · 끌기는 --camera 로 카메라를 고른다. ref(e3)는 마지막 화면에서만 쓴다.
입력 시간은 초 — 명령 하나는 8초 안(더 길게는 touch-down · key-down 뒤 touch-up · key-up).
연결: --url 또는 PLATFORM_APPIUM_URL (없으면 http://127.0.0.1:4723) · 토큰: --token 또는 PLATFORM_APPIUM_TOKEN, 둘 다 없으면 macOS Keychain 의 control-cli-farm
relay 토큰: CONTROL_CLI_RELAY_TOKEN, 없으면 macOS Keychain 의 control-cli-relay
앱: --app 또는 PLATFORM_APP · 폰: --udid 또는 PLATFORM_DEVICE_UDID · USB 게임 포트: --port (기본 ${GAME_PORT})`;

const quote = (s: string) => `'${s.replace(/\\/g, '\\\\').replace(/'/g, "\\'").replace(/\n/g, '\\n')}'`;
const ran = (method: string, ...args: string[]) => `Ran: await game.${method}(${args.join(', ')})`;
// 메서드 인자 — 없으면 칸을 싣지 않는다.
const list = (xs: string[]) => (xs.length ? [`[${xs.map(quote).join(', ')}]`] : []);
const opts = (shown: string[]) => (shown.length ? [`{ ${shown.join(', ')} }`] : []);
const sleep = (ms: number) => new Promise((ok) => setTimeout(ok, ms));

/**
 * 빈 폰(IDLE) 하나. 방금 놓은 폰은 팜이 정리하는 동안 OCCUPIED · cleaning 이라, 그런 폰이 있으면 정리가 끝나기를 기다린다.
 * 정리 중인 폰이 없으면 기다려도 안 바뀌어 바로 거절한다 — 두 거절 문구를 갈라야 AI 가 「다른 실행이 가져갔다」고 잘못 알리지 않는다
 */
async function idlePhone(farm: Conn): Promise<string> {
  const end = Date.now() + TIMING.cleanWaitMs;
  for (;;) {
    const v = (await call(farm, 'GET', '/api/devices')) as { devices?: { serial?: string; state?: string; detail?: string }[] } | null;
    // VISION 목록에는 PC(pc-<이름>)도 있다 — 폰만 본다. PC 는 hold --pc 로 잡는다.
    const devices = (v?.devices ?? []).filter((d) => !isPc(d.serial ?? ''));
    const idle = devices.find((d) => d.state === 'IDLE' && d.serial)?.serial;
    if (idle) return idle;
    if (!devices.some((d) => d.detail === 'cleaning')) throw new Error('잡을 수 있는 빈 폰이 없습니다 — 폰이 다른 실행에 쓰이는 중일 수 있습니다');
    if (Date.now() >= end) throw new Error(`디바이스 팜이 놓은 폰을 정리하는 중이라 아직 못 잡습니다(${TIMING.cleanWaitMs / 1000}초 기다림) — 조금 뒤 다시 잡습니다`);
    await sleep(TIMING.cleanStepMs);
  }
}

export async function run(argv: string[], o: Options): Promise<string> {
  // parseArgs 는 -10 을 짧은 옵션으로 읽는다 — 음수는 잠깐 다른 글자로 감쌌다 푼다(scroll ScrollList -10 · tilt 0 -5 0 · --power -1).
  const NEG = '\u0000';
  const un = (s: string) => (s.startsWith(NEG) ? s.slice(NEG.length) : s);
  const { values, positionals } = parseArgs({
    args: argv.map((a) => (/^-\.?\d/.test(a) ? NEG + a : a)),
    allowPositionals: true,
    options: {
      session: { type: 'string', short: 's' },
      url: { type: 'string' },
      token: { type: 'string' },
      app: { type: 'string' },
      udid: { type: 'string' },
      usb: { type: 'boolean' },
      pc: { type: 'boolean' },
      ios: { type: 'boolean' },
      relay: { type: 'boolean' },
      game: { type: 'string' },
      port: { type: 'string' },
      minutes: { type: 'string' },
      text: { type: 'string' },
      gone: { type: 'boolean' },
      timeout: { type: 'string' },
      max: { type: 'string' },
      exclude: { type: 'string', multiple: true },
      out: { type: 'string' },
      ref: { type: 'string' },
      type: { type: 'string' },
      add: { type: 'boolean' },
      inactive: { type: 'boolean' },
      camera: { type: 'string' },
      at: { type: 'string' },
      png: { type: 'boolean' },
      wait: { type: 'string' },
      duration: { type: 'string' },
      count: { type: 'string' },
      interval: { type: 'string' },
      power: { type: 'string' },
      dx: { type: 'string' },
      via: { type: 'string', multiple: true },
      driver: { type: 'string' },
      lang: { type: 'string' },
      listen: { type: 'string' },
      headless: { type: 'boolean' },
      next: { type: 'boolean' },
      pad: { type: 'string' },
      all: { type: 'boolean' },
      help: { type: 'boolean', short: 'h' },
      version: { type: 'boolean' },
    },
  });
  for (const [k, v] of Object.entries(values)) {
    if (typeof v === 'string') (values as Record<string, unknown>)[k] = un(v);
    else if (Array.isArray(v)) (values as Record<string, unknown>)[k] = v.map(un);
  }
  const [name, ...args] = positionals.map(un);
  if (values.version || name === 'version') return VERSION;
  if (name === undefined || name === 'help' || values.help) return HELP;
  const env = o.env;
  // AI 앱이 MCP 서버를 어느 폴더에서 띄울지 모른다(Claude Desktop 은 쓸 수 없는 /) — MCP 세션 파일은 홈 폴더에 둔다.
  if (name === 'mcp') o = { ...o, dir: join(env.HOME ?? homedir(), '.control-cli') };

  // 폰이 아니라 Unity 프로젝트 파일을 고치는 명령이다.
  if (name === 'instrument') {
    // 기본은 이 CLI 판 tag — CLI 가 아는 SDK 경로(?path=/sdk/unity)와 SDK 판이 늘 맞는다(그 tag 를 먼저 찍는다).
    const ref = values.ref ?? `v${VERSION}`;
    const address = values.relay ? args.find((a) => /^(ws|http)s?:\/\//.test(a)) : undefined;
    if (values.relay && !address) throw new Error('--relay 뒤에 게임이 걸 주소(ws:// · wss://)를 줍니다');
    const folders = args.filter((a) => a !== address);
    if (folders.length !== 1) throw new Error('instrument <Unity · Godot · Unreal 프로젝트 폴더> [--ref <태그 · 커밋>] [--relay <주소>] 꼴이어야 합니다');
    const gameAddress = address?.replace(/^http/, 'ws');
    // Godot 는 project.godot 로 알아본다 — SDK 는 이 CLI 에 실린 판이라 --ref 를 받지 않는다.
    if (existsSync(join(folders[0], 'project.godot'))) {
      if (values.ref) throw new Error('Godot SDK 는 이 CLI 에 실린 판을 넣습니다 — --ref 는 Unity 만 받습니다(다른 판은 그 판의 CLI 로)');
      instrumentGodot(folders[0], gameAddress);
      return [
        `Godot SDK(${VERSION}) 를 addons/control_cli 에 넣고 autoload ControlCli 를 project.godot 에 더했습니다`,
        ...(gameAddress ? [`relay 주소를 구웠습니다 — 게임이 ${gameAddress} 로 겁니다`] : []),
      ].join('\n');
    }
    // Unreal 은 .uproject 로 알아본다. SDK 는 Godot 처럼 이 CLI 에 실린 판이다.
    if (uproject(folders[0])) {
      if (values.ref) throw new Error('Unreal SDK 는 이 CLI 에 실린 판을 넣습니다. --ref 는 Unity 만 받습니다(다른 판은 그 판의 CLI 로)');
      instrumentUnreal(folders[0], gameAddress);
      return [
        `Unreal SDK(${VERSION}) 를 Plugins/ControlCli 에 넣고 .uproject 에서 켰습니다`,
        ...(gameAddress ? [`relay 주소를 구웠습니다 — 게임이 ${gameAddress} 로 겁니다`] : []),
        'Development 구성으로 빌드합니다. Shipping 빌드에는 SDK 가 들어가지 않습니다',
      ].join('\n');
    }
    const { asmdefs, warnings } = instrument(folders[0], ref, gameAddress);
    return [
      `SDK(${ref}) 를 Packages/manifest.json 에 더했습니다`,
      ...(gameAddress ? [`relay 주소를 구웠습니다 — 게임이 ${gameAddress} 로 겁니다`] : []),
      ...asmdefs.map((a) => `asmdef 참조 더함: ${a}`),
      ...warnings.map((w) => `경고: ${w}`),
      'QA 빌드 정의 심볼에 CONTROL_CLI 가 있어야 SDK 가 빌드에 들어갑니다',
    ].join('\n');
  }

  // 기록 파일만 읽는다 — 세션이 없어도 된다.
  if (name === 'export') {
    if (args.length !== 1) throw new Error(`export <기록.json> --lang ${LANGS.join('|')} [--out <파일>] 꼴이어야 합니다`);
    const lang = values.lang as Lang;
    if (!LANGS.includes(lang)) throw new Error(`--lang 은 ${LANGS.join(' · ')} 중 하나입니다`);
    const code = exportTest(steps(JSON.parse(await readFile(args[0], 'utf8'))), lang);
    if (values.out === undefined) return code.trimEnd();
    await writeFile(values.out, code);
    return `${values.out} 에 썼습니다 — ${FILES[lang]} 꼴(게임 주소는 CONTROL_CLI_GAME)`;
  }

  // -s=probe 도 받는다 (appium-cli · playwright-cli 와 같은 꼴)
  const sname = (values.session ?? 'default').replace(/^=/, '');
  if (!/^[\w-]+$/.test(sname)) throw new Error(`세션 이름은 글자 · 숫자 · _ · - 만 씁니다: ${sname}`);
  await mkdir(o.dir, { recursive: true });
  const file = join(o.dir, `${sname}.json`);
  // 할당 기록은 세션마다다 — 여러 디바이스(PC · 폰)를 세션 하나씩 잡는다. 기본 세션은 옛 이름 그대로(held · ticket · held-session).
  // 다른 세션은 held-<세션> · ticket-<세션>. test_platform 이 held · held-<글자>(옆의 ticket · ticket-<글자>)를 남은 할당으로 읽어 반납하는 형태와 같다.
  // 녹화 id 는 held- 로 시작하면 디바이스 기록으로 읽혀서 다른 세션은 recording-<세션> 이다
  // 자기 기록이 없는 세션은 기본 세션 기록을 쓴다 — 기본 세션으로 잡고 -s=g 로 여는 옛 흐름(test_platform)이 그대로 돈다. hold 는 늘 자기 기록에 쓴다
  const shared = { held: 'held', ticket: 'ticket', recording: 'held-session' };
  const own = sname === 'default' ? shared : { held: `held-${sname}`, ticket: `ticket-${sname}`, recording: `recording-${sname}` };
  // 세션 session 의 held-session 은 기본 세션의 PC 녹화 기록이다. hold 가 이 이름을 거절하니 자기 기록일 수 없다
  const holdNames = name === 'hold' || (sname !== 'session' && existsSync(join(o.dir, own.held))) ? own : shared;
  const heldFile = join(o.dir, holdNames.held);
  const heldSessionFile = join(o.dir, holdNames.recording);
  // 번호표. 사용 시작마다 새로 만들어 싣고, release 가 같은 값을 보내야 VISION 이 반납을 받는다(Devicefarm ADR-068).
  const ticketFile = join(o.dir, holdNames.ticket);
  const appium = connect(values.url ?? env.PLATFORM_APPIUM_URL ?? 'http://127.0.0.1:4723', values.token ?? env.PLATFORM_APPIUM_TOKEN);
  const farm = farmOf(appium);
  const port = values.port === undefined ? GAME_PORT : Number(values.port);
  if (!Number.isInteger(port) || port < 1 || port > 65535) throw new Error('--port 는 1~65535 정수여야 합니다');
  const portOf = (s: Session) => (values.port === undefined ? (s.port ?? GAME_PORT) : port);

  if (name === 'relay') {
    if (args[0] === 'status') {
      const url = relayUrl(args[1]);
      const games = await relayGames(url, relayHeaders(env)).catch((e: unknown) => {
        throw fetchError(e, `relay ${url}`, RELAY_LIST_MS);
      });
      return [`relay ${url} — 게임 ${games.length}개`, ...games.map((g) => `  ${gameLine(g)} · ${ago(g.since)}째 · 신호 ${ago(g.lastSeen)} 전`)].join('\n');
    }
    if (args.length) throw new Error('relay [--port <n>] [--token <비밀값>] · relay status [주소] 꼴이어야 합니다');
    const token = values.token ?? env.CONTROL_CLI_RELAY_TOKEN;
    const listenPort = values.port === undefined ? RELAY_PORT : port;
    const server = relay({ token });
    await new Promise<void>((ok, no) => {
      server.once('error', no);
      server.listen(listenPort, ok);
    });
    console.log(`relay 가 ${listenPort} 에서 게임을 받습니다 — 명령은 ${token ? '토큰이 있어야' : '이 컴퓨터에서만'}`);
    return new Promise<never>(() => {});
  }
  if (name === 'mcp') {
    // 세션 도구는 이 run 을 그대로 부른다 — 서버를 띄울 때 준 세션 · 연결 옵션을 넘긴다.
    const globals = [`--session=${sname}`, ...(['url', 'token', 'port'] as const).flatMap((k) => (values[k] === undefined ? [] : [`--${k}=${values[k]}`]))];
    await serve(process.stdin, process.stdout, {
      session: (argv) => run([...globals, ...argv], o),
      game: async (command: Command): Promise<Reply> => {
        const s = await load(file);
        const game = gameOf(s, farm, portOf(s), env);
        if (command.cmd !== 'ping') return game.call(command);
        // CLI ping 처럼 받은 caps 를 세션에 적는다 — 게임을 새 SDK 로 다시 띄웠을 수 있다.
        const reply = await game.ping();
        await save(file, { ...s, caps: game.caps });
        return reply as unknown as Reply;
      },
    });
    return '';
  }
  if (name === 'hold') {
    if (sname === 'session') throw new Error('세션 이름 session 은 PC 녹화 기록(held-session)과 겹쳐 hold 에 못 씁니다 — 다른 이름을 씁니다');
    const minutes = Number(values.minutes ?? 30);
    if (![30, 60, 120].includes(minutes)) throw new Error('--minutes 는 30 · 60 · 120 중 하나입니다');
    // --pc 는 PC 를 고르라는 뜻이라 환경값의 폰 번호보다 먼저다. --udid 는 그대로 그 디바이스를 잡는다
    let serial = values.udid ?? (values.pc ? undefined : env.PLATFORM_DEVICE_UDID);
    type Held = { held?: { serial?: string; until?: number; sessionId?: string } } | null;
    let v: Held;
    const label = holdLabel(env);
    const ticket = randomUUID();
    if (!serial && values.pc) {
      // PC 는 VISION 조건 잡기로 — platform 조건이 없으면 VISION 은 폰만 고른다(Devicefarm 안내서 15절).
      v = (await refusable(call(farm, 'POST', '/api/devices/acquire', { minutes, filter: 'platform=windows', ...label, ticket }))) as Held;
      serial = v?.held?.serial;
      if (!serial) throw new Error('VISION 이 잡은 PC 의 serial 을 주지 않았습니다');
    } else {
      // 다른 실행이 쓰는 폰은 고르지 않는다 — 팜은 QA Hub 를 한 사람으로 본다(게임 명세 「게임 연결」).
      serial ??= await idlePhone(farm);
      // 번호로 잡아도 같은 계정(qahub-runner)의 다른 일이 쓰는 폰은 VISION 이 거절하게 한다. 받아서 반납하면 그 일이 끊긴다 (Devicefarm ADR-066).
      // 내가 이미 잡은 폰을 다시 잡아도 거절된다. 잡은 폰이 살아 있으면 hold 를 다시 부르지 않는다
      v = (await refusable(call(farm, 'POST', `/api/devices/${encodeURIComponent(serial)}/hold`, { minutes, exclusive: true, ...label, ticket }))) as Held;
    }
    // 번호표를 먼저 쓴다. held 만 새 값이고 번호표가 앞 할당 것으로 남으면 release 가 틀린 번호표를 보낸다
    await writeFile(ticketFile, ticket);
    await writeFile(heldFile, serial);
    // PC 녹화는 잡기 동안이라 잡기 id 로 받는다(ADR-061 §3.5) — release 가 받는 주소를 알려 준다.
    if (v?.held?.sessionId) await writeFile(heldSessionFile, v.held.sessionId);
    else await rm(heldSessionFile, { force: true });
    const until = v?.held?.until === undefined ? '' : ` — ${new Date(v.held.until).toTimeString().slice(0, 5)} 까지`;
    return `${isPc(serial) ? 'PC' : '폰'} ${serial} 잡음${until}. 다 쓰면 close 뒤 release`;
  }
  if (name === 'release' && values.all) {
    // 이 폴더의 할당 기록 전부 — 세션마다 release 를 부른다. 하나가 실패해도 나머지를 놓고 실패를 모아 알린다
    if (values.udid) throw new Error('release --all 은 --udid 와 함께 쓰지 않습니다');
    const names = (await readdir(o.dir)).filter((f) => f === 'held' || (f.startsWith('held-') && f !== 'held-session')).map((f) => (f === 'held' ? 'default' : f.slice(5)));
    if (!names.length) return '놓을 할당 기록이 없습니다';
    const globals = (['url', 'token'] as const).flatMap((k) => (values[k] === undefined ? [] : [`--${k}=${values[k]}`]));
    const done = await Promise.allSettled(names.map((n) => run([`--session=${n}`, 'release', ...globals], o)));
    const lines = done.map((r, i) => `- 세션 ${names[i]}: ${r.status === 'fulfilled' ? r.value.split('\n')[0] : `실패 — ${(r.reason as Error).message}`}`);
    const failed = done.filter((r) => r.status === 'rejected').length;
    if (failed) throw new Error(`${names.length}개 중 ${failed}개를 못 놓았습니다\n${lines.join('\n')}`);
    return `${names.length}개 놓음\n${lines.join('\n')}`;
  }
  if (name === 'release') {
    const recorded = (await readFile(heldFile, 'utf8').catch(() => '')).trim();
    // 환경값 번호는 보지 않는다. 이 실행이 할당했다는 보증이 없어, 같은 계정(qahub-runner)의 다른 일이 쓰는 디바이스를 반납하면 그 일이 끊긴다
    const serial = values.udid ?? recorded;
    if (!serial) throw new Error(env.PLATFORM_DEVICE_UDID ? `${env.PLATFORM_DEVICE_UDID} 을 잡은 기록이 없어 놓지 않습니다. 같은 계정의 다른 실행이 쓰는 디바이스일 수 있습니다` : '놓을 폰을 모릅니다 — --udid 로 줍니다');
    const mine = recorded === serial;
    // 기록이 있으면 잡을 때 실은 번호표를 보낸다. 0.25.0 전에 잡은 기록은 번호표 파일이 없어 빼고 보낸다(VISION 도 번호표 없는 사용이다)
    const ticket = mine ? (await readFile(ticketFile, 'utf8').catch(() => '')).trim() : '';
    const recording = mine ? (await readFile(heldSessionFile, 'utf8').catch(() => '')).trim() : '';
    const forget = () => Promise.all([rm(heldFile, { force: true }), rm(heldSessionFile, { force: true }), rm(ticketFile, { force: true })]);
    try {
      await call(farm, 'DELETE', `/api/devices/${encodeURIComponent(serial)}/hold`, ticket ? { ticket } : undefined);
    } catch (e) {
      // 기록의 할당은 이미 풀렸다(시간이 지났거나 다른 일이 새로 할당). 기록을 남기면 open 이 다른 일의 디바이스에 게임을 설치한다
      if (!mine || (e as { status?: number }).status !== 409) throw e;
      await forget();
      throw new Error(`${(e as Error).message}. 할당이 이미 풀려 할당 기록을 지웠습니다`);
    }
    // 다른 기기를 --udid 로 놓았으면 잡아 둔 기록은 그대로 둔다.
    if (mine) await forget();
    if (!isPc(serial)) return `폰 ${serial} 놓음 — 팜이 깐 게임 · 데이터를 정리합니다`;
    return `PC ${serial} 놓음 — VISION 이 켠 게임을 끄고 Unity 데이터를 지웁니다${recording ? `\n녹화: GET ${farm.base}/api/sessions/${recording}/artifacts` : ''}`;
  }
  if (name === 'ui-check') {
    const on = args[0];
    if (args.length !== 1 || (on !== 'on' && on !== 'off')) throw new Error('ui-check on|off [--udid <serial>] 꼴이어야 합니다');
    // 사용 중인 사람만 켠다 — 남의 PC 면 VISION 이 409 로 거절한다
    const serial = values.udid ?? (await readFile(heldFile, 'utf8').catch(() => '')).trim();
    if (!serial) throw new Error('잡은 PC 가 없습니다 — hold --pc 부터 합니다');
    if (on === 'off') return await pcUiCheckOff(farm, serial), `PC ${serial} UI 점검 끔 — AI 점검이 끝나면 켤 때 받은 주소의 status 가 checking 이 아닙니다`;
    const id = await pcUiCheckOn(farm, serial);
    return `PC ${serial} UI 점검 켬\n결과: GET ${farm.base}/api/sessions/${id}/artifacts/ui-check.json (끄기 · release · 다시 켜기에서 끝납니다)`;
  }

  if (name === 'open') {
    if (await readFile(file).then(() => true, () => false)) throw new Error(`세션 ${sname} 이 이미 열려 있습니다 — close 부터 합니다`);
    if ([values.usb, values.pc, values.ios].filter(Boolean).length > 1) throw new Error('--usb · --pc · --ios 는 하나만 씁니다');
    // Windows 에서는 USB 길(adb · usbmuxd · devicectl)을 돌려 본 적이 없다 — 반쯤 되다 마는 대신 미리 알린다.
    if (process.platform === 'win32' && (values.usb || values.ios)) throw new Error(`Windows 에서는 --${values.usb ? 'usb' : 'ios'} 를 못 씁니다 — --pc · --relay · 디바이스 팜만 됩니다`);
    if (values.game !== undefined && !values.relay) throw new Error('--game 은 --relay 와 함께 씁니다');
    const address = values.relay ? args.find((a) => /^(ws|http)s?:\/\//.test(a)) : undefined;
    // --relay 만 주면 이미 켜진 게임에 붙는다 — 깔 게 없다(PLATFORM_APP 은 보지 않는다).
    const via: Session['via'] = values.ios ? 'ios' : values.pc ? 'pc' : values.usb ? 'usb' : values.relay && values.app === undefined ? 'relay' : 'farm';
    const local = via === 'pc' || via === 'ios' || via === 'relay';
    const udid =
      via === 'pc' || via === 'relay' ? undefined
      : via === 'ios' ? (await phone(values.udid)).udid
      : (values.udid ?? env.PLATFORM_DEVICE_UDID ?? (via === 'farm' ? (await readFile(heldFile, 'utf8').catch(() => '')).trim() || undefined : undefined));
    if (via === 'farm' && !udid) throw new Error('잡은 폰이 없습니다 — hold 부터 합니다');
    const pc = via === 'farm' && isPc(udid!);
    // PLATFORM_APP 은 폰 APK 주소다 — PC 에는 쓰지 않는다.
    const app = local || pc ? values.app : (values.app ?? env.PLATFORM_APP);
    if (pc && !app) throw new Error('PC 에 켤 게임이 필요합니다 — --app <빌드 zip 경로 | VISION 게임 목록의 이름>');
    if (via === 'farm' && !app) throw new Error('게임을 깔려면 --app 이나 PLATFORM_APP 이 필요합니다(QA APK 주소)');
    const s: Session = { via, udid, refs: {}, ...(values.port === undefined ? {} : { port }) };
    // relay 는 켜기 전에 본다 — --app 으로 켜면 켠 뒤 (다시) 붙은 게임을 고른다.
    const url = values.relay ? relayUrl(address) : undefined;
    const headers = relayHeaders(env);
    const started = url ? await ensureRelay(url, headers, o.dir) : '';
    const before = url && app ? await relayGames(url, headers) : undefined;
    if (via === 'pc') {
      const log = join(o.dir, `${sname}.log`);
      await rm(log, { force: true });
      if (app) s.pid = launch(app, values.port === undefined ? undefined : port, log);
      s.process = { pid: s.pid, ...(existsSync(log) ? { log } : {}) };
    } else if (via === 'ios') {
      if (app) s.pid = installAndLaunch(udid!, app).pid;
    } else if (pc) {
      // zip 이면 VISION 이 깔고 exe 이름을 게임 이름으로 준다. 아니면 이미 깔린(사람이 바로가기를 넣은) 게임의 이름이다.
      s.pcGame = /\.zip$/i.test(app!) ? await pcInstall(farm, udid!, await readFile(app!)) : app!;
      await pcLaunch(farm, udid!, s.pcGame);
    } else if (app) s.appium = await openSession(appium, app, udid);
    // 게임이 답하기 전에 실패해도 close 로 Appium 세션 · 띄운 게임을 닫을 수 있게 먼저 적는다.
    await save(file, s);
    const picked = url ? await pickGame(url, headers, values.game, before) : undefined;
    if (url && picked) s.relay = { url, key: picked.key };
    const game = gameOf(s, farm, portOf(s), env);
    const info = await untilAnswers(game);
    s.caps = game.caps;
    // 띄운 것이 게임을 따로 띄우고 끝나는 실행기면 그 번호로는 게임이 살아 있는지 모른다
    if (via === 'pc') s.process = { pid: info.pid ?? (s.pid !== undefined && alive(s.pid) ? s.pid : undefined), log: s.process?.log ?? info.log };
    await save(file, s);
    // 마지막 연결 — inspect 가 세션이 없을 때 이 칸으로 다시 연다. 깔 앱(--app) · 토큰은 적지 않는다(켜진 게임에 붙기만).
    const again = [
      ...(['usb', 'pc', 'ios', 'relay'] as const).filter((k) => values[k] === true).map((k) => `--${k}`),
      ...(address ? [address] : []),
      ...(['game', 'udid', 'port', 'url'] as const).flatMap((k) => (values[k] === undefined ? [] : [`--${k}=${values[k]}`])),
    ];
    await writeFile(join(o.dir, 'last-open.json'), JSON.stringify(again));
    const pid = s.pid ? ` · 프로세스 ${s.pid}` : '';
    const where =
      picked ? `relay · ${picked.platform} · ${picked.model}${via === 'farm' ? ` · 디바이스 팜 ${udid}` : ''}${pid}`
      : pc ? `VISION PC ${udid} · ${s.pcGame}` : via === 'farm' ? `디바이스 팜 ${udid}` : via === 'usb' ? 'USB' : via === 'pc' ? `PC${pid}` : `iPhone ${udid}${pid}`;
    const engine = info.engine ? ` · ${info.engine} ${info.engineVersion} · SDK ${info.sdkVersion}` : '';
    return `${started}세션 ${sname} 열림 — ${info.app} ${info.version} (${where})${engine}\n${await shot(game, s, appium, file, sname, o.dir)}`;
  }

  if (name === 'inspect') {
    let reopened = '';
    if (!existsSync(file)) {
      const again = JSON.parse(await readFile(join(o.dir, 'last-open.json'), 'utf8').catch(() => 'null')) as string[] | null;
      if (!again) throw new Error('열린 세션도, 지난 open 기록도 없습니다 — open 부터 합니다');
      reopened = `${await run([`--session=${sname}`, 'open', ...again], o)}\n`;
    }
    const ss = await load(file);
    const listen = values.listen === undefined ? INSPECT_PORT : Number(values.listen);
    if (!Number.isInteger(listen) || listen < 0 || listen > 65535) throw new Error('--listen 은 0~65535 정수여야 합니다');
    const { url, server } = await inspect(gameOf(ss, farm, portOf(ss), env), { port: listen, title: `세션 ${sname} · ${ss.via}`, env });
    o.onServer?.(server);
    if (!values.headless) {
      const opener = spawn(process.platform === 'darwin' ? 'open' : process.platform === 'win32' ? 'explorer' : 'xdg-open', [url], { detached: true, stdio: 'ignore' });
      opener.on('error', () => {});
      opener.unref();
    }
    return `${reopened}인스펙터 ${url} — 끝내려면 Ctrl+C (주소의 토큰이 있어야 명령이 갑니다)`;
  }

  const s = await load(file);
  if (name === 'close') {
    // Appium 이 세션을 이미 끝냈어도(300초 쉼 · 잡기 시간 끝) 파일은 지운다 — 남으면 open 이 막힌다.
    const closed = s.appium ? await call(appium, 'DELETE', `/session/${s.appium}`).then(() => '', (e: unknown) => ` (Appium 세션은 이미 없음: ${e instanceof Error ? e.message : String(e)})`) : '';
    // 띄운 게임이 이미 꺼졌어도 세션은 닫는다.
    const killed =
      s.pcGame !== undefined ? await pcStop(farm, s.udid!).then((stopped) => ` — 게임 ${s.pcGame} 을 ${stopped ? '껐습니다' : '끌 것이 없었습니다(이미 꺼짐)'}`, (e: unknown) => ` — 게임 ${s.pcGame} 을 끄지 못했습니다(release 가 끕니다): ${e instanceof Error ? e.message : String(e)}`)
      : s.pid === undefined ? '' : stopGame(s) ? ` — 게임(프로세스 ${s.pid})을 껐습니다` : ` — 게임(프로세스 ${s.pid})은 이미 꺼져 있었습니다`;
    await rm(file, { force: true });
    return `세션 ${sname} 닫음${closed}${killed}${s.via === 'farm' ? ` — ${isPc(s.udid!) ? 'PC 는' : '폰은'} 아직 잡혀 있습니다(release)` : ''}`;
  }

  const game = gameOf(s, farm, portOf(s), env);
  const target = (x: string | undefined, what = '주소') => {
    if (x === undefined) throw new Error(`${name} 에 ${what}(ref 나 오브젝트 이름 · 경로)가 필요합니다`);
    if (!/^e\d+$/.test(x)) return x;
    const address = s.refs[x];
    if (address === undefined) throw new Error(`ref ${x} 가 마지막 화면에 없습니다 — snapshot 을 다시 찍고 거기 ref 를 씁니다`);
    return address;
  };
  const after = async (line: string) => `${line}\n${await shot(game, s, appium, file, sname, o.dir, true)}`;
  const value = (v: unknown) => `- 값: ${JSON.stringify(v)}`;
  const prefType = (): PrefType | undefined => {
    if (values.type === undefined) return undefined;
    if (!['string', 'int', 'float'].includes(values.type)) throw new Error('--type 은 string · int · float 중 하나입니다');
    return values.type as PrefType;
  };
  const typed = () => (values.type === undefined ? [] : [quote(values.type)]);
  type Flag = 'inactive' | 'camera' | 'count' | 'interval' | 'duration' | 'power' | 'dx' | 'via' | 'pad';
  // Number('') 는 0 이다 — 빈 글자는 수가 아니다.
  const toNum = (s: string | undefined) => (s === undefined || s.trim() === '' ? NaN : Number(s));
  const num = (k: 'count' | 'interval' | 'duration' | 'power' | 'dx' | 'pad') => {
    const v = values[k];
    if (v === undefined) return undefined;
    const n = toNum(v as string);
    if (!Number.isFinite(n)) throw new Error(`--${k} 은 수입니다`);
    return n;
  };
  // --inactive · --camera · --count … — Game 옵션과 Ran 줄의 { … } 칸을 같이 만든다. 그 명령이 받는 것만.
  const flags = (...which: Flag[]) => {
    const o: FindOptions & { count?: number; interval?: number; duration?: number; power?: number; dx?: number; via?: string[]; pad?: number } = {};
    const shown: string[] = [];
    if (which.includes('inactive') && values.inactive) {
      o.inactive = true;
      shown.push('inactive: true');
    }
    if (which.includes('camera') && values.camera !== undefined) {
      o.camera = target(values.camera, '카메라 주소');
      shown.push(`camera: ${quote(o.camera)}`);
    }
    if (which.includes('via') && values.via?.length) {
      o.via = values.via.map((v) => target(v, '지날 자리'));
      shown.push(`via: [${o.via.map(quote).join(', ')}]`);
    }
    for (const k of ['count', 'interval', 'duration', 'power', 'dx', 'pad'] as const) {
      const n = which.includes(k) ? num(k) : undefined;
      if (n === undefined) continue;
      o[k] = n;
      shown.push(`${k}: ${n}`);
    }
    return { o, list: shown, shown: opts(shown) };
  };
  // 한 점 — 인자 둘이 다 수면 좌표, 아니면 ref · 주소. shown 은 Ran 줄 인자(좌표면 없음)
  const point = (xs: string[], usage: string): { at: At; shown?: string; where: string } => {
    if (xs.length === 2 && xs.every((x) => x.trim() !== '' && Number.isFinite(Number(x)))) return { at: { x: Number(xs[0]), y: Number(xs[1]) }, where: `좌표 (${xs[0]}, ${xs[1]})` };
    if (xs.length !== 1) throw new Error(`${usage} 꼴이어야 합니다`);
    const a = target(xs[0]);
    return { at: a, shown: quote(a), where: a };
  };
  const finger = (x: string | undefined, usage: string) => {
    if (x === undefined || !/^\d+$/.test(x)) throw new Error(`${usage} 꼴이어야 합니다`);
    return Number(x);
  };
  const waitLine = () => `- 기본 기다림 ${(s.waitMs ?? WAIT.timeoutMs) / 1000}초 — wait · wait-prop (장면 기다림은 ${WAIT.sceneMs / 1000}초)`;
  // 장면 기다리기 한도 — Ran 줄에도 같은 칸을 싣는다.
  const timeout = (): { timeoutMs?: number; shown: string[] } => {
    if (values.timeout === undefined) return { shown: [] };
    const sec = Number(values.timeout);
    if (!(sec > 0)) throw new Error('--timeout 은 0 보다 큰 초입니다');
    return { timeoutMs: sec * 1000, shown: [`timeoutMs: ${sec * 1000}`] };
  };

  switch (name) {
    case 'ping': {
      // 게임을 다시 띄웠으면 SDK 가 바뀌었을 수 있다 — 받은 caps 를 세션에 적는다.
      const r = await game.ping();
      s.caps = game.caps;
      await save(file, s);
      return JSON.stringify(r);
    }
    case 'tree':
      return JSON.stringify(await game.tree());
    case 'snapshot':
      return shot(game, s, appium, file, sname, o.dir, false, values.png === true);
    case 'click': {
      const a = target(args[0]);
      const f = flags('camera', 'count', 'interval');
      const spot = values.at === undefined ? undefined : values.at.split(',').map((v) => toNum(v));
      if (spot && !(spot.length === 2 && spot.every((v) => Number.isFinite(v)))) throw new Error('--at 은 「x,y」 비율입니다 — 0.05,0.05 는 왼쪽 아래 가장자리');
      const o = spot ? { ...f.o, at: spot as [number, number] } : f.o;
      await game.click(a, o);
      return after(ran('click', quote(a), ...opts(spot ? [...f.list, `at: [${spot.join(', ')}]`] : f.list)));
    }
    case 'drag': {
      const [a, b] = [target(args[0]), target(args[1], '놓을 자리')];
      const f = flags('camera', 'via', 'duration');
      await game.drag(a, b, f.o);
      return after(ran('drag', quote(a), quote(b), ...f.shown));
    }
    case 'type': {
      const a = target(args[0]);
      if (args[1] === undefined) throw new Error('type <ref|주소> <글자> 꼴이어야 합니다');
      const now = await game.type(a, args[1]);
      // 비밀번호 칸은 SDK 가 *** 로 가린다 — 넣은 글자를 대화 · 케이스 코드에 남기지 않는다.
      if (now === '***') return after(`${ran('type', quote(a), quote('***'))}\n- 비밀번호 칸이라 넣은 글자를 Ran 줄에 싣지 않습니다 — 케이스에는 비밀값으로 씁니다`);
      return after(`${ran('type', quote(a), quote(args[1]))}\n- 칸 글자: ${JSON.stringify(now)}`);
    }
    case 'text': {
      const a = target(args[0]);
      return `${ran('text', quote(a))}\n- 값: ${JSON.stringify(await game.text(a))}`;
    }
    case 'get': {
      const a = target(args[0]);
      if (args[1] === undefined) throw new Error('get <ref|주소> <컴포넌트.칸> 꼴이어야 합니다');
      const f = flags('inactive');
      return `${ran('get', quote(a), quote(args[1]), ...f.shown)}\n- 값: ${JSON.stringify(await game.get(a, args[1], f.o))}`;
    }
    case 'find':
    case 'find-all': {
      const a = target(args[0]);
      const f = flags('inactive', 'camera');
      const v = name === 'find' ? await game.find(a, f.o) : await game.findAll(a, f.o);
      return `${ran(name === 'find' ? 'find' : 'findAll', quote(a), ...f.shown)}\n- 값: ${JSON.stringify(v)}`;
    }
    case 'find-at': {
      const [x, y] = args.map((a) => toNum(a));
      if (args.length !== 2 || !Number.isFinite(x) || !Number.isFinite(y)) throw new Error('find-at <x> <y> [--camera <주소>] 꼴이어야 합니다');
      // 좌표는 살펴볼 때만 — tap 처럼 Ran 줄 없이 맞은 것의 주소를 준다.
      const hit = await game.findAt(x, y, flags('camera').o);
      const through = hit?.passes ? '(누르면 지나가고, 뒤에 막는 것이 없습니다)' : hit?.under ? `(누르면 지나가 ${hit.under.at(-1)} 에 닿습니다)` : '';
      return hit ? `- 좌표 (${x}, ${y}) 의 맨 위: ${hit.path}${through} — 케이스에는 주소로 씁니다` : `- 좌표 (${x}, ${y}) 에 맞는 것이 없습니다`;
    }
    case 'parent': {
      const a = target(args[0]);
      const f = flags('inactive');
      return `${ran('parent', quote(a), ...f.shown)}\n- 값: ${JSON.stringify(await game.parent(a, f.o))}`;
    }
    case 'wait-prop': {
      const a = target(args[0]);
      if (args[1] === undefined || args[2] === undefined) throw new Error('wait-prop <ref|주소> <컴포넌트.칸> <값> [--timeout <초>] [--inactive] 꼴이어야 합니다');
      const t = timeout();
      const f = flags('inactive');
      await game.waitForProp(a, args[1], args[2], { ...f.o, timeoutMs: t.timeoutMs });
      return ran('waitForProp', quote(a), quote(args[1]), quote(args[2]), ...opts([...t.shown, ...(f.o.inactive ? ['inactive: true'] : [])]));
    }
    case 'components': {
      const a = target(args[0]);
      const f = flags('inactive');
      return `${ran('components', quote(a), ...f.shown)}\n- 값: ${JSON.stringify(await game.components(a, f.o))}`;
    }
    case 'members': {
      const a = target(args[0]);
      if (args[1] === undefined) throw new Error('members <ref|주소> <컴포넌트>[.칸…] 꼴이어야 합니다');
      const f = flags('inactive');
      return `${ran('members', quote(a), quote(args[1]), ...f.shown)}\n- 값: ${JSON.stringify(await game.members(a, args[1], f.o))}`;
    }
    case 'text-set': {
      const a = target(args[0]);
      if (args[1] === undefined) throw new Error('text-set <ref|주소> <글자> 꼴이어야 합니다');
      const f = flags('inactive');
      const now = await game.setText(a, args[1], f.o);
      return after(`${ran('setText', quote(a), quote(args[1]), ...f.shown)}\n- 칸 글자: ${JSON.stringify(now)}`);
    }
    case 'config': {
      if (values.wait !== undefined) {
        const sec = Number(values.wait);
        if (!(sec > 0)) throw new Error('--wait 은 0 보다 큰 초입니다');
        s.waitMs = sec * 1000;
        await save(file, s);
      }
      return waitLine();
    }
    case 'wait': {
      const a = target(args[0]);
      const opts: WaitOptions = {};
      const shown: string[] = [];
      if (values.text !== undefined) {
        opts.text = values.text;
        shown.push(`text: ${quote(values.text)}`);
      }
      if (values.gone) {
        opts.gone = true;
        shown.push('gone: true');
      }
      if (values.timeout !== undefined) {
        const sec = Number(values.timeout);
        if (!(sec > 0)) throw new Error('--timeout 은 0 보다 큰 초입니다');
        opts.timeoutMs = sec * 1000;
        shown.push(`timeoutMs: ${opts.timeoutMs}`);
      }
      await game.waitFor(a, opts);
      return after(ran('waitFor', quote(a), ...(shown.length ? [`{ ${shown.join(', ')} }`] : [])));
    }
    case 'layout': {
      const a = args[0] === undefined ? undefined : target(args[0]);
      const r = await game.layout(a);
      const problems = r.problems.map((p) => (p.kind === 'outside' ? `- 안전 영역 밖: ${p.path}` : `- 겹침: ${p.path} ↔ ${p.otherPath}`));
      return [ran('layout', ...(a === undefined ? [] : [quote(a)])), `- 검사 ${r.checked}개 · 문제 ${r.problems.length}개`, ...problems].join('\n');
    }
    case 'watch': {
      if (args[0] === undefined) throw new Error('watch <ref|주소> <컴포넌트.칸> · watch <타입.칸> 꼴이어야 합니다');
      if (args[1] === undefined) return `${ran('watchStatic', quote(args[0]))}\n${value(await game.watchStatic(args[0]))}`;
      const a = target(args[0]);
      return `${ran('watch', quote(a), quote(args[1]))}\n${value(await game.watch(a, args[1]))}`;
    }
    case 'search': {
      if (args[0] === undefined) throw new Error('search <값> [--next] 꼴이어야 합니다');
      const r = await game.search(args[0], { next: values.next === true });
      return [
        ran('search', quote(args[0]), ...opts(values.next ? ['next: true'] : [])),
        `- 후보 ${r.count}개${r.capped ? '(10000개에서 멈춤 — 더 드문 값으로 다시)' : ''}`,
        ...r.found.map((f) => `- ${f.target === undefined ? '' : `${f.target} `}${f.prop} = ${JSON.stringify(f.value)}`),
        ...(r.count > r.found.length ? [`- … 외 ${r.count - r.found.length}개`] : []),
      ].join('\n');
    }
    case 'errors':
    case 'logs':
    case 'events':
    case 'texts':
    case 'changes': {
      if (args[0] !== undefined && !/^\d+$/.test(args[0])) throw new Error(`${name} [이 번호 뒤부터] 꼴이어야 합니다`);
      const since = Number(args[0] ?? 0);
      return JSON.stringify(await (name === 'errors' ? game.errors(since) : name === 'logs' ? game.logs(since) : name === 'events' ? game.events(since) : name === 'texts' ? game.texts(since) : game.changes(since)));
    }
    case 'sdk-log': {
      if (args[0] !== 'on' && args[0] !== 'off') throw new Error('sdk-log on|off 꼴이어야 합니다');
      await game.sdkLog(args[0] === 'on');
      return ran('sdkLog', String(args[0] === 'on'));
    }
    case 'key': {
      if (args[0] === undefined) throw new Error('key <키[+키…]> 꼴이어야 합니다 — KeyCode 이름(Escape · Space · Return · I · Alpha1 · Mouse0)');
      const f = flags('duration', 'power', 'pad');
      await game.key(args[0], f.o);
      return after(ran('key', quote(args[0]), ...f.shown));
    }
    case 'tap': {
      const [x, y] = args.map((a) => toNum(a));
      if (args.length !== 2 || !Number.isFinite(x) || !Number.isFinite(y)) throw new Error('tap <x> <y> 꼴이어야 합니다');
      await game.tap(x, y, flags('count', 'interval').o);
      return after(`- 좌표 (${x}, ${y}) 누름 — 케이스에는 주소로 씁니다`);
    }
    case 'touch-down': {
      const p = point(args, 'touch-down <ref|주소> 또는 touch-down <x> <y>');
      const f = flags('camera');
      const n = await game.touchDown(p.at, f.o);
      return after(`${p.shown ? ran('touchDown', p.shown, ...f.shown) : `- ${p.where} 누름 — 케이스에는 주소로 씁니다`}\n- 손가락 ${n}`);
    }
    case 'touch-move': {
      const usage = 'touch-move <손가락 번호> <ref|주소> 또는 touch-move <손가락 번호> <x> <y>';
      const n = finger(args[0], usage);
      const p = point(args.slice(1), usage);
      const f = flags('camera');
      await game.touchMove(n, p.at, f.o);
      return after(p.shown ? ran('touchMove', String(n), p.shown, ...f.shown) : `- 손가락 ${n} 을 ${p.where} 로 — 케이스에는 주소로 씁니다`);
    }
    case 'touch-up': {
      const n = finger(args[0], 'touch-up <손가락 번호>');
      await game.touchUp(n);
      return after(ran('touchUp', String(n)));
    }
    case 'swipe': {
      const usage = 'swipe <x,y> <x,y> [x,y…] [--duration <초>]';
      const points = args.map((a) => {
        const m = /^(-?[\d.]+),(-?[\d.]+)$/.exec(a);
        const p = m && { x: toNum(m[1]), y: toNum(m[2]) };
        if (!p || !Number.isFinite(p.x) || !Number.isFinite(p.y)) throw new Error(`${usage} 꼴이어야 합니다`);
        return p;
      });
      if (points.length < 2) throw new Error(`${usage} 꼴이어야 합니다`);
      await game.swipe(points, flags('duration').o);
      return after(`- 좌표 ${args.join(' → ')} 끎 — 케이스에는 drag 로 씁니다`);
    }
    case 'long-press':
    case 'mouse-move': {
      const p = point(args, `${name} <ref|주소> 또는 ${name} <x> <y> [--duration <초>]`);
      const f = flags('camera', 'duration');
      if (name === 'long-press') await game.longPress(p.at, f.o);
      else await game.mouseMove(p.at, f.o);
      return after(p.shown ? ran(name === 'long-press' ? 'longPress' : 'mouseMove', p.shown, ...f.shown) : `- ${p.where} ${name === 'long-press' ? '길게 누름' : '로 마우스'} — 케이스에는 주소로 씁니다`);
    }
    case 'scroll': {
      const usage = 'scroll [<ref|주소> | <x> <y>] <dy> [--dx <칸>] [--duration <초>]';
      const dy = toNum(args[args.length - 1]);
      if (!args.length || !Number.isFinite(dy)) throw new Error(`${usage} 꼴이어야 합니다`);
      const p = args.length > 1 ? point(args.slice(0, -1), usage) : undefined;
      const f = flags('camera', 'dx', 'duration');
      await game.scroll(dy, { ...f.o, ...(p ? { at: p.at } : {}) });
      if (p && !p.shown) return after(`- ${p.where} 에서 바퀴 ${dy} — 케이스에는 주소로 씁니다`);
      return after(ran('scroll', String(dy), ...opts([...(p ? [`at: ${p.shown}`] : []), ...f.list])));
    }
    case 'key-down':
    case 'key-up': {
      if (args[0] === undefined) throw new Error(`${name} <키[+키…]> 꼴이어야 합니다`);
      if (name === 'key-up') {
        const f = flags('pad');
        await game.keyUp(args[0], f.o);
        return after(ran('keyUp', quote(args[0]), ...f.shown));
      }
      const f = flags('power', 'pad');
      await game.keyDown(args[0], f.o);
      return after(ran('keyDown', quote(args[0]), ...f.shown));
    }
    case 'pad': {
      const types = ['xbox', 'ps5', 'ps4', 'switch', 'generic', 'off'];
      if (args[0] !== undefined && !types.includes(args[0])) throw new Error(`pad [${types.join('|')}] 꼴이어야 합니다`);
      const f = flags('pad');
      const r = await game.pad(args[0] as PadType | undefined, f.o);
      const hex = (n?: number) => (n === undefined ? '' : n.toString(16).padStart(4, '0'));
      const lines = [
        `- 패드: ${r.pad.type}${r.pad.layout ? ` · ${r.pad.layout}` : ''}${r.pad.buttons ? ` · ${Object.entries(r.pad.buttons).map(([spot, label]) => `${spot} ${label}`).join(' · ')}` : ''}`,
        ...(r.pads ? [`- 만든 패드: ${r.pads.map((p) => `${p.pad}번 ${p.type} · ${p.layout}`).join(' · ') || '없음'}`] : []),
        `- 장치: ${r.devices.map((d) => `${d.layout}${d.product ? ` 「${d.product}」` : ''}${d.vendorId !== undefined ? ` ${hex(d.vendorId)}:${hex(d.productId)}` : ''}(${d.native ? '실물' : '가상'})`).join(' · ') || '없음'}`,
      ];
      return args[0] === undefined ? lines.join('\n') : after([ran('pad', quote(args[0]), ...f.shown), ...lines].join('\n'));
    }
    case 'tilt': {
      const xyz = args.map(toNum);
      if (xyz.length !== 3 || !xyz.every(Number.isFinite)) throw new Error('tilt <x> <y> <z> [--duration <초>] 꼴이어야 합니다');
      const f = flags('duration');
      await game.tilt(xyz as [number, number, number], f.o);
      return after(ran('tilt', `[${xyz.join(', ')}]`, ...f.shown));
    }
    case 'pointer': {
      const a = target(args[0]);
      const e = args[1];
      if (e !== 'down' && e !== 'up' && e !== 'enter' && e !== 'exit') throw new Error('pointer <ref|주소> <down|up|enter|exit> 꼴이어야 합니다');
      await game.pointer(a, e);
      return after(ran('pointer', quote(a), quote(e)));
    }
    case 'input-reset':
      await game.resetInput();
      return after(ran('resetInput'));
    case 'call': {
      const a = target(args[0]);
      const [method, ...rest] = args.slice(1);
      if (method === undefined) throw new Error('call <ref|주소> <컴포넌트.메서드> [인자…] 꼴이어야 합니다');
      const f = flags('inactive');
      const v = await game.callMethod(a, method, rest, f.o);
      // 인자가 없어도 옵션이 있으면 빈 배열 자리를 채운다 — kit 의 callMethod(target, method, args, options) 차례.
      return after(`${ran('callMethod', quote(a), quote(method), ...(f.shown.length && !rest.length ? ['[]'] : list(rest)), ...f.shown)}\n${value(v)}`);
    }
    case 'set': {
      const a = target(args[0]);
      if (args[1] === undefined || args[2] === undefined) throw new Error('set <ref|주소> <컴포넌트.칸> <값> 꼴이어야 합니다');
      const f = flags('inactive');
      const v = await game.set(a, args[1], args[2], f.o);
      return after(`${ran('set', quote(a), quote(args[1]), quote(args[2]), ...f.shown)}\n${value(v)}`);
    }
    case 'static-call': {
      const [method, ...rest] = args;
      if (method === undefined) throw new Error('static-call <타입.메서드> [인자…] 꼴이어야 합니다');
      const v = await game.callStatic(method, rest);
      return after(`${ran('callStatic', quote(method), ...list(rest))}\n${value(v)}`);
    }
    case 'static-get':
      if (args[0] === undefined) throw new Error('static-get <타입.칸> 꼴이어야 합니다');
      return `${ran('getStatic', quote(args[0]))}\n${value(await game.getStatic(args[0]))}`;
    case 'static-set': {
      if (args[0] === undefined || args[1] === undefined) throw new Error('static-set <타입.칸> <값> 꼴이어야 합니다');
      const v = await game.setStatic(args[0], args[1]);
      return after(`${ran('setStatic', quote(args[0]), quote(args[1]))}\n${value(v)}`);
    }
    case 'console': {
      if (!args.length) throw new Error('console <명령…> 형태여야 합니다 — 콘솔 창에 치는 그대로');
      const command = args.join(' ');
      const printed = await game.console(command);
      return after(`${ran('console', quote(command))}\n- 출력: ${printed || '없음'}`);
    }
    case 'pref-get':
      if (args[0] === undefined) throw new Error('pref-get <키> [--type string|int|float] 꼴이어야 합니다');
      return `${ran('pref', quote(args[0]), ...typed())}\n${value(await game.pref(args[0], prefType()))}`;
    case 'pref-set':
      if (args[0] === undefined || args[1] === undefined) throw new Error('pref-set <키> <값> [--type string|int|float] 꼴이어야 합니다');
      await game.setPref(args[0], args[1], prefType());
      return ran('setPref', quote(args[0]), quote(args[1]), ...typed());
    case 'pref-delete':
      if (args[0] === undefined) throw new Error('pref-delete <키> 꼴이어야 합니다');
      await game.deletePref(args[0]);
      return ran('deletePref', quote(args[0]));
    case 'pref-clear':
      await game.clearPrefs();
      return ran('clearPrefs');
    case 'timescale-get':
      return `${ran('timeScale')}\n${value(await game.timeScale())}`;
    case 'timescale-set': {
      const scale = toNum(args[0]);
      if (!Number.isFinite(scale)) throw new Error('timescale-set <배율> 꼴이어야 합니다 — 1 보통 · 0 멈춤 · 2 두 배');
      await game.setTimeScale(scale);
      return ran('setTimeScale', String(scale));
    }
    case 'scenes':
      return `${ran('scenes')}\n${value(await game.scenes())}`;
    case 'scene-load':
    case 'scene-unload':
    case 'scene-wait': {
      if (args[0] === undefined) throw new Error(`${name} <장면>${name === 'scene-load' ? ' [--add]' : ''} [--timeout <초>] 꼴이어야 합니다`);
      const t = timeout();
      if (name === 'scene-load') {
        await game.loadScene(args[0], { add: values.add === true, timeoutMs: t.timeoutMs });
        return after(ran('loadScene', quote(args[0]), ...opts([...(values.add ? ['add: true'] : []), ...t.shown])));
      }
      if (name === 'scene-unload') await game.unloadScene(args[0], { timeoutMs: t.timeoutMs });
      else await game.waitForScene(args[0], { timeoutMs: t.timeoutMs });
      return after(ran(name === 'scene-unload' ? 'unloadScene' : 'waitForScene', quote(args[0]), ...opts(t.shown)));
    }
    case 'conform': {
      // --driver 면 명령을 그 언어 드라이버의 다리가 보낸다 — 다리는 CONTROL_CLI_GAME 주소로 직접 붙는다.
      const driven = values.driver === undefined ? undefined : driverLink(values.driver, { ...process.env, ...env, CONTROL_CLI_GAME: driverAddress(s, portOf(s)) });
      const g = driven ? new Game(driven.link, s.caps) : game;
      // 일시정지 줄은 Appium 세션이 있을 때(팜 · USB --app)만 앱을 뒤로 보낸다. HTTP 줄은 게임 포트에 바로 닿는 이 컴퓨터 PC 세션만 돈다.
      const hooks = {
        background: s.appium ? async () => void (await backgroundApp(appium, s.appium!, 2)) : undefined,
        raw: s.via === 'pc' && !s.relay ? (text: string) => rawTcp(portOf(s), text) : undefined,
      };
      const r = await conform(g, hooks).finally(() => driven?.close());
      s.caps = g.caps;
      await save(file, s);
      const out = (driven ? `드라이버 — ${values.driver}\n` : '') + report(r);
      // 실패가 있으면 종료 코드 1 — CI · 스크립트가 알아챈다.
      if (r.failed > 0) throw new Error(out);
      return out;
    }
    case 'replay': {
      if (args.length !== 1) throw new Error('replay <기록.json> 꼴이어야 합니다');
      const r = await replay(game, steps(JSON.parse(await readFile(args[0], 'utf8'))), env);
      const out = [`기록 ${args[0]} — ${r.ok ? '통과' : '실패'}`, ...r.lines].join('\n');
      if (!r.ok) throw new Error(out);
      return out;
    }
    case 'crawl':
      return crawl(game, {
        // Appium 이 없으면(PC · USB 로 이미 켠 게임) Escape 키 — Unity 는 폰 뒤로 키를 Escape 로 준다. iPhone 에는 뒤로 키가 없다.
        back: s.appium ? () => back(appium, s.appium!) : s.via === 'ios' ? undefined : () => game.key('Escape'),
        out: values.out ?? join(o.dir, 'crawl'),
        maxWindows: values.max === undefined ? undefined : Number(values.max),
        minutes: values.minutes === undefined ? undefined : Number(values.minutes),
        exclude: values.exclude ?? [],
      });
    default:
      throw new Error(`모르는 명령입니다: ${name} — help 로 목록을 봅니다`);
  }
}

/** 사용 시작을 VISION 이 409 로 거절하면(다른 일이 사용 중 · 번호표가 다른 사용 · 정리 중 · 예약 등) 종료 코드 3. 아무것도 잡지 않았으니 부른 쪽이 다른 디바이스로 넘어가도 된다. 빈 폰이 없는 것 같은 다른 실패는 1 이다 */
export const REFUSED_EXIT = 3;
const refusable = (p: Promise<unknown>) =>
  p.catch((e: unknown) => {
    throw (e as { status?: number }).status === 409 ? Object.assign(e as Error, { exitCode: REFUSED_EXIT }) : e;
  });

// VISION 화면에 보일 요청한 사람 · 용도(Devicefarm ADR-065). VISION 이 400 으로 거절할 값은 빼서 표시 때문에 사용 시작이 실패하지 않게 한다.
function holdLabel(env: Options['env']): { requestedBy?: string; purpose?: string } {
  const by = env.PLATFORM_APPIUM_REQUESTED_BY?.trim();
  const purpose = env.PLATFORM_APPIUM_PURPOSE?.trim();
  return {
    ...(by && !/[\p{Cc}\p{Cf}\p{Zl}\p{Zp}]/u.test(by) ? { requestedBy: [...by].slice(0, 40).join('') } : {}),
    ...(purpose === 'authoring' || purpose === 'run' ? { purpose } : {}),
  };
}

function gameOf(s: Session, farm: Conn, port: number, env: Options['env']): Game {
  // open --relay 가 게임을 고르기 전에 실패하면 세션 파일만 남는다. 그대로 두면 아래에서 이 컴퓨터 포트(다른 PC 게임)로 명령이 간다
  if (s.via === 'relay' && !s.relay) throw new Error('relay 에서 게임을 고르지 못한 세션입니다. close 뒤 다시 open 합니다');
  // PC 게임의 SDK 는 이 컴퓨터의 127.0.0.1 에 열려 있다 — adb 없이 바로 붙는다. relay 면 깔고 켠 길과 상관없이 relay 로.
  const link =
    s.relay ? relayLink(s.relay.url, relayHeaders(env), s.relay.key)
    : s.via === 'farm' ? farmLink(farm.base, farm.headers, s.udid!)
    : s.via === 'usb' ? usbLink(s.udid, port)
    : s.via === 'ios' ? iosLink(s.udid, port)
    : tcpLink(port);
  const game = new Game(s.via === 'pc' ? explained(link, s) : link, s.caps);
  if (s.waitMs !== undefined) game.waitMs = s.waitMs;
  return game;
}

// 죽은 이유까지 안 것. open 이 더 기다리지 않는다
class Died extends Error {}

// 게임이 답하지 않으면 엔진 로그, 없으면 macOS 의 오류 보고서에서 죽은 이유를 찾아 알린다
const explained = (link: Link, s: Session): Link => (command) =>
  link(command).catch((e: unknown) => {
    const { pid, log } = s.process ?? {};
    // 앱 전용 폴더의 로그는 읽으면 macOS 가 사용자에게 창을 띄워 묻고 그동안 멈춘다
    const why = log === undefined || log.includes('/Library/Containers/') ? undefined : whyDied(log);
    if (why !== undefined) throw new Died(`게임이 죽었습니다 — ${why} (${log})`);
    if (pid === undefined || alive(pid)) throw e;
    const report = process.platform === 'darwin' ? crashReport(pid) : undefined;
    if (report) throw new Died(`게임이 죽었습니다 — ${report.why} (${report.file})`);
    const later = process.platform === 'darwin' ? '. 오류로 죽었으면 macOS 가 보고서를 쓰는 10초쯤 뒤 아무 명령이나 다시 하면 이유가 나옵니다' : '';
    throw new Error(`게임이 꺼졌습니다(프로세스 ${pid})${log ? ` — 로그: ${log}` : ''}${later}`);
  });

// 드라이버 다리가 붙을 주소 — 드라이버는 TCP · relay 만 안다(drivers/ 의 Game 주소 꼴).
function driverAddress(s: Session, port: number): string {
  if (s.relay) return `${s.relay.url}/games/${encodeURIComponent(s.relay.key)}`;
  if (s.via === 'pc') return `tcp://127.0.0.1:${port}`;
  throw new Error('conform --driver 는 PC(open --pc) · relay(open --relay) 세션만 됩니다 — 드라이버는 TCP · relay 로 붙습니다');
}

// ws:// · wss:// 도 받는다 — 게임에 구운 주소를 그대로 써도 된다.
function relayUrl(address?: string): string {
  const url = (address ?? `http://127.0.0.1:${RELAY_PORT}`).replace(/^ws(s?):\/\//, 'http$1://').replace(/\/+$/, '');
  if (!/^https?:\/\/[^/]+$/.test(url)) throw new Error(`relay 주소는 http(s) · ws(s)://<호스트>[:<포트>] 꼴입니다: ${address}`);
  return url;
}

const relayHeaders = (env: Options['env']): Record<string, string> => (env.CONTROL_CLI_RELAY_TOKEN ? { Authorization: `Bearer ${env.CONTROL_CLI_RELAY_TOKEN}` } : {});

const RELAY_LIST_MS = 5000;

async function relayGames(url: string, headers: Record<string, string>): Promise<GameInfo[]> {
  const res = await fetch(`${url}/games`, { headers, signal: AbortSignal.timeout(RELAY_LIST_MS) });
  const body = (await res.json().catch(() => null)) as { value?: unknown } | null;
  if (!res.ok) throw new Error((body?.value as { message?: string } | undefined)?.message ?? `relay ${url} 가 HTTP ${res.status} 로 답했습니다`);
  return body?.value as GameInfo[];
}

const gameLine = (g: GameInfo) => `${g.app} ${g.version} · ${g.platform} · ${g.model}`;
const ago = (t: number) => {
  const s = Math.max(0, Math.round((Date.now() - t) / 1000));
  return s < 60 ? `${s}초` : `${Math.floor(s / 60)}분`;
};

// 이 컴퓨터 주소에 relay 가 없으면 띄운다 — 토큰 변수를 지워 늘 토큰 없이(명령은 이 컴퓨터에서만). close 는 끄지 않는다(다음 open · 다른 세션이 쓴다).
async function ensureRelay(url: string, headers: Record<string, string>, dir: string): Promise<string> {
  try {
    await relayGames(url, headers);
    return '';
  } catch (e) {
    if (!(e instanceof TypeError)) throw e; // 닿았는데 거절(403 …)이면 그대로 알린다
  }
  const { hostname, port } = new URL(url);
  if (!['127.0.0.1', 'localhost'].includes(hostname)) throw new Error(`relay ${url} 에 닿지 못했습니다 — 밖 relay 는 띄우지 않습니다. 주소 · 터널이 살아 있나 봅니다`);
  const logFile = join(dir, 'relay.log');
  const log = openSync(logFile, 'a');
  // 띄운 relay 도 main.ts 를 지나 Keychain control-cli-relay 를 읽는다 — 그것도 끈다.
  const { CONTROL_CLI_RELAY_TOKEN: _token, ...env } = process.env;
  const child = spawn(process.execPath, [join(import.meta.dirname, 'main.js'), 'relay', `--port=${port || 80}`], { detached: true, windowsHide: true, stdio: ['ignore', log, log], env: { ...env, CONTROL_CLI_KEYCHAIN: '0' } });
  child.on('error', () => {});
  child.unref();
  closeSync(log);
  const end = Date.now() + 5000;
  for (;;) {
    await sleep(100);
    try {
      await relayGames(url, headers);
      return `relay 를 띄웠습니다 — ${url} (프로세스 ${child.pid}, 기록 ${logFile})\n`;
    } catch (e) {
      if (!(e instanceof TypeError) || Date.now() >= end) throw new Error(`relay 를 띄우지 못했습니다 — ${logFile} 를 봅니다`);
    }
  }
}

// open 이 고를 게임 — want 가 있으면 key · 앱 · 기종 · 기기 이름에 그 글자가 든 것, before 가 있으면(--app 으로 켰다) 켠 뒤 붙거나 다시 붙은 것.
async function pickGame(url: string, headers: Record<string, string>, want: string | undefined, before?: GameInfo[]): Promise<GameInfo> {
  const end = Date.now() + TIMING.openWaitMs;
  for (;;) {
    let games = await relayGames(url, headers);
    if (before) games = games.filter((g) => !before.some((b) => b.key === g.key && b.since === g.since));
    // 한 PC 의 둘째 클라이언트 key 는 첫째 key 뒤에 :<포트> 가 붙은 것이다. key 가 그대로 맞으면 그것을 먼저 고른다.
    const exact = games.find((g) => g.key === want);
    if (exact) return exact;
    if (want !== undefined) games = games.filter((g) => [g.key, g.app, g.model, g.device].some((v) => v.includes(want)));
    if (games.length === 1) return games[0];
    if (games.length > 1) throw new Error([`게임이 ${games.length}개 붙어 있습니다 — --game 으로 고릅니다`, ...games.map((g) => `  ${gameLine(g)} (${g.key})`)].join('\n'));
    if (Date.now() >= end) throw new Error(`${TIMING.openWaitMs / 1000}초 안에 relay ${url} 에 붙은 게임이 없습니다${want ? `(--game ${want})` : ''} — QA 빌드에 instrument --relay 로 이 주소를 구웠나요?`);
    await sleep(TIMING.openStepMs);
  }
}

/** open --app 으로 띄운 게임을 끈다 — 이미 꺼졌으면 false */
function stopGame(s: Session): boolean {
  if (s.via !== 'ios') return stop(s.pid!);
  try {
    terminate(s.udid!, s.pid!);
    return true;
  } catch {
    return false;
  }
}

async function load(file: string): Promise<Session> {
  try {
    return JSON.parse(await readFile(file, 'utf8')) as Session;
  } catch {
    throw new Error('열린 세션이 없습니다 — open 부터 합니다');
  }
}

const save = (file: string, s: Session) => writeFile(file, JSON.stringify(s, null, 2));

// Unity 가 뜨고 첫 장면이 SDK 포트를 열 때까지 — 스플래시 · 로딩이 길다.
async function untilAnswers(game: Game): Promise<PingReply> {
  const end = Date.now() + TIMING.openWaitMs;
  for (;;) {
    try {
      return await game.ping();
    } catch (e) {
      if (e instanceof Died) throw e;
      if (Date.now() >= end)
        throw new Error(`게임이 ${TIMING.openWaitMs / 1000}초 안에 답하지 않았습니다 — QA 빌드(정의 심볼 CONTROL_CLI)인가요? (${e instanceof Error ? e.message : String(e)})`);
      await sleep(TIMING.openStepMs);
    }
  }
}

// 화면은 파일로 떨군다 — 트리 글이 대화에 실리지 않게 경로만 돌려준다.
async function shot(game: Game, s: Session, appium: Conn, file: string, sname: string, dir: string, settle = false, png = false): Promise<string> {
  const t = settle ? await settled(game) : await game.tree();
  const { text, refs } = snapshot(t);
  const base = join(dir, `${sname}-${Date.now()}`);
  await writeFile(`${base}.yml`, text);
  s.refs = refs;
  await save(file, s);
  const lines = [`- Snapshot: ${base}.yml`];
  // Appium 이 없으면(PC · USB 로 이미 켠 게임) 게임이 프레임 끝에서 찍는다 — 팜은 수 MB 답을 HTTP 로 나르지 않게 Appium 으로.
  // --png 은 게임이 PNG 로 찍는다(SDK 0.5.0) — Appium 은 원래 PNG.
  const ext = s.appium || png ? 'png' : 'jpg';
  const take = s.appium ? () => screenshot(appium, s.appium!) : () => game.screenshot(png ? 'png' : 'jpg');
  try {
    await writeFile(`${base}.${ext}`, await take());
    lines.push(`- Screenshot: ${base}.${ext}`);
  } catch (e) {
    lines.push(`- 스크린샷 못 받음: ${e instanceof Error ? e.message : String(e)}`);
  }
  return lines.join('\n');
}
