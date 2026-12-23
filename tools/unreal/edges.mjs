// conform 이 안 보는 Unreal 만의 경우를 본다 — 게임이 떠 있어야 한다(포트는 PORT, 기본 13100). check.sh 가 conform 다음에 돌린다
import assert from 'node:assert/strict';
import { after, before, test } from 'node:test';
import { READY } from '../../dist/game.js';
import { Game, tcpLink } from '../../dist/index.js';

const game = new Game(tcpLink(Number(process.env.PORT ?? 13100)));
const make = (name, ...args) => game.callStatic(`Edge.${name}`, args);
const fails = (run, word) => assert.rejects(run, (e) => e.message.includes(word) || assert.fail(`실패 글에 "${word}" 가 없습니다: ${e.message}`));
const until = async (what, read, ok) => {
  for (let i = 0, got; i < 30; i++) {
    if (ok((got = await read()))) return got;
    if (i === 29) assert.fail(`${what} — 마지막 ${JSON.stringify(got)}`);
    await new Promise((r) => setTimeout(r, 100));
  }
};

before(() => make('Make'));
after(() => make('Clear'));

test('객체 칸 · 인자에 하나로 안 풀리는 주소를 주면 이유를 답하고 게임은 산다', async () => {
  await fails(game.set('Edge', 'Edge.Target', '//Nothing'), '없습니다');
  await fails(game.set('Edge', 'Edge.Target', '//Bag/Slot'), '4개');
  await fails(game.callMethod('Edge', 'Edge.Aim', ['//Nothing']), '없습니다');
  await fails(game.set('Edge', 'Edge.Target', '/Game/Nope.Nope'), '/Game/Nope.Nope');
  assert.equal(await game.set('Edge', 'Edge.Target', '//WorldCube'), 'WorldCube');
  assert.equal(await game.callMethod('Edge', 'Edge.Aim', ['WorldCube']), 'WorldCube');
});

test('저장된 값이 빈 Getter 칸을 지나서도 쓴다', async () => assert.equal(await game.set('Edge', 'Edge.Made.MaxHP', '5'), 5));

test('엔진 이름 한도(1023자)를 넘는 글자는 거절한다', async () => {
  const long = 'x'.repeat(2000);
  await fails(game.set('Edge', 'Edge.Word', long), '1023');
  await fails(game.callMethod('Edge', long), '메서드');
  await fails(game.callStatic(`Edge.${long}`), '메서드');
  await fails(game.key(long), '모르는 키');
  assert.equal(await game.set('Edge', 'Edge.Word', 'x'.repeat(1023)), 'x'.repeat(1023));
});

test('비트로 저장된 참거짓을 Getter · Setter 로 읽고 쓴다', async () => {
  assert.equal(await game.get('LoginButton', 'Button.bIsEnabled'), true);
  assert.equal(await game.set('LoginButton', 'Button.bIsEnabled', 'false'), false);
  assert.equal((await game.find('LoginButton')).interactable, false);
  assert.equal(await game.set('LoginButton', 'Button.bIsEnabled', 'true'), true);
  assert.equal((await game.find('LoginButton')).interactable, true);
});

test('월드에 놓인 UI 의 버튼을 화면에 보이는 자리에서 누른다', async () => {
  const sign = await until('판의 자리', () => game.find('//Edge/EdgeSign'), (f) => f?.rect);
  const button = await game.find('SignButton');
  const [x, y, w, h] = sign.rect;
  assert.ok(w > 100 && h > 40 && x > 0 && y > 0, `판 ${sign.rect}`);
  // 판 300×150 에서 버튼은 (180, 80) 부터 100×50 이다
  const part = [(button.x - x) / w, (y + h - button.y) / h].map((v) => Math.round(v * 100) / 100);
  assert.deepEqual(part, [0.77, 0.7]);
  assert.equal((await game.findAt(button.x, button.y))?.path, button.path);
  await game.click('SignButton');
  await until('SignText', () => game.text('SignText'), (t) => t === 'sign 1');
});

test('하나씩만 있는 것이 아니거나 살아 있지 않으면 static 으로 읽고 쓰지 않는다', async () => {
  await fails(game.getStatic('Edge.Word'), '살아');
  await fails(game.setStatic('EdgeOne.No', '7'), '살아');
  assert.equal(typeof (await game.getStatic('SampleGameMode.bUseSeamlessTravel')), 'boolean');
});

