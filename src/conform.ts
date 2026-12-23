// 표준 화면에 정해진 차례로 명령을 보내 기대값과 견준다 — 엔진마다 같은 표준 화면이면 같은 결과가 나와야 한다(docs/roadmap/plan.md 「적합성 검사」)
import { WAIT, type Game, type GameEvent, type Node, type PingReply } from './game.js';

// 테스트가 줄일 수 있게 묶어 둔다 — 실기기에서 누른 뒤 글자가 바뀌기까지 1초 안팎이다. holdS · dragS · keyS 는 C 줄이 보내는 시간(가짜는 기다리지 않아 테스트는 작게).
// dragS · keyS 는 duration 을 무시해도 걸리는 바닥보다 길어야 한다 — via 끌기는 마디 둘 × 10프레임(30fps 0.67초), 키는 한 프레임, 둘 다 왕복이 더해진다.
export const CONFORM = { waitMs: 5000, holdS: 1, dragS: 2, keyS: 1.5 };

interface Step {
  /** 이 줄이 쓰는 명령 — 하나라도 게임 SDK 의 caps 에 없으면 미실행 */
  cmds: string[];
  label: string;
  /** 게임 밖 길 — conform 을 부른 쪽이 주지 않으면 미실행 */
  needs?: keyof ConformHooks;
  /** 이 UI 갈래가 있는 표준 화면에서만(Unity TMP · UI Toolkit · 숨긴 창) — 없는 엔진은 미실행 */
  ui?: Ui;
  /** 이 가상 패드를 만들 수 있는 게임에서만 — ping 의 pads 에 없으면(옛 Input 빌드 · 폰) 미실행 */
  pad?: string;
  run: (game: Game, hooks: ConformHooks) => Promise<void>;
}

/** 게임 SDK 밖에서만 할 수 있는 일 — CLI 가 세션에 맞춰 넘긴다 */
export interface ConformHooks {
  /** 앱을 잠깐 뒤로 보냈다 앞으로 — 팜 · USB 는 Appium backgroundApp. PC 는 SDK 가 runInBackground 를 켜 일시정지가 안 나고 iPhone 은 길이 없어 비운다 */
  background?: () => Promise<void>;
  /** 게임 포트에 글자를 그대로 쓰고, 게임이 연결을 끊을 때까지 받은 글자를 돌려준다. TCP 로 바로 붙은 PC 세션만 준다 */
  raw?: (text: string) => Promise<string>;
}

// hook 이 없을 때 미실행 줄에 적는 이유
const NEEDS: Record<keyof ConformHooks, string> = {
  background: '앱을 뒤로 보낼 길 없음: PC · iPhone · Appium 없는 USB',
  raw: '게임 포트에 바로 쓸 길 없음: 이 컴퓨터 PC 세션만',
};

export interface ConformResult {
  ping: PingReply;
  lines: string[];
  passed: number;
  failed: number;
  skipped: number;
}

function same(what: string, got: unknown, want: unknown): void {
  if (JSON.stringify(got) !== JSON.stringify(want)) throw new Error(`${what}: ${JSON.stringify(got)} — 기대 ${JSON.stringify(want)}`);
}

type Ui = 'tmp' | 'uitk' | 'hidden';
const UI_NAME: Record<Ui, string> = { tmp: 'TMP', uitk: 'UI Toolkit', hidden: '숨긴 창' };

/** 표준 화면 낱말 — 엔진마다 같은 화면 · 같은 반응이지만 이름 꼴이 다르다(docs/roadmap/p6-plan.md 「conform 엔진 표」). ping 의 engine 으로 고른다 */
export interface Sample {
  engine: string;
  /** tree 뿌리에 있어야 하는 것 */
  roots: string[];
  /** / 로 시작하는 경로로 찾을 것 */
  deep: string;
  /** 이 엔진 표준 화면에 있는 UI 갈래 */
  ui: Ui[];
  /** Bag 의 k 번째 칸(넷을 돈다) · Item 경로에서 칸 번호 · 칸 넷을 찾는 선택자 · 마지막 칸 */
  slot: (k: number) => string;
  slotOf: RegExp;
  slots: string;
  lastSlot: string;
  /** 글자 · 자리 칸 주소, ScrollList 위치(맨 위 1 · 맨 아래 0) 칸 */
  text: string;
  position: string;
  listPos: string;
  /** 단추 글자로 찾기 — 선택자 · 그 경로 · 부모 경로 */
  byText: [string, string, string];
  loginButtons: string[];
  /** find-at · rect 를 볼 것 */
  pointed: string[];
  /** LoginButton 이 물려받은 타입 이름 · 누를 것과 그 글자(제 글자가 없으면 자식 글자) */
  baseComponent: string;
  childLabel: [string, string];
  textSet: string[];
  /** TouchProbe 의 static 타입 이름 · static 글자 칸 · components 의 type · Output 칸 타입 · Say 인자 타입 */
  probe: string;
  note: string;
  probeType: string;
  outputType: string;
  sayArgs: string[];
  /** Second 장면 SecondScroll 의 세로 스크롤 양 */
  secondScroll: (g: Game) => Promise<number>;
}

export const UNITY: Sample = {
  engine: 'unity',
  roots: ['SampleCanvas', 'UitkDocument'],
  deep: '/UitkDocument/UitkPanel/UitkIdInput',
  ui: ['tmp', 'uitk', 'hidden'],
  slot: (k) => `/SampleCanvas/Bag/Slot[${k % 4}]`,
  slotOf: /\/Bag\/Slot\[(\d)\]\/Item$/,
  slots: '//Bag/Slot',
  lastSlot: '//Bag/Slot[-1]',
  text: 'Text.text',
  position: 'Transform.position',
  listPos: 'ScrollRect.verticalNormalizedPosition',
  byText: ['//*[@text=UITK Login]', '/UitkDocument/UitkPanel/UitkLoginButton', '/UitkDocument/UitkPanel'],
  loginButtons: ['/SampleCanvas/LoginButton', '/SampleCanvas/TmpLoginButton', '/UitkDocument/UitkPanel/UitkLoginButton'],
  pointed: ['LoginButton', 'UitkLoginButton', 'WorldCube'],
  baseComponent: 'Selectable',
  childLabel: ['/SampleCanvas/TmpLoginButton', 'TMP Login'],
  textSet: ['StatusText', 'TmpStatusText', 'UitkStatusText'],
  probe: 'Sample.TouchProbe',
  note: 'Sample.TouchProbe.Note',
  probeType: 'Sample.TouchProbe',
  outputType: 'Text',
  sayArgs: ['String', 'Int32'],
  secondScroll: async (g) => ((await g.get('SecondScroll', 'scrollOffset')) as number[] | null)?.[1] ?? 0,
};

