# P7 Unreal · 설계 · 구현 계획

로드맵은 [plan.md](plan.md) P7, 할 일 체크는 [checklist.md](checklist.md) P7, 결정 이유는 [context-notes.md](context-notes.md) "P7 설계".

상태. 2026-12-23 사용자가 승인했다("진행해"). P7-A(0~7단계)를 끝냈다. 다음은 P7-B Android 다.

## 왜

CLI · MCP · 드라이버 · 인스펙터는 엔진을 모른다. Unreal 게임 안에서 같은 JSON 한 줄 명령에 답하는 플러그인만 있으면 도구가 모두 따라온다. Godot(P6)에서 확인한 방식이다. 비교 기준인 AltTester 도 Unreal 을 지원한다(Unreal SDK 1.3.0, UE 5.3~5.8. 5.9 는 아직 목록에 없다).

## 정한 것

| 결정 | 정한 것 | 이유 |
|---|---|---|
| 버전 | 5.9.0 하나로 시작한다. 5.4~5.8 은 그 버전을 쓰는 게임이 생기면 더한다 | 5.7 은 Xcode 26.9 까지만 받아 이 맥에 Xcode 26 을 하나 더 깔아야 한다. 5.8 은 5.8.4 전까지 macOS 27 에서 게임 패키징이 깨진다. 버전마다 엔진 하나(수십 GB)와 conform 한 판이 더 든다 |
| 확인 장비 | 이 맥에서 스크립트로 굽고 conform 한다. GitHub 러너는 붙이지 않는다 | GitHub 이 빌려주는 러너는 디스크가 모자라 엔진이 안 들어간다. 이 맥을 러너로 등록하면 PR 마다 창이 뜨고 빌드가 돌아 작업을 방해한다. 필요해지면 같은 스크립트를 러너가 부르면 된다 |
| 플랫폼 차례 | macOS(P7-A) → Android(P7-B) → Windows(P7-C) | Windows 빌드는 맥에서 못 굽는다. UE 를 깐 Windows PC 가 있어야 한다 |

## 그림

```
sdk/unreal/ControlCli/          C++ 플러그인. instrument 가 게임의 Plugins/ControlCli 로 복사한다
  ControlCli.uplugin            모듈 ClientOnlyNoCommandlet(전용 서버 · cook 에서는 안 뜬다) · Shipping 제외
  Source/ControlCli/Private/
    Server                      TCP 127.0.0.1:13100 · relay · 명령 차례 · ping · { 로 시작하지 않는 줄 끊기
    Nodes                       Actor · Component · 위젯 트리, 선택자(src/select.ts 를 옮김), 화면 자리, visible
    Props                       get · set · call · static · members, 칸 경로(UPROPERTY · UFUNCTION)
    FakeInput                   Slate 에 터치 · 마우스 · 키 · 패드 · 기울기를 넣는다. 가짜 커서
    GameState                   레벨 · 시간 배율 · 저장 값 · 알림 · 로그 · texts · watch · 스크린샷
    Search · Layout
sample-unreal/                  표준 화면. C++ 위젯과 맵 두 개. 맵은 Python 스크립트로 만들어 저장소에는 글자만 둔다
tools/unreal/check.sh           샘플 복사 → instrument → 빌드 → conform. 이 맥 실측용
src/instrument.ts               .uproject 를 알아보고 플러그인을 넣고 켠다
src/conform.ts                  UNREAL 이름 표
```

## 설계