test('키가 글자도 숫자도 아닌 사전을 읽는다', async () => {
  const from = (await game.errors()).last;
  assert.deepEqual(await game.get('Edge', 'Edge.Cells'), { '[1,2]': 10, '[3,4]': 20 });
  assert.equal(await game.get('Edge', 'Edge.Cells["[3,4]"]'), 20);
  assert.deepEqual((await game.members('Edge', 'Edge.Cells')).fields.map((f) => f.name), ['[1,2]', '[3,4]']);
  assert.equal((await game.search(20)).found.find((f) => f.target === '/Edge')?.prop, 'Edge.Cells["[3,4]"]');
  assert.deepEqual((await game.errors(from)).errors, []);
});

test('아직 안 불러온 에셋은 경로로 답한다', async () => assert.equal(await game.get('Edge', 'Edge.Later'), '/Engine/BasicShapes/Cone.Cone'));

test('고정 길이 배열을 통째로 · 번호로 읽고, 쓰기는 거절한다', async () => {
  assert.deepEqual(await game.get('Edge', 'Edge.Ammo'), [1, 2, 3, 4]);
  assert.equal(await game.get('Edge', 'Edge.Ammo[-1]'), 4);
  assert.equal(await game.get('Edge', 'Edge.Ammo.Count'), 4);
  assert.equal((await game.members('Edge', 'Edge')).fields.find((f) => f.name === 'Ammo').count, 4);
  await fails(game.get('Edge', 'Edge.Ammo[4]'), '4개');
  await fails(game.set('Edge', 'Edge.Ammo', '9'), '읽기만');
  assert.equal((await game.search(3)).found.find((f) => f.target === '/Edge')?.prop, 'Edge.Ammo[2]');
});

test('가장 큰 uint64 가 음수로 나오지 않는다', async () => assert.equal(await game.get('Edge', 'Edge.Big'), 2 ** 64));

test('search 가 준 주소는 같은 클래스의 컴포넌트가 둘이어도 그 값을 읽는다', async () => {
  const { found } = await game.search(1001002);
  assert.equal(found.length, 1);
  assert.equal(await game.get(found[0].target, found[0].prop), 1001002);
});

test('떼고 새로 만든 HUD 를 watch 가 이어서 본다', async () => {
  await make('NewHud', 100);
  assert.equal(await game.watch('EdgeHud', 'EdgeHud.Hp'), 100);
  await make('NewHud', 70);
  await until('changes 의 Hp', async () => (await game.changes()).changes.at(-1)?.value, (v) => v === 70);
});

test('위가 꺼졌거나 누름을 안 받으면 버튼도 interactable 이 아니다', async () => {
  await make('NewHud', 1);
  await until('OffButton', () => game.find('OffButton'), (f) => f);
  assert.equal((await game.find('OffButton')).interactable, false);
  assert.equal((await game.find('GhostButton')).interactable, false);
});

test('숨은 Actor 에 붙은 보이는 Actor 를 찾는다', async () => {
  assert.equal(await game.find('TriggerBox'), null);
  const door = await game.find('StaticMeshActor');
  assert.equal(door?.path, '/StaticMeshActor');
  assert.equal((await game.findAt(door.x, door.y))?.path, '/StaticMeshActor');
  const all = await game.find('StaticMeshActor', { inactive: true });
  assert.deepEqual([all.path, all.active], ['/TriggerBox/StaticMeshActor', undefined]);
});

test('BP 함수 라이브러리의 숨은 월드 인자는 세지 않는다', async () => assert.equal(await make('Cheat', 100), 100));

test('Actor 의 bHidden 을 쓰면 화면에서도 사라진다', async () => {
  const drawn = () => game.callMethod('Edge', 'Edge.IsDrawn', [], { inactive: true });
  assert.equal(await drawn(), true);
  await game.set('Edge', 'Edge.bHidden', 'true');
  await until('그려짐', drawn, (v) => v === false);
  await game.set('Edge', 'Edge.bHidden', 'false', { inactive: true });
  await until('그려짐', drawn, (v) => v === true);
});

