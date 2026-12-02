// 화면 글자(uGUI Text · TMP_Text · UI Toolkit 글자 요소)를 매 프레임 훑어 새로 뜨거나 바뀐 글자에 번호를 붙여 들고 있다가 texts 명령에 돌려준다
using System;
using System.Collections.Generic;
using UnityEngine.UI;
#if CONTROL_CLI_UITK
using UnityEngine.UIElements;
#endif

namespace ControlCli
{
    internal static class ScreenTexts
    {
        private static readonly Feed Items = new Feed("texts", 500);
        // 지난 훑기에 떠 있던 글자 — 글자를 든 것(GameObject · 요소) → 글자. null 이면 아직 훑지 않는다.
        private static Dictionary<object, string> _shown;
        private static Dictionary<object, string> _next = new Dictionary<object, string>();

        // 처음 texts 를 받을 때부터 훑는다. 그때 떠 있던 글자는 기준으로만 두고 적지 않는다 — 안 쓰는 게임은 매 프레임 비용을 내지 않는다.
        public static string Since(long since)
        {
            if (_shown == null) Scan(false);
            return Items.Since(since);
        }

        // ControlServer.LateUpdate 가 부른다 — 게임이 Update 에서 바꾼 글자를 그 프레임에 본다.
        public static void Tick()
        {
            if (_shown != null) Scan(true);
        }

        // ponytail: 매 프레임 켜진 글자 컴포넌트를 다 찾는다 — 글자가 수천 개인 화면에서 무거우면 Canvas 단위로 바뀐 것만 보게 고친다.
        private static void Scan(bool record)
        {
            _next.Clear();
            foreach (var t in UnityEngine.Object.FindObjectsOfType<Text>())
                if (t.isActiveAndEnabled) See(new Item(t.gameObject), record);
#if CONTROL_CLI_TMP
            foreach (var t in UnityEngine.Object.FindObjectsOfType<TMPro.TMP_Text>())
                if (t.isActiveAndEnabled) See(new Item(t.gameObject), record);
#endif
#if CONTROL_CLI_UITK
            foreach (var doc in UnityEngine.Object.FindObjectsOfType<UIDocument>())
                if (doc.isActiveAndEnabled)
                    foreach (var c in Tree.ChildrenOf(new Item(doc.gameObject)))
                        if (c.Ve != null) Walk(c, record);
#endif
            var old = _shown ?? new Dictionary<object, string>();
            _shown = _next;
            _next = old;
        }

#if CONTROL_CLI_UITK
        // 컨트롤(버튼 · 입력칸) 속은 Tree.ChildrenOf 가 내려가지 않는다 — 비밀번호 칸 속 글자가 안 나간다.
        private static void Walk(Item item, bool record)
        {
            See(item, record);
            foreach (var c in Tree.ChildrenOf(item)) Walk(c, record);
        }
#endif

        // tree · find 와 같은 글자(Tree.TextOf — 비밀번호는 ***)를 본다. 지난 프레임에 없던 것이 뜨거나 글자가 바뀌면 적는다.
        private static void See(Item item, bool record)
        {
            var text = Tree.TextOf(item);
            if (string.IsNullOrEmpty(text)) return;
            _next[item.Key] = text;
            if (!record || (_shown.TryGetValue(item.Key, out var before) && before == text)) return;
            Items.Add(",\"occurredAt\":" + Json.Str(Feed.Stamp(DateTime.UtcNow)) + ",\"text\":" + Json.Str(Feed.Mask(text)) + ",\"path\":" + Json.Str(Tree.PathOf(item) ?? ""));
        }
    }
}
