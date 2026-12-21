// 게임 SDK 에 명령 하나를 보내는 길 — 디바이스 팜 게임 명령 주소 · relay(HTTP) · USB adb forward(TCP) · PC(TCP) · USB iPhone(usbmuxd)
import { execFileSync, spawn } from 'node:child_process';
import { existsSync } from 'node:fs';
import { createConnection, type Socket } from 'node:net';
import { join } from 'node:path';
import { createInterface } from 'node:readline';

import { connect as connectPhone } from './usbmux.js';

export type Command = { cmd: string } & Record<string, unknown>;
export interface Reply {
  ok: boolean;
  error?: string;
  [key: string]: unknown;
}
export type Link = (command: Command) => Promise<Reply>;

export const GAME_PORT = 13100;
// 게임은 10초에 스스로 답하고 팜은 15초에 끊는다(Devicefarm 안내서 12절) — 그 둘이 먼저 말하게 조금 더 기다린다.
const REPLY_TIMEOUT_MS = 20_000;

export function adbPath(): string {
  const home = process.env.ANDROID_HOME ?? process.env.ANDROID_SDK_ROOT ?? join(process.env.HOME ?? '', 'Library/Android/sdk');
  const p = join(home, 'platform-tools', 'adb');
  return existsSync(p) ? p : 'adb';
}

// 팜은 명령마다 forward 를 걸고 지운다. USB 는 내 컴퓨터라 한 번 걸어 두고 같은 포트를 쓴다.
export function usbLink(udid: string | undefined, port = GAME_PORT): Link {
  let forwarded = false;
  const tcp = tcpLink(port);
  return (command) => {
    if (!forwarded) {
      execFileSync(adbPath(), [...(udid ? ['-s', udid] : []), 'forward', `tcp:${port}`, `tcp:${port}`], { stdio: ['ignore', 'ignore', 'inherit'] });
      forwarded = true;
    }
    return tcp(command);
  };
}

export function tcpLink(port: number, host = '127.0.0.1'): Link {
  return (command) => talk(createConnection({ host, port }), command, port, false);
}

/** drivers/ 와 같은 주소 꼴 — tcp://<호스트>:<포트> 또는 relay http(s)://<호스트>/games/<key>(토큰은 CONTROL_CLI_RELAY_TOKEN). Recorder 가 내보낸 TS 테스트가 쓴다 */
export function linkTo(address: string, env: NodeJS.ProcessEnv = process.env): Link {
  const tcp = /^tcp:\/\/([^:/]+):(\d+)$/.exec(address);
  if (tcp) return tcpLink(Number(tcp[2]), tcp[1]);
  const r = /^(https?:\/\/[^/]+)\/games\/([^/]+)$/.exec(address);
  if (!r) throw new Error(`게임 주소는 tcp://<호스트>:<포트> 또는 http(s)://<relay>/games/<key> 꼴입니다: ${address}`);
  return relayLink(r[1], env.CONTROL_CLI_RELAY_TOKEN ? { Authorization: `Bearer ${env.CONTROL_CLI_RELAY_TOKEN}` } : {}, decodeURIComponent(r[2]));
}

/** 이 컴퓨터 게임 포트에 글자를 그대로 쓰고, 게임이 연결을 끊을 때까지 받은 글자를 돌려준다. conform 이 명령이 아닌 줄(브라우저의 HTTP 요청)을 보낼 때 쓴다 */
export function rawTcp(port: number, text: string, waitMs = 3000): Promise<string> {
  return new Promise((resolve, reject) => {
    const socket = createConnection({ host: '127.0.0.1', port });
    let got = '';
    socket.setEncoding('utf8');
    socket.once('connect', () => socket.write(text));
    socket.on('data', (chunk: string) => (got += chunk));
    // 게임이 읽지 않은 글자를 남긴 채 끊으면 닫힘 대신 reset 이 온다. 그것도 끊은 것이라 close 에서 답한다.
    socket.on('error', (e: NodeJS.ErrnoException) => {
      if (e.code !== 'ECONNRESET' && e.code !== 'EPIPE') reject(new Error(`게임 포트 ${port} 에 붙지 못했습니다 (${e.message})`));
    });
    socket.on('close', () => resolve(got));
    socket.setTimeout(waitMs, () => {
      reject(new Error(`게임이 ${waitMs / 1000}초 안에 연결을 끊지 않았습니다 (받은 글자: ${JSON.stringify(got.slice(0, 200))})`));
      socket.destroy();
    });
  });
}

