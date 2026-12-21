// 라이브러리 입구 — test_platform kit 이 CLI 를 띄우지 않고 같은 드라이버 · 연결 길(팜 · USB · PC · iPhone)을 쓴다
export { Game, settled, WAIT, type Found, type GameErrors, type LayoutProblem, type Node, type PingReply, type PrefType, type Scenes, type TreeReply, type WaitOptions } from './game.js';
// Game 메서드가 받고 돌려주는 나머지 타입 — kit 이 같은 형태를 다시 적지 않고 가져다 쓴다
export type { At, ClickOptions, FindOptions, GameChange, GameChanges, GameEvent, GameEvents, GameFound, GameLog, GameLogs, GameSearch, GameText, GameTexts, Member, Members, PadReply, PadType, PointerAction, PressOptions } from './game.js';
export { launch, stop } from './launch.js';
export { isPc, pcInstall, pcLaunch, pcStop, pcUiCheckOff, pcUiCheckOn } from './vision.js';
export { farmLink, iosLink, linkTo, relayLink, tcpLink, usbLink, GAME_PORT, type Command, type Link, type Reply } from './link.js';
export { flatten, snapshot, type Entry } from './snapshot.js';
