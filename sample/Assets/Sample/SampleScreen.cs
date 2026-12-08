// 샘플 화면을 코드로 만든다 — 장면 YAML 없이 Unity 판마다 같은 화면. 왼쪽 칸은 uGUI(글자 · 입력칸 · 버튼 · 끌기 슬롯), 오른쪽 칸은 TextMeshPro
using UnityEngine;
using UnityEngine.EventSystems;
using UnityEngine.SceneManagement;
using UnityEngine.UI;
#if SAMPLE_TMP
using TMPro;
#endif

namespace Sample
{
    public static class SampleScreen
    {
        private const float Left = -270, Right = 270;
        private static readonly DefaultControls.Resources Look = new DefaultControls.Resources();

        // 장면이 열릴 때마다 채운다 — conform 이 한 장면 열기로 Second 에 갔다 Sample 로 돌아오면 표준 화면을 다시 만든다. 첫 장면의 sceneLoaded 도 받으려고 장면을 열기 전에 건다.
        [RuntimeInitializeOnLoadMethod(RuntimeInitializeLoadType.BeforeSceneLoad)]
        private static void Watch() => SceneManager.sceneLoaded += (scene, mode) =>
        {
            if (scene.name == "Sample")
            {
                // 새 오브젝트는 지금 장면에 생긴다.
                SceneManager.SetActiveScene(scene);
                Build();
            }
            // 더해 열면 지금 장면이 Sample 그대로라 표시를 Second 로 옮긴다 — scene-unload 하면 같이 사라진다.
            else if (scene.name == "Second")
            {
                SceneManager.MoveGameObjectToScene(new GameObject("SecondMarker"), scene);
                // 한 장면으로 열면 EventSystem 이 없다 — UI Toolkit 이 입력을 스스로 읽는 길(SDK 의 UI Toolkit 직접)을 conform C 가 본다.
                if (mode == LoadSceneMode.Single) SampleUitk.BuildSecond();
            }
        };