test('숫자 칸은 들어가는 수만 받고 지수 표기도 제 값으로 넣는다', async () => {
  const bad = [['Gold', '1,000'], ['Gold', '1.5'], ['Gold', '3000000000'], ['Gold', ''], ['Gold', '0x10'], ['Level', '300'], ['Level', '-1'], ['Rate', '1,5'], ['Rate', '1.2.3'], ['Rate', 'nan'], ['UserNo', '9223372036854775808']];
  for (const [prop, value] of bad) {
    await assert.rejects(game.set('Edge', `Edge.${prop}`, value), (e) => e.message.includes(`"${value}"`), `${prop} ← ${value}`);
    assert.equal(await game.get('Edge', `Edge.${prop}`), 7, `${prop} ← ${value} 뒤의 값`);
  }
  assert.equal(await game.set('Edge', 'Edge.Gold', '1e3'), 1000);
  assert.equal(await game.set('Edge', 'Edge.Gold', '-2147483648'), -2147483648);
  assert.equal(await game.set('Edge', 'Edge.Level', '255'), 255);
  assert.equal(await game.set('Edge', 'Edge.Rate', '1.5e-3'), 0.0015);
  assert.equal(await game.set('Edge', 'Edge.Rate', '-.5'), -0.5);
  await game.set('Edge', 'Edge.UserNo', '1234567890123456789');
  assert.equal(await game.callMethod('Edge', 'Edge.UserNoText'), '1234567890123456789');
});

test('여러 값 가운데 하나라도 틀리면 아무것도 바꾸지 않는다', async () => {
  for (const [prop, bad] of [['StaticMeshComponent.RelativeLocation', '[1,"2x",3]'], ['Edge.Cell', '[5,1.5]'], ['Edge.Cell', '[5,3000000000]'], ['Edge.Many', '(5,x)']]) {
    const was = await game.get('Edge', prop);
    await fails(game.set('Edge', prop, bad), '아닙니다');
    assert.deepEqual(await game.get('Edge', prop), was, `${prop} ← ${bad}`);
  }
  assert.deepEqual(await game.set('Edge', 'Edge.Cell', '[5,-3]'), [5, -3]);
  assert.deepEqual(await game.set('Edge', 'Edge.Many', '(5,6,7)'), [5, 6, 7]);
});

test('여럿일 수 있는 컴포넌트 · 위젯은 static 으로 읽지 않는다', async () => {
  await fails(game.getStatic('EdgePart.Value'), '살아');
  await fails(game.setStatic('EdgePart.Value', '9'), '살아');
  await fails(game.getStatic('EdgeHud.Hp'), '살아');
});

test('Blueprint 실행 오류는 errors 에 하나씩 나오고, 경고는 나오지 않는다', async () => {
  const from = (await game.errors()).last;
  await make('Faults');
  const { errors } = await game.errors(from);
  assert.deepEqual(errors.map((e) => [e.type, e.message.split(/\r?\n/)[0]]), [
    ['Error', 'Accessed None trying to read property Target'],
    ['Error', 'Script Msg: Divide by zero: Divide_IntInt'],
  ]);
});

