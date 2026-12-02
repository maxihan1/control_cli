# 값으로 칸을 찾는다 — 켜진 노드의 스크립트 변수 중 값이 같은 것을 후보로 들고, 다음 값으로 다시 읽어 좁힌다(이름 난독화 대안)
extends RefCounted

const Nodes := preload("nodes.gd")
const Props := preload("props.gd")

const DEPTH := 4
const ELEMENTS := 100
const CAP := 10000
const SHOWN := 100

# 후보 — {node, target, prop, value}. null 이면 처음 검색 전이다.
static var _hits = null

# value 는 get 이 주는 형태의 글자 — 숫자면 숫자 칸, 아니면 글자 칸과 견준다.
static func run(value: String, next: bool) -> Dictionary:
	if value == "":
		return Props.fail("search 에 value 가 필요합니다")
	if next:
		if _hits == null:
			return Props.fail("먼저 next 없이 search 로 처음 검색합니다")
		var kept := []
		for h in _hits:
			if not is_instance_valid(h["node"]):
				continue
			var r := Props.get_prop(h["node"], h["prop"])
			if r["ok"] and _same(r["value"], value):
				h["value"] = r["value"]
				kept.append(h)
		_hits = kept
		return _reply(false)
	_hits = []
	_walk(Nodes.roots(false), [], value)
	return _reply(_hits.size() >= CAP)

# find 와 같은 뿌리(열린 장면 · autoload)부터 켜진 노드의 스크립트 변수를 본다. 엔진 칸(Label.text)은 보지 않는다.
static func _walk(level: Array, trail: Array, want: String) -> void:
	for n in level:
		var t: Array = trail + [n]
		var s: Script = n.get_script()
		if s != null:
			var name := Nodes.script_name(s)
			for p in s.get_script_property_list():
				if p["usage"] & PROPERTY_USAGE_SCRIPT_VARIABLE:
					_see(n.get(p["name"]), t, "%s.%s" % [name, p["name"]], want, 0)
		_walk(Nodes.children(n, false), t, want)

# 같은 값은 후보로, 사전 · 배열 · 스크립트 객체는 DEPTH 단까지 내려간다. 다른 노드는 따로 훑는다.
static func _see(v, trail: Array, prop: String, want: String, depth: int) -> void:
	if _hits.size() >= CAP:
		return
	match typeof(v):
		TYPE_INT, TYPE_FLOAT, TYPE_STRING, TYPE_STRING_NAME:
			if _same(v, want):
				_hits.append({"node": trail[-1], "target": Nodes.path_of(trail, false), "prop": prop, "value": Props.plain(v)})
			return
	if depth >= DEPTH:
		return
	if v is Dictionary:
		var i := 0
		for k in v:
			if i >= ELEMENTS:
				break
			i += 1
			if k is int:
				_see(v[k], trail, "%s[%d]" % [prop, k], want, depth + 1)
			elif (k is String or k is StringName) and not ("\"" in String(k) or "." in String(k) or "]" in String(k)):
				_see(v[k], trail, "%s[\"%s\"]" % [prop, String(k)], want, depth + 1)
	elif typeof(v) >= TYPE_ARRAY:
		for i in mini(v.size(), ELEMENTS):
			_see(v[i], trail, "%s[%d]" % [prop, i], want, depth + 1)
	elif v is Object and is_instance_valid(v) and not (v is Node) and v.get_script() != null:
		for p in v.get_script().get_script_property_list():
			if p["usage"] & PROPERTY_USAGE_SCRIPT_VARIABLE:
				_see(v.get(p["name"]), trail, "%s.%s" % [prop, p["name"]], want, depth + 1)

static func _same(v, want: String) -> bool:
	match typeof(v):
		TYPE_INT, TYPE_FLOAT:
			return want.is_valid_float() and float(v) == want.to_float()
		TYPE_STRING, TYPE_STRING_NAME:
			return String(v) == want
	return false

static func _reply(capped: bool) -> Dictionary:
	var found := []
	for h in _hits.slice(0, SHOWN):
		found.append({"target": h["target"], "prop": h["prop"], "value": h["value"]})
	var d := {"ok": true, "count": _hits.size(), "found": found}
	if capped:
		d["capped"] = true
	return d
