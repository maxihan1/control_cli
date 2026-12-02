// watch 로 등록한 칸(get · static-get 과 같은 주소)을 매 프레임 읽어 바뀔 때마다 번호를 붙여 들고 있다가 changes 명령에 돌려준다
using System;
using System.Collections.Generic;

namespace ControlCli
{
    internal static class Watches
    {
        private sealed class Watch
        {
            public string Target, Prop, Value;
            public Item Item;
        }

        // Props 의 읽기 답 꼴 — 값만 떼어 견주고 적는다.
        private const string Ok = "{\"ok\":true,\"value\":";
        private static readonly Feed Items = new Feed("changes", 500);
        private static readonly List<Watch> All = new List<Watch>();

        public static string Since(long since) => Items.Since(since);

        // target 이 비면 static 주소다. 처음 읽기가 실패하면 등록하지 않고 그 실패를 준다 — 틀린 이름을 바로 안다.
        public static string Add(string target, string prop)
        {
            var w = new Watch { Target = target ?? "", Prop = prop };
            var reply = Read(w);
            if (!reply.StartsWith(Ok, StringComparison.Ordinal) || All.Exists(x => x.Target == w.Target && x.Prop == w.Prop)) return reply;
            w.Value = ValueOf(reply);
            All.Add(w);
            return reply;
        }

        // ControlServer.LateUpdate 가 부른다 — 게임이 Update 에서 바꾼 값을 그 프레임에 본다. 읽히지 않는 프레임은 건너뛰고 앞 값을 둔다.
        public static void Tick()
        {
            foreach (var w in All)
            {
                var reply = Read(w);
                if (!reply.StartsWith(Ok, StringComparison.Ordinal)) continue;
                var value = ValueOf(reply);
                if (value == w.Value) continue;
                Items.Add(",\"occurredAt\":" + Json.Str(Feed.Stamp(DateTime.UtcNow)) + (w.Target.Length > 0 ? ",\"target\":" + Json.Str(w.Target) : "")
                    + ",\"prop\":" + Json.Str(w.Prop) + ",\"value\":" + value + ",\"before\":" + w.Value);
                w.Value = value;
            }
        }

        // 등록 때 찾은 것을 계속 읽는다. 없어지면(Destroy — 다시 만든 플레이어) 주소로 다시 찾는다.
        // ponytail: 없는 동안은 매 프레임 주소로 찾는다 — 오래 없는 칸이 많아 무거우면 1초마다로 줄인다.
        private static string Read(Watch w)
        {
            if (w.Target.Length == 0) return Props.GetStatic(w.Prop);
            if (!w.Item.Exists)
            {
                w.Item = Tree.Find(w.Target, out var problem);
                if (!w.Item.Exists) return "{\"ok\":false,\"error\":" + Json.Str(problem) + "}";
            }
#if CONTROL_CLI_UITK
            if (w.Item.Ve != null) return Props.GetOn(w.Item.Ve, w.Prop);
#endif
            return Props.Get(w.Item.Go, w.Prop);
        }

        private static string ValueOf(string reply) => reply.Substring(Ok.Length, reply.Length - Ok.Length - 1);
    }
}
