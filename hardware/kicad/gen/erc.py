"""ERC-style checks on KiCad's netlist using each pin's electrical type (KiCad's default rules)."""
import re, sys
t = open(sys.argv[1]).read()
nets = {}
for b in re.split(r'\n    \(net ', t.split("(nets", 1)[1])[1:]:
    name = re.search(r'\(name "([^"]*)"\)', b).group(1)
    nodes = re.findall(r'\(node \(ref "([^"]+)"\) \(pin "([^"]+)"\)(?: \(pinfunction "([^"]*)"\))? \(pintype "([^"]*)"\)', b)
    nets[name] = nodes
sys.path.insert(0, "gen")
from design import parts
flagged = {p["kind"].split(":")[1] for p in parts if p["lib"] == "power:PWR_FLAG"}
errs, warns = [], []
for name, nodes in nets.items():
    types = [nt[3].split("+")[0] for nt in nodes]
    real = [n for n in nodes if not n[0].startswith("#FLG")]
    drivers = sum(1 for x in types if x in ("power_out",)) + (1 if name.split("/")[-1] in flagged else 0)
    if "power_in" in types and drivers == 0:
        errs.append(f"{name}: power input not driven ({[n[0]+'.'+n[1] for n in nodes if n[3].startswith('power_in')]})")
    if drivers > 1:
        errs.append(f"{name}: {drivers} power outputs tied together")
    outs = sum(1 for x in types if x == "output")
    if outs > 1 or (outs and drivers):
        errs.append(f"{name}: output conflict {types}")
    if any(x == "no_connect" for x in types) and len(nodes) > 1:
        errs.append(f"{name}: no-connect pin wired to something")
    if all(x == "input" for x in types) and not all("no_connect" in n[3] for n in nodes):
        errs.append(f"{name}: only inputs, nothing drives it")
    if len(real) < 2 and not name.startswith("unconnected"):
        warns.append(f"{name}: only one pin")
    if name.startswith("unconnected") and any("hide" in n[3] for n in nodes):
        warns.append(f"{name}: hidden pin unconnected")
print(f"{len(nets)} nets checked")
print("ERRORS:" if errs else "No ERC errors.")
for e in errs: print("  -", e)
print("WARNINGS:" if warns else "No ERC warnings.")
for w in warns: print("  -", w)
