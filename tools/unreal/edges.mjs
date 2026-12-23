// conform 이 안 보는 Unreal 만의 경우를 본다 — 게임이 떠 있어야 한다(포트는 PORT, 기본 13100). check.sh 가 conform 다음에 돌린다
import assert from 'node:assert/strict';
import { after, before, test } from 'node:test';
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
