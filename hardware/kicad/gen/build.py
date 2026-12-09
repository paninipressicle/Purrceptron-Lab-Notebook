import os, re, uuid, json, sys, math
from collections import defaultdict
from kiutils.symbol import SymbolLib

sys.path.insert(0, os.path.dirname(__file__))
from design import parts, SHEETS
from custom_syms import CUSTOM, sym_sexpr

OUT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
LIBDIR = "/usr/share/kicad/symbols"
PROJECT = "purrceptron"
NS = uuid.UUID("6f1c2a2e-1b7e-4a55-9d0a-5a1c0de0cafe")
POWER = {"GND": "power:GND", "+3V3": "power:+3V3", "+5V": "power:+5V", "VBUS": "power:VBUS"}
FONT = "(effects (font (size 1.27 1.27)))"
G = 1.27


def U(*k):
    return str(uuid.uuid5(NS, "/".join(map(str, k))))


def f(v):
    v = round(v, 4)
    return ("%.4f" % v).rstrip("0").rstrip(".") if v != int(v) else str(int(v))


def snap(v):
    return round(round(v / G) * G, 4)


# ---------- library symbol text + pin geometry ----------
_libtext = {}


def lib_block(lib, name):
    if lib not in _libtext:
        _libtext[lib] = open(f"{LIBDIR}/{lib}.kicad_sym").read()
    t = _libtext[lib]
    i = t.find(f'\n  (symbol "{name}"')
    assert i >= 0, (lib, name)
    depth, j = 0, i + 1
    while True:
        ch = t[j]
        if ch == '"':
            j = t.find('"', j + 1)
        elif ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
            if depth == 0:
                break
        j += 1
    blk = t[i + 1:j + 1]
    assert "(extends" not in blk, (lib, name)
    return blk.replace(f'(symbol "{name}"', f'(symbol "{lib}:{name}"', 1)


_pins = {}


def pins_of(lib_id):
    if lib_id in _pins:
        return _pins[lib_id]
    lib, name = lib_id.split(":")
    if lib == "Purrceptron":
        d = CUSTOM[name]
        pins = [(n, pn, et, x, y, a) for n, pn, et, x, y, a in d["pins"]]
        body = d["body"]
    else:
        L = SymbolLib.from_file(f"{LIBDIR}/{lib}.kicad_sym")
        s = {s.entryName: s for s in L.symbols}[name]
        pins, xs, ys = [], [], []
        for u in s.units:
            for p in u.pins:
                pins.append((p.number, p.name, p.electricalType, p.position.X, p.position.Y, p.position.angle or 0))
            for g in u.graphicItems:
                if type(g).__name__ == "SyRect":
                    xs += [g.start.X, g.end.X]; ys += [g.start.Y, g.end.Y]
        if xs:
            body = (min(xs), max(ys), max(xs), min(ys))
        else:
            px = [p[3] for p in pins]; py = [p[4] for p in pins]
            body = (min(px), max(py), max(px), min(py))
    _pins[lib_id] = (pins, body)
    return _pins[lib_id]


OUTWARD = {0: (-1, 0), 180: (1, 0), 90: (0, 1), 270: (0, -1)}  # schematic coords (y down)
LABEL_ANG = {(-1, 0): 180, (1, 0): 0, (0, -1): 90, (0, 1): 270}


