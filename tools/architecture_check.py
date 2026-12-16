#!/usr/bin/env python3
"""Architecture check for Weaver based on CMake targets.

Modules are the CMake targets (read through the CMake File API). Headers are
assigned to the target that owns their .cpp (or the nearest sibling files).
The tool compares the real #include dependencies between targets with the
declared target_link_libraries, applies the layering rules of
tools/architecture_rules.json and reports cycles. Exit code is 1 when a rule
is violated or the number of cycles/undeclared dependencies grows over the
baseline.

Usage:
	python tools/architecture_check.py [--build-dir DIR] [--rules FILE]
		[--out build/architecture] [--compare previous.json] [--strict]
"""
import argparse
import fnmatch
import json
import re
import sys
from collections import Counter, defaultdict
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from dependency_graph import (HTML, INCLUDE_RE, ROOT, SOURCE_ROOTS, build_index,  # noqa: E402
							  collect_files, resolve, tarjan)

DEFAULT_BUILD = ROOT / "build" / "Windows" / "windows-pack-desktop"
SKIP_TARGETS = {"ALL_BUILD", "ZERO_CHECK"}


def load_targets(build_dir, config_name="Release"):
	reply = build_dir / ".cmake" / "api" / "v1" / "reply"
	index_file = sorted(reply.glob("codemodel-v2-*.json"))
	if not index_file:
		sys.exit(f"No CMake File API reply in {reply}. Create .cmake/api/v1/query/codemodel-v2 "
				 "and reconfigure.")
	model = json.loads(index_file[-1].read_text(encoding="utf-8"))
	config = next((c for c in model["configurations"] if c["name"] == config_name),
				  model["configurations"][0])
	raw, id_to_name = {}, {}
	for entry in config["targets"]:
		data = json.loads((reply / entry["jsonFile"]).read_text(encoding="utf-8"))
		id_to_name[data["id"]] = data["name"]
		raw[data["name"]] = data
	targets = {}
	for name, data in raw.items():
		if name in SKIP_TARGETS or data["type"] in ("UTILITY",):
			continue
		sources = [(ROOT / s["path"]).resolve() for s in data.get("sources", [])
				   if not s["path"].startswith("build/") and not Path(s["path"]).is_absolute()]
		deps = {id_to_name[d["id"]] for d in data.get("dependencies", [])
				if d["id"] in id_to_name}
		targets[name] = {
			"type": data["type"], "sources": sources,
			"declared": {d for d in deps if d not in SKIP_TARGETS},
		}
	return targets


def assign_files(files, targets):
	owner = {}
	for name, t in targets.items():
		for s in t["sources"]:
			if s in files:
				owner[s] = name
	src_root, inc_root = ROOT / "src", ROOT / "include"
	by_dir = defaultdict(Counter)
	direct = defaultdict(Counter)
	for path, name in list(owner.items()):
		direct[path.parent][name] += 1
		for parent in path.parents:
			by_dir[parent][name] += 1
	for path, base in files.items():
		if path in owner:
			continue
		rel = path.relative_to(base)
		for ext in (".cpp", ".cc"):
			twin = (src_root / rel).with_suffix(ext)
			if twin in owner:
				owner[path] = owner[twin]
				break
		else:
			for parent in rel.parents:
				if parent == Path("."):
					continue # la raiz no identifica un destino: adjudicarla al mas frecuente crea ciclos falsos
				key = (src_root / parent).resolve()
				counts = direct.get(key) or by_dir.get(key)
				if counts:
					owner[path] = counts.most_common(1)[0][0]
					break
	return owner


def transitive(graph, start):
	seen, todo = set(), list(graph.get(start, ()))
	while todo:
		n = todo.pop()
		if n not in seen:
			seen.add(n)
			todo.extend(graph.get(n, ()))
	return seen


