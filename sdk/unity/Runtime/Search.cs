// 값으로 칸을 찾는다 — 게임 스크립트 · static 칸 중 값이 같은 것을 후보로 들고, 다음 값으로 다시 읽어 좁힌다(이름 난독화 대안)
using System;
using System.Collections;
using System.Collections.Generic;
using System.Globalization;
using System.Reflection;
using UnityEngine;

namespace ControlCli
{
    internal static class Search
    {
        private sealed class Hit
        {
            public Component Owner; // null 이면 static
            public string Target, Prop, Value;
        }

        private const int Depth = 4, Elements = 100, Cap = 10000, Shown = 100;
        private const BindingFlags Instance = BindingFlags.Instance | BindingFlags.Public | BindingFlags.NonPublic | BindingFlags.DeclaredOnly;
        private const BindingFlags Static = BindingFlags.Static | BindingFlags.Public | BindingFlags.NonPublic | BindingFlags.DeclaredOnly;
        private const string Ok = "{\"ok\":true,\"value\":";
        private static List<Hit> _hits;

        // value 는 get 이 주는 형태의 글자 — 숫자면 숫자 칸, 아니면 글자 칸(열거 이름 포함)과 견준다.
        public static string Run(string value, bool next)
        {
            if (string.IsNullOrEmpty(value)) return Fail("search 에 value 가 필요합니다");
            var number = double.TryParse(value, NumberStyles.Float, CultureInfo.InvariantCulture, out var d) ? Props.Value(d) : null;
            var text = Json.Str(value);
            if (next)
            {
                if (_hits == null) return Fail("먼저 next 없이 search 로 처음 검색합니다");
                var kept = new List<Hit>();
                foreach (var h in _hits)
                {
                    if (h.Target != null && h.Owner == null) continue; // Destroy 됨
                    var reply = h.Owner == null ? Props.GetStatic(h.Prop) : Props.Get(h.Owner.gameObject, h.Prop);
                    if (!reply.StartsWith(Ok, StringComparison.Ordinal)) continue;
                    h.Value = reply.Substring(Ok.Length, reply.Length - Ok.Length - 1);
                    if (h.Value == number || h.Value == text) kept.Add(h);
                }
                _hits = kept;
                return Reply(false);
            }
            _hits = new List<Hit>();
            var paths = new Dictionary<GameObject, string>();
            foreach (var c in UnityEngine.Object.FindObjectsOfType<MonoBehaviour>())
            {
                if (!Game(c.GetType())) continue;
                if (!paths.TryGetValue(c.gameObject, out var path)) paths[c.gameObject] = path = Tree.PathOf(c.transform) ?? "";
                if (path.Length > 0) Fields(c, c.GetType(), Instance, c, path, c.GetType().Name, number, text, 0);
            }
            foreach (var a in AppDomain.CurrentDomain.GetAssemblies())
            {
                if (!Game(a)) continue;
                Type[] types;
                try { types = a.GetTypes(); }
                catch (ReflectionTypeLoadException e) { types = e.Types; }
                foreach (var t in types)
                    if (t != null && !t.ContainsGenericParameters && t.Name.IndexOf('<') < 0) Fields(null, t, Static, null, null, t.FullName, number, text, 0);
            }
            return Reply(_hits.Count >= Cap);
        }

        // owner 의 칸을 하나씩 — 같은 값은 후보로, 게임 타입 객체 · 목록 · 사전은 Depth 단까지 내려간다.
        // ponytail: static 칸을 읽으면 아직 안 돈 static 생성자가 돈다 — 문제가 되면 static 은 이미 쓴 타입만 보게 줄인다.
        private static void Fields(object owner, Type type, BindingFlags flags, Component root, string target, string prop, string number, string text, int depth)
        {
            for (var t = type; t != null && Game(t); t = t.BaseType)
                foreach (var f in t.GetFields(flags))
                {
                    if (f.IsLiteral || _hits.Count >= Cap) continue;
                    var name = f.Name;
                    // 자동 속성의 숨은 필드 <Gold>k__BackingField 는 속성 Gold 로 읽힌다. 다른 컴파일러 이름은 뺀다.
                    if (name.IndexOf('<') >= 0)
                    {
                        if (!name.EndsWith(">k__BackingField", StringComparison.Ordinal)) continue;
                        name = name.Substring(1, name.IndexOf('>') - 1);
                    }
                    object v;
                    try { v = f.GetValue(owner); }
                    catch (Exception) { continue; }
                    See(v, root, target, prop + "." + name, number, text, depth);
                }
        }

        private static void See(object v, Component root, string target, string prop, string number, string text, int depth)
        {
            // 다른 컴포넌트는 따로 훑는다. 데이터 묶음(ScriptableObject)은 칸을 따라 내려간다.
            if (v == null || v is bool || v is Delegate || v is UnityEngine.Object u && (u == null || !(u is ScriptableObject))) return;
            if (v is string || v is Enum || v.GetType().IsPrimitive || v is decimal)
            {
                var json = Props.Value(v);
                if (json == number || json == text) _hits.Add(new Hit { Owner = root, Target = target, Prop = prop, Value = json });
                return;
            }
            if (depth >= Depth) return;
            if (v is IDictionary dict)
            {
                var n = 0;
                foreach (DictionaryEntry e in dict)
                {
                    if (n++ >= Elements) break;
                    var key = e.Key is string || e.Key is Enum ? e.Key.ToString() : null;
                    if (key != null && key.IndexOfAny(new[] { '"', '.', ']' }) < 0) See(e.Value, root, target, prop + "[\"" + key + "\"]", number, text, depth + 1);
                    else if (e.Key is int || e.Key is long || e.Key is short || e.Key is byte) See(e.Value, root, target, prop + "[" + Convert.ToString(e.Key, CultureInfo.InvariantCulture) + "]", number, text, depth + 1);
                }
            }
            else if (v is IList list)
                for (var i = 0; i < list.Count && i < Elements; i++) See(list[i], root, target, prop + "[" + i + "]", number, text, depth + 1);
            else if (Game(v.GetType())) Fields(v, v.GetType(), Instance, root, target, prop, number, text, depth + 1);
        }

        private static readonly string[] NotGame = { "System", "mscorlib", "netstandard", "Mono.", "Unity", "Microsoft", "ControlCli" };

        private static bool Game(Type t) => Game(t.Assembly);

        private static bool Game(Assembly a)
        {
            var name = a.GetName().Name;
            foreach (var p in NotGame)
                if (name.StartsWith(p, StringComparison.Ordinal)) return false;
            return true;
        }

        private static string Reply(bool capped)
        {
            var sb = new System.Text.StringBuilder("{\"ok\":true,\"count\":").Append(_hits.Count).Append(",\"found\":[");
            for (var i = 0; i < _hits.Count && i < Shown; i++)
            {
                var h = _hits[i];
                if (i > 0) sb.Append(',');
                sb.Append('{');
                if (h.Target != null) sb.Append("\"target\":").Append(Json.Str(h.Target)).Append(',');
                sb.Append("\"prop\":").Append(Json.Str(h.Prop)).Append(",\"value\":").Append(h.Value).Append('}');
            }
            sb.Append(']');
            if (capped) sb.Append(",\"capped\":true");
            return sb.Append('}').ToString();
        }

        private static string Fail(string message) => "{\"ok\":false,\"error\":" + Json.Str(message) + "}";
    }
}