class Sheet:
    def __init__(self, key, title, page, root_uuid, sheet_uuid):
        self.key, self.title, self.page = key, title, page
        self.root_uuid, self.sheet_uuid = root_uuid, sheet_uuid
        self.items, self.libs = [], set()
        self.pwr_n = 0

    def path(self):
        return f"/{self.root_uuid}/{self.sheet_uuid}"

    def wire(self, a, b):
        self.items.append(f'  (wire (pts (xy {f(a[0])} {f(a[1])}) (xy {f(b[0])} {f(b[1])})) (stroke (width 0) (type default)) (uuid {U(self.key, "w", a, b)}))')

    def junction(self, p):
        self.items.append(f'  (junction (at {f(p[0])} {f(p[1])}) (diameter 0) (color 0 0 0 0) (uuid {U(self.key, "j", p)}))')

    def nc(self, p):
        self.items.append(f'  (no_connect (at {f(p[0])} {f(p[1])}) (uuid {U(self.key, "nc", p)}))')

    def label(self, name, p, d, glob):
        ang = LABEL_ANG[d]
        just = "left" if ang in (0, 90) else "right"
        if glob:
            self.items.append(
                f'  (global_label "{name}" (shape passive) (at {f(p[0])} {f(p[1])} {ang}) (fields_autoplaced)\n'
                f'    (effects (font (size 1.27 1.27)) (justify {just}))\n'
                f'    (uuid {U(self.key, "gl", name, p)})\n'
                f'    (property "Intersheetrefs" "${{INTERSHEET_REFS}}" (at {f(p[0])} {f(p[1])} 0) (effects (font (size 1.27 1.27)) hide))\n  )')
        else:
            self.items.append(
                f'  (label "{name}" (at {f(p[0])} {f(p[1])} {ang}) (fields_autoplaced)\n'
                f'    (effects (font (size 1.27 1.27)) (justify {just} bottom))\n'
                f'    (uuid {U(self.key, "lb", name, p)})\n  )')

    def power(self, net, p, d=None, ref=None):
        lib_id = POWER.get(net, net)
        self.libs.add(lib_id)
        self.pwr_n += 1
        ref = ref or f"#PWR{self.page:02d}{self.pwr_n:02d}"
        val = lib_id.split(":")[1]
        gnd = net == "GND"
        if d is None:
            d = (0, 1) if gnd else (0, -1)
        rot = {True: {(0, 1): 0, (1, 0): 90, (0, -1): 180, (-1, 0): 270},
               False: {(0, -1): 0, (-1, 0): 90, (0, 1): 180, (1, 0): 270}}[gnd][d]
        dist = 5.08 if gnd else 3.81
        if d[1] == 0:
            j = "L" if d[0] > 0 else "R"
            if (rot + 90) % 360 == 180:   # KiCad mirrors justification at this orientation
                j = "R" if j == "L" else "L"
            vp = (p[0] + d[0] * 4.2, p[1] - 0.25, j, 90)
        else:
            vp = (p[0], p[1] + d[1] * dist, "C")
        self.symbol(lib_id, p, ref, val, "", [(ref, "Reference", (p[0], p[1], "C"), True), (val, "Value", vp, False)],
                    pins=["1"], power=True, rot=rot)

    def symbol(self, lib_id, p, ref, value, fp, fields, pins, power=False, mpn="", rot=0):
        self.libs.add(lib_id)
        u = U(self.key, "sym", ref)
        props = []
        for text, key, pos, hide in fields:
            j = {"L": " (justify left)", "R": " (justify right)"}.get(pos[2] if len(pos) > 2 else "C", "")
            eff = "(effects (font (size 1.27 1.27))" + j + (" hide" if hide else "") + ")"
            px, py = pos[0], pos[1]
            fa = pos[3] if len(pos) > 3 else 0
            props.append(f'    (property "{key}" "{text}" (at {f(px)} {f(py)} {fa}) {eff})')
        if not any(k == "Footprint" for _, k, _, _ in fields):
            props.append(f'    (property "Footprint" "{fp}" (at {f(p[0])} {f(p[1])} 0) (effects (font (size 1.27 1.27)) hide))')
            props.append(f'    (property "Datasheet" "~" (at {f(p[0])} {f(p[1])} 0) (effects (font (size 1.27 1.27)) hide))')
        if mpn:
            props.append(f'    (property "MPN" "{mpn}" (at {f(p[0])} {f(p[1])} 0) (effects (font (size 1.27 1.27)) hide))')
        pin_s = "\n".join(f'    (pin "{n}" (uuid {U(self.key, "pin", ref, n)}))' for n in pins)
        self.items.append(
            f'  (symbol (lib_id "{lib_id}") (at {f(p[0])} {f(p[1])} {rot}) (unit 1)\n'
            f'    (in_bom {"no" if power else "yes"}) (on_board {"no" if power else "yes"}) (dnp no)\n'
            f'    (uuid {u})\n' + "\n".join(props) + "\n" + pin_s + "\n"
            f'    (instances (project "{PROJECT}" (path "{self.path()}" (reference "{ref}") (unit 1))))\n  )')

    def text(self):
        libs = []
        for lid in sorted(self.libs):
            lib, name = lid.split(":")
            libs.append(sym_sexpr(name, CUSTOM[name], "Purrceptron:") if lib == "Purrceptron" else "  " + lib_block(lib, name))
        return (f'(kicad_sch (version 20230121) (generator eeschema)\n\n  (uuid {U(self.key, "file")})\n\n  (paper "A4")\n\n'
                f'  (title_block (title "Purrceptron: {self.title}") (date "2026-09-30") (rev "B") (company "ECE 445"))\n\n'
                f'  (lib_symbols\n' + "\n".join(libs) + "\n  )\n\n" + "\n".join(self.items) + "\n)\n")