// USB iPhone — usbmuxd 가 이어 준 소켓이 곧 폰의 포트다. 명령마다 새로 잇는다(adb forward 처럼 걸어 둘 것이 없다).
export function iosLink(udid: string | undefined, port = GAME_PORT): Link {
  return async (command) => talk(await connectPhone(udid, port), command, port, true);
}

// 명령 한 줄을 쓰고 답 한 줄을 읽는다 — connected 가 아니면 이어진 뒤에 쓴다.
function talk(socket: Socket, command: Command, port: number, connected: boolean): Promise<Reply> {
  return new Promise((resolve, reject) => {
    const send = () => socket.write(JSON.stringify(command) + '\n');
    if (connected) send();
    else socket.once('connect', send);
    let buf = '';
    let done = false;
    const finish = (e: Error | null, line?: string) => {
      if (done) return;
      done = true;
      socket.destroy();
      if (e) return reject(e);
      try {
        resolve(asReply(JSON.parse(line!)));
      } catch (err) {
        reject(err instanceof Error ? err : new Error(String(err)));
      }
    };
    socket.setEncoding('utf8');
    socket.setTimeout(REPLY_TIMEOUT_MS, () => finish(new Error(`게임이 ${REPLY_TIMEOUT_MS / 1000}초 안에 답하지 않았습니다`)));
    socket.on('data', (chunk: string) => {
      // 오류 기록 답은 수백 KB 라 새 조각에서만 줄 끝을 찾는다.
      const nl = chunk.indexOf('\n');
      if (nl < 0) buf += chunk;
      else finish(null, buf + chunk.slice(0, nl));
    });
    socket.on('error', (e) => finish(new Error(`게임 포트 ${port} 에 붙지 못했습니다 — QA 빌드가 켜져 있나요? (${e.message})`)));
    // 폰 쪽 포트가 안 열려 있어도 adb 는 연결을 받았다가 바로 닫는다.
    socket.on('close', () => finish(new Error(`게임이 답 없이 연결을 닫았습니다 — 폰에서 QA 빌드가 켜져 있고 포트 ${port} 를 여나요?`)));
    // usbmuxd 가 이어 준 소켓은 Connect 답을 읽고 멈춰 둔 채로 온다 — 다시 흐르게 한다.
    socket.resume();
  });
}

// HTTP 로 명령 하나를 보내고 {value: 게임 답} 을 받는다 — 성공 · 오류는 HTTP 코드로 가른다(디바이스 팜 · relay 가 같은 꼴, Devicefarm 안내서 12절 · 7절).
function postLink(endpoint: string, headers: Record<string, string>, refused: (status: number, message?: string) => string): Link {
  return async (command) => {
    const res = await fetch(endpoint, {
      method: 'POST',
      headers: { ...headers, 'Content-Type': 'application/json' },
      body: JSON.stringify(command),
      signal: AbortSignal.timeout(REPLY_TIMEOUT_MS),
    });
    const body = (await res.json().catch(() => null)) as { value?: unknown } | null;
    if (!res.ok) throw new Error(refused(res.status, (body?.value as { message?: string } | undefined)?.message));
    return asReply(body?.value);
  };
}