test('console 은 찍힌 글자를 답하고, 없는 명령은 실패한다', async () => {
  assert.equal(await game.console('EdgeGold 500'), 'gold 500');
  assert.equal(await game.console('Edge.Where a b'), 'where 2');
  assert.equal(await game.console('Edge.Note'), 'note one\nnote two');
  // 같은 글을 두 번 찍어도, 여러 줄로 줘도 이번에 찍힌 것만 다 나온다
  assert.equal(await game.console('EdgeGold 9\nEdgeGold 9'), 'gold 9\ngold 9');
  assert.match(await game.console('t.MaxFPS'), /t\.MaxFPS = "/);
  await game.console('slomo 0.5');
  assert.equal(await game.timeScale(), 0.5);
  await game.console('slomo 1');
  await fails(game.console('EdgeGolddd 500'), 'EdgeGolddd 500');
  await fails(game.console('Edge.Where | EdgeGolddd 1'), 'EdgeGolddd 1');
  await fails(game.console(' '), '비었');
});

test('Actor 2만 개에서 search · find-all · watch 가 게임을 세우지 않는다', async () => {
  const timed = async (run) => {
    const start = Date.now();
    await run();
    return Date.now() - start;
  };
  const fps = async () => {
    const from = await make('Frame');
    await new Promise((r) => setTimeout(r, 1000));
    return (await make('Frame')) - from;
  };
  await make('NewHud', 1);
  await game.watch('EdgeHud', 'EdgeHud.Hp');
  await game.watch('Edge', 'Edge.Word');
  const before = await fps();
  await make('Crowd', 20000);
  const search = await timed(() => game.search(12345));
  const all = await timed(async () => assert.equal((await game.findAll('//EdgeOne')).length, 20000));
  // 보던 것이 사라진 채로 둔다
  await game.callMethod('Edge', 'Edge.K2_DestroyActor');
  const lost = await fps();
  console.log(`# search ${search}ms · find-all ${all}ms · 초당 프레임 ${before} → ${lost}`);
  assert.ok(search < 1500 && all < 3000, `search ${search}ms · find-all ${all}ms`);
  assert.ok(lost > before * 0.8, `초당 프레임 ${before} → ${lost}`);
});

test('충돌 설정을 안 바꾼 캐릭터도, 그 캐릭터 뒤의 것도 누르고, 정말 덮인 것은 거절한다', async () => {
  await make('Stage');
  const hero = await until('EdgeHero 의 자리', () => game.find('EdgeHero'), (f) => f?.rect);
  const top = await game.findAt(hero.x, hero.y);
  assert.deepEqual([top?.path, top?.under], ['/EdgeHero', ['/EdgeItem[0]']]);
  await game.click('EdgeHero');
  const presses = () => game.get('/EdgeItem[0]', 'EdgeItem.Presses');
  const from = await presses();
  await game.click('/EdgeItem[0]');
  await until('EdgeItem 의 누름', presses, (n) => n === from + 1);
  READY.maxMs = 300;
  await fails(game.click('//*[@tag=Wall]'), '/EdgeItem[0] 가 덮고');
  READY.maxMs = 3000;
  // 캐릭터를 비켜난 자리에서는 벽이 맨 위다
  const wall = await game.find('//*[@tag=Wall]');
  const side = await game.findAt(wall.rect[0] + 8, wall.y);
  assert.deepEqual([side?.path, side?.under], [wall.path, undefined]);
});

test('뒤에 누름을 막는 것이 없으면 앞의 캐릭터가 덮었다고 하지 않는다', async () => {
  await make('Stage');
  const hero = await until('EdgeHero 의 자리', () => game.find('EdgeHero'), (f) => f?.rect);
  for (const i of [0, 1]) await game.callMethod(`/EdgeItem[${i}]`, 'EdgeItem.SetActorEnableCollision', ['false']);
  const top = await game.findAt(hero.x, hero.y);
  assert.deepEqual([top?.path, top?.under, top?.passes], ['/EdgeHero', undefined, true]);
  await game.click('/EdgeItem[0]');
});

test('제 눈에 안 그려지는 1인칭 몸은 맨 위로 답하지 않는다', async () => {
  await make('Stage');
  await game.set('EdgeHero', 'StaticMeshComponent.RelativeLocation', '[120,0,64]');
  const center = async () => (await game.findAt(270, 400))?.path;
  const look = (at) => game.callStatic('SamplePC.SetViewTargetWithBlend', [at, '0', 'VTBlend_Linear', '0', 'false']);
  try {
    await look('EdgeHero');
    await until('눈앞의 몸', center, (p) => p === '/EdgeHero');
    await game.set('EdgeHero', 'StaticMeshComponent.bOwnerNoSee', 'true');
    assert.notEqual(await center(), '/EdgeHero');
  } finally {
    await look('MainCamera');
  }
});

test('카메라 뒤로 간 머리 위 UI 는 안 보인다고 답한다', async () => {
  await make('Stage');
  const tag = async () => walk((await game.tree()).tree, 'EdgeTag')[0]?.children?.[0]?.visible;
  await until('머리 위 UI', tag, (v) => v === true);
  await game.callMethod('EdgeTag', 'K2_SetActorLocation', ['[-1500,0,-53]', 'false', 'true']);
  await until('카메라 뒤의 머리 위 UI', tag, (v) => v === false);
});

test('오른쪽부터 놓는 화면에서도 자리가 맞는다', async () => {
  await make('Clear');
  const slot = (i) => game.find(`/SampleCanvas/Bag/Slot[${i}]`);
  assert.ok((await slot(0)).x < (await slot(3)).x);
  try {
    await game.set('SampleCanvas', 'FlowDirectionPreference', 'RightToLeft');
    await until('뒤집힌 자리', async () => [(await slot(0)).x, (await slot(3)).x], ([a, b]) => a > b);
    const first = await slot(0);
    const top = await until('첫 칸 자리의 맨 위', async () => (await game.findAt(first.x, first.y))?.path, (p) => p?.startsWith('/SampleCanvas/Bag/'));
    assert.ok(top.startsWith(first.path), `${first.path} 자리에 ${top}`);
  } finally {
    await game.set('SampleCanvas', 'FlowDirectionPreference', 'Inherit');
  }
});

const walk = (nodes, name) => nodes.flatMap((n) => [...(n.name === name ? [n] : []), ...walk(n.children ?? [], name)]);
const seen = async (name) => walk((await game.tree()).tree, name)[0]?.visible;

test('굴려 나간 줄은 실제 자리와 안 보임으로 답한다', async () => {
  await make('Page', false);
  const list = await until('Lines 의 자리', () => game.find('Lines'), (f) => f?.rect?.[3] > 100);
  const [, bottom, , height] = list.rect;
  const inside = (r) => r[1] >= bottom - 1 && r[1] + r[3] <= bottom + height + 1;
  const [first, last] = [await game.find('Line0'), await game.find('Line29')];
  assert.ok(inside(first.rect), `Line0 ${first.rect} · 목록 ${list.rect}`);
  assert.deepEqual([last.rect[0], last.rect[2], last.rect[3]], [first.rect[0], first.rect[2], first.rect[3]]);
  assert.ok(last.rect[1] + last.rect[3] < bottom, `Line29 ${last.rect} · 목록 ${list.rect}`);
  assert.deepEqual([await seen('Line0'), await seen('Line29')], [true, false]);
  await game.callMethod('Lines', 'ScrollBox.ScrollToEnd');
  await until('끝까지 굴린 Line29', () => game.find('Line29'), (f) => inside(f.rect));
  const gone = await game.find('Line0');
  assert.ok(gone.rect[1] > bottom + height, `Line0 ${gone.rect} · 목록 ${list.rect}`);
  assert.deepEqual([await seen('Line0'), await seen('Line29')], [false, true]);
});

test('layout 은 굴려 나간 줄과 팝업이 덮은 버튼을 세지 않는다', async () => {
  await make('Page', false);
  await until('Lines 의 자리', () => game.find('Lines'), (f) => f?.rect?.[3] > 100);
  const open = await game.layout('EdgePage');
  assert.deepEqual(open.problems, []);
  // 콤보박스 둘 · 메뉴 버튼 · 보이는 줄
  assert.ok(open.checked > 5 && open.checked < 15, `검사 ${open.checked}개`);
  // 화면 가장자리에 걸친 버튼은 알린다. 반 넘게 나가 있어도 같다
  for (const by of [80, 170]) {
    await game.callMethod('Server', 'SetRenderTranslation', [`[${by},0]`]);
    const cut = await until(`오른쪽으로 ${by} 나간 Server`, () => game.layout('EdgePage'), (r) => r.problems.length > 0);
    assert.deepEqual(cut.problems.map((p) => [p.kind, p.name]), [['outside', 'Server']]);
  }
  await make('Page', true);
  await until('CloseButton', () => game.find('CloseButton'), (f) => f?.rect?.[3] > 10);
  assert.deepEqual(await game.layout(), { checked: 1, problems: [] });
});

test('펼친 콤보박스의 줄과 메뉴의 버튼을 찾아 누른다', async () => {
  await make('Page', false);
  await until('Quality 의 자리', () => game.find('Quality'), (f) => f?.rect?.[3] > 10);
  assert.deepEqual(await game.findAll('//Quality/*'), []);
  await game.click('Quality');
  const rows = await until('Quality 의 줄', () => game.findAll('//Quality/*'), (all) => all.length === 3);
  assert.deepEqual(rows.map((r) => [r.path, r.text, r.interactable]), ['Low', 'High', 'Ultra'].map((text, i) => [`/EdgePage/Quality/Option[${i}]`, text, true]));
  assert.equal((await game.findAt(rows[1].x, rows[1].y))?.path, rows[1].path);
  await game.click('//*[@text=High]');
  await until('고른 값', () => game.text('Quality'), (t) => t === 'High');
  await until('닫힌 Quality', () => game.findAll('//Quality/*'), (all) => all.length === 0);

  await game.click('Server');
  await until('Server 의 줄', () => game.findAll('//Server/*'), (all) => all.length === 2);
  await game.click('//Server/*[@text=Europe]');
  await until('고른 값', () => game.get('Server', 'ComboBoxKey.SelectedOption'), (v) => v === 'Europe');

  // 목록 안의 콤보박스는 펼친 줄이 목록 밖으로 나가도 보인다
  await game.click('Nested');
  await until('Nested 의 줄', () => game.findAll('//Nested/*'), (all) => all.length === 2);
  assert.deepEqual(walk((await game.tree()).tree, 'Nested')[0].children.map((r) => r.visible), [true, true]);
  await game.click('//Nested/*[@text=Off]');
  await until('고른 값', () => game.text('Nested'), (t) => t === 'Off');

  assert.equal(await game.find('MenuPick'), null);
  await game.click('OpenMenu');
  const pick = await until('MenuPick', () => game.find('MenuPick'), (f) => f?.rect?.[3] > 10);
  assert.equal(pick.path, '/EdgePage/Menu/EdgeMenu/MenuPick');
  await game.click('MenuPick');
  await until('PageText', () => game.text('PageText'), (t) => t === 'picked');
});