1. **이름** — Actor 는 에디터 라벨(`GetActorNameOrLabel`), 위젯은 디자이너에서 붙인 이름이다. 실행 중에 만든 것은 `BP_Enemy_C_2147482345` 처럼 판마다 바뀌므로 클래스 이름(`BP_Enemy`)에 형제 순번 `[n]` 을 붙인다. AltTester 는 이 문제를 1.3.0 에서 같은 방식으로 고쳤다
2. **트리** — 뿌리는 화면에 붙은 UserWidget(그리는 차례)과 부모가 없는 Actor 다. Actor 자식은 붙은 Actor, 위젯 자식은 패널 자식이다. UserWidget 의 뿌리 패널은 이름에 뜻이 없어(`CanvasPanel_0`) 주소에서 빼고 `components` 에 보인다. 게임 모드 · 컨트롤러 · 디버거처럼 엔진이 스스로 두는 Actor 는 게임이 만든 클래스일 때만 보인다. Unreal 은 부모가 숨어도 거기 붙은 Actor 를 그리므로, 숨은 Actor 에 붙은 보이는 Actor 는 한 층 위로 올린다. ListView 항목과 CommonUI 스택은 패널 자식이 아니라서, 위젯이 만든 Slate 아래에서 `SObjectWidget` 을 찾아 잇는다
3. **선택자** — `@tag` 는 Actor Tags, `@layer` 는 충돌 프리셋 이름(에디터 Layer 는 패키징하면 없다), `@component` 는 붙은 컴포넌트와 그 부모 클래스 이름, `@id` 는 레벨에 저장된 것이면 경로 hash 이고 실행 중 만든 것이면 instance id 다
4. **칸 주소** — `[컴포넌트.]칸[.칸…]`. `UPROPERTY` 를 따라 구조체 · 배열 `[i]` · Map `["키"]` 까지 간다. Getter · Setter 가 있으면 그쪽을 부른다(`TextBlock.Text` 를 쓰면 화면도 바뀐다). SceneComponent 자리 값은 쓴 뒤 transform 을 갱신한다
5. **static** — Unreal 에는 static `UPROPERTY` 가 없다. 타입 이름이 Subsystem · GameInstance · GameMode · GameState · PlayerController 면 지금 살아 있는 것을 읽고 쓰고, 없으면 실패한다. 여럿일 수 있는 Actor 도 실패한다. 그 밖(설정 객체 …)은 클래스 기본 객체(CDO)를 본다. `static-call` 은 static `UFUNCTION` 이고 `WorldContextObject` 인자는 SDK 가 채운다. 그래서 `KismetSystemLibrary.ExecuteConsoleCommand` 로 콘솔 명령(치트)도 부를 수 있다
6. **입력** — 플랫폼이 부르는 것과 같은 Slate 입구에 넣는다. 그래서 UMG · Enhanced Input · 옛 Input 이 다 같이 본다. 손가락 10~19 는 터치 0~9, 키는 Unity KeyCode 이름을 `FKey` 로 바꾼다. `JoystickButton*` 은 게임패드 키다
7. **가짜 커서** — Slate 는 매 프레임 커서 자리로 hover 를 다시 센다. `mouse-move` 때 `UsePlatformCursorForCursorUser(false)` 로 엔진의 가짜 커서로 바꿔 그것만 옮기고, `input-reset` 때 되돌린다. 사용자의 진짜 마우스는 움직이지 않는다. 숨어 있던 커서가 첫 이동에서 제자리로 돌아가는 엔진 동작이 있어, 옮긴 뒤 자리가 다르거나 진짜 커서로 바뀌었으면 다음 프레임에 다시 옮긴다
8. **뒤에 있는 창** — `SetHandleDeviceInputWhenApplicationNotActive(true)` 를 켜고 `t.IdleWhenNotForeground` 를 0 으로 둔다. macOS 에서는 터치할 때 게임 창이 앞으로 나온다(엔진이 맥의 클릭 관습을 따라 한다). 키 · 글자 · hover 는 뒤에 있는 채로 된다
9. **type** — 입력칸에 초점을 주고 글자마다 문자 이벤트를 넣어 글자 수 제한과 `OnTextChanged` 거르기가 사람이 칠 때 차례로 돈다
10. **레벨** — `scene-load` 는 `OpenLevel`, `add` 는 이름을 고정한 레벨 인스턴스다. `scenes` 는 World Partition 칸(자동으로 쪼갠 조각)을 빼고 센다
11. **저장 값** — 키가 `슬롯/칸` 이면 그 SaveGame 슬롯의 칸을 읽고 쓴다. 슬롯이 없는 키는 SDK 전용 슬롯에 둔다. `pref-clear` 는 PlayerPrefs 처럼 슬롯을 모두 지운다
12. **시간 배율** — 엔진 기본 한도가 0.0001~20 이라 `timescale-set` 이 받은 값(0~100)에 맞춰 WorldSettings 한도를 먼저 넓힌다
13. **로그** — `FOutputDevice` 로 받는다. Error · Fatal 은 `errors` 에도 남긴다. 받는 thread 가 여럿이라 잠금을 둔다
14. **relay** — 엔진 `WebSockets` 모듈. Windows · Mac · Linux · Android · iOS 를 지원한다. 주소는 instrument 가 `Config/DefaultGame.ini` 의 `[ControlCli]` 에 쓴다
15. **instrument** — Godot 처럼 CLI 에 실린 SDK 를 복사하므로 `--ref` 를 받지 않는다. `.uproject` 의 `Plugins` 에 `ControlCli` 를 켠다. Blueprint 만 쓴 프로젝트도 엔진 빌드 도구가 임시 C++ 타깃을 만들어 함께 굽는다
16. **출시 빌드** — `.uplugin` 의 `TargetConfigurationDenyList` 에 Shipping 을 넣는다. 실수로 넣어도 출시 빌드에는 안 들어간다
17. **끝낼 때** — 종료 요청이 오면 포트부터 닫는다. 새로 구운 앱의 첫 실행은 엔진이 셰이더 준비를 다 기다린 뒤에 꺼져 20초쯤 걸리는데, 그동안 새 명령이 꺼지는 게임에 붙지 않게 한다. 샘플은 `r.PSOPrecaching=0` 으로 이 기다림을 없앤다
18. **판** — CLI 0.31.0 · Unreal SDK 0.1.0. Unity · Godot SDK 는 그대로다

