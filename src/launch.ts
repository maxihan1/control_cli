// PC 게임을 띄우고 끈다 — open --pc --app 과 라이브러리(QA Hub kit)가 같이 쓴다
import { spawn } from 'node:child_process';
import { closeSync, existsSync, fstatSync, openSync, readdirSync, readFileSync, readSync, statSync } from 'node:fs';
import { homedir } from 'node:os';
import { dirname, join, resolve } from 'node:path';

/** 게임을 띄우고 프로세스 번호를 돌려준다 — macOS .app 은 Contents/MacOS 안 실행 파일을 바로 띄워야 번호를 잡아 stop 이 끌 수 있다.
 *  port 를 주면 SDK 가 그 포트를 열게 --control-cli-port=<port> 인자로 띄운다(한 PC 에 클라이언트 여럿 · SDK Unity 0.18.0 · Godot 0.6.0).
 *  log 는 패키징한 Unreal macOS 앱의 엔진 로그를 받아 둘 파일이다. 다른 게임이면 만들지 않는다 */
export function launch(app: string, port?: number, log?: string): number {
  // 끝의 / 는 떼고 본다(셸이 폴더 이름 뒤에 붙인다) — Windows 는 \ 도.
  let exe = resolve(app.replace(process.platform === 'win32' ? /[\\/]+$/ : /\/+$/, ''));
  // 그 앱은 sandbox 안에서 돌아 제 로그를 앱 전용 폴더(~/Library/Containers)에 쓰고, macOS 는 다른 프로그램이 거기를 읽을 때마다 사용자에게 묻는다
  const out = log !== undefined && existsSync(join(exe, 'Contents', 'UE')) ? openSync(log, 'w') : undefined;
  if (exe.endsWith('.app')) {
    const dir = join(exe, 'Contents', 'MacOS');
    const files = existsSync(dir) ? readdirSync(dir) : [];
    if (files.length !== 1) throw new Error(`${dir} 에서 실행 파일 하나를 찾지 못했습니다(${files.join(', ') || '없음'})`);
    exe = join(dir, files[0]);
  }
  if (!existsSync(exe)) throw new Error(`게임 실행 파일이 없습니다: ${exe}`);
  // 작업 폴더는 실행 파일 폴더 — 탐색기에서 두 번 눌러 띄운 것과 같게(옆 파일을 상대 경로로 읽는 게임).
  // windowsHide 는 걸지 않는다 — Windows 에서 게임 창까지 숨긴다(Unity 창 손잡이가 0 · 스크린샷이 프레임 밖 ReadPixels 오류).
  const args = [...(port === undefined ? [] : [`--control-cli-port=${port}`]), ...(out === undefined ? [] : ['-stdout', '-FullStdOutLogOutput'])];
  const child = spawn(exe, args, { detached: true, stdio: ['ignore', out ?? 'ignore', out ?? 'ignore'], cwd: dirname(exe) });
  if (out !== undefined) closeSync(out);
  // 띄우기 실패는 나중에 이벤트로 온다 — 그때는 게임이 답하지 않는 것으로 드러난다.
  child.on('error', () => {});
  child.unref();
  if (child.pid === undefined) throw new Error(`${app} 을 띄우지 못했습니다`);
  return child.pid;
}

/** launch 로 띄운 게임을 끈다 — 이미 꺼졌으면 false */
export function stop(pid: number): boolean {
  try {
    process.kill(pid);
    return true;
  } catch {
    return false;
  }
}

/** 엔진 로그에서 게임이 죽은 이유를 찾는다. Unreal 은 C++ 오류가 나면 게임이 통째로 꺼지면서 로그 끝에 이유를 남긴다. 없으면 undefined */
export function whyDied(log: string): string | undefined {
  let fd: number;
  try {
    fd = openSync(log, 'r');
  } catch {
    return undefined;
  }
  const size = fstatSync(fd).size;
  const tail = Buffer.alloc(Math.min(size, 1 << 20));
  readSync(fd, tail, 0, tail.length, size - tail.length);
  closeSync(fd);
  const text = tail.toString('utf8');
  // 게임이 스스로 멈춘 것(check · Fatal)은 appError 줄이 이유다. macOS 는 그때도 뒤의 Critical error 에는 0x3 주소만 적는다
  const mark = ['appError called: ', '=== Critical error: ==='].find((m) => text.includes(m));
  if (mark === undefined) return undefined;
  // Windows 는 줄마다 [시각][프레임]카테고리: 가 붙고, 빈 줄과 "Fatal error!" 가 먼저 온다. 이유는 그다음 문단이다
  const lines = text.slice(text.lastIndexOf(mark) + mark.length).split(/\r?\n/).map((l) => l.replace(/^\[[^\]]*\]\[[^\]]*\]\w+: (?:Error: )?/, '').trim());
  const from = lines.findIndex((l) => l !== '' && l !== 'Fatal error!');
  const to = lines.findIndex((l, i) => i > from && l === '');
  return from < 0 ? undefined : lines.slice(from, to < 0 ? undefined : to).slice(0, 3).join(' ');
}

/** macOS 가 남긴 오류 보고서(.ips)에서 그 프로세스의 이유와 호출 자리를 찾는다. 패키징한 Unreal 앱은 엔진이 오류를 잡지 않아 로그에 이유가 없다. 보고서는 죽고 몇 초 뒤에 생긴다 */
export function crashReport(pid: number, dir = join(homedir(), 'Library', 'Logs', 'DiagnosticReports')): { why: string; file: string } | undefined {
  if (!existsSync(dir)) return undefined;
  const files = readdirSync(dir).filter((f) => f.endsWith('.ips')).map((f) => join(dir, f));
  // 새 것부터 20개만 본다
  for (const file of files.sort((a, b) => statSync(b).mtimeMs - statSync(a).mtimeMs).slice(0, 20)) {
    try {
      const text = readFileSync(file, 'utf8');
      const r = JSON.parse(text.slice(text.indexOf('\n'))) as Report;
      if (r.pid !== pid) continue;
      const at = r.threads.find((t) => t.triggered)?.frames.flatMap((f) => (f.symbol ? [f.symbol.replace(/\(.*$/, '')] : [])).slice(0, 3) ?? [];
      return { why: [`${r.exception.signal} ${r.exception.subtype ?? r.termination?.indicator ?? ''}`.trim(), ...(at.length ? [at.join(' ← ')] : [])].join(' · '), file };
    } catch {
      // 형태가 다른 보고서는 건너뛴다
    }
  }
  return undefined;
}
interface Report {
  pid: number;
  exception: { signal: string; subtype?: string };
  termination?: { indicator?: string };
  threads: { triggered?: boolean; frames: { symbol?: string }[] }[];
}

/** 그 번호의 프로세스가 살아 있는가 */
export function alive(pid: number): boolean {
  try {
    process.kill(pid, 0);
    return true;
  } catch (e) {
    return (e as NodeJS.ErrnoException).code === 'EPERM';
  }
}