        private static void Build()
        {
            // Input System 을 켠 게임은 그 UI 입력 모듈을 쓴다 — SDK 의 Touchscreen 이벤트 길을 본다.
#if SAMPLE_INPUTSYSTEM && ENABLE_INPUT_SYSTEM
            new GameObject("EventSystem", typeof(EventSystem), typeof(UnityEngine.InputSystem.UI.InputSystemUIInputModule));
#else
            new GameObject("EventSystem", typeof(EventSystem), typeof(StandaloneInputModule));
#endif
            new GameObject("Main Camera", typeof(Camera)) { tag = "MainCamera" }.transform.position = new Vector3(0, 0, -10);
            var cube = GameObject.CreatePrimitive(PrimitiveType.Cube);
            cube.name = "WorldCube";
            cube.transform.position = new Vector3(0, -2.5f, 0);
            // conform B — 내장 태그 · 레이어(프로젝트 설정 없이)로 선택자를 본다.
            cube.tag = "Player";
            cube.layer = 4; // Water
            // 화면을 덮지 않게 끈 옆 카메라 — camera 칸이 Camera.main 과 다른 자리를 셈하는지. 세로 화면 반 폭(거리 10 에서 약 2.6)보다 덜 비켜 큐브가 시야 안이다.
            var side = new GameObject("SideCamera", typeof(Camera));
            side.GetComponent<Camera>().enabled = false;
            side.transform.position = new Vector3(1.5f, 0, -10);

            var canvas = new GameObject("SampleCanvas", typeof(Canvas), typeof(CanvasScaler), typeof(GraphicRaycaster));
            canvas.GetComponent<Canvas>().renderMode = RenderMode.ScreenSpaceOverlay;
            var scaler = canvas.GetComponent<CanvasScaler>();
            scaler.uiScaleMode = CanvasScaler.ScaleMode.ScaleWithScreenSize;
            scaler.referenceResolution = new Vector2(1080, 1920);
            var root = canvas.transform;

            // uGUI — 아이디 칸은 영숫자 8자라 「qa_user01!」은 「qauser01」로 걸러진다.
            var status = Label(root, "StatusText", Left, 0);
            var id = Field(root, "IdInput", Left, 1, 8, InputField.ContentType.Alphanumeric);
            Field(root, "PasswordInput", Left, 2, 16, InputField.ContentType.Password);
            var presses = 0;
            Place(DefaultControls.CreateButton(Look), root, "LoginButton", Left, 3).GetComponent<Button>().onClick.AddListener(() => status.text = "login " + id.text + " " + ++presses);

            // 끌기 — Bag/Slot[0] 의 Item 을 다른 칸으로 옮긴다.
            var bag = Place(new GameObject("Bag", typeof(RectTransform), typeof(HorizontalLayoutGroup)), root, "Bag", Left, 4).transform;
            for (var i = 0; i < 4; i++) DefaultControls.CreateImage(Look).transform.SetParent(bag, false);
            foreach (Transform slot in bag) slot.name = "Slot";
            var item = DefaultControls.CreateImage(Look);
            item.name = "Item";
            item.GetComponent<Image>().color = Color.yellow;
            ((RectTransform)item.transform).sizeDelta = new Vector2(60, 60);
            item.AddComponent<DragItem>();
            item.transform.SetParent(bag.GetChild(0), false);

            canvas.AddComponent<TouchProbe>().Output = Label(root, "TouchText", Left, 5);
            // 꺼진 글자 — inactive 로만 찾는다.
            var hidden = Label(root, "HiddenText", Right, 5);
            hidden.text = "hidden";
            hidden.gameObject.SetActive(false);
            // 켜졌지만 안 보이는 창 — tree 의 visible:false(투명도 0 · 화면 밖). 그림이 없어 누름을 가리지 않는다.
            var faded = new GameObject("FadedPanel", typeof(RectTransform), typeof(CanvasGroup));
            faded.transform.SetParent(root, false);
            faded.GetComponent<CanvasGroup>().alpha = 0;
            var away = new GameObject("AwayPanel", typeof(RectTransform));
            away.transform.SetParent(root, false);
            ((RectTransform)away.transform).anchoredPosition = new Vector2(5000, 0);
            // C — 입력 탐침(손가락 · 키 · 축 · 단추 · 기울기)과 Pointer 칸 · 세로 목록.
            var input = Label(root, "InputText", Left, 6);
            input.fontSize = 28;
            // 지금 패드 — layout · 확인/취소 글자 · 누른 버튼 · 십자키 · 스틱 · 방아쇠(conform C pad 줄). 긴 줄이라 글자를 줄인다.
            var pad = Label(root, "PadText", Left, 7);
            pad.fontSize = 22;
            pad.raycastTarget = false;
            // 일곱째 줄 자리는 아래 붙인 UI Toolkit 패널이 덮는다 — InputText 바로 밑으로 올린다.
            ((RectTransform)pad.transform).anchoredPosition += new Vector2(0, 110);
            var probe = canvas.AddComponent<InputProbe>();
            probe.Output = input;
            probe.Pad = pad;
            var pointerText = Label(root, "PointerText", Right, 4);
            pointerText.fontSize = 28;
            var holdBox = Place(DefaultControls.CreateImage(Look), root, "HoldBox", Right, 4);
            holdBox.GetComponent<Image>().color = new Color(0.6f, 0.8f, 1f);
            holdBox.AddComponent<PointerBox>().Output = pointerText;
            Half((RectTransform)holdBox.transform, -1);
            Half((RectTransform)pointerText.transform, 1);
            BuildList(root);
#if SAMPLE_TMP
            BuildTmp(root);
#endif
            SampleUitk.Build();
        }

#if SAMPLE_TMP
        // TMP — uGUI 칸과 같은 규칙을 걸어 같은 글자를 넣으면 같은 결과가 나와야 한다.
        private static void BuildTmp(Transform root)
        {
            var look = new TMP_DefaultControls.Resources();
            var status = Place(TMP_DefaultControls.CreateText(look), root, "TmpStatusText", Right, 0).GetComponent<TMP_Text>();
            status.text = "";
            status.fontSize = 48;
            var id = TmpField(look, root, "TmpIdInput", 1, 8, TMP_InputField.ContentType.Alphanumeric);
            TmpField(look, root, "TmpPasswordInput", 2, 16, TMP_InputField.ContentType.Password);
            var presses = 0;
            var button = Place(TMP_DefaultControls.CreateButton(look), root, "TmpLoginButton", Right, 3);
            button.GetComponentInChildren<TMP_Text>().text = "TMP Login";
            button.GetComponent<Button>().onClick.AddListener(() => status.text = "tmp login " + id.text + " " + ++presses);
        }