## 고르지 않은 방법

- **엔진 내장 Remote Control API** — 속성과 함수는 되지만 터치 · 위젯 트리 · 좌표로 찾기가 없다. 결국 플러그인을 따로 만들어야 한다
- **엔진 내장 Unreal MCP** — Experimental 이고 5.8 부터 있다. `.uplugin` 에 `NoRedist` 표시가 있어 게임 빌드에 실어 나눠 줘도 되는지 분명하지 않다
- **엔진 AutomationDriver 로 입력** — `Developer` 폴더 모듈이다. EULA 7조는 Developer 폴더 코드가 든 제품을 "Engine Product" 로 보고, 엔진을 고친 제품이라는 안내를 화면과 문서에 넣으라고 한다. 고객 QA 빌드에 그런 의무가 생기지 않게 `Runtime` 모듈만 쓴다

## 소스로 확인한 것 (UE 5.9.0 · 태그 `5.9.0-release`)

실행해서 본 것이 아니라 엔진 소스를 읽어 확인한 것이다. 엔진 소스는 5.9 부터 https://github.com/UnrealEngine/UnrealEngine 에 공개돼 있다.

- 에디터 라벨은 Development 빌드에 남는다. `Actor.h` 의 `ACTOR_HAS_LABELS` 가 Debug · Development 에서 켜지고 `AActor::Serialize` 가 cook 때 라벨을 쓴다. Test 빌드에서는 빠져 엔진 이름으로 보인다
- `FSlateApplication` 의 `OnTouchStarted` · `ProcessKeyDownEvent` · `ProcessKeyCharEvent` · `ProcessMouseMoveEvent` · `OnControllerButtonPressed` · `OnMotionDetected` 가 모두 public 이다. 터치는 창 인자가 없어도 된다
- 가짜 커서는 `FSlateApplication::UsePlatformCursorForCursorUser` 와 `FSlateUser::SetCursorPosition` 으로 쓴다. 처음에 적은 `OverrideCursor` 는 protected 라 컴파일에서 막혔다(0단계)
- macOS Development 빌드의 기본 권한은 `Sandbox.Server` 라 포트를 열 수 있다. Shipping 은 `Sandbox.NoNet` 이다
- `ISaveGameSystem::GetSaveGameNames` 로 슬롯 목록을 얻는다
- `Apple_SDK.json` 은 Xcode 15.2~27.9 를 받는다
- EULA 1조. 엔진을 부르거나 링크한다는 이유만으로 우리 코드가 Modified Code 가 되지 않는다. SDK 소스는 MIT 그대로 둔다

