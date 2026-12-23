// CLI 를 가짜 디바이스 팜 · 가짜 게임에 붙여 잡기 → 열기 → 액션 → Ran 줄 → 닫기 → 놓기를 돌려 본다
import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { chmod, mkdir, mkdtemp, readdir, readFile, writeFile } from 'node:fs/promises';
import type { AddressInfo } from 'node:net';
import { tmpdir } from 'node:os';
import { join, sep } from 'node:path';
import { after, before, test } from 'node:test';

import { capabilities } from './appium.js';
import { HELP, REFUSED_EXIT, run, TIMING } from './cli.js';
import { CONFORM } from './conform.js';
import { button, fakeFarm, FakeGame, fakeRelayGame, fakeTcp, fakeUsbmux, node, standardScreen } from './fake-game.js';
import { READY, SETTLE, WAIT } from './game.js';
import { fetchError, GAME_PORT } from './link.js';
import { relay } from './relay.js';

const WIN = process.platform === 'win32';

Object.assign(SETTLE, { maxMs: 30, stepMs: 5 });
Object.assign(WAIT, { intervalMs: 5 });
Object.assign(READY, { maxMs: 200, stepMs: 5 });
Object.assign(CONFORM, { waitMs: 50, holdS: 0.1, dragS: 0, keyS: 0 });
Object.assign(TIMING, { openWaitMs: 200, openStepMs: 5, cleanWaitMs: 100, cleanStepMs: 5 });

const status = node('StatusText', { text: '' });
const game = new FakeGame([
  node('Boot', {}, [
    node('LoginView', {}, [
      node('IdInput', { kind: 'InputField', interactable: true, text: '' }),
      button('LoginButton', '로그인', () => (status.text = '아이디는 4~16자입니다')),
      button('SignupButton', '가입'),
      status,
      node('PwInput', { kind: 'InputField', interactable: true, text: '', password: true }),
      node('Player', { props: { 'PlayerController.moveSpeed': 4.5 } }),
    ]),
  ]),
]);
let farm: Awaited<ReturnType<typeof fakeFarm>>;
let dir: string;
const cli = (...argv: string[]) => run(argv, { env: { PLATFORM_APPIUM_URL: farm.url, PLATFORM_APP: 'http://builds/qa.apk' }, dir });

before(async () => {
  farm = await fakeFarm(game);
  dir = await mkdtemp(join(tmpdir(), 'control-cli-'));
});
after(() => farm.server.close());

test('versionCode 가 같은 새 QA 빌드도 늘 다시 깐다', () => {
  assert.equal(capabilities('qa.apk')['appium:enforceAppInstall'], true);
});

test('잡기 전에는 열지 않는다', async () => {
  await assert.rejects(cli('open'), /hold 부터/);
});

