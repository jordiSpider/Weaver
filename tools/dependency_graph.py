#!/usr/bin/env python3
"""Include-dependency graph of Weaver (include/ and src/).

Files are grouped into modules (directories truncated at --depth). The tool
writes an interactive HTML graph, a Graphviz .dot, a JSON snapshot and prints
metrics so the evolution of the decoupling can be compared between runs.

Usage:
	python tools/dependency_graph.py [--depth 7] [--out build/dependency_graph]
									 [--compare previous.json]
"""
import argparse
import json
import re
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SOURCE_ROOTS = [ROOT / "include", ROOT / "src"]
EXTENSIONS = {".h", ".hpp", ".cpp", ".cc", ".inl", ".tpp"}
INCLUDE_RE = re.compile(r'^\s*#\s*include\s*([<"])([^>"]+)[>"]', re.M)


def collect_files():
	files = {}
	for base in SOURCE_ROOTS:
		for path in base.rglob("*"):
			if path.is_file() and path.suffix.lower() in EXTENSIONS:
				files[path.resolve()] = base
	return files


def build_index(files):
	index = {}
	for path, base in files.items():
		index[path.relative_to(base).as_posix()] = path
	return index


def resolve(include, origin, index):
	if include in index:
		return index[include]
	candidate = (origin.parent / include).resolve()
	if candidate.exists() and candidate.suffix.lower() in EXTENSIONS:
		return candidate
	return None


def module_of(path, base, depth):
	parts = path.relative_to(base).parent.parts
	return "/".join(parts[:depth]) or "(root)"


def tarjan(nodes, edges):
	index, low, on, stack, result = {}, {}, set(), [], []
	counter = [0]
	sys.setrecursionlimit(10000)

	def visit(v):
		index[v] = low[v] = counter[0]
		counter[0] += 1
		stack.append(v)
		on.add(v)
		for w in edges.get(v, ()):
			if w not in index:
				visit(w)
				low[v] = min(low[v], low[w])
			elif w in on:
				low[v] = min(low[v], index[w])
		if low[v] == index[v]:
			comp = []
			while True:
				w = stack.pop()
				on.discard(w)
				comp.append(w)
				if w == v:
					break
			result.append(comp)

	for n in nodes:
		if n not in index:
			visit(n)
	return result


def analyze(depth):
	files = collect_files()
	index = build_index(files)
	modules = defaultdict(lambda: {"files": 0, "loc": 0, "external": set()})
	file_module = {p: module_of(p, b, depth) for p, b in files.items()}
	weights = defaultdict(int)
	file_edges = defaultdict(set)
	file_includes = {}

	for path in files:
		text = path.read_text(encoding="utf-8", errors="ignore")
		mod = file_module[path]
		modules[mod]["files"] += 1
		modules[mod]["loc"] += text.count("\n") + 1
		includes = set()
		for kind, inc in INCLUDE_RE.findall(text):
			target = resolve(inc, path, index)
			if target is None:
				if kind == "<" and "." in inc or kind == "<" and "/" in inc:
					modules[mod]["external"].add(inc.split("/")[0])
				continue
			includes.add(target)
			tmod = file_module[target]
			if tmod != mod:
				weights[(mod, tmod)] += 1
				file_edges[path].add(target)
		file_includes[path] = includes

	edges = defaultdict(set)
	for (a, b) in weights:
		edges[a].add(b)

	fan_out = {m: len(edges.get(m, ())) for m in modules}
	fan_in = defaultdict(int)
	for a, bs in edges.items():
		for b in bs:
			fan_in[b] += 1

	components = [c for c in tarjan(list(modules), edges) if len(c) > 1]
	cyclic = {m for c in components for m in c}

	nodes = []
	for name, data in sorted(modules.items()):
		fo, fi = fan_out[name], fan_in[name]
		nodes.append({
			"id": name,
			"files": data["files"],
			"loc": data["loc"],
			"fan_in": fi,
			"fan_out": fo,
			"instability": round(fo / (fo + fi), 2) if fo + fi else 0.0,
			"cyclic": name in cyclic,
			"external": sorted(data["external"]),
		})
	links = [{"source": a, "target": b, "weight": w}
			 for (a, b), w in sorted(weights.items())]

	return {
		"depth": depth,
		"nodes": nodes,
		"links": links,
		"cycles": [sorted(c) for c in components],
		"summary": {
			"modules": len(nodes),
			"files": sum(n["files"] for n in nodes),
			"loc": sum(n["loc"] for n in nodes),
			"module_edges": len(links),
			"cross_module_includes": sum(weights.values()),
			"modules_in_cycles": len(cyclic),
			"largest_cycle": max((len(c) for c in components), default=0),
		},
	}