## 단계

시간은 Claude 작업 기준 어림이고 사용자가 할 설치 · 로그인은 뺐다. 0단계에서 잰 빌드 시간(아래 "0단계 결과")으로 고쳤다.

### P7-A. macOS (남은 1~7단계 3시간쯤)

| 단계 | 하는 일 | 확인 | 시간 |
|---|---|---|---|
| 0 | 작은 플러그인으로 여섯 가지를 본다 | 아래 "0단계 결과" | 끝(20분) |
| 1 | Server · ping · `instrument` · caps 테스트 | `npm test` 통과. `open --pc` 가 "unreal 5.9.0" 을 보인다 | 15분 |
| 2 | 표준 화면 `sample-unreal/` · conform `UNREAL` 표 · `tools/unreal/check.sh` | 샘플이 빌드되고 화면이 다 나오며 Error 로그가 없다. conform 은 `open` 이 `tree` 를 써서 3단계부터 돈다 | 20분 |
| 3 | 트리 · 찾기 · 선택자 · 화면 자리 · visible · layout | `tools/unreal/check.sh` 로 conform 이 끝까지 돈다. tree · find · 선택자 · rect · 영구 id 줄 통과 | 25분 |
| 4 | 칸 읽기 · 쓰기 · 호출 · static · members · search · watch · texts | conform 의 get · set · call · 칸 경로 · L1 · L2 · L3 · L5 줄 | 30분 |
| 5 | 입력 전부 | conform 의 type · click · drag 와 C 줄 | 40분 |
| 6 | 레벨 · 시간 배율 · 저장 값 · 로그 · 알림 · 스크린샷 | conform 의 나머지 A · D 줄 | 25분 |
| 7 | 패키징한 앱 · 클라이언트 둘 · relay · 드라이버 · README · 판 · PR | 아래 "끝 기준" | 35분 |

3~6단계는 패키징하지 않고 `UnrealEditor -game` 으로 띄워 확인한다. 패키징은 0단계와 7단계에서만 한다.

### P7-B. Android (1시간 30분쯤)

- Android Studio 와 SDK 36 · NDK r27c 설치, 라이선스 동의(사용자)
- arm64 Development APK → USB 폰 → conform. 화면 키보드가 뜨는 `type` 과 일시정지 알림을 본다
- 끝 기준은 USB 폰에서 실패 0

### P7-C. Windows · 러너 (기다림)

UE 를 깐 Windows PC 가 정해지면 계획을 쓴다. 그때 먼저 볼 것은 `close` 다. Windows 로 패키징하면 맨 위 `<게임>.exe` 는 `Binaries/Win64` 의 진짜 게임을 띄우는 껍데기라, 우리가 띄운 프로세스를 꺼도 게임이 남을 수 있다.

## 0단계 결과 (2026-12-23 · 이 맥 · M6 · macOS 27.3 · Xcode 27.3 · UE 5.9.0)