// Godot 는 같은 이름 형제를 못 둬 Bag 칸이 Slot0~3 이다. 칸 주소는 [클래스.]칸 — Label.text · Node3D.position(sample-godot/).
export const GODOT: Sample = {
  engine: 'godot',
  roots: ['SampleCanvas', 'WorldCube'],
  deep: '/SampleCanvas/IdInput',
  ui: [],
  slot: (k) => `/SampleCanvas/Bag/Slot${k % 4}`,
  slotOf: /\/Bag\/Slot(\d)\/Item$/,
  slots: '//Bag/*',
  lastSlot: '//Bag/*[-1]',
  text: 'Label.text',
  position: 'Node3D.position',
  listPos: 'vertical_normalized',
  byText: ['//*[@text=Login]', '/SampleCanvas/LoginButton', '/SampleCanvas'],
  loginButtons: ['/SampleCanvas/LoginButton'],
  pointed: ['LoginButton', 'WorldCube'],
  baseComponent: 'BaseButton',
  childLabel: ['/SampleCanvas/LoginButton', 'Login'],
  textSet: ['StatusText'],
  probe: 'TouchProbe',
  note: 'TouchProbe.Note',
  probeType: 'res://touch_probe.gd',
  outputType: 'Label',
  sayArgs: ['String', 'int'],
  secondScroll: async (g) => (await g.get('SecondScroll', 'scroll_vertical')) as number,
};

// Unreal 의 Bag 칸은 이름 없이 만든 위젯 넷이라 클래스 이름에 순번이 붙고, 버튼 글자는 자식 TextBlock 이다. 칸 주소는 [컴포넌트 · 위젯 클래스.]칸(sample-unreal/).
export const UNREAL: Sample = {
  engine: 'unreal',
  roots: ['SampleCanvas', 'WorldCube'],
  deep: '/SampleCanvas/IdInput',
  ui: ['hidden'],
  slot: (k) => `/SampleCanvas/Bag/Slot[${k % 4}]`,
  slotOf: /\/Bag\/Slot\[(\d)\]\/Item$/,
  slots: '//Bag/Slot',
  lastSlot: '//Bag/Slot[-1]',
  text: 'TextBlock.Text',
  position: 'StaticMeshComponent.RelativeLocation',
  listPos: 'ScrollList.VerticalNormalized',
  byText: ['//*[@text=Login]', '/SampleCanvas/LoginButton/LoginLabel', '/SampleCanvas/LoginButton'],
  loginButtons: ['/SampleCanvas/LoginButton'],
  pointed: ['LoginButton', 'WorldCube'],
  baseComponent: 'ContentWidget',
  childLabel: ['/SampleCanvas/LoginButton', 'Login'],
  textSet: ['StatusText'],
  probe: 'TouchProbe',
  // Unreal 에는 static 칸이 없다. 게임을 도는 동안 하나뿐인 Subsystem 의 칸을 본다
  note: 'SampleState.Note',
  probeType: '/Script/ControlCliSample.TouchProbe',
  outputType: 'TextBlock',
  sayArgs: ['String', 'int32'],
  secondScroll: async (g) => (await g.get('SecondScroll', 'ScrollList.Offset')) as number,
};

const SAMPLES: Record<string, Sample> = { unity: UNITY, godot: GODOT, unreal: UNREAL };

const typed = (target: string, want: string, ui?: Ui): Step => ({
  ui,
  cmds: ['type'],
  label: `type ${target} 'qa_user01!' → ${want}`,
  run: async (g) => same(target, await g.type(target, 'qa_user01!'), want),
});

// 상태 글자가 누르기 전과 달라지고 이 글자가 들어 있어야 통과 — 다시 돌려 앞 판 글자가 남아 있어도 이번 누르기를 본다(샘플은 누를 때마다 번호가 늘거나 글자가 바뀐다).
const pressed = (cmd: 'click' | 'key', target: string, status: string, text: string, ui?: Ui): Step => ({
  ui,
  cmds: [cmd, 'find'],
  label: `${cmd} ${target} → ${status} 에 「${text}」`,
  run: async (g) => {
    const before = (await g.find(status))?.text;
    if (cmd === 'click') await g.click(target);
    else await g.key(target);
    const end = Date.now() + CONFORM.waitMs;
    for (;;) {
      const now = (await g.find(status))?.text;
      if (now !== undefined && now !== before && now.includes(text)) return;
      if (Date.now() >= end) throw new Error(`${status}: ${JSON.stringify(now ?? null)} — 기대 「${text}」 · 누르기 전(${JSON.stringify(before ?? null)})과 달라야 함`);
      await new Promise((ok) => setTimeout(ok, WAIT.intervalMs));
    }
  },
});

// 값이 그렇게 될 때까지 다시 읽는다 — 실기기는 다음 프레임에 바뀐다
async function poll<T>(what: string, read: () => Promise<T>, ok: (v: T) => boolean): Promise<T> {
  const end = Date.now() + CONFORM.waitMs;
  for (;;) {
    const v = await read();
    if (ok(v)) return v;
    if (Date.now() >= end) throw new Error(`${what} — 마지막 ${JSON.stringify(v)}`);
    await new Promise((r) => setTimeout(r, WAIT.intervalMs));
  }
}
const textOf = (g: Game, target: string) => async () => (await g.find(target))?.text ?? '';
// 「fingers 2 · keys A LeftShift · …」 꼴 글자에서 이름 뒤 값 — InputText · PointerText
const part = (text: string, name: string) => text.split(' · ').find((p) => p.startsWith(`${name} `))?.slice(name.length + 1);
const shows = (g: Game, target: string, name: string, value: string) => poll(`${target} 의 ${name} — 기대 ${value}`, textOf(g, target), (t) => part(t, name) === value);
// Item 이 든 칸 번호 — 끌기 줄은 늘 다른 칸으로 옮겨 다시 돌려도 움직임을 본다
async function slotOf(g: Game, s: Sample): Promise<number> {
  const path = (await g.find('Item'))?.path ?? '없음';
  const k = Number(s.slotOf.exec(path)?.[1]);
  if (!Number.isInteger(k)) throw new Error(`Item 자리: ${path}`);
  return k;
}
const listPos = (g: Game, s: Sample) => async () => (await g.get('ScrollList', s.listPos)) as number;
// 눌러 둔 채 실패하면 다음 줄이 갇힌다 — 끝에 거둔다.
const released = (run: (g: Game) => Promise<void>) => async (g: Game) => {
  try {
    await run(g);
  } finally {
    await g.resetInput().catch(() => undefined);
  }
};

// 콘솔 패드마다 — 맞아야 하는 layout(xbox 는 Windows · macOS, macOS 는 Input System 판에 따라 둘 — 1.11 은 XboxOneGampadMacOSWireless) · PadText 의 확인/취소 글자 · 그 패드의 글자로 누른 버튼이 간 자리 · 방아쇠 이름 · 다른 플랫폼의 이름(거절돼야 한다)
const PADS = [
  { type: 'ps5', layouts: ['DualSenseGamepadHID'], ok: 'Cross', no: 'Circle', press: 'Pad.Cross', held: 'south=Cross', trigger: 'Pad.L2', alien: 'Pad.A' },
  { type: 'ps4', layouts: ['DualShock4GamepadHID'], ok: 'Cross', no: 'Circle', press: 'Pad.Cross', held: 'south=Cross', trigger: 'Pad.L2', alien: 'Pad.A' },
  { type: 'switch', layouts: ['SwitchProControllerHID'], ok: 'A', no: 'B', press: 'Pad.A', held: 'east=A', trigger: 'Pad.ZL', alien: 'Pad.Cross' },
  { type: 'xbox', layouts: ['XInputControllerWindows', 'XboxGamepadMacOSWireless', 'XboxOneGampadMacOSWireless'], ok: 'A', no: 'B', press: 'Pad.A', held: 'south=A', trigger: 'Pad.LT', alien: 'Pad.Cross' },
] as const;