def analyze(build_dir, rules, config_name="Release"):
	targets = load_targets(build_dir, config_name)
	files = collect_files()
	index = build_index(files)
	owner = assign_files(files, targets)
	rel = {p: p.relative_to(b).as_posix() for p, b in files.items()}
	# Las cabeceras sin .cpp gemelo pueden declarar su destino con {"assign_to": destino, "files": [...]}
	for rule in rules:
		target = rule.get("assign_to")
		if target in targets:
			for p, r in rel.items():
				if any(fnmatch.fnmatch(r, g) for g in rule["files"]):
					owner[p] = target
	unassigned = sorted(rel[p] for p in files if p not in owner)

	stats = {n: {"files": 0, "loc": 0, "external": set()} for n in targets}
	stats["(unassigned)"] = {"files": 0, "loc": 0, "external": set()}
	weights = defaultdict(int)
	file_edges = defaultdict(list)

	for path in files:
		mod = owner.get(path, "(unassigned)")
		text = path.read_text(encoding="utf-8", errors="ignore")
		stats[mod]["files"] += 1
		stats[mod]["loc"] += text.count("\n") + 1
		for kind, inc in INCLUDE_RE.findall(text):
			target = resolve(inc, path, index)
			if target is None:
				if kind == "<":
					stats[mod]["external"].add(inc.split("/")[0])
				continue
			tmod = owner.get(target, "(unassigned)")
			if tmod != mod:
				weights[(mod, tmod)] += 1
				file_edges[(mod, tmod)].append((rel[path], rel[target]))

	actual = defaultdict(set)
	for (a, b) in weights:
		actual[a].add(b)
	declared = {n: t["declared"] for n, t in targets.items()}

	undeclared, unused = [], []
	for a, bs in actual.items():
		for b in sorted(bs):
			if a in declared and b in declared.get(a, ()) | transitive(declared, a):
				continue
			if a in declared:
				undeclared.append({"from": a, "to": b, "includes": weights[(a, b)],
								   "example": file_edges[(a, b)][0]})
	for a, ds in declared.items():
		for d in sorted(ds):
			if d not in actual.get(a, ()) and d in targets and targets[d]["sources"]:
				unused.append({"from": a, "to": d})

	violations = check_rules(rules, owner, rel, file_edges)

	fan_in = defaultdict(int)
	for a, bs in actual.items():
		for b in bs:
			fan_in[b] += 1
	components = [c for c in tarjan(list(stats), actual) if len(c) > 1]
	cyclic = {m for c in components for m in c}

	nodes = []
	for name, d in sorted(stats.items()):
		if d["files"] == 0:
			continue
		fo = len(actual.get(name, ()))
		fi = fan_in[name]
		nodes.append({"id": name, "files": d["files"], "loc": d["loc"], "fan_in": fi,
					  "fan_out": fo, "instability": round(fo / (fo + fi), 2) if fo + fi else 0.0,
					  "cyclic": name in cyclic, "external": sorted(d["external"])})
	links = [{"source": a, "target": b, "weight": w} for (a, b), w in sorted(weights.items())]
	return {
		"nodes": nodes, "links": links,
		"cycles": [sorted(c) for c in components],
		"undeclared": undeclared, "unused_links": unused,
		"violations": violations, "unassigned": unassigned,
		"summary": {
			"targets": len(nodes), "files": sum(n["files"] for n in nodes),
			"target_edges": len(links),
			"cross_target_includes": sum(weights.values()),
			"targets_in_cycles": len(cyclic),
			"largest_cycle": max((len(c) for c in components), default=0),
			"undeclared_dependencies": len(undeclared),
			"unused_links": len(unused),
			"rule_violations": len(violations),
			"unassigned_files": len(unassigned),
		},
	}


def check_rules(rules, owner, rel, file_edges):
	"""Rules: {"name", "files": [glob...], "forbid_includes": [glob...]}.
	'files' selects sources by relative path; 'forbid_includes' are globs on the
	relative path of the included header (or 'target:<name>')."""
	violations = []
	return_all = _all_includes(owner, rel)
	for rule in rules:
		for src in sorted(rel[p] for p in rel):
			if not any(fnmatch.fnmatch(src, g) for g in rule["files"]):
				continue
			for dst, dst_target in return_all.get(src, ()):
				for pat in rule.get("forbid_includes", ()):
					hit = (dst_target == pat[7:]) if pat.startswith("target:") \
						else fnmatch.fnmatch(dst, pat)
					if hit:
						violations.append({"rule": rule["name"], "file": src, "includes": dst})
	return violations


