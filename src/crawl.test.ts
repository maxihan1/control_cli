// 창 훑기를 가짜 HUD 에 돌려 새 창 찍기 · 닫기 · 위험 버튼 건너뛰기 · 대표 슬롯 · 상한을 본다
import assert from 'node:assert/strict';
import { mkdtemp, readFile } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { test } from 'node:test';

import { back, connect } from './appium.js';
import { crawl, type WindowRecord } from './crawl.js';
import { button, fakeFarm, FakeGame, node, type FakeNode } from './fake-game.js';
import { Game, SETTLE } from './game.js';

Object.assign(SETTLE, { maxMs: 20, stepMs: 5 });

function hud(): FakeGame {
  const layer = node('PanelLayer', {}, []);
  const add = (n: FakeNode) => () => void layer.children!.push(n);
  const remove = (n: FakeNode) => () => void layer.children!.splice(layer.children!.indexOf(n), 1);
  const confirm: FakeNode = node('ConfirmPopup', {}, [node('Msg', { text: '살까요?' })]);
  confirm.children!.push(button('CancelButton', '취소', remove(confirm)));
  const shop: FakeNode = node('ShopPanel', {}, [node('Title', { text: '상점' }), button('BuyButton', '구매', add(confirm))]);
  shop.children!.push(button('CloseButton', '닫기', remove(shop)));
  const tip: FakeNode = node('ItemTip', {}, [node('Name', { text: '검' })]);
  tip.children!.push(button('CloseButton', '닫기', remove(tip)));
  const inventory = node('InventoryPanel', {}, [node('Grid', {}, [button('Slot', '검', add(tip)), button('Slot', '방패', add(tip))])]);
  const game = new FakeGame([
    node('HudCanvas', {}, [
      layer,
      button('ShopButton', '상점', add(shop)),
      button('InvenButton', '가방', add(inventory)),
      button('LogoutButton', '로그아웃', () => assert.fail('로그아웃을 눌렀다')),
      button('NoopButton', '아무것도'),
    ]),
  ], 'World');
  game.onBack = () => {
    const i = layer.children!.indexOf(inventory);
    if (i >= 0) layer.children!.splice(i, 1);
  };
  return game;
}

const gameOf = (fake: FakeGame) => new Game(async (c) => fake.handle(c));

test('버튼을 하나씩 눌러 새 창을 찍고 닫는다 — 창 안은 한 단계 더 · 로그아웃 · 둘째 슬롯은 안 누른다', async () => {
  const fake = hud();
  const farm = await fakeFarm(fake);
  const out = await mkdtemp(join(tmpdir(), 'crawl-'));
  try {
    const summary = await crawl(gameOf(fake), { back: () => back(connect(farm.url), 'S1'), out, exclude: [] });
    assert.match(summary, /- 창 5개 · 누른 버튼 5개/);
    assert.match(summary, /- 멈춘 까닭: 끝까지 훑음/);
    const list = JSON.parse(await readFile(join(out, 'list.json'), 'utf8')) as WindowRecord[];
    assert.deepEqual(
      list.map((r) => [r.주소, r.이름, r.연곳 && `${r.연곳.창} ${r.연곳.버튼} ${r.연곳.글자}`]),
      [
        ['scene:World', 'World', null],
        ['/HudCanvas/PanelLayer/ShopPanel', '상점', 'scene:World ShopButton 상점'],
        ['/HudCanvas/PanelLayer/ConfirmPopup', 'ConfirmPopup', '/HudCanvas/PanelLayer/ShopPanel BuyButton 구매'],
        ['/HudCanvas/PanelLayer/InventoryPanel', 'InventoryPanel', 'scene:World InvenButton 가방'],
        ['/HudCanvas/PanelLayer/ItemTip', 'ItemTip', '/HudCanvas/PanelLayer/InventoryPanel /HudCanvas/PanelLayer/InventoryPanel/Grid/Slot[0] 검'],
      ],
    );
    assert.equal(await readFile(join(out, '002.yml'), 'utf8'), [
        '# /HudCanvas/PanelLayer/ShopPanel',
        '# 연 곳: scene:World 의 ShopButton 「상점」',
        '- ShopPanel [주소=ShopPanel]',
        '  - Text Title "상점" [주소=Title]',
        '  - Button BuyButton [주소=BuyButton]',
        '    - Text Text "구매" [주소=/HudCanvas/PanelLayer/ShopPanel/BuyButton/Text]',
        '  - Button CloseButton [주소=CloseButton]',
        '    - Text Text "닫기" [주소=/HudCanvas/PanelLayer/ShopPanel/CloseButton/Text]',
        '',
      ].join('\n'));
    assert.ok(!fake.clicks.some((p) => p.includes('Slot[1]')));
    // 다 닫고 처음 화면으로 돌아왔다
    assert.equal(fake.roots[0].children![0].children!.length, 0);
    assert.ok(farm.seen.includes('POST /wd/hub/session/S1/back'));
  } finally {
    farm.server.close();
  }
});