// 디바이스 팜 게임 명령 주소 — 잡은 사람만 받는다.
export function farmLink(farm: string, headers: Record<string, string>, serial: string): Link {
  const link = postLink(`${farm}/api/devices/${encodeURIComponent(serial)}/game`, headers, (status, message) => `디바이스 팜이 게임 명령을 HTTP ${status} 로 거절했습니다${message ? `: ${message}` : ''}`);
  return (command) =>
    link(command).catch((e: unknown) => {
      throw fetchError(e, `디바이스 팜 ${farm}`, REPLY_TIMEOUT_MS);
    });
}

// relay 에 붙은 게임 — key 는 <앱>@<기기 id 앞 8자>라 게임을 다시 켜도 같은 세션으로 간다. relay 의 거절 글은 그대로 보인다.
export function relayLink(url: string, headers: Record<string, string>, key: string): Link {
  const link = postLink(`${url}/games/${encodeURIComponent(key)}/command`, headers, (status, message) => message ?? `relay 가 게임 명령을 HTTP ${status} 로 거절했습니다`);
  return (command) =>
    link(command).catch((e: unknown) => {
      // fetch 는 닿지 못하면 TypeError('fetch failed') 를 던진다.
      throw e instanceof TypeError ? new Error(`relay ${url} 에 닿지 못했습니다 — relay 가 꺼졌으면 close 뒤 open --relay 로 다시 엽니다`) : fetchError(e, `relay ${url}`, REPLY_TIMEOUT_MS);
    });
}

// conform --driver — 다른 언어 드라이버의 다리를 띄워 명령 한 줄을 stdin 으로 쓰고 답 한 줄을 stdout 에서 읽는다. 명령은 하나씩 차례로 온다.
export function driverLink(command: string, env: NodeJS.ProcessEnv): { link: Link; close: () => void } {
  const child = spawn(command, { shell: true, env, stdio: ['pipe', 'pipe', 'pipe'] });
  let stderr = '';
  let ended: Error | undefined;
  const waiting: ((line: string | Error) => void)[] = [];
  child.stderr.setEncoding('utf8').on('data', (d: string) => (stderr = (stderr + d).slice(-2000)));
  child.stdin.on('error', () => undefined);
  createInterface({ input: child.stdout }).on('line', (line) => waiting.shift()?.(line));
  child.on('close', (code) => {
    ended = new Error(`드라이버 다리 「${command}」가 끝났습니다(종료 코드 ${code})${stderr.trim() ? ` — ${stderr.trim()}` : ''}`);
    for (const w of waiting.splice(0)) w(ended);
  });
  const link: Link = (c) =>
    new Promise((resolve, reject) => {
      if (ended) return reject(ended);
      waiting.push((line) => {
        if (line instanceof Error) return reject(line);
        try {
          resolve(asReply(JSON.parse(line)));
        } catch (e) {
          reject(new Error(`드라이버 다리의 답이 JSON 한 줄이 아닙니다: ${line.slice(0, 200)} (${e instanceof Error ? e.message : String(e)})`));
        }
      });
      child.stdin.write(JSON.stringify(c) + '\n');
    });
  return { link, close: () => child.stdin.end() };
}

/** fetch 가 던진 것에 어디였는지를 붙인다. 닿지 못하면 TypeError('fetch failed'), 한도(ms)를 넘기면 TimeoutError 가 온다. 다른 오류는 그대로 */
export const fetchError = (e: unknown, what: string, ms: number): unknown =>
  e instanceof TypeError ? new Error(`${what} 에 닿지 못했습니다. 주소가 맞고 켜져 있는지 봅니다`)
  : (e as { name?: string } | null)?.name === 'TimeoutError' ? new Error(`${what} 이 ${ms / 1000}초 안에 답하지 않았습니다`)
  : e;

function asReply(v: unknown): Reply {
  if (v === null || typeof v !== 'object' || Array.isArray(v)) throw new Error(`게임 답이 JSON 객체가 아닙니다: ${JSON.stringify(v)?.slice(0, 200)}`);
  return v as Reply;
}