HTML = """<!doctype html><meta charset="utf-8"><title>Weaver dependencies</title>
<style>
body{margin:0;font:12px sans-serif;background:#fafafa}
#info{position:fixed;top:8px;left:8px;background:#fffd;padding:8px;border:1px solid #ccc;max-width:340px}
canvas{display:block}
</style>
<div id="info"><b>Weaver include graph</b><br>
Tama&ntilde;o = l&iacute;neas de c&oacute;digo &middot; Rojo = en ciclo &middot; Grosor = n&ordm; de includes<br>
Arrastra nodos; rueda = zoom.<div id="detail">Pasa el rat&oacute;n sobre un nodo.</div></div>
<canvas id="c"></canvas>
<script>
const data = __DATA__;
const cv = document.getElementById('c'), ctx = cv.getContext('2d');
function resize(){cv.width = innerWidth; cv.height = innerHeight;}
resize(); onresize = resize;
const byId = {};
const nodes = data.nodes.map((n,i)=>{
  const a = i/data.nodes.length*6.283;
  const o = Object.assign({x:cv.width/2+Math.cos(a)*250, y:cv.height/2+Math.sin(a)*250, vx:0, vy:0}, n);
  o.r = 5 + Math.sqrt(n.loc)/6; byId[n.id] = o; return o;});
const links = data.links.map(l=>({s:byId[l.source], t:byId[l.target], w:l.weight}));
const maxW = Math.max(1, ...links.map(l=>l.w));
let scale = 1, ox = 0, oy = 0, drag = null, hover = null;
function step(){
  for (const a of nodes) for (const b of nodes) if (a !== b){
	let dx = a.x-b.x, dy = a.y-b.y, d2 = dx*dx+dy*dy+0.01, d = Math.sqrt(d2);
	const f = 2500/d2; a.vx += dx/d*f; a.vy += dy/d*f;}
  for (const l of links){
	let dx = l.t.x-l.s.x, dy = l.t.y-l.s.y, d = Math.sqrt(dx*dx+dy*dy)+0.01;
	const f = (d-160)*0.01; l.s.vx += dx/d*f; l.s.vy += dy/d*f; l.t.vx -= dx/d*f; l.t.vy -= dy/d*f;}
  for (const n of nodes){
	n.vx += (cv.width/2-n.x)*0.002; n.vy += (cv.height/2-n.y)*0.002;
	if (n !== drag){n.x += n.vx; n.y += n.vy;}
	n.vx *= 0.8; n.vy *= 0.8;}
}
function arrow(l){
  const dx = l.t.x-l.s.x, dy = l.t.y-l.s.y, d = Math.sqrt(dx*dx+dy*dy)+0.01;
  const ux = dx/d, uy = dy/d, x1 = l.s.x+ux*l.s.r, y1 = l.s.y+uy*l.s.r, x2 = l.t.x-ux*l.t.r, y2 = l.t.y-uy*l.t.r;
  ctx.beginPath(); ctx.moveTo(x1,y1); ctx.lineTo(x2,y2); ctx.stroke();
  ctx.beginPath(); ctx.moveTo(x2,y2); ctx.lineTo(x2-ux*8-uy*4, y2-uy*8+ux*4);
  ctx.lineTo(x2-ux*8+uy*4, y2-uy*8-ux*4); ctx.closePath(); ctx.fill();
}
function draw(){
  step(); ctx.setTransform(1,0,0,1,0,0); ctx.clearRect(0,0,cv.width,cv.height);
  ctx.setTransform(scale,0,0,scale,ox,oy);
  for (const l of links){
	const hl = hover && (l.s === hover || l.t === hover);
	ctx.strokeStyle = ctx.fillStyle = hl ? '#d33' : 'rgba(80,80,80,'+(hover?0.08:0.35)+')';
	ctx.lineWidth = 0.5 + 4*l.w/maxW; arrow(l);}
  ctx.font = '10px sans-serif';
  for (const n of nodes){
	ctx.fillStyle = n.cyclic ? '#e57373' : '#64b5f6'; ctx.strokeStyle = '#333'; ctx.lineWidth = 1;
	ctx.beginPath(); ctx.arc(n.x,n.y,n.r,0,6.283); ctx.fill(); ctx.stroke();
	ctx.fillStyle = '#111'; ctx.fillText(n.id.split('/').slice(-2).join('/'), n.x+n.r+2, n.y+3);}
  requestAnimationFrame(draw);
}
function pick(e){const x=(e.offsetX-ox)/scale, y=(e.offsetY-oy)/scale;
  return nodes.find(n=>(n.x-x)**2+(n.y-y)**2 <= n.r*n.r);}
cv.onmousemove = e=>{
  if (drag){drag.x=(e.offsetX-ox)/scale; drag.y=(e.offsetY-oy)/scale; return;}
  hover = pick(e)||null;
  document.getElementById('detail').innerHTML = hover ?
	'<br><b>'+hover.id+'</b><br>Archivos: '+hover.files+' &middot; LOC: '+hover.loc+
	'<br>Fan-in: '+hover.fan_in+' &middot; Fan-out: '+hover.fan_out+
	'<br>Inestabilidad: '+hover.instability+(hover.cyclic?'<br><b>En ciclo</b>':'')+
	'<br>Externas: '+(hover.external.join(', ')||'-') : 'Pasa el rat&oacute;n sobre un nodo.';};
cv.onmousedown = e=>{drag = pick(e)||null;}; onmouseup = ()=>{drag = null;};
cv.onwheel = e=>{e.preventDefault(); const k = e.deltaY<0?1.1:0.9;
  ox = e.offsetX-(e.offsetX-ox)*k; oy = e.offsetY-(e.offsetY-oy)*k; scale *= k;};
draw();
</script>"""


