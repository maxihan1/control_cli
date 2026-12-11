# 바뀐 것

## 0.21.0

- 가상 패드를 4개까지 만든다. `pad` 의 `pad`(1~4)가 그 번호 패드를 만들거나 바꾸고, `key` · `key-down` · `key-up` 의 `pad` 가 패드 키(`Pad.<이름>` · `JoystickButton*`)를 그 번호 패드로 보낸다. 2~4번 패드 키는 `Joystick<n>Button*` 이라 옛 Input `GetKey` 도 그 이름으로 맞는다. `pad` 답에 만든 패드 전부(`pads`)가 실린다. caps 기능 `multipad`.

## 0.20.0

- `tree` 노드마다 `visible` 을 싣는다. 켜졌어도 CanvasGroup 투명도를 곱해 0.01 이하 · 그리는 Canvas 가 꺼짐 · 화면과 안 겹침 · 크기 0 이면 `false` 다. 다른 칸은 그대로다.