test('창 상한에서 멈추고 열어 둔 창은 닫는다', async () => {
  const fake = hud();
  const out = await mkdtemp(join(tmpdir(), 'crawl-'));
  assert.match(await crawl(gameOf(fake), { out, exclude: [], maxWindows: 2 }), /- 창 2개 · 누른 버튼 1개 · \d+초\n- 멈춘 까닭: 창 상한 2개/);
  assert.equal(fake.roots[0].children![0].children!.length, 0);
});

test('--exclude 에 맞는 버튼은 안 누르고, 뒤로 키 없이 못 닫는 창에서 멈춘다', async () => {
  const fake = hud();
  const out = await mkdtemp(join(tmpdir(), 'crawl-'));
  assert.match(await crawl(gameOf(fake), { out, exclude: ['/상점/'] }), /멈춘 까닭: scene:World 의 InvenButton 뒤 화면을 되돌리지 못함/);
  assert.ok(!fake.clicks.includes('/HudCanvas/ShopButton'));
});

test('--exclude 정규식에 g · y flag 를 줘도 맞는 버튼을 하나도 누르지 않는다', async () => {
  for (const exclude of ['/Button/g', '/.*Button/y']) {
    const fake = hud();
    const out = await mkdtemp(join(tmpdir(), 'crawl-'));
    assert.match(await crawl(gameOf(fake), { out, exclude: [exclude] }), /- 창 1개 · 누른 버튼 0개/, exclude);
    assert.deepEqual(fake.clicks, [], exclude);
  }
});

test('이름이 같은 뿌리(Canvas 둘) 아래 버튼도 누르고, 도중 오류에도 그때까지 찍은 목록을 남긴다', async () => {
  const layer = node('Layer', {}, []);
  const fake = new FakeGame([
    node('Canvas', {}, [button('MenuButton', '메뉴', () => void layer.children!.push(node('Menu', {}, [button('CloseButton', '닫기', () => void layer.children!.pop())])))]),
    node('Canvas', {}, [layer, button('BrokenButton', '고장')]),
  ]);
  const game = new Game(async (c) => {
    if (c.cmd === 'click' && c.target === '/Canvas[1]/BrokenButton') throw new Error('디바이스 팜이 게임 명령을 HTTP 409 로 거절했습니다');
    return fake.handle(c);
  });
  const out = await mkdtemp(join(tmpdir(), 'crawl-'));
  assert.match(await crawl(game, { out, exclude: [] }), /- 창 2개 · 누른 버튼 1개 · \d+초\n- 멈춘 까닭: 오류로 멈춤: 디바이스 팜이 게임 명령을 HTTP 409/);
  const list = JSON.parse(await readFile(join(out, 'list.json'), 'utf8')) as WindowRecord[];
  assert.deepEqual(list.map((r) => r.주소), ['scene:Boot', '/Canvas[1]/Layer/Menu']);
});