def main():
    root_uuid = U("root")
    net_sheets = defaultdict(set)
    for p in parts:
        for n in p["nets"].values():
            if isinstance(n, tuple):
                n = n[0]
            if n:
                net_sheets[n].add(p["sheet"])
    sheets = {}
    for i, (key, title) in enumerate(SHEETS):
        sheets[key] = Sheet(key, title, i + 2, root_uuid, U("sheetsym", key))

    expected = defaultdict(set)   # net -> {(ref,pin)}
    for p in parts:
        sh = sheets[p["sheet"]]
        if p["lib"] == "power:PWR_FLAG":
            _, net, x, y = p["kind"].split(":")
            a = (float(x), float(y)); b = (a[0] + 7.62, a[1])
            sh.wire(a, b)
            if net in POWER:
                sh.power(net, a)
            else:
                sh.label(net, a, (-1, 0), glob=len(net_sheets[net]) > 1)
            sh.libs.add("power:PWR_FLAG")
            sh.symbol("power:PWR_FLAG", b, p["ref"], "PWR_FLAG", "",
                      [(p["ref"], "Reference", (b[0], b[1], "C"), True), ("PWR_FLAG", "Value", (b[0], b[1] - 3.81, "C"), False)],
                      pins=["1"], power=True)
            continue
        pins, body = pins_of(p["lib"])
        sx, sy = p["x"], p["y"]
        done = {}
        terms = []   # one entry per distinct pin position
        for num, pname, et, px, py, ang in pins:
            if num not in p["nets"]:
                raise SystemExit(f"{p['ref']} pin {num} ({pname}) not assigned")
            net = p["nets"][num]
            turn = None
            if isinstance(net, tuple):
                net, turn = net
            pos = (snap(sx + px), snap(sy - py))
            if net:
                expected[net].add((p["ref"], num))
            if pos in done:
                assert done[pos] == net, (p["ref"], num, net, done[pos])
                continue
            done[pos] = net
            d = OUTWARD[int(ang)]
            kind = "nc" if net is None else "power" if net in POWER else \
                   "global" if len(net_sheets[net]) > 1 else "local"
            terms.append(dict(pos=pos, d=d, net=net, turn=turn, kind=kind, join=None))

        # Neighbouring pins on the same side with the same net share one label or power
        # symbol: their stubs are tied together with a short wire instead.
        by_pos = {t["pos"]: t for t in terms}
        for i, t in enumerate(terms):
            if t["kind"] == "nc" or t["turn"]:
                continue
            perp = (t["d"][1], t["d"][0])
            for u in terms[:i]:
                if u["net"] != t["net"] or u["d"] != t["d"] or u["turn"]:
                    continue
                off = ((u["pos"][0] - t["pos"][0]) * abs(perp[0]) + (u["pos"][1] - t["pos"][1]) * abs(perp[1]))
                if (u["pos"][0] - t["pos"][0]) * abs(t["d"][0]) or (u["pos"][1] - t["pos"][1]) * abs(t["d"][1]):
                    continue   # not side by side
                if abs(abs(off) - 2.54) < 0.01 or (abs(abs(off) - 5.08) < 0.01 and
                        (snap(t["pos"][0] + abs(perp[0]) * off / 2), snap(t["pos"][1] + abs(perp[1]) * off / 2)) not in by_pos):
                    t["join"] = u
                    break

        def width(t):
            """Rough drawn width of a label or power symbol beyond its stub end (mm)."""
            if t["kind"] == "global":
                return 1.1 * len(t["net"]) + 3.0
            if t["kind"] == "power":
                return 4.2 + 1.1 * len(POWER[t["net"]].split(":")[1]) + 0.5
            return 0

        for t in terms:
            pos, d, net = t["pos"], t["d"], t["net"]
            stub = 2.54
            if t["kind"] == "local" and not t["turn"] and not t["join"]:
                # Local label text sits above (or, rotated, left of) its wire. If the pin on that
                # side carries a boxed label or power symbol, run the stub past it.
                nb = (pos[0], snap(pos[1] - 2.54)) if d[1] == 0 else (snap(pos[0] - 2.54), pos[1])
                u = by_pos.get(nb)
                if u and u["d"] == d and not u["join"] and u["kind"] in ("global", "power"):
                    need = 2.54 + width(u) + 1.0
                    stub = math.ceil(need / 2.54) * 2.54
            end = (snap(pos[0] + d[0] * stub), snap(pos[1] + d[1] * stub))
            t["end"] = end
            if t["kind"] == "nc":
                sh.nc(pos)
                continue
            sh.wire(pos, end)
            if t["join"]:
                sh.wire(end, t["join"]["end"])
            elif t["kind"] == "power":
                sh.power(net, end, d)
            else:
                if t["turn"]:
                    d = {"L": (-1, 0), "R": (1, 0), "U": (0, -1), "D": (0, 1)}[t["turn"]]
                    end2 = (end[0] + d[0] * 7.62, end[1] + d[1] * 7.62)
                    sh.wire(end, end2)
                    end = end2
                sh.label(net, end, d, glob=t["kind"] == "global")
        # Junction dots where three or more wires/pins meet at a tied stub end.
        hits = defaultdict(int)
        for t in terms:
            if t["kind"] == "nc":
                continue
            hits[t["end"]] += 1
            if t["join"]:
                hits[t["end"]] += 1
                hits[t["join"]["end"]] += 1
            elif t["kind"] == "power":
                hits[t["end"]] += 1
        for pt, n in hits.items():
            if n >= 3:
                sh.junction(pt)
        # reference / value placement
        x1, y1, x2, y2 = body
        kind = p["kind"]
        if kind == "vert":
            rp, vp = (sx + 2.54, sy - 1.27, "L"), (sx + 2.54, sy + 1.27, "L")
        elif kind in ("horiz",):
            rp, vp = (sx, sy - 5.08, "C"), (sx, sy + 3.81, "C")
        elif kind == "conn":
            rp, vp = (sx, sy - y1 - 2.54, "C"), (sx, sy - y2 + 2.54, "C")
        elif kind == "tp":
            rp, vp = (sx, sy - 5.08, "C"), (sx, sy - 7.62, "C")
        elif p.get("fields") == "tl":
            rp, vp = (sx + x1, sy - y1 - 3.81, "L"), (sx + x1, sy - y1 - 1.27, "L")
        else:
            rp, vp = (sx + x2 + 1.27, sy - y1 - 3.81, "L"), (sx + x2 + 1.27, sy - y1 - 1.27, "L")
        uniq = sorted({n for n, *_ in pins}, key=lambda s: (len(s), s))
        sh.symbol(p["lib"], (sx, sy), p["ref"], p["value"], p["fp"],
                  [(p["ref"], "Reference", rp, False), (p["value"], "Value", vp, False)],
                  pins=uniq, mpn=p["mpn"])

    from design import notes as sheet_notes
    for k, (sk, x, y, txt) in enumerate(sheet_notes):
        sheets[sk].items.append(f'  (text "{txt}" (at {f(x)} {f(y)} 0) (effects (font (size 1.27 1.27)) (justify left bottom)) (uuid {U("snote", k)}))')
    os.makedirs(OUT, exist_ok=True)
    for key, sh in sheets.items():
        open(f"{OUT}/{key}.kicad_sch", "w").write(sh.text())

    # root sheet with one sheet symbol per page
    items = []
    for i, (key, title) in enumerate(SHEETS):
        x, y = 20.32 + (i % 3) * 91.44, 55.88 + (i // 3) * 55.88
        su = U("sheetsym", key)
        items.append(
            f'  (sheet (at {f(x)} {f(y)}) (size 76.2 38.1) (fields_autoplaced)\n'
            f'    (stroke (width 0.1524) (type solid)) (fill (color 0 0 0 0.0000))\n    (uuid {su})\n'
            f'    (property "Sheetname" "{title}" (at {f(x)} {f(y - 0.7112)} 0) (effects (font (size 1.524 1.524)) (justify left bottom)))\n'
            f'    (property "Sheetfile" "{key}.kicad_sch" (at {f(x)} {f(y + 38.6888)} 0) (effects (font (size 1.27 1.27)) (justify left top)))\n'
            f'    (instances (project "{PROJECT}" (path "/{root_uuid}" (page "{i + 2}"))))\n  )')
    notes = [
        "Purrceptron main board. One page per subsystem; nets connect by label name.",
        "Rails: VBUS (USB 5 V), BAT (cell), SYS (charger output), +3V3 (TPS63021), +5V (TPS61023).",
        "Pin numbers and part values follow the Purrceptron PCB Build Sheet.",
    ]
    for k, t in enumerate(notes):
        items.append(f'  (text "{t}" (at 20.32 {f(25.4 + k * 5.08)} 0) (effects (font (size 1.524 1.524)) (justify left bottom)) (uuid {U("note", k)}))')
    root = (f'(kicad_sch (version 20230121) (generator eeschema)\n\n  (uuid {root_uuid})\n\n  (paper "A4")\n\n'
            f'  (title_block (title "Purrceptron main board") (date "2026-09-30") (rev "B") (company "ECE 445"))\n\n'
            f'  (lib_symbols)\n\n' + "\n".join(items) + '\n\n  (sheet_instances (path "/" (page "1")))\n)\n')
    open(f"{OUT}/{PROJECT}.kicad_sch", "w").write(root)

    # project library, lib tables, project file
    lib = "(kicad_symbol_lib (version 20220914) (generator purrceptron_gen)\n" + \
          "\n".join(sym_sexpr(n, d) for n, d in CUSTOM.items()) + "\n)\n"
    open(f"{OUT}/purrceptron.kicad_sym", "w").write(lib)
    open(f"{OUT}/sym-lib-table", "w").write(
        '(sym_lib_table\n  (version 7)\n  (lib (name "Purrceptron")(type "KiCad")(uri "${KIPRJMOD}/purrceptron.kicad_sym")(options "")(descr "Purrceptron project symbols"))\n)\n')
    if not os.path.exists(f"{OUT}/{PROJECT}.kicad_pro"):
        json.dump({"meta": {"filename": f"{PROJECT}.kicad_pro", "version": 1}}, open(f"{OUT}/{PROJECT}.kicad_pro", "w"), indent=2)
    json.dump({k: sorted(map(list, v)) for k, v in expected.items()}, open(f"{OUT}/gen/expected_nets.json", "w"), indent=1)
    print("parts:", len(parts), "nets:", len(expected))


if __name__ == "__main__":
    main()
