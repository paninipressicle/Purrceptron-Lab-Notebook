"""Compare KiCad's exported netlist against the intended pin->net map (from design.py)."""
import json, re, sys, os, subprocess
from collections import defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
PRJ = os.path.dirname(HERE)
net_file = sys.argv[1]
t = open(net_file).read()

# components
comps = dict(re.findall(r'\(comp \(ref "([^"]+)"\)\s*\(value "([^"]*)"\)', t))
fps = dict(re.findall(r'\(comp \(ref "([^"]+)"\)\s*\(value "[^"]*"\)\s*\(footprint "([^"]*)"\)', t))
# nets
nets = {}
for m in re.finditer(r'\(net \(code "?\d+"?\) \(name "([^"]*)"\)(.*?)\)\n    \(net |\(net \(code "?\d+"?\) \(name "([^"]*)"\)(.*?)\)\)\s*\)\s*$', t, re.S):
    pass
blocks = re.split(r'\n    \(net ', t.split("(nets", 1)[1])
for b in blocks[1:]:
    name = re.search(r'\(name "([^"]*)"\)', b).group(1)
    nodes = set(re.findall(r'\(node \(ref "([^"]+)"\) \(pin "([^"]+)"\)', b))
    nets[name] = nodes

exp = {k: set(map(tuple, v)) for k, v in json.load(open(f"{HERE}/expected_nets.json")).items()}
problems = []
if any("?" in r for r in comps):
    problems.append(f"unannotated refs: {[r for r in comps if '?' in r]}")

node2net = {}
for n, nodes in nets.items():
    for nd in nodes:
        node2net[nd] = n
for name, nodes in exp.items():
    found = {node2net.get(nd) for nd in nodes}
    if len(found) != 1 or None in found:
        problems.append(f"{name}: split across {found}")
        continue
    kn = found.pop()
    extra = {nd for nd in nets[kn] if not nd[0].startswith("#")} - nodes
    if extra:
        problems.append(f"{name}: KiCad net {kn} has extra pins {sorted(extra)}")
    short = kn.split("/")[-1]
    if short != name:
        problems.append(f"{name}: KiCad calls it {kn}")
    if len(nodes) < 2:
        problems.append(f"{name}: only one pin {nodes}")
# every real pin that ended up alone in a KiCad net must be an intended no-connect
for n, nodes in nets.items():
    real = {nd for nd in nodes if not nd[0].startswith("#")}
    if n.startswith("unconnected") and any(nd in node2net and any(nd in v for v in exp.values()) for nd in real):
        problems.append(f"pin meant to connect is unconnected: {n}")

print(f"components: {len([c for c in comps if not c.startswith('#')])}, KiCad nets: {len(nets)}, intended nets: {len(exp)}")
missing_fp = [r for r in comps if not r.startswith("#") and not fps.get(r)]
if missing_fp:
    problems.append(f"no footprint: {missing_fp}")
print("PROBLEMS:" if problems else "All intended connections match KiCad's netlist exactly.")
for p in problems:
    print("  -", p)