test('줄인 목록에서 빠진 중간 오브젝트도 줄마다 붙은 주소에 들어간다', async () => {
  const canvas = node('Canvas', {}, []);
  const popup: FakeNode = node('Popup', {}, [node('Frame', {}, [node('Body', {}, [button('OkButton', '확인')])])]);
  popup.children!.push(button('CloseButton', '닫기', () => void canvas.children!.pop()));
  canvas.children!.push(button('OpenButton', '열기', () => void canvas.children!.push(popup)));
  const fake = new FakeGame([canvas]);
  const out = await mkdtemp(join(tmpdir(), 'crawl-'));
  await crawl(gameOf(fake), { out, exclude: [] });
  const text = await readFile(join(out, '002.yml'), 'utf8');
  assert.ok(!text.includes('- Frame') && !text.includes('- Body'), text);
  assert.match(text, /- Button OkButton \[주소=OkButton\]\n {4}- Text Text "확인" \[주소=\/Canvas\/Popup\/Frame\/Body\/OkButton\/Text\]\n/);
});

test('글자도 버튼도 없는 새 오브젝트(로직 · 강조 그림)는 창으로 적지 않고, 되돌릴 때 사라지길 기다리지도 않는다', async () => {
  const canvas = node('Canvas', {}, []);
  const popup: FakeNode = node('Popup', {}, [node('Title', { text: '설정' })]);
  popup.children!.push(button('CloseButton', '닫기', () => void canvas.children!.splice(canvas.children!.indexOf(popup), 1)));
  const fake = new FakeGame([canvas]);
  canvas.children!.push(button('OpenButton', '열기', () => {
    canvas.children!.push(popup, node('Hover', {}, [node('Glow')]));
    fake.roots.push(node('PersistentPlayer0'), node('WindZone'));
  }));
  const out = await mkdtemp(join(tmpdir(), 'crawl-'));
  assert.match(await crawl(gameOf(fake), { out, exclude: [] }), /- 창 2개 · 누른 버튼 1개 · \d+초\n- 멈춘 까닭: 끝까지 훑음/);
  const list = JSON.parse(await readFile(join(out, 'list.json'), 'utf8')) as WindowRecord[];
  assert.deepEqual(list.map((r) => r.주소), ['scene:Boot', '/Canvas/Popup']);
});

test('장면이 바뀌면 새 장면 뿌리를 앞 장면의 창으로 적지 않고 scene:<새 장면> 한 줄로 남긴 뒤 돌아온다', async () => {
  const menu = [node('MainMenu UI Canvas', {}, [])];
  const fake = new FakeGame(menu, 'MainMenu');
  const select = [
    node('CharSelectLocal UI Canvas', {}, [node('Title', { text: '캐릭터 선택' }), button('SelectButton', '고르기')]),
    node('Characters', {}, [node('Cat', { text: '고양이' })]),
  ];
  menu[0].children!.push(button('QuickStart', '빠른시작', () => void Object.assign(fake, { roots: select, scene: 'CharSelectLocal' })));
  const out = await mkdtemp(join(tmpdir(), 'crawl-'));
  const summary = await crawl(gameOf(fake), { back: async () => Object.assign(fake, { roots: menu, scene: 'MainMenu' }), out, exclude: [] });
  assert.match(summary, /- 창 2개 · 누른 버튼 1개 · \d+초\n- 멈춘 까닭: 끝까지 훑음/);
  const list = JSON.parse(await readFile(join(out, 'list.json'), 'utf8')) as WindowRecord[];
  assert.deepEqual(
    list.map((r) => [r.주소, r.이름, r.틀, r.연곳 && `${r.연곳.창} ${r.연곳.버튼} ${r.연곳.글자}`]),
    [
      ['scene:MainMenu', 'MainMenu', 'scene:MainMenu', null],
      ['scene:CharSelectLocal', 'CharSelectLocal', 'scene:CharSelectLocal', 'scene:MainMenu QuickStart 빠른시작'],
    ],
  );
  const text = await readFile(join(out, '002.yml'), 'utf8');
  assert.match(text, /^# scene:CharSelectLocal\n# 연 곳: scene:MainMenu 의 QuickStart 「빠른시작」\n/);
  assert.match(text, /- Text Cat "고양이"/);
  // 새 장면 안은 누르지 않고 앞 장면으로 돌아왔다
  assert.ok(!fake.clicks.some((p) => p.includes('SelectButton')));
  assert.equal(fake.scene, 'MainMenu');
});