_cache = {}


def _all_includes(owner, rel):
	if "all" in _cache:
		return _cache["all"]
	files = collect_files()
	index = build_index(files)
	result = defaultdict(list)
	for path in files:
		text = path.read_text(encoding="utf-8", errors="ignore")
		for kind, inc in INCLUDE_RE.findall(text):
			target = resolve(inc, path, index)
			if target is not None:
				result[rel[path]].append((rel[target], owner.get(target, "(unassigned)")))
	_cache["all"] = result
	return result


def report(result, previous, verbose):
	print("== Resumen ==")
	for k, v in result["summary"].items():
		delta = ""
		if previous and k in previous["summary"]:
			d = v - previous["summary"][k]
			delta = f"  ({d:+d})" if d else "  (=)"
		print(f"{k:26}{v}{delta}")
	print("\n== Destinos por acoplamiento ==")
	for n in sorted(result["nodes"], key=lambda n: -(n["fan_in"] + n["fan_out"])):
		print(f'in={n["fan_in"]:2} out={n["fan_out"]:2} files={n["files"]:3} loc={n["loc"]:6} '
			  f'{"CICLO " if n["cyclic"] else ""}{n["id"]}')
	for c in result["cycles"]:
		print(f"\nCiclo de {len(c)} destinos: {', '.join(c)}")
	if result["undeclared"]:
		print("\n== Dependencias reales no declaradas en CMake ==")
		for u in result["undeclared"][: (None if verbose else 15)]:
			print(f'{u["from"]} -> {u["to"]} ({u["includes"]} includes) p.ej. '
				  f'{u["example"][0]} -> {u["example"][1]}')
	if result["unused_links"]:
		print("\n== Enlaces CMake sin ningún include directo ==")
		for u in result["unused_links"]:
			print(f'{u["from"]} -> {u["to"]}')
	if result["violations"]:
		print("\n== Violaciones de reglas ==")
		for v in result["violations"][: (None if verbose else 40)]:
			print(f'[{v["rule"]}] {v["file"]} incluye {v["includes"]}')
	if result["unassigned"] and verbose:
		print("\n== Archivos sin destino ==")
		print("\n".join(result["unassigned"]))


def main():
	ap = argparse.ArgumentParser()
	ap.add_argument("--build-dir", default=str(DEFAULT_BUILD))
	ap.add_argument("--rules", default=str(ROOT / "tools" / "architecture_rules.json"))
	ap.add_argument("--out", default=str(ROOT / "build" / "architecture"))
	ap.add_argument("--config", default="Release")
	ap.add_argument("--compare")
	ap.add_argument("--verbose", action="store_true")
	args = ap.parse_args()

	rules = json.loads(Path(args.rules).read_text(encoding="utf-8")) if Path(args.rules).exists() else []
	result = analyze(Path(args.build_dir), rules, args.config)
	previous = json.loads(Path(args.compare).read_text(encoding="utf-8")) if args.compare else None
	out = Path(args.out)
	out.parent.mkdir(parents=True, exist_ok=True)
	out.with_suffix(".json").write_text(json.dumps(result, indent=1), encoding="utf-8")
	out.with_suffix(".html").write_text(HTML.replace("__DATA__", json.dumps(result)), encoding="utf-8")
	report(result, previous, args.verbose)
	failed = bool(result["violations"]) and not previous
	if previous:
		for key in ("targets_in_cycles", "undeclared_dependencies", "rule_violations"):
			failed |= result["summary"][key] > previous["summary"].get(key, 0)
	sys.exit(1 if failed else 0)


if __name__ == "__main__":
	main()
