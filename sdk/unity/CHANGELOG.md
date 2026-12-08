# 바뀐 것

## 0.20.0

- `tree` 노드마다 `visible` 을 싣는다. 켜졌어도 CanvasGroup 투명도를 곱해 0.01 이하 · 그리는 Canvas 가 꺼짐 · 화면과 안 겹침 · 크기 0 이면 `false` 다. 다른 칸은 그대로다.