test('잡기 → 열기 → 화면 → 액션마다 Ran 줄 → 닫기 → 놓기', async () => {
  assert.match(await cli('hold'), /폰 R1 잡음/);
  const opened = await cli('open');
  assert.match(opened, /세션 default 열림 — com\.fake\.game 1\.0 \(디바이스 팜 R1\)/);
  assert.match(opened, /- Screenshot: .*\.png/);
  assert.ok(farm.seen.includes('POST /wd/hub/session'));

  const shot = (await readFile(/- Snapshot: (.*\.yml)/.exec(opened)![1], 'utf8')).split('\n');
  assert.equal(shot[0], '# 장면 Boot · 화면 2400×1080');
  assert.ok(shot.includes('- LoginView [ref=e1]'));
  assert.ok(shot.includes('  - InputField IdInput "" [ref=e2]'));
  assert.ok(shot.includes('  - Button LoginButton [ref=e3]'));
  assert.ok(shot.includes('    - Text Text "로그인" [ref=e4]'));

  assert.match(await cli('type', 'e2', "qa'01"), /^Ran: await game\.type\('IdInput', 'qa\\'01'\)\n- 칸 글자: "qa'01"/);
  assert.match(await cli('click', 'e3'), /^Ran: await game\.click\('LoginButton'\)\n- Snapshot:/);
  assert.match(await cli('text', 'StatusText'), /Ran: await game\.text\('StatusText'\)\n- 값: "아이디는 4~16자입니다"/);
  assert.match(await cli('wait', 'StatusText', '--text', '아이디는', '--timeout', '1'), /^Ran: await game\.waitFor\('StatusText', \{ text: '아이디는', timeoutMs: 1000 \}\)/);
  assert.match(await cli('wait', 'Nothing', '--gone'), /^Ran: await game\.waitFor\('Nothing', \{ gone: true \}\)/);
  await assert.rejects(cli('wait', 'Nothing', '--timeout', '0.05'), /Nothing 이 0\.05초 안에 뜨지 않았습니다 \(마지막: 없음\)/);
  assert.match(await cli('get', 'Player', 'PlayerController.moveSpeed'), /Ran: await game\.get\('Player', 'PlayerController\.moveSpeed'\)\n- 값: 4\.5/);
  assert.match(await cli('layout'), /Ran: await game\.layout\(\)\n- 검사 2개 · 문제 1개\n- 겹침: \/C\/A ↔ \/C\/B/);
  // 같은 이름이 여럿인 Text 는 경로가 주소다
  assert.match(await cli('find', 'e4'), /Ran: await game\.find\('\/Boot\/LoginView\/LoginButton\/Text'\)/);
  // 좌표 누르기는 Ran 줄을 찍지 않는다
  assert.doesNotMatch(await cli('tap', '10', '20'), /Ran:/);

  assert.deepEqual(game.commands.find((c) => c.cmd === 'type'), { cmd: 'type', target: 'IdInput', text: "qa'01" });
  assert.match(await cli('close'), /세션 default 닫음 — 폰은 아직 잡혀 있습니다/);
  assert.match(await cli('release'), /폰 R1 놓음/);
  assert.ok(farm.seen.includes('DELETE /wd/hub/session/S1'));
  assert.ok(farm.seen.includes('DELETE /api/devices/R1/hold'));
});

test('ref 는 마지막 화면 것만 · 팜 거절은 까닭을 그대로', async () => {
  await cli('hold');
  await cli('-s=b', 'open');
  await assert.rejects(cli('-s=b', 'click', 'e99'), /ref e99 가 마지막 화면에 없습니다/);
  await assert.rejects(cli('-s=b', 'text', 'Text'), /Text 이 2개라 하나를 고를 수 없습니다/);
  await cli('release');
  await assert.rejects(cli('-s=b', 'ping'), /HTTP 409 로 거절했습니다: 잡은 폰이 아니다/);
  await cli('-s=b', 'close');
  await assert.rejects(cli('-s=b', 'ping'), /열린 세션이 없습니다/);
});

test('비밀번호 칸에 넣은 글자는 Ran 줄에 싣지 않는다', async () => {
  await cli('hold');
  await cli('-s=c', 'open');
  const out = await cli('-s=c', 'type', 'PwInput', 'S3cret!');
  assert.match(out, /^Ran: await game\.type\('PwInput', '\*\*\*'\)\n- 비밀번호 칸이라/);
  assert.doesNotMatch(out, /S3cret/);
  await cli('-s=c', 'close');
  await cli('release');
});

test('Appium 이 세션을 이미 끝냈어도 close 는 파일을 지워 다시 열 수 있다 · 다른 폰을 놓아도 잡은 폰 기록은 남는다', async () => {
  await cli('hold');
  await cli('-s=d', 'open');
  farm.state.sessionGone = true;
  try {
    assert.match(await cli('-s=d', 'close'), /세션 d 닫음 \(Appium 세션은 이미 없음: .*HTTP 404/);
  } finally {
    farm.state.sessionGone = false;
  }
  assert.match(await cli('-s=d', 'open'), /세션 d 열림/);
  await cli('-s=d', 'close');
  await cli('release', '--udid', 'R2');
  assert.equal(await readFile(join(dir, 'held'), 'utf8'), 'R1');
  await cli('release');
});

test('방금 놓은 폰을 팜이 정리하는 동안은 기다렸다가 잡는다', async () => {
  let calls = 0;
  farm.state.devices = () => [{ serial: 'R1', state: ++calls < 3 ? 'OCCUPIED' : 'IDLE', detail: calls < 3 ? 'cleaning' : 'ready' }];
  try {
    assert.match(await cli('hold'), /폰 R1 잡음/);
    assert.equal(calls, 3);
  } finally {
    farm.state.devices = () => [{ serial: 'R1', state: 'IDLE', detail: 'ready' }];
    await cli('release');
  }
});

test('--pc 없이 잡으면 목록 앞에 빈 PC 가 있어도 폰을 잡는다', async () => {
  farm.state.devices = () => [{ serial: 'pc-pc1', state: 'IDLE', detail: 'ready' }, { serial: 'R1', state: 'IDLE', detail: 'ready' }];
  try {
    assert.match(await cli('hold'), /폰 R1 잡음/);
  } finally {
    farm.state.devices = () => [{ serial: 'R1', state: 'IDLE', detail: 'ready' }];
    await cli('release');
  }
});

test('빈 폰도 정리 중인 폰도 없으면 기다리지 않고 다른 실행이 쓰는 중이라고 거절한다', async () => {
  let calls = 0;
  farm.state.devices = () => (calls++, [{ serial: 'R1', state: 'OCCUPIED', detail: 'session' }]);
  try {
    await assert.rejects(cli('hold'), /잡을 수 있는 빈 폰이 없습니다 — 폰이 다른 실행에 쓰이는 중일 수 있습니다/);
    assert.equal(calls, 1);
  } finally {
    farm.state.devices = () => [{ serial: 'R1', state: 'IDLE', detail: 'ready' }];
  }
});

test('정리가 기다림 한도를 넘기면 다른 실행 탓이 아니라 팜이 정리하는 중이라고 거절한다', async () => {
  farm.state.devices = () => [{ serial: 'R1', state: 'OCCUPIED', detail: 'cleaning' }];
  try {
    await assert.rejects(cli('hold'), (e: Error) => /디바이스 팜이 놓은 폰을 정리하는 중이라 아직 못 잡습니다/.test(e.message) && !/다른 실행/.test(e.message));
  } finally {
    farm.state.devices = () => [{ serial: 'R1', state: 'IDLE', detail: 'ready' }];
  }
});

test('PC — 띄운 게임에 adb 없이 붙고, 스크린샷은 게임이 찍고, key 는 Ran 줄을 남기고, close 가 게임을 끈다', async () => {
  // Windows 의 가짜 게임은 node 라 --port 로 붙는 --control-cli-port 인자를 모르는 옵션으로 보고 꺼진다 — 기본 포트에 열고 --port 를 안 준다.
  const pc = await fakeTcp(game, WIN ? GAME_PORT : 0);
  const port = String(pc.port);
  // 가짜 게임 — 끝에 폴더 구분 글자를 붙여 연다(셸이 붙여 주는 꼴).
  let app = join(dir, 'Game.app') + sep;
  if (WIN) {
    // Windows 는 sh 스크립트를 못 띄운다 — node 를 게임 삼아 띄우고, 인자 없이도 살아 있게 멈춰 있는 모듈을 물린다.
    app = process.execPath + sep;
    await writeFile(join(dir, 'stay.cjs'), 'setInterval(() => {}, 1000);\n');
    process.env.NODE_OPTIONS = `--require "${join(dir, 'stay.cjs').replaceAll('\\', '/')}"`;
  } else {
    const macos = join(dir, 'Game.app', 'Contents', 'MacOS');
    await mkdir(macos, { recursive: true });
    // exec 로 sh 를 sleep 으로 바꾼다 — close 가 끈 프로세스가 곧 게임이라 고아가 남지 않는다.
    await writeFile(join(macos, 'game'), '#!/bin/sh\nexec sleep 30\n', { mode: 0o755 });
  }
  try {
    const opened = await cli('-s=pc', 'open', '--pc', '--app', app, ...(WIN ? [] : ['--port', port]));
    assert.match(opened, /세션 pc 열림 — com\.fake\.game 1\.0 \(PC · 프로세스 \d+\)/);
    assert.equal(await readFile(/- Screenshot: (.*\.jpg)/.exec(opened)![1], 'utf8'), 'jpg');
    assert.match(await cli('-s=pc', 'key', 'Escape', '--port', port), /Ran: await game\.key\('Escape'\)/);
    assert.equal(game.keys.at(-1), 'Escape');
    assert.match(await cli('-s=pc', 'close'), /게임\(프로세스 \d+\)을 껐습니다/);
  } finally {
    delete process.env.NODE_OPTIONS;
    pc.server.close();
  }
});

test('게임 SDK 의 caps 에 없는 명령은 보내지 않고 미리 거절한다 · open 줄에 엔진 · SDK 판', async () => {
  const g = new FakeGame([node('Boot', {}, [node('A', { text: 'a' })])]);
  g.caps = g.caps.filter((c) => c !== 'layout');
  const pc = await fakeTcp(g);
  const port = String(pc.port);
  try {
    assert.match(await cli('-s=caps', 'open', '--pc', '--port', port), /\(PC\) · fake 0 · SDK 0\.3\.0/);
    await assert.rejects(cli('-s=caps', 'layout', '--port', port), /이 게임의 SDK 는 layout 를 못 합니다/);
    assert.ok(!g.commands.some((c) => c.cmd === 'layout'), 'layout 이 게임에 갔습니다');
    // 게임을 새 SDK 로 다시 띄운 뒤 — ping 이 세션의 caps 를 새로 적는다
    g.caps.push('layout');
    await cli('-s=caps', 'ping', '--port', port);
    assert.match(await cli('-s=caps', 'layout', '--port', port), /Ran: await game\.layout\(\)/);
    await cli('-s=caps', 'close');
    // 배열이 아닌 caps 는 믿지 않는다 — 글자 일부로 맞춰 거절하지 않고 옛 SDK 처럼 다 보낸다
    (g as unknown as { caps: unknown }).caps = 'ping tree';
    await cli('-s=caps', 'open', '--pc', '--port', port);
    assert.match(await cli('-s=caps', 'layout', '--port', port), /Ran: await game\.layout\(\)/);
    await cli('-s=caps', 'close');
  } finally {
    pc.server.close();
  }
});

test('칸 경로 [i] · members 펼치기 — caps 에 nested 가 없는 옛 SDK 는 [i] 를 보내지 않고 거절하고, 펼치기 실패에는 판을 알린다', async () => {
  const g = standardScreen();
  const pc = await fakeTcp(g);
  const port = String(pc.port);
  try {
    await cli('-s=nest', 'open', '--pc', '--port', port);
    assert.match(await cli('-s=nest', 'get', 'SampleCanvas', 'TouchProbe.Waves[1].Name', '--port', port), /- 값: "boss"/);
    assert.match(await cli('-s=nest', 'members', 'SampleCanvas', 'TouchProbe.Waves', '--port', port), /"count":2,"items":\[/);
    await cli('-s=nest', 'close');
    g.caps = g.caps.filter((c) => c !== 'nested');
    await cli('-s=nest', 'open', '--pc', '--port', port);
    const sent = g.commands.length;
    await assert.rejects(cli('-s=nest', 'get', 'SampleCanvas', 'TouchProbe.Waves[1].Name', '--port', port), /칸 경로의 \[i\] 원소를 못 읽습니다 — Unity SDK 0\.14\.0/);
    assert.equal(g.commands.length, sent, '옛 SDK 에 [i] 를 보냈습니다');
    await assert.rejects(cli('-s=nest', 'members', 'SampleCanvas', 'TouchProbe.Data', '--port', port), /컴포넌트가 없습니다.* — 이 게임의 SDK 는 칸 펼치기\(members 컴포넌트\.칸\)를 못 합니다/);
    // 점 든 전체 이름 컴포넌트는 옛 SDK 에서도 그대로 된다
    assert.match(await cli('-s=nest', 'members', 'SampleCanvas', 'Sample.TouchProbe', '--port', port), /"name":"Output"/);
    await cli('-s=nest', 'close');
  } finally {
    pc.server.close();
  }
});

test('사전 키 ["키"] — caps 에 keys 가 없는 옛 SDK 에는 보내지 않고 올릴 판을 알린다. [n] 은 목록 원소와 같은 글자라 보낸다', async () => {
  const g = standardScreen();
  const pc = await fakeTcp(g);
  const port = String(pc.port);
  try {
    await cli('-s=keys', 'open', '--pc', '--port', port);
    assert.match(await cli('-s=keys', 'get', 'SampleCanvas', 'TouchProbe.Stats["STR"]', '--port', port), /- 값: 10/);
    await cli('-s=keys', 'close');
    g.caps = g.caps.filter((c) => c !== 'keys');
    await cli('-s=keys', 'open', '--pc', '--port', port);
    const sent = g.commands.length;
    await assert.rejects(cli('-s=keys', 'get', 'SampleCanvas', 'TouchProbe.Stats["STR"]', '--port', port), /사전 키\(\["키"\]\)를 못 읽습니다 — Unity SDK 0\.17\.0 · Godot SDK 0\.5\.0/);
    assert.equal(g.commands.length, sent, '옛 SDK 에 ["키"] 를 보냈습니다');
    assert.match(await cli('-s=keys', 'get', 'SampleCanvas', 'TouchProbe.Items[1001]', '--port', port), /- 값: "sword"/);
    await cli('-s=keys', 'close');
  } finally {
    pc.server.close();
  }
});

test('conform — 표준 화면이면 PC 는 일시정지 줄만 미실행, 다르면 종료 코드로 알린다', async () => {
  const ok = await fakeTcp(standardScreen());
  const bad = await fakeTcp(new FakeGame([node('Boot')]));
  try {
    await cli('-s=cf', 'open', '--pc', '--port', String(ok.port));
    assert.match(await cli('-s=cf', 'conform', '--port', String(ok.port)), /통과 66 · 실패 0 · 미실행 1$/);
    await cli('-s=cf', 'close');
    await cli('-s=cf2', 'open', '--pc', '--port', String(bad.port));
    await assert.rejects(cli('-s=cf2', 'conform', '--port', String(bad.port)), /통과 \d+ · 실패 [1-9]/);
    await cli('-s=cf2', 'close');
  } finally {
    ok.server.close();
    bad.server.close();
  }
});

test('VISION 윈도우 PC — 조건 잡기 → zip 깔기 · 켜기 → 명령 · 스크린샷은 SDK → 닫으면 끄기 → 놓으면 녹화 주소', async () => {
  const f = await fakeFarm(game);
  const own = await mkdtemp(join(tmpdir(), 'control-cli-'));
  // PLATFORM_APP 은 폰 APK 주소라 PC 에 쓰지 않는다
  const pc = (...argv: string[]) => run(argv, { env: { PLATFORM_APPIUM_URL: f.url, PLATFORM_APP: 'http://builds/qa.apk' }, dir: own });
  try {
    assert.match(await pc('hold', '--pc'), /PC pc-pc1 잡음/);
    assert.ok(f.seen.includes('POST /api/devices/acquire'));
    await assert.rejects(pc('open'), /PC 에 켤 게임/);
    const zip = join(own, 'BossRoom.zip');
    await writeFile(zip, Buffer.from([0x50, 0x4b, 3, 4, 0xff]));
    const opened = await pc('open', '--app', zip);
    assert.match(opened, /세션 default 열림 — com\.fake\.game 1\.0 \(VISION PC pc-pc1 · BossRoom\)/);
    assert.match(opened, /- Screenshot: .*\.jpg/);
    assert.equal(f.state.zip?.type, 'application/zip');
    assert.deepEqual([...f.state.zip!.bytes], [0x50, 0x4b, 3, 4, 0xff]);
    assert.equal(f.state.launched, 'BossRoom');
    assert.ok(!f.seen.includes('POST /wd/hub/session'));
    assert.match(await pc('click', 'LoginButton'), /^Ran: await game\.click\('LoginButton'\)/);
    // UI 점검은 켤 때마다 새 sessionId 를 받고, 끄면 그 번호로 결과를 받는다(Devicefarm 안내서 15절 · ADR-070)
    assert.match(await pc('ui-check', 'on'), /PC pc-pc1 UI 점검 켬\n결과: GET .*\/api\/sessions\/uicheck-1\/artifacts\/ui-check\.json/);
    assert.match(await pc('ui-check', 'on'), /uicheck-2/);
    assert.deepEqual(f.state.uiCheckBody, { on: true });
    assert.match(await pc('ui-check', 'off'), /PC pc-pc1 UI 점검 끔/);
    assert.deepEqual(f.state.uiCheckBody, { on: false });
    await assert.rejects(pc('ui-check', 'maybe'), /ui-check on\|off/);
    assert.match(await pc('close'), /세션 default 닫음 — 게임 BossRoom 을 껐습니다 — PC 는 아직 잡혀 있습니다/);
    assert.equal(f.state.launched, undefined);
    // 사람이 깐 게임은 목록 이름으로 켠다 — 깔지 않는다
    f.state.zip = undefined;
    await pc('open', '--app', 'BossRoomQA');
    assert.equal(f.state.launched, 'BossRoomQA');
    assert.equal(f.state.zip, undefined);
    await pc('close');
    assert.match(await pc('release'), /PC pc-pc1 놓음 — VISION 이 켠 게임을 끄고 Unity 데이터를 지웁니다\n녹화: GET .*\/api\/sessions\/hold-1\/artifacts/);
    assert.ok(f.seen.includes('DELETE /api/devices/pc-pc1/hold'));
    // 놓은 뒤에는 잡은 기록이 없다 · 남의 PC 는 VISION 이 409 로 거절한다
    await assert.rejects(pc('ui-check', 'on'), /잡은 PC 가 없습니다/);
    await assert.rejects(pc('ui-check', 'on', '--udid', 'pc-pc1'), /HTTP 409/);
  } finally {
    f.server.close();
  }
});

test('hold 는 요청한 사람 · 용도 환경값을 VISION 이 받는 모양일 때만 폰 · PC 사용 시작 본문에 싣는다(ADR-065)', async () => {
  const f = await fakeFarm(game);
  const own = await mkdtemp(join(tmpdir(), 'control-cli-'));
  const by = (v: string, purpose?: string) => ({ PLATFORM_APPIUM_REQUESTED_BY: v, ...(purpose ? { PLATFORM_APPIUM_PURPOSE: purpose } : {}) });
  const cases: [Record<string, string>, Record<string, string>][] = [
    [{}, {}],
    [by('  김QA ', 'authoring'), { requestedBy: '김QA', purpose: 'authoring' }],
    [by('   ', 'run'), { purpose: 'run' }],
    // 40글자는 UTF-16 칸이 아니라 글자로 센다
    [by('😀'.repeat(41)), { requestedBy: '😀'.repeat(40) }],
    [by('김\nQA', 'run'), { purpose: 'run' }],
    [by('김\u200bQA'), {}],
    [by('김QA', 'review'), { requestedBy: '김QA' }],
  ];
  try {
    for (const [extra, label] of cases) {
      const env = { PLATFORM_APPIUM_URL: f.url, ...extra };
      // 가짜 VISION 도 exclusive 면 사용 중인 폰을 거절한다. 목록은 늘 R1 이 빈 폰이라 회차마다 비운다
      f.held.clear();
      await run(['hold'], { env, dir: own });
      assert.deepEqual(noTicket(f.state.holdBody), { minutes: 30, exclusive: true, ...label }, `폰 ${JSON.stringify(extra)}`);
      await run(['hold', '--pc'], { env, dir: own });
      assert.deepEqual(noTicket(f.state.holdBody), { minutes: 30, filter: 'platform=windows', ...label }, `PC ${JSON.stringify(extra)}`);
    }
  } finally {
    f.server.close();
  }
});

// 번호표는 사용 시작마다 새로 만든 UUID 라 본문 비교에서 떼고 모양만 본다
function noTicket(body: unknown): unknown {
  const { ticket, ...rest } = body as { ticket?: unknown };
  assert.match(String(ticket), /^[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$/);
  return rest;
}

// 같은 계정(qahub-runner)의 다른 일이 쓰는 폰을 받아 반납 때 그 일을 끊지 않게 늘 싣는다 (Devicefarm ADR-066)
test('hold 는 번호를 줘도 · 빈 폰을 골라도 exclusive 를 싣고, 이미 사용 중인 폰이면 VISION 의 거절을 그대로 낸다', async () => {
  const f = await fakeFarm(game);
  const own = await mkdtemp(join(tmpdir(), 'control-cli-'));
  const env = { PLATFORM_APPIUM_URL: f.url };
  try {
    await run(['hold', '--udid', 'R1'], { env, dir: own });
    assert.deepEqual(noTicket(f.state.holdBody), { minutes: 30, exclusive: true });
    await assert.rejects(run(['hold', '--udid', 'R1'], { env, dir: own }), /HTTP 409 로 답했습니다: 번호표가 다른 사용입니다/);
    await run(['release'], { env, dir: own });
    await run(['hold'], { env, dir: own });
    assert.deepEqual(noTicket(f.state.holdBody), { minutes: 30, exclusive: true });
  } finally {
    f.server.close();
  }
});

test('conform — 팜은 Appium 으로 앱을 뒤로 보내 일시정지 줄까지 66줄 통과하고, 게임 포트에 바로 닿지 않아 HTTP 줄만 미실행', async () => {
  const f = await fakeFarm(standardScreen());
  const own = await mkdtemp(join(tmpdir(), 'control-cli-'));
  const fc = (...argv: string[]) => run(argv, { env: { PLATFORM_APPIUM_URL: f.url, PLATFORM_APP: 'http://builds/qa.apk' }, dir: own });
  try {
    await fc('hold');
    await fc('-s=fc', 'open');
    assert.match(await fc('-s=fc', 'conform'), /통과 66 · 실패 0 · 미실행 1$/);
    assert.ok(f.seen.includes('POST /wd/hub/session/S1/execute/sync'));
    await fc('-s=fc', 'close');
    await fc('release');
  } finally {
    f.server.close();
  }
});

test('search — 값이 같은 게임 스크립트 칸 · static 칸의 get 주소, --next 는 앞 후보만 다시 읽어 좁힌다', async () => {
  const pc = await fakeTcp(standardScreen());
  const sr = (...argv: string[]) => cli('-s=sr', ...argv, '--port', String(pc.port));
  try {
    await sr('open', '--pc');
    await assert.rejects(sr('search', '7', '--next'), /먼저 next 없이 search 로 처음 검색합니다/);
    await sr('static-set', 'Sample.TouchProbe.Note', '507');
    // Text.text 처럼 엔진 컴포넌트 칸은 보지 않는다.
    await sr('set', 'StatusText', 'Text.text', '507');
    assert.equal(
      await sr('search', '507'),
      "Ran: await game.search('507')\n- 후보 2개\n- /SampleCanvas TouchProbe.Gold = 507\n- Sample.TouchProbe.Note = \"507\"",
    );
    await sr('set', 'SampleCanvas', 'TouchProbe.Gold', '514');
    assert.equal(await sr('search', '514', '--next'), "Ran: await game.search('514', { next: true })\n- 후보 1개\n- /SampleCanvas TouchProbe.Gold = 514");
    await sr('close');
  } finally {
    pc.server.close();
  }
});

test('알림 명령 — logs · events · texts · changes 는 번호 뒤만 JSON 으로, sdk-log · watch 는 Ran 줄', async () => {
  const pc = await fakeTcp(standardScreen());
  const nt = (...argv: string[]) => cli('-s=nt', ...argv, '--port', String(pc.port));
  try {
    await nt('open', '--pc');
    assert.equal(await nt('sdk-log', 'on'), 'Ran: await game.sdkLog(true)');
    await nt('scene-load', 'Second', '--add');
    assert.equal(await nt('sdk-log', 'off'), 'Ran: await game.sdkLog(false)');
    const logs = JSON.parse(await nt('logs')) as { last: number; logs: { message: string }[] };
    assert.ok(logs.logs.some((l) => l.message === '[ControlCli] scene-load Second — 성공'), JSON.stringify(logs));
    await nt('scene-unload', 'Second');
    const events = JSON.parse(await nt('events', '1')) as { last: number; events: { seq: number; type: string; scene: string }[] };
    assert.deepEqual(events.events.map((e) => [e.seq, e.type, e.scene]), [[2, 'scene.unloaded', 'Second']]);
    await nt('text-set', 'StatusText', 'hello');
    const texts = JSON.parse(await nt('texts')) as { texts: { seq: number; text: string; path: string }[] };
    assert.deepEqual(texts.texts.map((t) => [t.seq, t.text, t.path]), [[1, 'hello', '/SampleCanvas/StatusText']]);
    assert.equal(await nt('watch', 'StatusText', 'Text.text'), `Ran: await game.watch('StatusText', 'Text.text')\n- 값: "hello"`);
    assert.equal(await nt('watch', 'Sample.TouchProbe.Note'), `Ran: await game.watchStatic('Sample.TouchProbe.Note')\n- 값: null`);
    await assert.rejects(nt('watch', 'StatusText', 'Text.nope'), /Text\.nope 칸이 없습니다/);
    await nt('set', 'StatusText', 'Text.text', 'bye');
    await nt('static-set', 'Sample.TouchProbe.Note', 'n1');
    const changes = JSON.parse(await nt('changes')) as { changes: { seq: number; target?: string; prop: string; value: unknown; before: unknown }[] };
    assert.deepEqual(
      changes.changes.map((c) => [c.seq, c.target, c.prop, c.before, c.value]),
      [
        [1, 'StatusText', 'Text.text', 'hello', 'bye'],
        [2, undefined, 'Sample.TouchProbe.Note', null, 'n1'],
      ],
    );
    await assert.rejects(nt('logs', 'x'), /logs \[이 번호 뒤부터\] 꼴이어야 합니다/);
    await assert.rejects(nt('sdk-log', 'yes'), /sdk-log on\|off 꼴이어야 합니다/);
    await nt('close');
  } finally {
    pc.server.close();
  }
});

test('PC 게임이 죽으면 엔진 로그에서 이유를 찾아 알리고, 못 찾으면 꺼진 것만 알린다', async () => {
  const g = new FakeGame([node('Hud')]);
  const log = join(dir, 'Game.log');
  // macOS 와 Windows 는 줄 앞에 붙는 것과 빈 줄 자리가 다르다. macOS 는 check · Fatal 의 이유를 appError 줄에만 제대로 적는다
  const mac = '[2026.12.23-08.14.50:588][103]LogMac: ';
  const win = '[2026.12.23-08.14.50:588][103]LogWindows: Error: ';
  const signal = `${mac}=== Critical error: ===\nSIGSEGV: invalid attempt to access memory at address 0x3\n\n${mac}\n0x07064a9c libGame.dylib!UBoss::Hit() [Boss.cpp:12]\n`;
  const cases: [string, string, string][] = [
    ['mac-signal', signal, 'SIGSEGV: invalid attempt to access memory at address 0x3'],
    ['mac-check', `${mac}Error: appError called: Assertion failed: Boss != nullptr [File:./Boss.cpp] [Line: 12] \nBoss is missing\n\n\n${signal}`, 'Assertion failed: Boss != nullptr [File:./Boss.cpp] [Line: 12] Boss is missing'],
    ['win', ['=== Critical error: ===', '', 'Fatal error!', '', 'Unhandled Exception: EXCEPTION_ACCESS_VIOLATION reading address 0x0000000000000000', '', '[Callstack] 0x00007ff6 Game.exe!UBoss::Hit()'].map((l) => `${win}${l}\r\n`).join(''), 'Unhandled Exception: EXCEPTION_ACCESS_VIOLATION reading address 0x0000000000000000'],
  ];
  const opened = async (name: string) => {
    const pc = await fakeTcp(g);
    await cli(`-s=${name}`, 'open', '--pc', '--port', String(pc.port));
    await new Promise((ok) => pc.server.close(ok));
    return () => cli(`-s=${name}`, 'errors').then(() => 'ok', (e: Error) => e.message);
  };
  for (const [name, text, why] of cases) {
    g.process = { pid: process.pid, log };
    await writeFile(log, 'LogInit: hello\n');
    const asked = await opened(name);
    assert.match(await asked(), /^게임 포트 \d+ 에 붙지 못했습니다/, '살아 있는 게임이면 하던 말을 한다');
    await writeFile(log, `LogInit: hello\n${text}`);
    assert.equal(await asked(), `게임이 죽었습니다 — ${why} (${log})`);
  }
  // 앱 전용 폴더의 로그는 읽지 않는다. 읽으면 macOS 가 창을 띄워 묻고 그동안 멈춘다
  const gone = spawnSync(process.execPath, ['-e', '']).pid;
  g.process = { pid: gone, log: '/Users/qa/Library/Containers/com.game/Data/Library/Logs/Game/Game.log' };
  assert.equal(await (await opened('gone'))(), `게임이 꺼졌습니다(프로세스 ${gone}) — 로그: ${g.process.log}${process.platform === 'darwin' ? '. 오류로 죽었으면 macOS 가 보고서를 쓰는 10초쯤 뒤 아무 명령이나 다시 하면 이유가 나옵니다' : ''}`);
});

test('게임을 따로 띄우고 끝나는 실행기로 열어도 게임이 답할 때까지 기다리고, 그 뒤 게임이 살아 있는데 꺼졌다고 하지 않는다', { skip: WIN && '셸 스크립트를 실행기 삼는다' }, async () => {
  const app = join(dir, 'launcher.sh');
  await writeFile(app, '#!/bin/sh\nexit 0\n');
  await chmod(app, 0o755);
  const spare = await fakeTcp(new FakeGame([node('Hud')]));
  await new Promise((ok) => spare.server.close(ok));
  // 실행기가 끝나고 0.1초 뒤에 게임이 포트를 연다
  const late = new Promise<Awaited<ReturnType<typeof fakeTcp>>>((ok) => setTimeout(() => void fakeTcp(new FakeGame([node('Hud')]), spare.port).then(ok), 100));
  const { openWaitMs } = TIMING;
  TIMING.openWaitMs = 5000;
  const opened = await cli('-s=launcher', 'open', '--pc', '--app', app, '--port', String(spare.port)).catch((e: Error) => e.message);
  TIMING.openWaitMs = openWaitMs;
  await new Promise(async (ok) => (await late).server.close(ok));
  assert.match(opened, /^세션 launcher 열림/);
  await assert.rejects(cli('-s=launcher', 'errors'), /게임 포트 \d+ 에 붙지 못했습니다/);
});

test('게임 상태 명령 — Ran 줄이 kit 의 game.* 이름 · 인자 꼴로 찍힌다', async () => {
  const screen = standardScreen();
  screen.consoleCommands = { GiveGold: (n) => `gold ${n}\nsaved`, slomo: () => '' };
  const pc = await fakeTcp(screen);
  const gs = (...argv: string[]) => cli('-s=gs', ...argv, '--port', String(pc.port));
  try {
    await gs('open', '--pc');
    assert.match(await gs('call', 'SampleCanvas', 'TouchProbe.Say', 'hi', '3'), /^Ran: await game\.callMethod\('SampleCanvas', 'TouchProbe\.Say', \['hi', '3'\]\)\n- 값: "hi 3"\n- Snapshot:/);
    assert.match(await gs('set', 'StatusText', 'Text.text', 'x'), /^Ran: await game\.set\('StatusText', 'Text\.text', 'x'\)\n- 값: "x"/);
    assert.match(await gs('static-call', 'Sample.TouchProbe.Add', '2', '3'), /^Ran: await game\.callStatic\('Sample\.TouchProbe\.Add', \['2', '3'\]\)\n- 값: 5/);
    assert.match(await gs('console', 'GiveGold', '500'), /^Ran: await game\.console\('GiveGold 500'\)\n- 출력: gold 500\nsaved\n- Snapshot:/);
    assert.match(await gs('console', 'slomo 0.5'), /^Ran: await game\.console\('slomo 0\.5'\)\n- 출력: 없음\n- Snapshot:/);
    await assert.rejects(gs('console', 'GiveGolddd', '500'), /^Error: 콘솔 명령이 없습니다: GiveGolddd 500$/);
    await assert.rejects(gs('console'), /console <명령…> 형태여야 합니다/);
    assert.match(await gs('static-set', 'Sample.TouchProbe.Note', 'n'), /^Ran: await game\.setStatic\('Sample\.TouchProbe\.Note', 'n'\)\n- 값: "n"/);
    assert.equal(await gs('static-get', 'Sample.TouchProbe.Note'), "Ran: await game.getStatic('Sample.TouchProbe.Note')\n- 값: \"n\"");
    assert.equal(await gs('pref-set', 'lv', '3', '--type', 'int'), "Ran: await game.setPref('lv', '3', 'int')");
    assert.equal(await gs('pref-get', 'lv', '--type', 'int'), "Ran: await game.pref('lv', 'int')\n- 값: 3");
    assert.equal(await gs('pref-get', 'nope'), "Ran: await game.pref('nope')\n- 값: null");
    assert.equal(await gs('pref-delete', 'lv'), "Ran: await game.deletePref('lv')");
    assert.equal(await gs('pref-clear'), 'Ran: await game.clearPrefs()');
    assert.equal(await gs('timescale-set', '0.5'), 'Ran: await game.setTimeScale(0.5)');
    assert.equal(await gs('timescale-get'), 'Ran: await game.timeScale()\n- 값: 0.5');
    assert.match(await gs('scene-load', 'Second', '--add'), /^Ran: await game\.loadScene\('Second', \{ add: true \}\)\n- Snapshot:/);
    assert.match(await gs('scenes'), /^Ran: await game\.scenes\(\)\n- 값: \{"active":"Sample","loaded":\["Sample","Second"\]/);
    assert.match(await gs('scene-unload', 'Second'), /^Ran: await game\.unloadScene\('Second'\)\n- Snapshot:/);
    assert.match(await gs('scene-wait', 'Sample', '--timeout', '5'), /^Ran: await game\.waitForScene\('Sample', \{ timeoutMs: 5000 \}\)/);
    await assert.rejects(gs('timescale-set', 'fast'), /timescale-set <배율> 꼴이어야 합니다/);
    await assert.rejects(gs('call', 'SampleCanvas'), /call <ref\|주소> <컴포넌트\.메서드> \[인자…\] 꼴이어야 합니다/);
    await assert.rejects(gs('pref-get', 'lv', '--type', 'bool'), /--type 은 string · int · float 중 하나입니다/);
    await gs('close');
  } finally {
    pc.server.close();
  }
});

test('찾기 · 설정 명령 — Ran 줄이 kit 의 game.* 이름 · 인자 꼴로 찍힌다', async () => {
  const pc = await fakeTcp(standardScreen());
  const fs = (...argv: string[]) => cli('-s=fs', ...argv, '--port', String(pc.port));
  try {
    await fs('open', '--pc');
    assert.match(await fs('find', '//*[@tag=Player]'), /^Ran: await game\.find\('\/\/\*\[@tag=Player\]'\)\n- 값: \{"path":"\/WorldCube"/);
    assert.match(await fs('find', 'HiddenText', '--inactive'), /^Ran: await game\.find\('HiddenText', \{ inactive: true \}\)\n- 값: .*"active":false/);
    assert.match(await fs('find-all', '//Bag/Slot'), /^Ran: await game\.findAll\('\/\/Bag\/Slot'\)\n- 값: \[\{"path":"\/SampleCanvas\/Bag\/Slot\[0\]"/);
    assert.match(await fs('find', 'WorldCube', '--camera', 'SideCamera'), /^Ran: await game\.find\('WorldCube', \{ camera: 'SideCamera' \}\)\n- 값: .*"x":400/);
    assert.equal(await fs('find-at', '540', '600'), '- 좌표 (540, 600) 의 맨 위: /WorldCube — 케이스에는 주소로 씁니다');
    assert.equal(await fs('find-at', '1', '1'), '- 좌표 (1, 1) 에 맞는 것이 없습니다');
    assert.match(await fs('parent', 'Item'), /^Ran: await game\.parent\('Item'\)\n- 값: \{"path":"\/SampleCanvas\/Bag\/Slot\[0\]"/);
    assert.match(await fs('wait-prop', 'UitkLoginButton', 'text', 'UITK Login', '--timeout', '5'), /^Ran: await game\.waitForProp\('UitkLoginButton', 'text', 'UITK Login', \{ timeoutMs: 5000 \}\)/);
    assert.match(await fs('components', 'SampleCanvas'), /^Ran: await game\.components\('SampleCanvas'\)\n- 값: .*"TouchProbe"/);
    assert.match(await fs('members', 'SampleCanvas', 'TouchProbe'), /^Ran: await game\.members\('SampleCanvas', 'TouchProbe'\)\n- 값: .*"Say"/);
    assert.match(await fs('text-set', 'StatusText', 'hi'), /^Ran: await game\.setText\('StatusText', 'hi'\)\n- 칸 글자: "hi"\n- Snapshot:/);
    assert.match(await fs('get', 'HiddenText', 'Text.text', '--inactive'), /^Ran: await game\.get\('HiddenText', 'Text\.text', \{ inactive: true \}\)\n- 값: "hidden"/);
    assert.match(await fs('click', 'WorldCube', '--camera', 'SideCamera'), /^Ran: await game\.click\('WorldCube', \{ camera: 'SideCamera' \}\)/);
    assert.equal(await fs('config'), '- 기본 기다림 10초 — wait · wait-prop (장면 기다림은 30초)');
    assert.equal(await fs('config', '--wait', '20'), '- 기본 기다림 20초 — wait · wait-prop (장면 기다림은 30초)');
    assert.equal(await fs('config'), '- 기본 기다림 20초 — wait · wait-prop (장면 기다림은 30초)');
    assert.match(await fs('snapshot', '--png'), /- Screenshot: .*\.png/);
    await assert.rejects(fs('wait-prop', 'StatusText', 'Text.text'), /wait-prop <ref\|주소> <컴포넌트\.칸> <값> \[--timeout <초>\] \[--inactive\] 꼴이어야 합니다/);
    await assert.rejects(fs('config', '--wait', '0'), /--wait 은 0 보다 큰 초입니다/);
    await assert.rejects(fs('find-at', '1'), /find-at <x> <y> \[--camera <주소>\] 꼴이어야 합니다/);
    await fs('close');
  } finally {
    pc.server.close();
  }
});

test('컴포넌트 이름 — 물려받은 타입 이름으로도 찾고, 없으면 붙은 컴포넌트 · 이름이 비슷한 것을 알려 준다', async () => {
  // Boss Room 의 HUD 버튼 — UIHUDButton 이 Button 을 물려받고, 글자는 TMP 다.
  const hud = 'Unity.BossRoom.Gameplay.UI.UIHUDButton';
  const pc = await fakeTcp(new FakeGame([
    node('Button0', {
      kind: 'UIHUDButton',
      interactable: true,
      components: ['UnityEngine.RectTransform', 'UnityEngine.UI.Image', hud],
      bases: { [hud]: ['UnityEngine.UI.Button', 'UnityEngine.UI.Selectable'] },
      props: { 'UIHUDButton.interactable': true },
      set: (p, v) => (p === 'UIHUDButton.interactable' ? v === 'true' : undefined),
      methods: { 'UIHUDButton.Press': () => 'pressed' },
      members: { UIHUDButton: { fields: [], properties: [], methods: [] } },
    }, [node('Text', { text: 'Attack', components: ['UnityEngine.RectTransform', 'UnityEngine.CanvasRenderer', 'TMPro.TextMeshProUGUI'], props: { 'TextMeshProUGUI.text': 'Attack' } })]),
  ]));
  const cn = (...argv: string[]) => cli('-s=cn', ...argv, '--port', String(pc.port));
  try {
    await cn('open', '--pc');
    assert.match(await cn('get', 'Button0', 'Button.interactable'), /\n- 값: true/);
    assert.match(await cn('get', 'Button0', 'Selectable.interactable'), /\n- 값: true/);
    assert.match(await cn('set', 'Button0', 'Button.interactable', 'false'), /\n- 값: false/);
    assert.match(await cn('call', 'Button0', 'Button.Press'), /\n- 값: "pressed"/);
    assert.match(await cn('members', 'Button0', 'UnityEngine.UI.Button'), /\n- 값: \{"fields":\[\]/);
    assert.match(await cn('get', 'Text', 'TextMeshProUGUI.text'), /\n- 값: "Attack"/);
    const missing = /Text 에 Text 컴포넌트가 없습니다 — 붙은 것: RectTransform · CanvasRenderer · TextMeshProUGUI/;
    await assert.rejects(cn('get', 'Text', 'Text.text'), missing);
    await assert.rejects(cn('set', 'Text', 'Text.text', 'x'), missing);
    await assert.rejects(cn('call', 'Text', 'Text.SetText', 'x'), missing);
    await assert.rejects(cn('members', 'Text', 'Text'), missing);
    // 선택자도 물려받은 이름으로 맞고, 버튼 글자는 자식에서 읽고, 없는 이름은 비슷한 것을 알린다.
    assert.match(await cn('find-all', '//*[@component=Selectable]'), /"path":"\/Button0"/);
    assert.match(await cn('text', 'Button0'), /\n- 값: "Attack"/);
    await assert.rejects(cn('click', 'Butto'), /켜진 오브젝트 중에 Butto 이 없습니다 — 이름이 비슷한 것: \/Button0/);
    await assert.rejects(cn('click', '/Button0/Tex'), /\(Tex 에서 끊김\) — 이름이 비슷한 것: \/Button0\/Text/);
    await cn('close');
  } finally {
    pc.server.close();
  }
});

test('click — 덮은 것이 걷히길 기다렸다 누르고, 그대로면 덮은 것을 알린다 · --at 은 사각형 안 비율 자리', async () => {
  let presses = 0;
  // 같은 자리에 먼저 걸리는 Fade 가 맨 위다(가짜 find-at 은 트리 차례로 맞춘다).
  const fade = node('Fade', { at: [540, 960] });
  const ok = node('OkButton', { kind: 'Button', interactable: true, at: [540, 960], onClick: () => presses++ });
  const shade = node('Shade', { kind: 'Button', interactable: true, at: [540, 960] });
  // Unreal 캐릭터는 누름을 지나치게 둔다. 그 캐릭터도, 바로 뒤의 상자도 누를 수 있고, 상자 뒤의 벽은 덮인 것이다
  const stage = [node('Hero', { at: [300, 300], passes: true }), node('Chest', { at: [300, 300] }), node('Wall', { at: [300, 300] }), node('Ghost', { at: [300, 300], ghost: true })];
  const g = new FakeGame([node('Hud', {}, [fade, ok]), node('Window', {}, [shade]), ...stage]);
  const pc = await fakeTcp(g);
  const ck = (...argv: string[]) => cli('-s=ck', ...argv, '--port', String(pc.port));
  try {
    await ck('open', '--pc');
    await assert.rejects(ck('click', 'OkButton'), /OkButton 을 누를 자리 \(540, 960\) 를 \/Hud\/Fade 가 덮고 있습니다 — 0\.2초 기다려도 그대로입니다/);
    assert.equal(presses, 0);
    setTimeout(() => (fade.active = false), 30);
    assert.match(await ck('click', 'OkButton'), /^Ran: await game\.click\('OkButton'\)/);
    assert.equal(presses, 1);
    // 가짜 사각형은 자리 둘레 100×100 — 왼쪽 아래 가장자리를 누른다.
    assert.match(await ck('click', 'Shade', '--at', '0.05,0.05'), /^Ran: await game\.click\('Shade', \{ at: \[0\.05, 0\.05\] \}\)/);
    assert.deepEqual(g.commands.filter((c) => c.cmd === 'tap').map((c) => [c.x, c.y]), [[495, 915]]);
    await ck('click', 'Hero');
    await ck('click', 'Chest');
    await assert.rejects(ck('click', 'Wall'), /Wall 을 누를 자리 \(300, 300\) 를 \/Chest 가 덮고 있습니다/);
    // 뒤에 막는 것이 없으면 충돌이 없는 것(Ghost)도 캐릭터에 덮인 것이 아니다
    stage[1].active = stage[2].active = false;
    await ck('click', 'Ghost');
    assert.equal(await ck('find-at', '300', '300'), '- 좌표 (300, 300) 의 맨 위: /Hero(누르면 지나가고, 뒤에 막는 것이 없습니다) — 케이스에는 주소로 씁니다');
    stage[1].active = stage[2].active = undefined;
    assert.equal(await ck('find-at', '300', '300'), '- 좌표 (300, 300) 의 맨 위: /Hero(누르면 지나가 /Chest 에 닿습니다) — 케이스에는 주소로 씁니다');
    await assert.rejects(ck('click', 'Shade', '--at', '2,0'), /at 은 0~1 두 수입니다/);
    await assert.rejects(ck('click', 'Shade', '--at', 'x'), /--at 은 「x,y」 비율입니다/);
    await ck('close');
  } finally {
    pc.server.close();
  }
});

test('입력 명령 — Ran 줄이 kit 의 game.* 이름 · 인자 꼴로 찍히고, 좌표는 Ran 줄이 없고, 음수도 읽는다', async () => {
  const screen = standardScreen();
  const pc = await fakeTcp(screen);
  const io = (...argv: string[]) => cli('-s=io', ...argv, '--port', String(pc.port));
  try {
    await io('open', '--pc');
    assert.match(await io('click', 'LoginButton', '--count', '2', '--interval', '0.2'), /^Ran: await game\.click\('LoginButton', \{ count: 2, interval: 0\.2 \}\)/);
    assert.match(await io('touch-down', 'Item'), /^Ran: await game\.touchDown\('Item'\)\n- 손가락 10\n/);
    assert.match(await io('touch-move', '10', '/SampleCanvas/Bag/Slot[1]'), /^Ran: await game\.touchMove\(10, '\/SampleCanvas\/Bag\/Slot\[1\]'\)/);
    assert.match(await io('touch-up', '10'), /^Ran: await game\.touchUp\(10\)/);
    assert.match(await io('touch-down', '100', '200'), /^- 좌표 \(100, 200\) 누름 — 케이스에는 주소로 씁니다\n- 손가락 10\n/);
    assert.match(await io('drag', 'Item', '/SampleCanvas/Bag/Slot[3]', '--via', '/SampleCanvas/Bag/Slot[2]', '--duration', '0.5'), /^Ran: await game\.drag\('Item', '\/SampleCanvas\/Bag\/Slot\[3\]', \{ via: \['\/SampleCanvas\/Bag\/Slot\[2\]'\], duration: 0\.5 \}\)/);
    assert.match(await io('swipe', '810,550', '810,850', '--duration', '0.3'), /^- 좌표 810,550 → 810,850 끎 — 케이스에는 drag 로 씁니다/);
    assert.match(await io('long-press', 'HoldBox', '--duration', '1'), /^Ran: await game\.longPress\('HoldBox', \{ duration: 1 \}\)/);
    assert.match(await io('mouse-move', 'HoldBox'), /^Ran: await game\.mouseMove\('HoldBox'\)/);
    assert.match(await io('scroll', 'ScrollList', '-10'), /^Ran: await game\.scroll\(-10, \{ at: 'ScrollList' \}\)/);
    assert.match(await io('scroll', '3', '--dx', '1'), /^Ran: await game\.scroll\(3, \{ dx: 1 \}\)/);
    assert.match(await io('key', 'A+LeftShift', '--duration', '0.5'), /^Ran: await game\.key\('A\+LeftShift', \{ duration: 0\.5 \}\)/);
    assert.match(await io('key-down', 'JoystickButton16', '--power', '-1'), /^Ran: await game\.keyDown\('JoystickButton16', \{ power: -1 \}\)/);
    assert.match(await io('key-up', 'JoystickButton16'), /^Ran: await game\.keyUp\('JoystickButton16'\)/);
    assert.match(await io('tilt', '0', '-5', '0', '--duration', '1'), /^Ran: await game\.tilt\(\[0, -5, 0\], \{ duration: 1 \}\)/);
    assert.match(await io('pointer', 'HoldBox', 'enter'), /^Ran: await game\.pointer\('HoldBox', 'enter'\)/);
    assert.match(await io('input-reset'), /^Ran: await game\.resetInput\(\)/);
    assert.match(await io('pad', 'ps5'), /^Ran: await game\.pad\('ps5'\)\n- 패드: ps5 · DualSenseGamepadHID · south Cross · east Circle · .*\n- 만든 패드: 1번 ps5 · DualSenseGamepadHID\n- 장치: DualSenseGamepadHID\(가상\)/);
    assert.match(await io('key', 'Pad.Cross'), /^Ran: await game\.key\('Pad\.Cross'\)/);
    await assert.rejects(io('key', 'Pad.A'), /ps5 패드에 없는 이름입니다: Pad\.A/);
    assert.equal(await io('pad'), '- 패드: ps5 · DualSenseGamepadHID · south Cross · east Circle · west Square · north Triangle · leftShoulder L1 · rightShoulder R1 · leftTrigger L2 · rightTrigger R2 · select Create · start Options · leftStick L3 · rightStick R3\n- 만든 패드: 1번 ps5 · DualSenseGamepadHID\n- 장치: DualSenseGamepadHID(가상)');
    // 로컬 멀티 — 2번 패드를 따로 만들고 --pad 2 키는 2번 패드 키(Joystick2Button*)로 간다
    assert.match(await io('pad', 'generic', '--pad', '2'), /^Ran: await game\.pad\('generic', \{ pad: 2 \}\)\n- 패드: generic · Gamepad · .*\n- 만든 패드: 1번 ps5 · DualSenseGamepadHID · 2번 generic · Gamepad\n- 장치: DualSenseGamepadHID\(가상\) · Gamepad\(가상\)/);
    assert.match(await io('key-down', 'JoystickButton0+Pad.Up', '--pad', '2'), /^Ran: await game\.keyDown\('JoystickButton0\+Pad\.Up', \{ pad: 2 \}\)/);
    assert.deepEqual([...screen.held.keys()], ['Joystick2Button0', 'Joystick2Button12']);
    assert.match(await io('key-up', 'JoystickButton0', '--pad', '2'), /^Ran: await game\.keyUp\('JoystickButton0', \{ pad: 2 \}\)/);
    await assert.rejects(io('key', 'Pad.Cross', '--pad', '2'), /Pad\.Cross 는 2번 콘솔 패드를 골라야 씁니다/);
    await assert.rejects(io('key', 'Pad.Cross', '--pad', '5'), /pad 는 1~4 정수입니다/);
    assert.match(await io('pad', 'off', '--pad', '2'), /- 만든 패드: 1번 ps5 · DualSenseGamepadHID\n/);
    assert.match(await io('pad', 'off'), /^Ran: await game\.pad\('off'\)\n- 패드: off\n- 만든 패드: 없음\n- 장치: 없음/);
    await assert.rejects(io('pad', 'wii'), /pad \[xbox\|ps5\|ps4\|switch\|generic\|off\] 꼴이어야 합니다/);
    await assert.rejects(io('pointer', 'HoldBox', 'press'), /pointer <ref\|주소> <down\|up\|enter\|exit> 꼴이어야 합니다/);
    await assert.rejects(io('long-press', 'HoldBox', '--duration', '9'), /long-press 은 8초 안이어야 합니다/);
    await assert.rejects(io('touch-up', 'x'), /touch-up <손가락 번호> 꼴이어야 합니다/);
    await assert.rejects(io('swipe', '1,1'), /swipe <x,y> <x,y> \[x,y…\] \[--duration <초>\] 꼴이어야 합니다/);
    await assert.rejects(io('click', 'LoginButton', '--count', 'two'), /--count 은 수입니다/);
    // -.5 도 음수 · 빈 글자는 0 이 아니다 · 수가 아닌 좌표는 SDK 로 안 간다
    assert.match(await io('tilt', '0', '-.5', '0'), /^Ran: await game\.tilt\(\[0, -0\.5, 0\]\)/);
    await assert.rejects(io('scroll', ''), /scroll \[<ref\|주소> \| <x> <y>\] <dy>/);
    await assert.rejects(io('tilt', '', '0', '0'), /tilt <x> <y> <z>/);
    await assert.rejects(io('click', 'LoginButton', '--count', ''), /--count 은 수입니다/);
    await assert.rejects(io('swipe', '1.2.3,4', '5,6'), /swipe <x,y> <x,y>/);
    await io('close');
  } finally {
    pc.server.close();
  }
});

test('iPhone — usbmuxd 로 USB 폰(Wi-Fi 쪽 말고)의 13100 에 붙고, 스크린샷은 게임이 찍는다', { skip: WIN && 'usbmuxd 는 Unix 소켓 — Windows 에서는 --ios 를 거절한다' }, async () => {
  const path = join(dir, 'usbmuxd.sock');
  const mux = await fakeUsbmux(game, path);
  process.env.USBMUXD_SOCKET_ADDRESS = `UNIX:${path}`;
  try {
    const opened = await cli('-s=ios', 'open', '--ios');
    assert.match(opened, /세션 ios 열림 — com\.fake\.game 1\.0 \(iPhone UDID-1\)/);
    assert.match(opened, /- Screenshot: .*\.jpg/);
    assert.match(await cli('-s=ios', 'click', 'LoginButton'), /Ran: await game\.click\('LoginButton'\)/);
    assert.ok(mux.connects.length >= 3);
    assert.deepEqual(new Set(mux.connects.map((c) => `${c.id}:${c.port}`)), new Set(['9:13100']));
    assert.equal(await cli('-s=ios', 'close'), '세션 ios 닫음');
    await assert.rejects(cli('-s=ios2', 'open', '--ios', '--udid', 'NOPE'), /USB 로 꽂힌 iPhone 중에 NOPE 가 없습니다/);
  } finally {
    delete process.env.USBMUXD_SOCKET_ADDRESS;
    mux.server.close();
  }
});

test('Windows 에서는 --usb · --ios 를 열기 전에 거절한다', { skip: !WIN && 'Windows 에서만' }, async () => {
  await assert.rejects(cli('-s=winusb', 'open', '--usb'), /Windows 에서는 --usb 를 못 씁니다 — --pc · --relay · 디바이스 팜만 됩니다/);
  await assert.rejects(cli('-s=winios', 'open', '--ios'), /Windows 에서는 --ios 를 못 씁니다/);
});

test('--usb · --pc · --ios 는 하나만 쓰고, PC 는 팜용 PLATFORM_APP 을 띄우지 않는다', async () => {
  await assert.rejects(cli('-s=both', 'open', '--usb', '--pc'), /--usb · --pc · --ios 는 하나만 씁니다/);
  const pc = await fakeTcp(game);
  try {
    assert.match(await cli('-s=pc2', 'open', '--pc', '--port', String(pc.port)), /\(PC\)/);
    assert.equal(await cli('-s=pc2', 'close'), '세션 pc2 닫음');
  } finally {
    pc.server.close();
  }
});

test('instrument 는 --ref 가 없으면 이 CLI 판 tag 로 SDK 를 고정한다', async () => {
  const root = await mkdtemp(join(tmpdir(), 'instrument-cli-'));
  await mkdir(join(root, 'Packages'));
  await mkdir(join(root, 'Assets'));
  await writeFile(join(root, 'Packages', 'manifest.json'), JSON.stringify({ dependencies: {} }));
  const { version } = JSON.parse(await readFile(new URL('../package.json', import.meta.url), 'utf8')) as { version: string };
  assert.match(await cli('instrument', root), new RegExp(`^SDK\\(v${version.replaceAll('.', '\\.')}\\) 를`));
  assert.ok((await readFile(join(root, 'Packages', 'manifest.json'), 'utf8')).includes(`?path=/sdk/unity#v${version}"`));
});

test('instrument 는 .uproject 가 있는 폴더에 Unreal 플러그인을 넣고, --ref 는 거절한다', async () => {
  const root = await mkdtemp(join(tmpdir(), 'instrument-cli-unreal-'));
  await writeFile(join(root, 'Game.uproject'), '{"FileVersion":3}');
  await assert.rejects(cli('instrument', root, '--ref', 'v1'), /Unreal SDK 는 이 CLI 에 실린 판/);
  assert.match(await cli('instrument', root, '--relay', 'wss://relay.example.com'), /^Unreal SDK\(.*Plugins\/ControlCli[\s\S]*wss:\/\/relay\.example\.com/);
  assert.match(await readFile(join(root, 'Game.uproject'), 'utf8'), /"ControlCli"/);
});

test('README 의 설치 예시 tag 는 이 CLI 판이다. 판을 올리면 같이 고친다', async () => {
  const { version } = JSON.parse(await readFile(new URL('../package.json', import.meta.url), 'utf8')) as { version: string };
  const readme = await readFile(new URL('../README.md', import.meta.url), 'utf8');
  const tags = [...readme.matchAll(/npm i -[Dg] github:maxihan1\/control_cli#(v[\d.]+)/g)].map((m) => m[1]);
  assert.deepEqual(tags, [`v${version}`, `v${version}`]);
});

test('--help · -h 는 help 와 같고 --version · version 은 CLI 판을 찍는다. 세션이 없어도 된다', async () => {
  for (const argv of [['--help'], ['-h'], ['click', 'X', '--help']]) assert.equal(await cli(...argv), HELP);
  const { version } = JSON.parse(await readFile(new URL('../package.json', import.meta.url), 'utf8')) as { version: string };
  assert.equal(await cli('--version'), version);
  assert.equal(await cli('version'), version);
  assert.match(HELP, /help · --version/);
});

test('빈 글자는 0 이 아니다. timescale-set · tap · find-at · click --at 이 형태를 알리며 거절하고 게임에 보내지 않는다', async () => {
  const pc = await fakeTcp(game);
  await cli('-s=blank', 'open', '--pc', '--port', String(pc.port));
  const sent = game.commands.length;
  try {
    await assert.rejects(cli('-s=blank', 'timescale-set', ''), /timescale-set <배율> 꼴이어야/);
    await assert.rejects(cli('-s=blank', 'tap', '', '5'), /tap <x> <y> 꼴이어야/);
    await assert.rejects(cli('-s=blank', 'find-at', '5', ' '), /find-at <x> <y>/);
    await assert.rejects(cli('-s=blank', 'click', 'LoginButton', '--at', '0.5,'), /--at 은/);
    assert.equal(game.commands.length, sent);
  } finally {
    await cli('-s=blank', 'close');
    pc.server.close();
  }
});

test('팜 · relay 에 닿지 못하면 fetch failed 대신 어느 주소에 못 닿았는지 알리고, 한도를 넘기면 몇 초였는지 알린다', async () => {
  const none = { env: {}, dir };
  await assert.rejects(run(['hold', '--url', 'http://127.0.0.1:9/wd/hub'], none), /http:\/\/127\.0\.0\.1:9 에 닿지 못했습니다/);
  await assert.rejects(run(['relay', 'status', 'http://127.0.0.1:9'], none), /relay http:\/\/127\.0\.0\.1:9 에 닿지 못했습니다/);
  await cli('hold');
  await cli('-s=down', 'open');
  try {
    await assert.rejects(cli('-s=down', 'ping', '--url', 'http://127.0.0.1:9/wd/hub'), /디바이스 팜 http:\/\/127\.0\.0\.1:9 에 닿지 못했습니다/);
  } finally {
    await cli('-s=down', 'close');
    await cli('release');
  }
  assert.equal((fetchError(new DOMException('aborted', 'TimeoutError'), '디바이스 팜 http://farm', 20_000) as Error).message, '디바이스 팜 http://farm 이 20초 안에 답하지 않았습니다');
  const other = new Error('다른 오류');
  assert.equal(fetchError(other, '디바이스 팜 http://farm', 20_000), other);
});

test('hold --pc 는 환경값 PLATFORM_DEVICE_UDID 에 폰이 있어도 PC 를 잡는다', async () => {
  const f = await fakeFarm(game);
  const own = await mkdtemp(join(tmpdir(), 'control-cli-'));
  const pc = (...argv: string[]) => run(argv, { env: { PLATFORM_APPIUM_URL: f.url, PLATFORM_DEVICE_UDID: 'R1' }, dir: own });
  try {
    assert.match(await pc('hold', '--pc'), /PC pc-pc1 잡음/);
    assert.ok(f.seen.includes('POST /api/devices/acquire'));
    await pc('release');
  } finally {
    f.server.close();
  }
});

test('세션 이름 session 은 기본 세션의 PC 녹화 기록(held-session)을 자기 할당 기록으로 읽지 않는다', async () => {
  const f = await fakeFarm(game);
  const own = await mkdtemp(join(tmpdir(), 'control-cli-'));
  const pc = (...argv: string[]) => run(argv, { env: { PLATFORM_APPIUM_URL: f.url }, dir: own });
  try {
    await pc('hold', '--pc');
    assert.equal(await readFile(join(own, 'held-session'), 'utf8'), 'hold-1');
    // 자기 기록이 없는 세션은 기본 세션 기록을 쓴다. session 도 같다
    assert.match(await pc('-s=session', 'release'), /PC pc-pc1 놓음/);
  } finally {
    f.server.close();
  }
});

test('relay 로 연 게임은 conform 이 일시정지 줄(Appium 없음) 말고 모두 통과하고, 다시 붙어도 같은 세션으로 간다', async () => {
  const r = relay();
  await new Promise<void>((ok) => r.listen(0, '127.0.0.1', ok));
  const url = `http://127.0.0.1:${(r.address() as AddressInfo).port}`;
  const game = standardScreen();
  let ws = await fakeRelayGame(game, url);
  try {
    assert.match(await cli('-s=relay', 'open', '--relay', url), /^세션 relay 열림 — com\.fake\.game 1\.0 \(relay · macOS · FakeBook\) · fake 0 · SDK 0\.3\.0/m);
    assert.match(await cli('-s=relay', 'conform'), /\n통과 65 · 실패 0 · 미실행 2$/);
    ws.close();
    // relay 가 끊김을 알기 전이면 502(끊겼습니다), 안 뒤면 404(붙어 있지 않습니다)
    await assert.rejects(cli('-s=relay', 'snapshot'), /relay 에 붙어 있지 않습니다|relay 와 끊겼습니다/);
    ws = await fakeRelayGame(game, url);
    assert.match(await cli('-s=relay', 'snapshot'), /- Snapshot:/);
    assert.equal(await cli('-s=relay', 'close'), '세션 relay 닫음');
  } finally {
    ws.close();
    r.closeAllConnections();
    r.close();
  }
});

test('relay 에 게임이 여럿이면 목록을 보이고 --game 으로 고른다 · 없으면 기다리다 실패 · relay status', async () => {
  const r = relay();
  await new Promise<void>((ok) => r.listen(0, '127.0.0.1', ok));
  const url = `http://127.0.0.1:${(r.address() as AddressInfo).port}`;
  await assert.rejects(cli('-s=none', 'open', '--relay', url), /relay .* 에 붙은 게임이 없습니다 — QA 빌드에 instrument --relay/);
  await cli('-s=none', 'close'); // open 이 먼저 적어 둔 세션 파일
  const a = await fakeRelayGame(standardScreen(), url, { deviceId: 'phone-0001', platform: 'Android', model: 'SM-A325N' });
  const b = await fakeRelayGame(standardScreen(), url);
  try {
    await assert.rejects(cli('-s=two', 'open', '--relay', url), /게임이 2개 붙어 있습니다 — --game 으로 고릅니다\n  com\.fake\.game 1\.0 · /);
    // 게임을 못 고른 채 남은 세션의 명령은 이 컴퓨터 13100 포트(다른 PC 게임)로 보내지 않는다
    await assert.rejects(cli('-s=two', 'ping'), /relay 에서 게임을 고르지 못한 세션입니다\. close 뒤 다시 open 합니다/);
    await cli('-s=two', 'close');
    assert.match(await cli('-s=two', 'open', '--relay', url, '--game', 'SM-A325N'), /\(relay · Android · SM-A325N\)/);
    assert.match(await cli('relay', 'status', url), /^relay http:\/\/127\.0\.0\.1:\d+ — 게임 2개\n  com\.fake\.game 1\.0 · /);
    await cli('-s=two', 'close');
  } finally {
    a.close();
    b.close();
    r.closeAllConnections();
    r.close();
  }
});

test('한 PC 의 클라이언트 둘이 relay 에 붙어 있어도 --game 에 key 를 그대로 주면 첫째(포트가 안 붙은 key)를 고른다', async () => {
  const r = relay();
  await new Promise<void>((ok) => r.listen(0, '127.0.0.1', ok));
  const url = `http://127.0.0.1:${(r.address() as AddressInfo).port}`;
  // 둘째의 key 는 첫째의 key 뒤에 :13102 가 붙은 것이라, 글자가 든 것을 고르면 첫째를 짚을 수 없다
  const a = await fakeRelayGame(standardScreen(), url, { deviceId: 'same-pc-1' });
  const b = await fakeRelayGame(standardScreen(), url, { deviceId: 'same-pc-1', port: 13102 });
  try {
    assert.match(await cli('-s=first', 'open', '--relay', url, '--game', 'com.fake.game@same-pc-'), /^세션 first 열림 — com\.fake\.game/m);
    await cli('-s=first', 'close');
  } finally {
    a.close();
    b.close();
    r.closeAllConnections();
    r.close();
  }
});

test('이 컴퓨터 주소에 relay 가 없으면 open 이 백그라운드로 띄우고, 밖 주소는 띄우지 않는다', async () => {
  const { createServer } = await import('node:net');
  const probe = createServer();
  await new Promise<void>((ok) => probe.listen(0, '127.0.0.1', ok));
  const port = (probe.address() as AddressInfo).port;
  await new Promise((ok) => probe.close(ok));
  const url = `http://127.0.0.1:${port}`;
  // 게임은 SDK 처럼 relay 가 뜰 때까지 다시 건다.
  let ws: WebSocket | undefined;
  const dial = setInterval(() => void fakeRelayGame(standardScreen(), url).then((w) => ((ws = w), clearInterval(dial)), () => {}), 50);
  Object.assign(TIMING, { openWaitMs: 5000 });
  try {
    const out = await cli('-s=spawned', 'open', '--relay', url);
    assert.match(out, /^relay 를 띄웠습니다 — http:\/\/127\.0\.0\.1:\d+ \(프로세스 \d+/);
    process.kill(Number(/프로세스 (\d+)/.exec(out)![1]));
    await cli('-s=spawned', 'close');
  } finally {
    clearInterval(dial);
    ws?.close();
    Object.assign(TIMING, { openWaitMs: 200 });
  }
  await assert.rejects(cli('-s=far', 'open', '--relay', 'wss://relay.invalid'), /relay https:\/\/relay\.invalid 에 닿지 못했습니다 — 밖 relay 는 띄우지 않습니다/);
});

// 같은 계정(qahub-runner)의 다른 일이 쓰는 디바이스를 반납해 그 일을 끊지 않게 한다 (Devicefarm ADR-068)
test('hold 는 사용 시작마다 번호표를 새로 싣고 ticket 파일에 두며, release 는 같은 번호표로만 반납한다', async () => {
  const f = await fakeFarm(game);
  const own = await mkdtemp(join(tmpdir(), 'control-cli-'));
  const env = { PLATFORM_APPIUM_URL: f.url };
  try {
    await run(['hold'], { env, dir: own });
    const first = (f.state.holdBody as { ticket: string }).ticket;
    assert.equal(await readFile(join(own, 'ticket'), 'utf8'), first);
    await run(['release'], { env, dir: own });
    assert.ok(!f.held.has('R1'));
    await assert.rejects(readFile(join(own, 'ticket')), /ENOENT/);
    await run(['hold'], { env, dir: own });
    assert.notEqual((f.state.holdBody as { ticket: string }).ticket, first);
    // 기록이 남은 채 할당 시간이 끝나 같은 계정의 다른 일이 그 디바이스를 할당했다. 남은 기록으로는 반납하지 못하고 풀린 기록은 지운다
    f.held.clear();
    await run(['hold', '--udid', 'R1'], { env, dir: await mkdtemp(join(tmpdir(), 'control-cli-')) });
    await assert.rejects(run(['release'], { env, dir: own }), /HTTP 409 로 답했습니다: 번호표가 다릅니다.*\. 할당이 이미 풀려 할당 기록을 지웠습니다/);
    assert.ok(f.held.has('R1'));
    await assert.rejects(readFile(join(own, 'held')), /ENOENT/);
    await assert.rejects(readFile(join(own, 'ticket')), /ENOENT/);
  } finally {
    f.server.close();
  }
});

test('release 는 환경값 번호가 아니라 잡은 기록의 디바이스를 반납한다 · --udid 로 직접 주면 번호표 없이 보낸다', async () => {
  const f = await fakeFarm(game);
  const own = await mkdtemp(join(tmpdir(), 'control-cli-'));
  try {
    await run(['hold', '--udid', 'R1'], { env: { PLATFORM_APPIUM_URL: f.url }, dir: await mkdtemp(join(tmpdir(), 'control-cli-')) });
    await assert.rejects(run(['release'], { env: { PLATFORM_APPIUM_URL: f.url, PLATFORM_DEVICE_UDID: 'R1' }, dir: own }), /R1 을 잡은 기록이 없어 놓지 않습니다/);
    assert.ok(!f.seen.includes('DELETE /api/devices/R1/hold'));
    await assert.rejects(run(['release', '--udid', 'R1'], { env: { PLATFORM_APPIUM_URL: f.url }, dir: own }), /번호표가 다릅니다/);
    assert.ok(f.held.has('R1'));
    // 환경값이 다른 번호여도 잡은 기록의 디바이스를 반납한다
    await run(['hold', '--udid', 'R3'], { env: { PLATFORM_APPIUM_URL: f.url }, dir: own });
    assert.match(await run(['release'], { env: { PLATFORM_APPIUM_URL: f.url, PLATFORM_DEVICE_UDID: 'R1' }, dir: own }), /폰 R3 놓음/);
    assert.ok(f.held.has('R1') && !f.held.has('R3'));
    // 0.25.0 전에 잡아 번호표 파일이 없는 기록은 번호표 없이 반납한다
    await fetch(`${f.url.replace(/\/wd\/hub$/, '')}/api/devices/R2/hold`, { method: 'POST', body: JSON.stringify({ minutes: 30 }) });
    await writeFile(join(own, 'held'), 'R2');
    await run(['release'], { env: { PLATFORM_APPIUM_URL: f.url }, dir: own });
    assert.ok(!f.held.has('R2'));
  } finally {
    f.server.close();
  }
});

// 온라인 멀티 — PC 호스트와 폰을 세션 하나씩 잡아 한 스크립트에서 조작하고 함께 놓는다
test('여러 디바이스 — 세션마다 따로 잡고(held-<세션> · ticket-<세션>) 따로 열어 조작하고, release --all 이 모두 놓는다', async () => {
  const f = await fakeFarm(game);
  const own = await mkdtemp(join(tmpdir(), 'control-cli-'));
  const records = async () => (await readdir(own)).filter((n) => /^(held|ticket|recording)/.test(n)).sort();
  const as = (session: string, ...argv: string[]) => run([`-s=${session}`, ...argv], { env: { PLATFORM_APPIUM_URL: f.url, PLATFORM_APP: 'http://builds/qa.apk' }, dir: own });
  try {
    assert.match(await as('host', 'hold', '--pc'), /PC pc-pc1 잡음/);
    assert.match(await as('p2', 'hold', '--udid', 'R2'), /폰 R2 잡음/);
    assert.match(await as('default', 'hold', '--udid', 'R3'), /폰 R3 잡음/);
    assert.deepEqual(await records(), ['held', 'held-host', 'held-p2', 'recording-host', 'ticket', 'ticket-host', 'ticket-p2']);
    assert.equal(await readFile(join(own, 'held-host'), 'utf8'), 'pc-pc1');
    assert.equal(await readFile(join(own, 'held-p2'), 'utf8'), 'R2');
    await assert.rejects(as('session', 'hold'), /세션 이름 session 은 PC 녹화 기록\(held-session\)과 겹쳐/);

    // 세션마다 자기 디바이스로 연다 — 호스트 PC 는 키 · 패드, 폰은 누르기
    assert.match(await as('host', 'open', '--app', 'BossRoom'), /세션 host 열림 — .*\(VISION PC pc-pc1 · BossRoom\)/);
    assert.match(await as('p2', 'open'), /세션 p2 열림 — .*\(디바이스 팜 R2\)/);
    assert.match(await as('host', 'key', 'Return'), /^Ran: await game\.key\('Return'\)/);
    assert.match(await as('p2', 'click', 'LoginButton'), /^Ran: await game\.click\('LoginButton'\)/);
    assert.match(await as('host', 'ui-check', 'on'), /PC pc-pc1 UI 점검 켬/);
    await as('host', 'close');
    await as('p2', 'close');

    const out = await as('host', 'release', '--all');
    assert.match(out, /^3개 놓음\n/);
    assert.match(out, /- 세션 host: PC pc-pc1 놓음/);
    assert.match(out, /- 세션 p2: 폰 R2 놓음/);
    assert.match(out, /- 세션 default: 폰 R3 놓음/);
    assert.ok(!f.held.has('pc-pc1') && !f.held.has('R2') && !f.held.has('R3'));
    assert.deepEqual(await records(), []);
    assert.equal(await as('host', 'release', '--all'), '놓을 할당 기록이 없습니다');

    // 하나를 못 놓아도 나머지는 놓고 실패를 모아 알린다
    await as('a', 'hold', '--udid', 'R1');
    await as('b', 'hold', '--udid', 'R2');
    // a 의 할당이 풀린 뒤 다른 일이 R1 을 잡았다 — a 의 번호표로는 못 놓는다
    f.held.delete('R1');
    await run(['hold', '--udid', 'R1'], { env: { PLATFORM_APPIUM_URL: f.url }, dir: await mkdtemp(join(tmpdir(), 'control-cli-')) });
    await assert.rejects(as('a', 'release', '--all'), /2개 중 1개를 못 놓았습니다\n- 세션 a: 실패 — .*번호표가 다릅니다.*\n- 세션 b: 폰 R2 놓음/);
    assert.ok(f.held.has('R1') && !f.held.has('R2'));
  } finally {
    f.server.close();
  }
});

test('사용 시작을 VISION 이 409 로 거절하면 종료 코드 3, 다른 실패는 따로 주지 않는다', async () => {
  const f = await fakeFarm(game);
  const env = { PLATFORM_APPIUM_URL: f.url };
  try {
    f.held.add('R1');
    await assert.rejects(run(['hold', '--udid', 'R1'], { env, dir: await mkdtemp(join(tmpdir(), 'control-cli-')) }), (e: Error & { exitCode?: number }) => e.exitCode === REFUSED_EXIT && /번호표가 다른 사용/.test(e.message));
    // VISION 이 답하지 않는 실패(연결 끊김)도 3 이 아니다
    await assert.rejects(run(['hold', '--udid', 'R1'], { env: { PLATFORM_APPIUM_URL: 'http://127.0.0.1:9/wd/hub' }, dir: await mkdtemp(join(tmpdir(), 'control-cli-')) }), (e: Error & { exitCode?: number }) => e.exitCode === undefined);
  } finally {
    f.server.close();
  }
});