const padStep = (p: (typeof PADS)[number]): Step => ({
  cmds: ['pad', 'key-down', 'key-up', 'input-reset', 'find'],
  pad: p.type,
  label: `C pad ${p.type} → ${p.layouts.join(' | ')} · ${p.press} → ${p.held} · 십자키 · 스틱 · 방아쇠 · ${p.alien} 거절 · off`,
  run: async (g) => {
    try {
      const made = await g.pad(p.type);
      same('pad 답의 type', made.pad.type, p.type);
      same(`layout ${made.pad.layout} 이 ${p.layouts.join(' | ')} 중 하나`, p.layouts.some((l) => l === made.pad.layout), true);
      same('devices 에 가상 패드', made.devices.some((d) => d.layout === made.pad.layout && !d.native), true);
      await shows(g, 'PadText', 'pad', made.pad.layout!);
      await shows(g, 'PadText', 'ok', p.ok);
      await shows(g, 'PadText', 'no', p.no);
      await g.keyDown(p.press);
      await shows(g, 'PadText', 'held', p.held);
      await g.keyUp(p.press);
      await shows(g, 'PadText', 'held', '-');
      await g.keyDown('Pad.Up+Pad.Right');
      await shows(g, 'PadText', 'dpad', '1,1');
      await g.keyUp('Pad.Up+Pad.Right');
      await g.keyDown('Pad.Down+Pad.Left');
      await shows(g, 'PadText', 'dpad', '-1,-1');
      await g.keyUp('Pad.Down+Pad.Left');
      await shows(g, 'PadText', 'dpad', '0,0');
      // 스틱 부호 — 왼쪽 · 위, 오른 스틱은 반대로. 가운데가 0 이 아닌 상태 형식(ps · switch)에서 음수 쪽이 가운데로 써지던 자리다.
      await g.keyDown('Pad.LX+Pad.RY', { power: -1 });
      await g.keyDown('Pad.LY+Pad.RX', { power: 1 });
      await shows(g, 'PadText', 'L', '-1,1');
      await shows(g, 'PadText', 'R', '1,-1');
      await g.keyUp('Pad.LX+Pad.LY+Pad.RX+Pad.RY');
      await shows(g, 'PadText', 'L', '0,0');
      await shows(g, 'PadText', 'R', '0,0');
      await g.keyDown(p.trigger);
      await shows(g, 'PadText', 'LT', '1');
      await g.keyUp(p.trigger);
      await shows(g, 'PadText', 'LT', '0');
      // 다른 플랫폼의 글자는 조용히 다른 자리로 가지 않고 거절된다.
      const refused = await g.key(p.alien).then(
        () => '',
        (e: Error) => e.message,
      );
      same(`${p.alien} 거절 — 받은 답: ${refused || '성공'}`, refused.includes(p.alien), true);
    } finally {
      await g.resetInput().catch(() => undefined);
      await g.pad('off').catch(() => undefined);
    }
    same('off 뒤 pad', (await g.pad()).pad.type, 'off');
    await shows(g, 'PadText', 'pad', '-');
  },
});