| 물은 것 | 결과 |
|---|---|
| C++ 플러그인이 든 게임이 `.app` 까지 구워지나 | 된다. 5.8.3 까지 깨지던 마무리 단계도 통과했다 |
| 패키징한 앱이 `127.0.0.1:13100` 을 여나 | 된다. 켠 뒤 3~5초 |
| 창이 뒤에 있을 때 입력이 닿나 | 터치 · 키 · 글자 · hover 다 된다. 터치만 창을 앞으로 꺼낸다 |
| 가짜 커서의 hover 가 남나 | 된다. 첫 이동은 한 번 더 옮겨야 한다. 커서를 바꾸는 방법은 처음 적은 것과 다르다(설계 7) |
| 패키징한 앱에서 에디터 라벨이 읽히나 | 된다. 한글 라벨도 그대로다. 실행 중 만든 것은 `StaticMeshActor_2147482362` 처럼 나온다 |
| Blueprint 만 쓴 프로젝트에 instrument 한 뒤 구워지나 | 된다. 엔진이 임시 C++ 타깃을 만든다 |

걸린 시간. C++ 증분 빌드 5초, 에디터 실행 첫 회 3분 45초 · 그다음 10초, `-game` 실행 6초, 패키징 첫 회 287초 · 그다음 97초.

## 맞출 수 없는 줄 (미실행 11)

- TMP · UI Toolkit 줄 다섯. Unity 에만 있는 UI 다
- 가상 패드 줄 다섯. Unreal 은 콘솔별 패드 흉내를 뒤로 미룬다. `JoystickButton*` 키는 된다
- 일시정지 줄 하나. PC 는 앱을 뒤로 보낼 방법이 없다(Unity PC 와 같다)

## 끝 기준 (P7-A)

- 이 맥에서 패키징한 macOS 앱의 conform 이 "통과 56 · 실패 0 · 미실행 11". Godot(55)보다 하나 많은 것은 `visible` 줄이다
- 둘째 클라이언트(`--port 13102`)와 relay 로도 같은 결과
- Blueprint 만 쓴 프로젝트 하나에 instrument → 패키징 → `open --pc` → `tree`
- `npm test` 통과, README 지원 표 · "Unreal 에 넣기" 절, Unity · Godot CI 회귀 없음

## 위험

- **UE6** — Epic 은 2026-11 에 UE6 에서 Blueprint 와 Actor 체계를 빼고 Verse · Scene Graph 로 간다고 밝혔다. 이 SDK 는 UE5 게임용이고 UE6 는 새로 만들어야 한다. UE5 는 수정 업데이트가 이어진다
- **reflection 한계** — `UPROPERTY` · `UFUNCTION` 이 아닌 C++ 멤버는 못 읽고 못 부른다. AltTester 와 같다
- **Slate 로만 그린 UI** — UMG 를 쓰지 않은 화면은 트리와 찾기에 안 나온다. 스크린샷과 좌표 `tap` 만 된다. 그런 게임이 오면 더한다
- **큰 맵** — 샘플에 Actor 2만 개를 띄워 쟀다(이 맥 M6, 2026-12-23). 평소 프레임은 8.3ms 그대로이고 `texts` · `watch` 를 켜도 같다. 명령이 도는 프레임만 길어진다. `find` 8~12ms, `tree` 34ms(답 901KB) 다. 게임 클래스 Actor 2만 개에서 `search` 15ms, 2만 개를 다 찾는 `find-all` 은 0.1초다(`edges.mjs` 가 잰다). 컴포넌트가 많은 실제 게임은 더 걸리므로 첫 게임에서 다시 잰다
- **엔진 에러 로그** — 빈 프로젝트도 켤 때 엔진이 Error 를 둘 남긴다(`LogEnhancedInput` 의 `AppendTagsToInputMode` · `RemoveTagsFromInputMode`, 플레이어 입력 객체가 생기기 전). conform 의 "errors 가 비었다" 줄이 깨지므로 샘플은 `bEnableInputModeFiltering=False` 로 끈다. 2단계에서 확인한다
- **창 크기** — 이 맥 내장 화면은 쓸 수 있는 높이가 863pt 다. 샘플 창은 540×800 안에서 겹치지 않게 배치한다. Godot 샘플(540×960)은 내장 화면에서 잘려 conform 한 줄이 실패한다
