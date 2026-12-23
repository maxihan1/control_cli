#!/bin/bash
# 표준 화면(sample-unreal)에 SDK 를 넣어 이 컴퓨터에서 빌드하고 띄워 conform 과 edges.mjs(Unreal 만의 경우)를 돌린다
#
#   tools/unreal/check.sh             에디터 바이너리로 바로 띄운다(빠르다)
#   tools/unreal/check.sh --package   macOS 앱으로 패키징해 띄운다
#   tools/unreal/check.sh --build     빌드만 한다
#   tools/unreal/check.sh --run       빌드하고 띄우기만 한다 — 포트가 열리면 프로세스 번호를 찍고 끝난다
#
# 엔진 위치는 UE_ROOT(기본 /Users/Shared/Epic Games/UE_5.9). 저장소의 샘플은 건드리지 않고 tools/unreal/.work 에 복사해 쓴다
set -euo pipefail
UE="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.9}/Engine"
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
WORK="$ROOT/tools/unreal/.work"
GAME="$WORK/ControlCliSample"
PROJECT="$GAME/ControlCliSample.uproject"
CLI="$ROOT/dist/main.js"

# 엔진 도구는 말이 많다 — 로그는 파일에 두고 실패했을 때만 오류 줄을 보인다
quiet() {
  local log="$WORK/$1.log"; shift
  "$@" > "$log" 2>&1 || { grep -E 'error|Error:|BUILD FAILED' "$log" | sed "s|$GAME/||g" | cut -c1-260 | sort -u | head -40; echo "실패 — $log"; exit 1; }
}

mkdir -p "$GAME"
rsync -a --delete --exclude /Binaries --exclude /Content --exclude /DerivedDataCache --exclude /Intermediate --exclude /Plugins --exclude /Saved "$ROOT/sample-unreal/" "$GAME/"
node "$CLI" instrument "$GAME" > /dev/null
quiet build "$UE/Build/BatchFiles/Mac/Build.sh" ControlCliSampleEditor Mac Development -project="$PROJECT" -waitmutex
if [ ! -f "$GAME/Content/Sample.umap" ] || [ "$GAME/Tools/make_maps.py" -nt "$GAME/Content/Sample.umap" ]; then
  rm -f "$GAME/Content/Sample.umap" "$GAME/Content/Second.umap"
  quiet maps "$UE/Binaries/Mac/UnrealEditor-Cmd" "$PROJECT" -run=pythonscript -script="$GAME/Tools/make_maps.py" -unattended -nopause -nosplash -nullrhi -stdout -FullStdOutLogOutput
fi
[ "${1:-}" = --build ] && exit 0

if [ "${1:-}" = --package ]; then
  quiet package "$UE/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$PROJECT" -nop4 -utf8output -unattended -platform=Mac -clientconfig=Development -build -cook -stage -pak -package -archive -archivedirectory="$WORK/out"
  APP=(--app "$WORK/out/Mac/ControlCliSample.app")
else
  # 게임이 죽으면 엔진이 로그(컴퓨터 이름 · 경로가 든다)를 Epic 으로 보낸다. 시험이라 끈다
  "$UE/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" "$PROJECT" -game -windowed -ResX=540 -ResY=800 -unattended -nosplash \
    "-ini:EditorSettings:[/Script/UnrealEd.CrashReportsPrivacySettings]:bSendUnattendedBugReports=False" > /dev/null 2>&1 &
  GAME_PID=$!
  for _ in $(seq 1 200); do nc -z 127.0.0.1 13100 2>/dev/null && break; sleep 0.3; done
  [ "${1:-}" = --run ] && { echo "$GAME_PID"; exit 0; }
  trap 'kill $GAME_PID 2>/dev/null || true' EXIT
  APP=()
fi
cd "$WORK"
node "$CLI" -s=unreal open --pc ${APP[@]+"${APP[@]}"} > /dev/null
STATUS=0; node "$CLI" -s=unreal conform || STATUS=$?
node --test --test-reporter=spec "$ROOT/tools/unreal/edges.mjs" || STATUS=$?
node "$CLI" -s=unreal close > /dev/null
exit $STATUS