// 표준 화면 — Unity 는 sample/Assets/Sample, Godot 는 sample-godot, Unreal 은 sample-unreal. 엔진마다 같은 이름 · 같은 반응을 만들고 이름 꼴은 s(Sample)에서.
const stepsFor = (s: Sample): Step[] => [
  {
    cmds: ['tree'],
    label: `tree 뿌리에 ${s.roots.join(' · ')}`,
    run: async (g) => {
      const t = await g.tree();
      const roots = t.tree.map((n) => n.name);
      same('없는 뿌리', s.roots.filter((n) => !roots.includes(n)), []);
      same('장면 이름', t.scene, 'Sample');
    },
  },
  {
    ui: 'hidden',
    cmds: ['tree'],
    label: 'tree 노드마다 visible — 켜진 채 숨긴 FadedPanel(투명도 0) · AwayPanel(화면 밖)은 false, LoginButton 은 true',
    run: async (g) => {
      const all: Node[] = [];
      const walk = (ns: Node[]): void => ns.forEach((n) => (all.push(n), walk(n.children ?? [])));
      walk((await g.tree()).tree);
      same('visible 없는 노드', all.filter((n) => typeof n.visible !== 'boolean').map((n) => n.name), []);
      const visible = (name: string) => all.find((n) => n.name === name)?.visible;
      same('FadedPanel · AwayPanel · LoginButton', [visible('FadedPanel'), visible('AwayPanel'), visible('LoginButton')], [false, false, true]);
    },
  },
  { cmds: ['find'], label: `find ${s.deep}`, run: async (g) => same('찾음', (await g.find(s.deep)) !== null, true) },
  typed('IdInput', 'qauser01'),
  typed('TmpIdInput', 'qauser01', 'tmp'),
  typed('UitkIdInput', 'qa_user0', 'uitk'),
  pressed('click', 'LoginButton', 'StatusText', 'login qauser01'),
  pressed('click', 'TmpLoginButton', 'TmpStatusText', 'tmp login qauser01', 'tmp'),
  pressed('click', 'UitkLoginButton', 'UitkStatusText', 'uitk login qa_user0', 'uitk'),
  {
    cmds: ['drag', 'find'],
    label: 'drag Item → 다른 칸',
    run: async (g) => {
      // 처음엔 0 번 칸 → 3 번 칸. 다시 돌려 이미 3 번 칸에 있으면 2 번 칸으로 — 옮겨졌는지를 본다.
      const to = s.slot((await g.find(`${s.slot(3)}/Item`)) ? 2 : 3);
      await g.drag('Item', to);
      same(`${to}/Item 있음`, (await g.find(`${to}/Item`)) !== null, true);
    },
  },
  pressed('click', 'WorldCube', 'TouchText', 'cube'),
  pressed('key', 'I', 'TouchText', 'key I'),
  {
    cmds: ['get'],
    label: `get WorldCube ${s.position} → 숫자 셋`,
    run: async (g) => {
      const v = await g.get('WorldCube', s.position);
      if (!(Array.isArray(v) && v.length === 3 && v.every((n) => typeof n === 'number'))) throw new Error(`값 ${JSON.stringify(v)} — 숫자 셋이어야 합니다`);
    },
  },
  { cmds: ['tap'], label: 'tap 10 10', run: (g) => g.tap(10, 10) },
  { cmds: ['layout'], label: 'layout 이 답한다', run: async (g) => void (await g.layout()) },
  { cmds: ['screenshot'], label: 'screenshot 이 그림을 준다', run: async (g) => same('그림이 있음', (await g.screenshot()).length > 0, true) },
  // A — 게임 상태(P2-A). 표준 화면의 SampleCanvas 에 TouchProbe(Say · static Add · static Note), 빌드 두 번째 장면 Second 에 SecondMarker.
  {
    cmds: ['call', 'find'],
    label: 'A call SampleCanvas TouchProbe.Say hi 3 → TouchText 「hi 3」',
    run: async (g) => {
      same('돌려준 값', await g.callMethod('SampleCanvas', 'TouchProbe.Say', ['hi', 3]), 'hi 3');
      same('TouchText', (await g.find('TouchText'))?.text, 'hi 3');
    },
  },
  {
    cmds: ['set', 'get', 'find'],
    label: `A set StatusText ${s.text} · WorldCube ${s.position}.y 를 바꿨다 되돌린다`,
    run: async (g) => {
      same('StatusText', await g.set('StatusText', s.text, 'set by conform'), 'set by conform');
      same('StatusText 글자', (await g.find('StatusText'))?.text, 'set by conform');
      // 값 타입 칸(Vector3.y)을 바꾸면 SDK 가 position 에 다시 써 넣어야 큐브가 움직인다.
      const p = (await g.get('WorldCube', s.position)) as number[];
      same('position.y', await g.set('WorldCube', `${s.position}.y`, String(p[1] + 0.5)), p[1] + 0.5);
      same('position', await g.get('WorldCube', s.position), [p[0], p[1] + 0.5, p[2]]);
      same('되돌림', await g.set('WorldCube', s.position, JSON.stringify(p)), p);
    },
  },
  {
    cmds: ['static-call', 'static-get', 'static-set'],
    label: `A static-call ${s.probe}.Add 2 3 → 5 · static-set/get ${s.note}`,
    run: async (g) => {
      same('Add', await g.callStatic(`${s.probe}.Add`, [2, 3]), 5);
      const note = `note ${Date.now()}`;
      same('static-set', await g.setStatic(s.note, note), note);
      same('static-get', await g.getStatic(s.note), note);
    },
  },
  {
    cmds: ['timescale-get', 'timescale-set'],
    label: 'A timescale-set 0.5 → 0.5 → 1 로 되돌림',
    run: async (g) => {
      await g.setTimeScale(0.5);
      same('배율', await g.timeScale(), 0.5);
      await g.setTimeScale(1);
      same('되돌린 배율', await g.timeScale(), 1);
    },
  },
  {
    cmds: ['pref-get', 'pref-set', 'pref-delete', 'pref-clear'],
    label: 'A pref — int · float · string 넣고 읽기 · 키 지우기 · 다 지우기',
    run: async (g) => {
      await g.setPref('conform_int', 7, 'int');
      await g.setPref('conform_float', 0.5, 'float');
      await g.setPref('conform_text', 'qa 한글');
      same('int', await g.pref('conform_int', 'int'), 7);
      same('float', await g.pref('conform_float', 'float'), 0.5);
      same('string', await g.pref('conform_text'), 'qa 한글');
      await g.deletePref('conform_int');
      same('지운 키', await g.pref('conform_int', 'int'), null);
      same('남은 키', await g.pref('conform_float', 'float'), 0.5);
      await g.clearPrefs();
      same('다 지운 뒤', [await g.pref('conform_float', 'float'), await g.pref('conform_text')], [null, null]);
    },
  },
  // B — 찾기 · 설정(P2-B). 표준 화면의 WorldCube(태그 Player · 레이어 Water) · SideCamera(꺼진 Camera) · HiddenText(꺼짐) · Second 의 SecondSaved(장면에 저장).
  {
    cmds: ['find-all', 'find'],
    label: `B find-all ${s.slots} → 넷 · ${s.lastSlot} → ${s.slot(3)}`,
    run: async (g) => {
      same('Slot', (await g.findAll(s.slots)).map((f) => f.path), [0, 1, 2, 3].map(s.slot));
      same('마지막', (await g.find(s.lastSlot))?.path, s.slot(3));
    },
  },
  {
    cmds: ['find', 'find-all'],
    label: 'B 선택자 @tag · @layer · @component · @text · contains · 이어 붙이기',
    run: async (g) => {
      same('tag', (await g.find('//*[@tag=Player]'))?.path, '/WorldCube');
      same('layer', (await g.find('//*[@layer=Water]'))?.path, '/WorldCube');
      same('tag + layer', (await g.findAll('//*[@tag=Player][@layer=Water]')).length, 1);
      same('component', (await g.find('//*[@component=TouchProbe]'))?.path, '/SampleCanvas');
      same('text', (await g.find(s.byText[0]))?.path, s.byText[1]);
      same('contains', (await g.findAll('//*[contains(@name,LoginButton)]')).map((f) => f.path).sort(), s.loginButtons);
    },
  },
  {
    cmds: ['find', 'components'],
    label: `B 물려받은 이름 [@component=${s.baseComponent}] · 버튼 없이 누름을 받는 HoldBox · ${s.childLabel[0]} 글자 · 없는 이름에 비슷한 것`,
    run: async (g) => {
      same(`[@component=${s.baseComponent}]`, (await g.find(`//LoginButton[@component=${s.baseComponent}]`))?.path, s.loginButtons[0]);
      same('HoldBox interactable', (await g.find('HoldBox'))?.interactable, true);
      same(`${s.childLabel[0]} 글자`, (await g.find(s.childLabel[0]))?.text, s.childLabel[1]);
      const missing = await g.components('LoginButto').then(() => '', (e: Error) => e.message);
      if (!missing.includes(`이름이 비슷한 것: ${s.loginButtons[0]}`)) throw new Error(`components LoginButto 실패 글 ${JSON.stringify(missing)} — 「이름이 비슷한 것: ${s.loginButtons[0]}」이 들어야 합니다`);
    },
  },
  {
    cmds: ['find', 'find-all'],
    label: '따옴표로 감싼 값 안의 ] 는 값의 일부다 — [contains(@name,"Login]")] 는 꼴 오류 없이 빈 목록',
    run: async (g) => {
      same('따옴표 안 ]', (await g.findAll('//*[contains(@name,"Login]")]')).length, 0);
      same('따옴표 값', (await g.find(`//*[@name='LoginButton']`))?.path, s.loginButtons[0]);
    },
  },
  {
    cmds: ['find'],
    label: `B ${s.byText[0]}/.. → ${s.byText[2]} · parent Item → Bag 칸`,
    run: async (g) => {
      same('..', (await g.find(`${s.byText[0]}/..`))?.path, s.byText[2]);
      const p = (await g.parent('Item'))?.path ?? '';
      if (!s.slotOf.test(`${p}/Item`)) throw new Error(`Item 의 부모 ${JSON.stringify(p)} — ${s.slot(0)} 꼴이어야 합니다`);
    },
  },
  {
    cmds: ['find', 'find-at'],
    label: 'B find 의 x,y 로 find-at → 같은 것 · camera SideCamera 는 다른 x',
    run: async (g) => {
      for (const name of s.pointed) {
        const f = (await g.find(name))!;
        const at = (await g.findAt(f.x!, f.y!))?.path ?? '';
        // 버튼 속 글자가 맞을 수 있다 — 그 버튼이거나 그 아래면 된다.
        if (at !== f.path && !at.startsWith(`${f.path}/`)) throw new Error(`${name} (${f.x}, ${f.y}) 의 find-at ${JSON.stringify(at)} — ${f.path} 이어야 합니다`);
      }
      const main = (await g.find('WorldCube'))!;
      const side = (await g.find('WorldCube', { camera: 'SideCamera' }))!;
      if (side.x === main.x) throw new Error(`SideCamera 로 본 x(${side.x})가 Camera.main 과 같습니다`);
      same('SideCamera find-at', (await g.findAt(side.x!, side.y!, { camera: 'SideCamera' }))?.path, '/WorldCube');
    },
  },
  {
    cmds: ['find', 'rect'],
    label: `find 의 rect 가 x,y 를 품는다 — ${s.pointed.join(' · ')}`,
    run: async (g) => {
      for (const name of s.pointed) {
        const f = (await g.find(name))!;
        const [x, y, w, h] = f.rect ?? [0, 0, 0, 0];
        if (!(w > 0 && h > 0 && f.x! >= x && f.x! <= x + w && f.y! >= y && f.y! <= y + h && f.screen?.length === 2))
          throw new Error(`${name} 의 rect ${JSON.stringify(f.rect)} · 자리 (${f.x}, ${f.y}) · screen ${JSON.stringify(f.screen)} — rect 가 자리를 품고 screen 이 있어야 합니다`);
      }
    },
  },
  {
    cmds: ['find', 'get'],
    label: 'B HiddenText 는 찾기에 없고 inactive 로는 active:false · get',
    run: async (g) => {
      same('켜진 것만', await g.find('HiddenText'), null);
      const f = await g.find('HiddenText', { inactive: true });
      same('inactive', [f?.active, f?.text], [false, 'hidden']);
      same('get', await g.get('HiddenText', s.text, { inactive: true }), 'hidden');
    },
  },
  {
    cmds: ['scenes', 'scene-load', 'scene-unload', 'find'],
    label: 'B 영구 id — SecondSaved 는 다시 열어도 id 가 같고 [@id] 로 찾는다',
    run: async (g) => {
      await g.loadScene('Second', { add: true });
      const a = (await g.find('SecondSaved'))?.id;
      const marker = (await g.find('SecondMarker'))?.id;
      same('[@id]', (await g.find(`//*[@id=${a}]`))?.path, '/SecondSaved');
      await g.unloadScene('Second');
      await g.loadScene('Second', { add: true });
      same('다시 연 SecondSaved id', (await g.find('SecondSaved'))?.id, a);
      // 실행 중 만든 SecondMarker 는 instance id 라 바뀐다 — 같은 id 가 우연이 아님을 본다.
      if ((await g.find('SecondMarker'))?.id === marker) throw new Error(`SecondMarker id(${marker})가 다시 열어도 같습니다 — 영구 id 가 아닌 instance id 여야 합니다`);
      await g.unloadScene('Second');
    },
  },
  {
    cmds: ['components', 'members'],
    label: `B components SampleCanvas · members TouchProbe → Output · Say(${s.sayArgs.join(', ')})`,
    run: async (g) => {
      const c = await g.components('SampleCanvas');
      same('TouchProbe', c.some((x) => x.name === 'TouchProbe' && x.type === s.probeType), true);
      const m = await g.members('SampleCanvas', 'TouchProbe');
      same('Output', m.fields.some((f) => f.name === 'Output' && f.type === s.outputType), true);
      same('Say', m.methods.some((x) => x.name === 'Say' && JSON.stringify(x.args) === JSON.stringify(s.sayArgs) && x.returns === 'String'), true);
    },
  },
  {
    cmds: ['get', 'members', 'nested'],
    label: 'B 칸 경로 get TouchProbe.Waves.Count · Waves[1].Name · Waves[-1].Counts[0] · Breaks[1] · members TouchProbe.Data · Waves · Waves[0]',
    run: async (g) => {
      same('Waves.Count', await g.get('SampleCanvas', 'TouchProbe.Waves.Count'), 2);
      same('Waves[1].Name', await g.get('SampleCanvas', 'TouchProbe.Waves[1].Name'), 'boss');
      same('Waves[-1].Counts[0]', await g.get('SampleCanvas', 'TouchProbe.Waves[-1].Counts[0]'), 1);
      same('Breaks[1]', await g.get('SampleCanvas', 'TouchProbe.Breaks[1]'), 3);
      same('Data.MaxHP', (await g.members('SampleCanvas', 'TouchProbe.Data')).fields.find((f) => f.name === 'MaxHP')?.value, 30);
      same('Waves count', (await g.members('SampleCanvas', 'TouchProbe.Waves')).count, 2);
      same('Waves[0].Counts count', (await g.members('SampleCanvas', 'TouchProbe.Waves[0]')).fields.find((f) => f.name === 'Counts')?.count, 2);
    },
  },
  {
    cmds: ['get', 'keys'],
    label: 'L3 사전 키 get TouchProbe.Stats["STR"] · Stats.Count · Items[1001]',
    run: async (g) => {
      same('Stats["STR"]', await g.get('SampleCanvas', 'TouchProbe.Stats["STR"]'), 10);
      same('Stats.Count', await g.get('SampleCanvas', 'TouchProbe.Stats.Count'), 2);
      same('Items[1001]', await g.get('SampleCanvas', 'TouchProbe.Items[1001]'), 'sword');
    },
  },
  {
    cmds: ['search', 'set', 'get'],
    label: 'L5 값 검색 — set TouchProbe.Gold <n> → search n 에 /SampleCanvas TouchProbe.Gold, n+1 로 바꾸면 search n+1 next 가 그 칸 하나 → get 이 n+1',
    // 9자리 수 — 다른 칸과 겹치지 않는다. 판마다 바뀌어 앞 판의 후보가 남지 않는다.
    run: async (g) => {
      const n = 100_000_000 + (Date.now() % 800_000_000);
      const gold = { target: '/SampleCanvas', prop: 'TouchProbe.Gold' };
      await g.set('SampleCanvas', gold.prop, String(n));
      const first = await g.search(n);
      if (!first.found.some((f) => f.target === gold.target && f.prop === gold.prop))
        throw new Error(`search ${n} 에 ${gold.target} ${gold.prop} 가 없습니다 (받은 것 ${JSON.stringify(first)})`);
      await g.set('SampleCanvas', gold.prop, String(n + 1));
      const next = await g.search(n + 1, { next: true });
      same('search next', next.found, [{ ...gold, value: n + 1 }]);
      same('찾은 주소 get', await g.get(next.found[0].target!, next.found[0].prop), n + 1);
    },
  },
  {
    ui: 'uitk',
    cmds: ['get'],
    label: 'B UI Toolkit get UitkLoginButton text · UitkPanel layout.height · wait-prop',
    run: async (g) => {
      same('text', await g.get('UitkLoginButton', 'text'), 'UITK Login');
      const h = await g.get('UitkPanel', 'layout.height');
      if (!(typeof h === 'number' && h > 0)) throw new Error(`UitkPanel 높이 ${JSON.stringify(h)} — 0 보다 큰 숫자여야 합니다`);
      await g.waitForProp('UitkLoginButton', 'text', 'UITK Login', { timeoutMs: CONFORM.waitMs });
    },
  },
  {
    cmds: ['texts', 'text-set', 'find'],
    label: `L1 화면 글자 — text-set ${s.textSet.join(' · ')} 'conform-<n> <이름> token=<x×48>' → texts 에 칸마다 경로 · 「… token=***」`,
    // 다음 B text-set 줄이 같은 칸을 다시 덮는다 — 이 줄이 남긴 글자가 뒤 줄 · 다음 판에 남지 않는다.
    run: async (g) => {
      const from = (await g.texts()).last;
      const n = Date.now();
      const want: string[] = [];
      for (const name of s.textSet) {
        await g.setText(name, `conform-${n} ${name} token=${'x'.repeat(48)}`);
        want.push(`${(await g.find(name))?.path} conform-${n} ${name} token=***`);
      }
      // SDK 는 다음 프레임에 훑는다 — 칸 수만큼 모일 때까지 다시 묻는다.
      const got = async () => (await g.texts(from)).texts.filter((t) => t.text.startsWith(`conform-${n}`)).map((t) => `${t.path} ${t.text}`);
      await poll(`화면 글자 ${want.length}개`, got, (v) => v.length >= want.length);
      same('화면 글자', (await got()).sort(), want.sort());
    },
  },
  {
    cmds: ['watch', 'changes', 'static-set', 'set'],
    label: `L2 값 감시 — watch ${s.note} · StatusText ${s.text}, 번갈아 두 번씩 'watch-<n>-<k>' 로 바꾸면 changes 에 바꾼 차례대로 before → value`,
    run: async (g) => {
      const from = (await g.changes()).last;
      const note = s.note;
      const last = { note: await g.watchStatic(note), status: await g.watch('StatusText', s.text) };
      const n = Date.now();
      const want: Record<string, unknown>[] = [];
      const got = async () =>
        (await g.changes(from)).changes.filter((c) => String(c.value).startsWith(`watch-${n}-`)).map(({ target, prop, value, before }) => ({ target, prop, value, before }));
      const change = async (key: 'note' | 'status', v: string) => {
        await (key === 'note' ? g.setStatic(note, v) : g.set('StatusText', s.text, v));
        want.push({ ...(key === 'status' ? { target: 'StatusText' } : {}), prop: key === 'note' ? note : s.text, value: v, before: last[key] });
        last[key] = v;
        // 한 프레임에 두 번 바뀌면 마지막 값만 보인다 — 바꿀 때마다 그 줄이 올 때까지 기다린다.
        await poll(`값 변경 ${want.length}줄`, got, (x) => x.length >= want.length);
      };
      for (const k of [1, 2]) {
        await change('note', `watch-${n}-${k}`);
        await change('status', `watch-${n}-${k}`);
      }
      same('값 변경', await got(), want);
    },
  },
  {
    cmds: ['text-set', 'find', 'get'],
    label: `B text-set ${s.textSet.join(' · ')} · 입력칸은 type 으로`,
    run: async (g) => {
      for (const name of s.textSet) {
        same(name, await g.setText(name, 'text-set ok'), 'text-set ok');
        same(`${name} 글자`, (await g.find(name))?.text, 'text-set ok');
      }
      await g.waitForProp('StatusText', s.text, 'text-set ok', { timeoutMs: CONFORM.waitMs });
      const refused = await g.setText('IdInput', 'x').then(() => '', (e: unknown) => (e instanceof Error ? e.message : String(e)));
      if (!refused.includes('type')) throw new Error(`IdInput text-set — 「type 으로 넣습니다」 실패여야 합니다 (받은 것 ${JSON.stringify(refused)})`);
    },
  },
  {
    cmds: ['screenshot'],
    label: 'B screenshot png → PNG 머리',
    run: async (g) => same('PNG 머리', [...(await g.screenshot('png')).subarray(0, 8)], [0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a]),
  },
  // C — 입력(P2-C). 표준 화면에 InputText(입력 탐침) · HoldBox · PointerText · ScrollList. cmds 의 touch-down 은 SDK 0.6.0 표 — 바뀐 칸을 못 읽는 옛 SDK 는 미실행.
  {
    cmds: ['click', 'find', 'touch-down'],
    label: 'C click LoginButton count 2 → 끝 번호가 2 늚',
    run: async (g) => {
      const n = async () => Number(/ (\d+)$/.exec(await textOf(g, 'StatusText')())?.[1] ?? NaN);
      await g.click('LoginButton');
      const first = await poll('StatusText 끝 번호', n, (v) => Number.isFinite(v));
      await g.click('LoginButton', { count: 2 });
      await poll(`StatusText 끝 번호 — 기대 ${first + 2}`, n, (v) => v === first + 2);
    },
  },
  {
    cmds: ['touch-down', 'touch-up', 'input-reset', 'find'],
    label: 'C 손가락 둘 — touch-down 둘 → fingers 2 · touch-up → fingers 0',
    run: released(async (g) => {
      const a = await g.touchDown('StatusText');
      const b = await g.touchDown('TouchText');
      same('번호가 다름', a !== b, true);
      await shows(g, 'InputText', 'fingers', '2');
      await g.touchUp(a);
      await g.touchUp(b);
      await shows(g, 'InputText', 'fingers', '0');
    }),
  },
  {
    cmds: ['touch-down', 'touch-move', 'touch-up', 'input-reset', 'find'],
    label: 'C touch-down Item · touch-move 다음 칸 · touch-up → Item 이 그 칸',
    run: released(async (g) => {
      const to = s.slot((await slotOf(g, s)) + 1);
      const f = await g.touchDown('Item');
      await g.touchMove(f, to);
      await g.touchUp(f);
      same(`${to}/Item 있음`, (await g.find(`${to}/Item`)) !== null, true);
    }),
  },
  {
    cmds: ['drag', 'find', 'touch-down'],
    label: 'C drag Item via 다음 칸 → 그다음 칸 · duration 만큼 걸림',
    run: async (g) => {
      const k = await slotOf(g, s);
      const t0 = Date.now();
      await g.drag('Item', s.slot(k + 2), { via: [s.slot(k + 1)], duration: CONFORM.dragS });
      same('걸린 초가 duration 이상', (Date.now() - t0) / 1000 >= CONFORM.dragS, true);
      same(`${s.slot(k + 2)}/Item 있음`, (await g.find(`${s.slot(k + 2)}/Item`)) !== null, true);
    },
  },
  {
    cmds: ['swipe', 'find', 'get'],
    label: 'C swipe ScrollList → 위치가 바뀜',
    run: async (g) => {
      const list = await g.find('ScrollList');
      if (list?.x === undefined || list.y === undefined) throw new Error(`ScrollList 자리: ${JSON.stringify(list)}`);
      const before = await listPos(g, s)();
      // 위로 밀면 아래 것이 올라와 위치가 준다 — 이미 아래쪽이면 아래로 민다.
      const up = before > 0.5 ? 1 : -1;
      // 누른 자리가 끌 대상이라 가운데에서 시작한다 — 목록은 140 높이라 가운데 ± 150 은 밖이다.
      await g.swipe([{ x: list.x, y: list.y }, { x: list.x, y: list.y + 150 * up }], { duration: 0.3 });
      await poll(`ScrollList 위치 — 기대 ${up > 0 ? '줄어듦' : '늚'}(앞 ${before})`, listPos(g, s), (v) => (up > 0 ? v < before : v > before));
    },
  },
  {
    cmds: ['pointer', 'find'],
    label: 'C pointer HoldBox enter · down · up · exit → PointerText last',
    run: async (g) => {
      for (const e of ['enter', 'down', 'up', 'exit'] as const) {
        await g.pointer('HoldBox', e);
        await shows(g, 'PointerText', 'last', e);
      }
    },
  },
  {
    cmds: ['long-press', 'pointer', 'find', 'touch-down'],
    label: 'C long-press HoldBox → PointerText held 가 duration 이상',
    run: async (g) => {
      // 앞 줄이 남긴 held 로 통과하지 않게 down · up 을 바로 이어 보내 작게 둔다.
      const min = CONFORM.holdS - 0.05;
      await g.pointer('HoldBox', 'down');
      await g.pointer('HoldBox', 'up');
      await poll(`PointerText 의 held — 기대 ${min} 미만(다시 둠)`, textOf(g, 'PointerText'), (t) => part(t, 'last') === 'up' && Number(part(t, 'held')) < min);
      await g.longPress('HoldBox', { duration: CONFORM.holdS });
      await poll(`PointerText 의 held — 기대 ${CONFORM.holdS} 이상`, textOf(g, 'PointerText'), (t) => Number(part(t, 'held')) >= min);
    },
  },
  {
    cmds: ['mouse-move', 'find'],
    label: 'C mouse-move HoldBox → enter · StatusText 로 → exit',
    run: async (g) => {
      // PC Input System 은 앞 줄의 손가락이 Mouse 라 마우스가 HoldBox 에 남아 있다 — 밖으로 뺐다 들인다.
      await g.mouseMove('StatusText');
      await g.mouseMove('HoldBox');
      await shows(g, 'PointerText', 'last', 'enter');
      await g.mouseMove('StatusText');
      await shows(g, 'PointerText', 'last', 'exit');
    },
  },
  {
    cmds: ['scroll', 'get', 'touch-down'],
    label: 'C scroll ScrollList → 위치가 바뀜',
    run: async (g) => {
      const before = await listPos(g, s)();
      const dy = before > 0.5 ? -10 : 10;
      await g.scroll(dy, { at: 'ScrollList' });
      await poll(`ScrollList 위치 — 기대 ${dy < 0 ? '줄어듦' : '늚'}(앞 ${before})`, listPos(g, s), (v) => (dy < 0 ? v < before : v > before));
    },
  },
  {
    cmds: ['key-down', 'key-up', 'input-reset', 'find'],
    label: 'C key-down A+LeftShift → keys A LeftShift · key-up → keys -',
    run: released(async (g) => {
      await g.keyDown('A+LeftShift');
      await shows(g, 'InputText', 'keys', 'A LeftShift');
      await g.keyUp('A+LeftShift');
      await shows(g, 'InputText', 'keys', '-');
    }),
  },
  {
    cmds: ['key', 'text-set', 'find', 'touch-down'],
    label: 'C key I duration → duration 만큼 걸림 · TouchText 「key I」',
    run: async (g) => {
      await g.setText('TouchText', '-');
      const t0 = Date.now();
      await g.key('I', { duration: CONFORM.keyS });
      same('걸린 초가 duration 이상', (Date.now() - t0) / 1000 >= CONFORM.keyS, true);
      await poll('TouchText — 기대 「key I」', textOf(g, 'TouchText'), (t) => t === 'key I');
    },
  },
  {
    cmds: ['key-down', 'key-up', 'input-reset', 'find'],
    label: 'C 축 · 조이스틱 — RightArrow+JoystickButton16 → axis 1 · LeftControl+JoystickButton0 → fire 1',
    run: released(async (g) => {
      await g.keyDown('RightArrow+JoystickButton16', { power: 1 });
      await shows(g, 'InputText', 'axis', '1');
      await g.keyDown('LeftControl+JoystickButton0');
      await shows(g, 'InputText', 'fire', '1');
      await g.keyUp('RightArrow+JoystickButton16+LeftControl+JoystickButton0');
      await shows(g, 'InputText', 'axis', '0');
      await shows(g, 'InputText', 'fire', '0');
    }),
  },
  ...PADS.map(padStep),
  {
    cmds: ['pad', 'key-down', 'key-up', 'input-reset', 'find', 'multipad'],
    pad: 'generic',
    label: 'C pad 1 · 2번 → pads 2개 · JoystickButton0 --pad 2 → InputText pads 01 · 1번 → 10 · off',
    run: async (g) => {
      try {
        await g.pad('generic', { pad: 1 });
        const made = await g.pad('generic', { pad: 2 });
        same('pad 답의 2번', made.pad.type, 'generic');
        same('pads', made.pads?.map((p) => `${p.pad} ${p.type}`), ['1 generic', '2 generic']);
        same('가상 패드 장치 수', made.devices.filter((d) => !d.native).length, 2);
        await shows(g, 'InputText', 'pads', '00');
        await g.keyDown('JoystickButton0', { pad: 2 });
        await shows(g, 'InputText', 'pads', '01');
        await g.keyUp('JoystickButton0', { pad: 2 });
        await shows(g, 'InputText', 'pads', '00');
        await g.keyDown('JoystickButton0');
        await shows(g, 'InputText', 'pads', '10');
        await g.keyUp('JoystickButton0');
      } finally {
        await g.resetInput().catch(() => undefined);
        await g.pad('off', { pad: 2 }).catch(() => undefined);
        await g.pad('off').catch(() => undefined);
      }
      same('off 뒤 pads', (await g.pad()).pads, []);
      await shows(g, 'InputText', 'pads', '-');
    },
  },
  {
    cmds: ['tilt', 'find'],
    label: 'C tilt 0 v 0 → InputText tilt v',
    run: async (g) => {
      // 판마다 다른 값 — 앞 판 값이 남아 있어도 이번 기울기를 본다.
      const v = 20 + (Date.now() % 30);
      await g.tilt([0, v, 0]);
      await shows(g, 'InputText', 'tilt', String(v));
    },
  },
  {
    cmds: ['touch-down', 'key-down', 'input-reset', 'find'],
    label: 'C input-reset — 눌러 둔 손가락 · 키를 거둔다',
    run: released(async (g) => {
      await g.touchDown('StatusText');
      await g.keyDown('W');
      await shows(g, 'InputText', 'fingers', '1');
      await shows(g, 'InputText', 'keys', 'W');
      await g.resetInput();
      await shows(g, 'InputText', 'fingers', '0');
      await shows(g, 'InputText', 'keys', '-');
    }),
  },
  // 장면 줄은 맨 뒤 — 한 장면 열기로 Second 에 갔다 Sample 로 돌아오면 표준 화면이 새로 선다.
  {
    cmds: ['scenes', 'scene-load', 'scene-unload', 'find'],
    label: 'A scene-load Second add → SecondMarker · scene-unload → 사라짐',
    run: async (g) => {
      same('지금 장면', (await g.scenes()).active, 'Sample');
      await g.loadScene('Second', { add: true });
      const s = await g.scenes();
      same('열린 장면', [s.active, s.loaded], ['Sample', ['Sample', 'Second']]);
      same('SecondMarker 있음', (await g.find('SecondMarker')) !== null, true);
      await g.unloadScene('Second');
      same('닫은 뒤', (await g.scenes()).loaded, ['Sample']);
      same('SecondMarker', await g.find('SecondMarker'), null);
    },
  },
  {
    cmds: ['scenes', 'scene-load', 'find'],
    label: 'A scene-load Second → Sample 로 돌아오면 표준 화면을 다시 만든다',
    run: async (g) => {
      await g.loadScene('Second');
      same('열린 장면', (await g.scenes()).loaded, ['Second']);
      same('SampleCanvas', await g.find('SampleCanvas'), null);
      await g.loadScene('Sample');
      await g.waitForScene('Sample');
      same('SampleCanvas 있음', (await g.find('SampleCanvas')) !== null, true);
    },
  },
  {
    cmds: ['scene-load', 'scenes', 'click', 'mouse-move', 'scroll', 'get', 'find', 'input-reset'],
    label: 'C UI Toolkit 직접 — Second(EventSystem 없음)의 SecondButton click · hover · scroll',
    run: async (g) => {
      try {
        await g.loadScene('Second');
        await g.click('SecondButton');
        await poll('SecondText — 기대 「second 1」', textOf(g, 'SecondText'), (t) => t === 'second 1');
        // PC 는 click 손가락이 마우스라 이미 SecondButton 위다 — 밖으로 뺐다 들인다.
        await g.mouseMove('SecondText');
        await g.mouseMove('SecondButton');
        await poll('SecondText — 기대 「enter」', textOf(g, 'SecondText'), (t) => t === 'enter');
        await g.scroll(-10, { at: 'SecondScroll' });
        await poll('SecondScroll 의 세로 스크롤 — 기대 0 보다 큼', () => s.secondScroll(g), (v) => v > 0);
      } finally {
        await g.resetInput().catch(() => undefined);
        await g.loadScene('Sample');
        await g.waitForScene('Sample');
      }
    },
  },
  // D — 알림(P2-D). 줄마다 받아 둔 last 뒤만 본다 — 다시 돌려도 앞 판 알림에 속지 않는다. 이름 · 가리기는 Issue Bunker 정책과 같다(context-notes 「P2-D 설계」).
  {
    cmds: ['events', 'scene-load', 'scene-unload', 'scenes'],
    label: 'D 장면 알림 — scene-load Second --add · scene-unload Second → scene.loaded · scene.unloaded',
    run: async (g) => {
      const from = (await g.events()).last;
      await g.loadScene('Second', { add: true });
      await g.unloadScene('Second');
      const got = (await g.events(from)).events.flatMap((e) => (e.type === 'scene.loaded' ? [`${e.type} ${e.scene} ${e.mode}`] : e.type === 'scene.unloaded' ? [`${e.type} ${e.scene}`] : []));
      same('장면 알림', got, ['scene.loaded Second add', 'scene.unloaded Second']);
    },
  },
  {
    cmds: ['logs', 'static-call'],
    label: `D 로그 — static-call ${s.probe}.Log 'conform-<n> token=<x×48>' → Log 「conform-<n> token=***」`,
    run: async (g) => {
      const from = (await g.logs()).last;
      const n = Date.now();
      await g.callStatic(`${s.probe}.Log`, [`conform-${n} token=${'x'.repeat(48)}`]);
      const got = (await g.logs(from)).logs.filter((l) => l.message.startsWith(`conform-${n}`)).map((l) => `${l.type} ${l.message}`);
      same('로그', got, [`Log conform-${n} token=***`]);
    },
  },
  {
    cmds: ['sdk-log', 'logs', 'type'],
    label: 'D sdk-log — 켜면 type IdInput 이 「[ControlCli] type IdInput text=*** — 성공」, 끄면 안 남는다',
    run: async (g) => {
      const from = (await g.logs()).last;
      const secret = `secret${Date.now() % 100}`;
      await g.sdkLog(true);
      try {
        await g.type('IdInput', secret);
      } finally {
        await g.sdkLog(false);
      }
      await g.type('IdInput', secret);
      const got = (await g.logs(from)).logs.map((l) => l.message);
      same('sdk-log 줄', got.filter((m) => m.startsWith('[ControlCli]')), ['[ControlCli] type IdInput text=*** — 성공']);
      if (got.some((m) => m.includes(secret))) throw new Error(`넣은 글자 ${secret} 이 로그에 남았다`);
    },
  },
  {
    cmds: ['events'],
    needs: 'background',
    label: 'D 일시정지 알림 — 앱을 2초 뒤로 → game.paused · game.resumed',
    run: async (g, hooks) => {
      const from = (await g.events()).last;
      await hooks.background!();
      // 돌아오는 동안은 게임이 답하지 않을 수 있다 — 빈 목록으로 보고 다시 묻는다.
      const types = async () => (await g.events(from).catch(() => ({ events: [] as GameEvent[] }))).events.map((e) => e.type).filter((t) => t.startsWith('game.'));
      await poll('일시정지 알림 — 기대 game.paused · game.resumed', types, (t) => t.length >= 2);
      same('일시정지 알림', await types(), ['game.paused', 'game.resumed']);
    },
  },
  {
    cmds: ['static-set', 'static-get'],
    needs: 'raw',
    label: `HTTP 요청으로 온 줄은 명령으로 읽지 않고 끊는다. POST 본문의 static-set 뒤에도 ${s.note} 가 그대로`,
    run: async (g, hooks) => {
      // 브라우저에서 연 사이트가 fetch 로 이 포트에 보내는 요청과 같은 글자다. 본문 줄이 명령으로 읽히면 Note 가 바뀐다.
      const note = `note ${Date.now()}`;
      await g.setStatic(s.note, note);
      const body = JSON.stringify({ cmd: 'static-set', prop: s.note, value: 'from http' });
      const got = await hooks.raw!(`POST / HTTP/1.1\r\nHost: 127.0.0.1\r\nContent-Type: text/plain\r\nContent-Length: ${Buffer.byteLength(body) + 1}\r\n\r\n${body}\n`);
      same('HTTP 요청에 돌려준 글자', got, '');
      same('Note', await g.getStatic(s.note), note);
    },
  },
  { cmds: ['errors'], label: 'errors 가 비었다', run: async (g) => same('오류', (await g.errors()).errors.map((e) => e.message), []) },
];