        private static TMP_InputField TmpField(TMP_DefaultControls.Resources look, Transform root, string name, int row, int limit, TMP_InputField.ContentType type)
        {
            var field = Place(TMP_DefaultControls.CreateInputField(look), root, name, Right, row).GetComponent<TMP_InputField>();
            field.characterLimit = limit;
            field.contentType = type;
            field.textComponent.fontSize = 48;
            var placeholder = (TMP_Text)field.placeholder;
            placeholder.text = name;
            placeholder.fontSize = 48;
            return field;
        }
#endif

        // x 칸 · 위에서부터 row 번째 줄에 둔다(1080×1920 기준 칸 넓이 500 · 한 줄 200).
        private static GameObject Place(GameObject go, Transform parent, string name, float x, int row)
        {
            go.name = name;
            var rect = (RectTransform)go.transform;
            rect.SetParent(parent, false);
            rect.anchorMin = rect.anchorMax = rect.pivot = new Vector2(0.5f, 1f);
            rect.anchoredPosition = new Vector2(x, -100 - row * 200);
            rect.sizeDelta = new Vector2(500, 140);
            return go;
        }

        // 한 칸(넓이 500)의 반 — side -1 왼쪽 · 1 오른쪽
        private static void Half(RectTransform rect, int side)
        {
            rect.sizeDelta = new Vector2(240, rect.sizeDelta.y);
            rect.anchoredPosition += new Vector2(side * 130, 0);
        }

        // 세로 목록 — swipe · scroll 이 ScrollRect 를 움직이는지. 바퀴 한 칸이 30 픽셀.
        private static void BuildList(Transform root)
        {
            var list = Place(new GameObject("ScrollList", typeof(RectTransform), typeof(Image), typeof(RectMask2D), typeof(ScrollRect)), root, "ScrollList", Right, 6);
            var content = new GameObject("Content", typeof(RectTransform), typeof(VerticalLayoutGroup)).GetComponent<RectTransform>();
            content.SetParent(list.transform, false);
            content.anchorMin = new Vector2(0, 1);
            content.anchorMax = Vector2.one;
            content.pivot = new Vector2(0.5f, 1);
            content.sizeDelta = new Vector2(0, 1000);
            var layout = content.GetComponent<VerticalLayoutGroup>();
            layout.childControlHeight = layout.childForceExpandHeight = true;
            for (var i = 0; i < 10; i++)
            {
                var row = DefaultControls.CreateText(Look).GetComponent<Text>();
                row.text = "row " + i;
                row.fontSize = 40;
                row.transform.SetParent(content, false);
            }
            var scroll = list.GetComponent<ScrollRect>();
            scroll.content = content;
            scroll.horizontal = false;
            scroll.scrollSensitivity = 30;
        }

        private static Text Label(Transform parent, string name, float x, int row)
        {
            var label = Place(DefaultControls.CreateText(Look), parent, name, x, row).GetComponent<Text>();
            label.text = "";
            label.fontSize = 48;
            label.alignment = TextAnchor.MiddleCenter;
            return label;
        }

        private static InputField Field(Transform parent, string name, float x, int row, int limit, InputField.ContentType type)
        {
            var field = Place(DefaultControls.CreateInputField(Look), parent, name, x, row).GetComponent<InputField>();
            field.characterLimit = limit;
            field.contentType = type;
            field.textComponent.fontSize = 48;
            var placeholder = (Text)field.placeholder;
            placeholder.text = name;
            placeholder.fontSize = 48;
            return field;
        }
    }
}