def write_outputs(result, out):
	out.parent.mkdir(parents=True, exist_ok=True)
	out.with_suffix(".json").write_text(json.dumps(result, indent=1), encoding="utf-8")
	out.with_suffix(".html").write_text(
		HTML.replace("__DATA__", json.dumps(result)), encoding="utf-8")
	dot = ["digraph weaver {", "  rankdir=LR; node [shape=circle,style=filled];"]
	for n in result["nodes"]:
		size = 0.3 + (n["loc"] ** 0.5) / 60
		color = "#e57373" if n["cyclic"] else "#64b5f6"
		dot.append(f'  "{n["id"]}" [width={size:.2f},fixedsize=true,fillcolor="{color}",fontsize=9];')
	for l in result["links"]:
		dot.append(f'  "{l["source"]}" -> "{l["target"]}" [penwidth={0.5 + l["weight"] ** 0.5:.2f}];')
	dot.append("}")
	out.with_suffix(".dot").write_text("\n".join(dot), encoding="utf-8")


def report(result, previous):
	s = result["summary"]
	print("== Resumen ==")
	for k, v in s.items():
		delta = ""
		if previous and k in previous["summary"]:
			d = v - previous["summary"][k]
			delta = f"  ({d:+d})" if d else "  (=)"
		print(f"{k:24}{v}{delta}")
	print("\n== Mayor acoplamiento (fan-in + fan-out) ==")
	for n in sorted(result["nodes"], key=lambda n: -(n["fan_in"] + n["fan_out"]))[:15]:
		print(f'{n["fan_in"] + n["fan_out"]:4}  in={n["fan_in"]:3} out={n["fan_out"]:3} '
			  f'loc={n["loc"]:6} {"CICLO " if n["cyclic"] else ""}{n["id"]}')
	if result["cycles"]:
		print("\n== Ciclos entre módulos ==")
		for c in sorted(result["cycles"], key=len, reverse=True)[:5]:
			print(f"{len(c)} módulos: {', '.join(c[:6])}{' ...' if len(c) > 6 else ''}")


def main():
	parser = argparse.ArgumentParser()
	parser.add_argument("--depth", type=int, default=7,
						help="directory levels (inside include/ or src/) that define a module")
	parser.add_argument("--out", default=str(ROOT / "build" / "dependency_graph"))
	parser.add_argument("--compare", help="previous JSON snapshot to show deltas")
	args = parser.parse_args()

	result = analyze(args.depth)
	previous = json.loads(Path(args.compare).read_text(encoding="utf-8")) if args.compare else None
	write_outputs(result, Path(args.out))
	report(result, previous)
	print(f"\nGenerado: {args.out}.html / .dot / .json")


if __name__ == "__main__":
	main()
