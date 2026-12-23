// QA 빌드 직전 손질이 패키지 · asmdef 참조를 바르게 더하고 가짜 터치를 가리는 파일을 찾는지 본다
import { test } from 'node:test';
import assert from 'node:assert/strict';
import { existsSync, mkdtempSync, mkdirSync, readFileSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { addInputReference, addPackage, godotSetting, instrument, instrumentGodot, instrumentUnreal, packageUrl, shadowsFakeInput, uproject, INPUT_ASSEMBLY, PACKAGE, RELAY_FILE } from './instrument.js';

test('패키지는 다른 의존을 남기고 고른 ref 로 더한다', () => {
  const out = addPackage({ dependencies: { 'com.unity.ugui': '2.0.0' } }, 'abc123');
  assert.deepEqual(out.dependencies, { 'com.unity.ugui': '2.0.0', [PACKAGE]: packageUrl('abc123') });
  assert.match(packageUrl('abc123'), /\?path=\/sdk\/unity#abc123$/);
});

test('게임 어셈블리에만 참조를 한 번 더한다', () => {
  const game = { references: ['UnityEngine.UI'] };
  assert.equal(addInputReference(game), true);
  assert.deepEqual(game.references, ['UnityEngine.UI', INPUT_ASSEMBLY]);
  assert.equal(addInputReference(game), false);
  assert.equal(addInputReference({ includePlatforms: ['Editor'] }), false);
  assert.equal(addInputReference({ noEngineReferences: true }), false);
  const bare: { references?: string[] } = {};
  assert.equal(addInputReference(bare), true);
  assert.deepEqual(bare.references, [INPUT_ASSEMBLY]);
  // 프로젝트 안에 폴더째 넣은 SDK 자신의 어셈블리 — 더하면 ControlCli.Input ↔ ControlCli.Runtime 순환 참조로 컴파일이 멈춘다
  for (const name of ['ControlCli.Runtime', 'ControlCli.Input', 'ControlCli.Id']) {
    const sdk = { name, references: ['UnityEngine.UI'] };
    assert.equal(addInputReference(sdk), false, name);
    assert.deepEqual(sdk.references, ['UnityEngine.UI'], name);
  }
});

test('namespace 안의 using UnityEngine 만 가짜 터치를 가린다고 본다', () => {
  assert.equal(shadowsFakeInput('using UnityEngine;\nnamespace A\n{\n  class B { int n = Input.touchCount; }\n}'), false);
  assert.equal(shadowsFakeInput('namespace A\n{\n  using UnityEngine;\n  class B { int n = Input.touchCount; }\n}'), true);
  assert.equal(shadowsFakeInput('namespace A;\nusing UnityEngine;\nclass B { int n = Input.touchCount; }'), true);
  assert.equal(shadowsFakeInput('namespace A\n{\n  using UnityEngine;\n  class B { }\n}'), false);
  assert.equal(shadowsFakeInput('using UnityEngine;\nnamespace UnityEngine.UI.Extensions\n{\n  class B { int n = Input.touchCount; }\n}'), true);
  assert.equal(shadowsFakeInput('// namespace Old\nusing UnityEngine;\nclass B { int n = Input.touchCount; }'), false);
});

test('BOM 붙은 파일 · Packages 안 내장 패키지도 고친다', () => {
  const root = mkdtempSync(join(tmpdir(), 'instrument-'));
  mkdirSync(join(root, 'Packages', 'com.studio.game', 'Runtime'), { recursive: true });
  mkdirSync(join(root, 'Assets'));
  writeFileSync(join(root, 'Packages', 'manifest.json'), '﻿' + JSON.stringify({ dependencies: {} }));
  writeFileSync(join(root, 'Packages', 'com.studio.game', 'Runtime', 'Game.asmdef'), '﻿' + JSON.stringify({ name: 'Game' }));

  const result = instrument(root, 'v1');

  assert.deepEqual(result.asmdefs, [join('Packages', 'com.studio.game', 'Runtime', 'Game.asmdef')]);
  const manifest = JSON.parse(readFileSync(join(root, 'Packages', 'manifest.json'), 'utf8'));
  assert.equal(manifest.dependencies[PACKAGE], packageUrl('v1'));
});

test('깨진 asmdef 가 있으면 파일 이름을 알리고 아무것도 안 바꾼다', () => {
  const root = mkdtempSync(join(tmpdir(), 'instrument-'));
  mkdirSync(join(root, 'Packages'));
  mkdirSync(join(root, 'Assets'));
  const manifest = JSON.stringify({ dependencies: {} });
  writeFileSync(join(root, 'Packages', 'manifest.json'), manifest);
  writeFileSync(join(root, 'Assets', 'A.asmdef'), JSON.stringify({ name: 'A' }));
  writeFileSync(join(root, 'Assets', 'Broken.asmdef'), '{ "name": ');

  assert.throws(() => instrument(root, 'v1'), /Broken\.asmdef/);
  assert.equal(readFileSync(join(root, 'Packages', 'manifest.json'), 'utf8'), manifest);
  assert.equal(readFileSync(join(root, 'Assets', 'A.asmdef'), 'utf8'), JSON.stringify({ name: 'A' }));
});

test('프로젝트 폴더를 고치고 무엇을 바꿨는지 돌려준다', () => {
  const root = mkdtempSync(join(tmpdir(), 'instrument-'));
  mkdirSync(join(root, 'Packages'));
  mkdirSync(join(root, 'Assets', 'Game', 'Editor'), { recursive: true });
  writeFileSync(join(root, 'Packages', 'manifest.json'), JSON.stringify({ dependencies: {} }));
  writeFileSync(join(root, 'Assets', 'Game', 'Game.asmdef'), JSON.stringify({ name: 'Game', references: [] }));
  writeFileSync(join(root, 'Assets', 'Game', 'Editor', 'Game.Editor.asmdef'), JSON.stringify({ name: 'Game.Editor', includePlatforms: ['Editor'] }));
  writeFileSync(join(root, 'Assets', 'Game', 'Hidden.cs'), 'namespace G {\n using UnityEngine;\n class H { bool t = Input.touchCount > 0; }\n}');

  const result = instrument(root, 'v1');

  assert.deepEqual(result.asmdefs, [join('Assets', 'Game', 'Game.asmdef')]);
  assert.equal(result.warnings.length, 1);
  assert.match(result.warnings[0], /Hidden\.cs/);
  const manifest = JSON.parse(readFileSync(join(root, 'Packages', 'manifest.json'), 'utf8'));
  assert.equal(manifest.dependencies[PACKAGE], packageUrl('v1'));
  const editor = JSON.parse(readFileSync(join(root, 'Assets', 'Game', 'Editor', 'Game.Editor.asmdef'), 'utf8'));
  assert.equal(editor.references, undefined);
});

test('relay 주소를 주면 Resources 에 주소 파일을 넣고, 안 주면 남은 파일을 지운다', () => {
  const root = mkdtempSync(join(tmpdir(), 'instrument-relay-'));
  mkdirSync(join(root, 'Packages'));
  mkdirSync(join(root, 'Assets'));
  writeFileSync(join(root, 'Packages', 'manifest.json'), JSON.stringify({ dependencies: {} }));
  instrument(root, 'v1', 'ws://192.168.0.10:13101');
  assert.equal(readFileSync(join(root, RELAY_FILE), 'utf8'), 'ws://192.168.0.10:13101\n');
  instrument(root, 'v1');
  assert.equal(existsSync(join(root, RELAY_FILE)), false);
});

test('Godot — 애드온을 넣고 autoload 를 한 줄로, relay 는 주면 쓰고 안 주면 지운다', () => {
  const root = mkdtempSync(join(tmpdir(), 'instrument-godot-'));
  writeFileSync(join(root, 'project.godot'), 'config_version=5\n\n[application]\n\nconfig/name="g"\n\n[autoload]\n\nGame="*res://game.gd"\n');
  instrumentGodot(root, 'ws://192.168.0.10:13101');
  instrumentGodot(root, 'ws://192.168.0.10:13101');
  let text = readFileSync(join(root, 'project.godot'), 'utf8');
  assert.equal(text.match(/^ControlCli=/gm)?.length, 1);
  assert.match(text, /\[autoload\]\n\nControlCli="\*res:\/\/addons\/control_cli\/control_cli\.gd"\n\nGame=/);
  assert.match(text, /\[control_cli\]\n\nrelay="ws:\/\/192\.168\.0\.10:13101"\n$/);
  assert.ok(existsSync(join(root, 'addons', 'control_cli', 'control_cli.gd')));
  instrumentGodot(root);
  text = readFileSync(join(root, 'project.godot'), 'utf8');
  assert.doesNotMatch(text, /relay=/);
  assert.equal(godotSetting('[a]\n\nx=1\n', 'b', 'y', undefined), '[a]\n\nx=1\n');
});

function unrealProject(json: object = { FileVersion: 3 }): { root: string; file: string } {
  const root = mkdtempSync(join(tmpdir(), 'instrument-unreal-'));
  const file = join(root, 'Game.uproject');
  writeFileSync(file, JSON.stringify(json, null, '\t'));
  return { root, file };
}

test('Unreal. 플러그인을 넣고 .uproject 에 한 번만 켠다. 있던 플러그인과 칸은 그대로 둔다', () => {
  const { root, file } = unrealProject({ FileVersion: 3, EngineAssociation: '5.9', Plugins: [{ Name: 'Niagara', Enabled: true }] });
  instrumentUnreal(root);
  instrumentUnreal(root);
  assert.deepEqual(JSON.parse(readFileSync(file, 'utf8')), {
    FileVersion: 3,
    EngineAssociation: '5.9',
    Plugins: [{ Name: 'Niagara', Enabled: true }, { Name: 'ControlCli', Enabled: true }],
  });
  assert.ok(existsSync(join(root, 'Plugins', 'ControlCli', 'ControlCli.uplugin')));
});

test('Unreal. 꺼 둔 ControlCli 는 다시 켜고, 앞에 넣은 판의 파일은 남기지 않는다', () => {
  const { root, file } = unrealProject({ Plugins: [{ Name: 'ControlCli', Enabled: false }] });
  const old = join(root, 'Plugins', 'ControlCli', 'Source', 'Old.cpp');
  mkdirSync(join(root, 'Plugins', 'ControlCli', 'Source'), { recursive: true });
  writeFileSync(old, '');
  instrumentUnreal(root);
  assert.deepEqual(JSON.parse(readFileSync(file, 'utf8')).Plugins, [{ Name: 'ControlCli', Enabled: true }]);
  assert.equal(existsSync(old), false);
});

test('Unreal. 에디터가 UTF-16 으로 저장한 .uproject(설명이 한글)도 같은 인코딩으로 다시 쓴다', () => {
  const { root, file } = unrealProject();
  writeFileSync(file, '\ufeff' + JSON.stringify({ Description: '리니지 라이크' }), 'utf16le');
  instrumentUnreal(root);
  const bytes = readFileSync(file);
  assert.deepEqual([...bytes.subarray(0, 2)], [0xff, 0xfe]);
  assert.deepEqual(JSON.parse(bytes.toString('utf16le').slice(1)), { Description: '리니지 라이크', Plugins: [{ Name: 'ControlCli', Enabled: true }] });
});

test('Unreal. relay 주소는 주면 Config/DefaultGame.ini 에 쓰고, 안 주면 그 줄만 지운다', () => {
  const { root } = unrealProject();
  const ini = join(root, 'Config', 'DefaultGame.ini');
  instrumentUnreal(root);
  assert.equal(existsSync(ini), false);
  instrumentUnreal(root, 'ws://192.168.0.10:13101');
  assert.match(readFileSync(ini, 'utf8'), /\[ControlCli\]\n\nRelay=ws:\/\/192\.168\.0\.10:13101\n$/);
  writeFileSync(ini, '[/Script/EngineSettings.GeneralProjectSettings]\nProjectName=G\n\n' + readFileSync(ini, 'utf8'));
  instrumentUnreal(root);
  assert.doesNotMatch(readFileSync(ini, 'utf8'), /Relay=/);
  assert.match(readFileSync(ini, 'utf8'), /ProjectName=G/);
});

test('Unreal. .uproject 가 없으면 Unreal 이 아니고, 둘이면 어느 것인지 물으며 멈춘다', () => {
  const { root, file } = unrealProject();
  assert.equal(uproject(root), file);
  writeFileSync(join(root, 'Other.uproject'), '{}');
  assert.throws(() => uproject(root), (e: Error) => e.message.includes('Game.uproject') && e.message.includes('Other.uproject'));
  assert.equal(uproject(mkdtempSync(join(tmpdir(), 'instrument-none-'))), undefined);
});