export async function conform(game: Game, hooks: ConformHooks = {}): Promise<ConformResult> {
  const ping = await game.ping();
  const r: ConformResult = { ping, lines: [], passed: 0, failed: 0, skipped: 0 };
  // 옛 SDK(engine 없음)는 Unity 다. 모르는 엔진도 Unity 낱말로 본다 — 틀린 줄은 실패로 드러난다.
  const s = SAMPLES[ping.engine ?? 'unity'] ?? UNITY;
  for (const step of stepsFor(s)) {
    // caps 는 ping 이 꼴을 보고 game 에 적은 것 — 옛 SDK(caps 없음)는 다 보낸다.
    const missing = step.cmds.filter((c) => game.caps && !game.caps.includes(c));
    const why = step.ui && !s.ui.includes(step.ui) ? `${s.engine} 표준 화면에 없음(${UI_NAME[step.ui]})`
      : !missing.length && step.pad && !(ping.pads ?? []).includes(step.pad) ? (ping.input === 'old' ? '옛 Input 빌드 — 가상 패드는 Input System 게임만' : `이 플랫폼에서는 ${step.pad} 패드를 만들 수 없음`)
      : missing.length ? `이 SDK 의 caps 에 ${missing.join(' · ')} 없음` : step.needs && !hooks[step.needs] ? NEEDS[step.needs] : undefined;
    if (why) {
      r.skipped++;
      r.lines.push(`- ${step.label} (미실행 — ${why})`);
      continue;
    }
    try {
      await step.run(game, hooks);
      r.passed++;
      r.lines.push(`✓ ${step.label}`);
    } catch (e) {
      r.failed++;
      r.lines.push(`✗ ${step.label} — ${e instanceof Error ? e.message : String(e)}`);
    }
  }
  return r;
}

export function report(r: ConformResult): string {
  const engine = r.ping.engine ? `${r.ping.engine} ${r.ping.engineVersion} · SDK ${r.ping.sdkVersion} · protocol ${r.ping.protocol}` : 'protocol 1(옛 SDK — caps 없음)';
  return [`conform — ${r.ping.app} ${r.ping.version} · ${engine}`, ...r.lines, `통과 ${r.passed} · 실패 ${r.failed} · 미실행 ${r.skipped}`].join('\n');
}
