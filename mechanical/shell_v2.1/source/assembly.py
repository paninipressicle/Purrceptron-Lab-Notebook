"""Electronics envelopes, placed parts, interference and lowering checks (v2)."""
import json, math, sys, os
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import numpy as np
import cadquery as cq
import trimesh
import purr_cad as P

cy = {d['ref']: d for d in json.load(open(os.path.join(HERE, 'courtyards.json')))}
pads = json.load(open(os.path.join(HERE, 'pads.json')))

# ---------------------------------------------------------------- envelopes
HEIGHTS = {'L1': 3.0, 'L2': 3.0, 'C25': 3.1, 'C27': 3.1, 'SW1': 5.0, 'SW2': 5.0, 'SW3': 5.0,
           'J1': 3.3, 'J2': 16.0, 'J6': 16.0, 'J8': 11.0, 'J9': 11.0,
           'J3': 28.5, 'J4': 28.5, 'J5': 28.5, 'J7': 28.5}
TP = {'TP1', 'TP2', 'TP3', 'TP4', 'TP5'}


def ubox(u0, u1, v0, v1, z0, z1):
    x0, y0 = P.pcb_xy(u0, v0)
    x1, y1 = P.pcb_xy(u1, v1)
    return P.box(x0, x1, y0, y1, z0, z1)


_STEP = {}


def step(name):
    if name not in _STEP:
        _STEP[name] = cq.importers.importStep(os.path.join(HERE, 'ref', name))
    return _STEP[name]


def speaker_ref():
    """Adafruit 3351 CAD model, cone face down, 70 mm along Y."""
    s = step('speaker_3351.step').val()
    s = s.rotate(cq.Vector(0, 0, 0), cq.Vector(0, 0, 1), 90)          # CAD X -> Y
    s = s.translate(cq.Vector(P.SPK_CX + 15.0, -35.0, P.SPK_CONE_Z))
    return cq.Workplane('XY').add(s)


def matrix_ref():
    """Two Adafruit 1.2in 8x8 matrices (from the 1048 CAD) on the 16x8 backpack."""
    m = step('matrix_1048.step').solids().vals()[1]                   # matrix body with pins
    out = None
    for sy in (-1, 1):
        # CAD: matrix front at z = -8, backpack front surface at z = 0. Ours: front toward +X.
        mm = m.rotate(cq.Vector(0, 0, 0), cq.Vector(0, 1, 0), -90)      # CAD -Z -> +X
        mm = mm.translate(cq.Vector(P.BP_X1, sy * 16.002, P.FACE_ZC))
        out = mm if out is None else out.fuse(mm)
    return cq.Workplane('XY').add(out)


def envelopes():
    env = {}
    env['pcb'] = ubox(0, P.PCB_W, 0, P.PCB_H, P.PCB_ZB, P.PCB_ZT)
    comps = None
    for ref, d in cy.items():
        if ref == 'U5':
            b = ubox(37.9, 55.9, 60.5, 86.0, P.PCB_ZT, P.PCB_ZT + 3.1)
        elif ref in TP:
            pc = [p for f in pads if f['ref'] == ref for p in f['pads']][0]
            b = ubox(pc['u'] - 1.75, pc['u'] + 1.75, pc['v'] - 1.25, pc['v'] + 1.25, P.PCB_ZT, P.PCB_ZT + 8.5)
        else:
            h = HEIGHTS.get(ref, 2.0)
            b = ubox(d['u0'] + 0.25, d['u1'] - 0.25, d['v0'] + 0.25, d['v1'] - 0.25, P.PCB_ZT, P.PCB_ZT + h)
        comps = b if comps is None else comps.union(b)
    env['pcb_parts'] = comps
    pins = None
    for f in pads:
        for p in f['pads']:
            if p['type'] == 'thru_hole':
                b = ubox(p['u'] - p['hu'], p['u'] + p['hu'], p['v'] - p['hv'], p['v'] + p['hv'],
                         P.PCB_ZB - 2.0, P.PCB_ZB)
                pins = b if pins is None else pins.union(b)
    env['pcb_pins'] = pins
    env['battery'] = P.box(P.BATT['x0'], P.BATT['x1'], -P.BATT['hy'], P.BATT['hy'], P.BATT['z0'], P.BATT['z1'])
    # N20: worst-case body length (41.5 behind the face), 4 mm bushing 0.7 proud, 10 mm shaft
    m = None
    for s in (1, -1):
        gf = P.GEARBOX_FACE
        body = P.box(P.AXLE_X - 6, P.AXLE_X + 6, s * (gf - P.MOTOR_LEN_MAX), s * gf,
                     P.AXLE_Z - 5, P.AXLE_Z + 5)
        bush = P.cyl_y(P.AXLE_X, P.AXLE_Z, s * gf, s * (gf + 0.7), 4.0)
        shaft = P.cyl_y(P.AXLE_X, P.AXLE_Z, s * gf, s * (gf + P.SHAFT_LEN), P.SHAFT_D)
        u = body.union(bush).union(shaft)
        m = u if m is None else m.union(u)
    env['motors'] = m
    w = None
    for s in (1, -1):
        c = P.cyl_y(P.AXLE_X, P.AXLE_Z, s * P.WHEEL_IN, s * (P.WHEEL_IN + P.WHEEL_W), P.WHEEL_D)
        w = c if w is None else w.union(c)
    env['wheels'] = w
    env['speaker'] = speaker_ref()
    # face: backpack PCB (Eagle outline), matrices (CAD), HT16K33, header + plug on the back
    face = P.box(P.BP_X0, P.BP_X1, -36.195, 36.195, P.FACE_ZC - 16.0, P.FACE_ZC + 16.0)
    face = face.union(matrix_ref())
    face = face.union(P.box(P.BP_X0 - 2.65, P.BP_X0, -16.1 - 9.0, -16.1 + 9.0, P.FACE_ZC - 3.8, P.FACE_ZC + 3.8))
    face = face.union(P.box(33.0, P.BP_X0, -35.6, -33.0, P.FACE_ZC - 5.1, P.FACE_ZC + 5.1))
    env['face'] = face
    # SG92R envelope over every shaft position from 4 to 8 mm from the near end, TowerPro A-F
    zc, hd = P.SERVO_Z, P.SV_D_MAX / 2
    sv = P.box(P.SV_TOWER_X + 1.0, P.SV_BASE_X, P.SV_Y0, P.SV_Y1, zc - hd, zc + hd)          # case
    sv = sv.union(P.cyl_x(0, zc, P.SV_TOWER_X, P.SV_TOWER_X + 1.0, 11.0))                   # tower top
    ear_u = P.SV_BASE_X - P.SV_F                                                            # ear underside
    sv = sv.union(P.box(ear_u - 3.0, ear_u, P.SV_Y0 - (P.SV_E - 22.8) / 2,
                        P.SV_Y1 + (P.SV_E - 22.8) / 2, zc - hd, zc + hd))                   # ears, up to 3 thick
    sv = sv.union(P.cyl_x(0, zc, P.SV_SHAFT_TOP_X, P.SV_TOWER_X, 5.0))                     # output shaft
    env['servo'] = sv
    horn = P.cyl_x(0, zc, P.SV_SHAFT_TOP_X, P.SV_SHAFT_TOP_X + 4.5, 9.0)
    horn = horn.union(P.prism_x([(-3.0, zc), (3.0, zc), (2.25, zc + 18.0), (-2.25, zc + 18.0)],
                                P.SV_SHAFT_TOP_X, P.SV_SHAFT_TOP_X + 2.0))
    env['horn'] = horn
    z = P.J1_PLUG_ZONE
    env['usb_plug'] = P.box(z['x0'] + 1.0, z['x1'], z['y0'] + 0.8, z['y1'] - 1.2, z['z0'] + 1.0, z['z1'] - 1.5)
    z = P.USB_HEAD_ZONE
    head = P.box(z['x0'], z['x1'], z['y0'] + 0.5, z['y1'] - 0.5, z['z0'] + 0.5, z['z1'] - 0.5)
    head = head.union(P.box(z['x0'], z['x0'] + 1.2, P.USB_Y - 17.0, P.USB_Y + 17.0, P.USB_Z - 4.0, P.USB_Z + 4.0))
    env['usb_head'] = head
    return env


# ---------------------------------------------------------------- parts in place

def parts():
    pr = {}
    pr['shell'] = P.shell()
    pr['base'] = P.base()
    wh = P.wheel()
    pr['wheel_r'] = wh.rotate((0, 0, 0), (1, 0, 0), 90).translate((P.AXLE_X, -P.WHEEL_IN, P.AXLE_Z))
    pr['wheel_l'] = wh.rotate((0, 0, 0), (1, 0, 0), -90).translate((P.AXLE_X, P.WHEEL_IN, P.AXLE_Z))
    pr['skid'] = P.skid()
    pr['plunger'] = P.plunger()
    pr['face_bracket'] = P.face_bracket()
    pr['tail'] = P.tail()
    pr['servo_clip'] = P.servo_clip()
    pr['usb_bezel'] = P.usb_bezel()
    return pr


def to_mesh(wpobj, tol=0.03):
    shape = wpobj.val() if hasattr(wpobj, 'val') else wpobj
    if hasattr(wpobj, 'solids') and len(wpobj.solids().vals()) > 1:
        shape = cq.Compound.makeCompound(wpobj.solids().vals())
    vs, fs = shape.tessellate(tol, 0.2)
    m = trimesh.Trimesh(np.array([v.toTuple() for v in vs]), np.array(fs), process=True)
    return clean(m)


def clean(m):
    m.merge_vertices(digits_vertex=5)
    m.update_faces(m.nondegenerate_faces(height=1e-6))
    m.remove_unreferenced_vertices()
    m.merge_vertices(digits_vertex=5)
    if not m.is_watertight:
        trimesh.repair.fill_holes(m)
    trimesh.repair.fix_normals(m)
    return m


def inter_vol(a, b):
    try:
        r = a.intersection(b, engine='manifold')
        return float(r.volume) if r is not None and len(r.faces) else 0.0
    except Exception:
        return float('nan')


# intended contacts: (part, envelope) pairs that are allowed to overlap a little
INTENDED = {('wheel_r', 'motors'): 'D-bore flat on the round shaft model',
            ('wheel_l', 'motors'): 'D-bore flat on the round shaft model',
            ('servo_clip', 'servo'): '0.4 mm crush ribs on the case bottom',
            ('base', 'speaker'): 'pegs in the ear holes of the CAD model',
            ('face_bracket', 'face'): 'pegs through the backpack holes (holes not modeled)'}

if __name__ == '__main__':
    env = envelopes()
    pr = parts()
    M = {k: to_mesh(v) for k, v in pr.items()}
    E = {k: to_mesh(v) for k, v in env.items()}
    for k, m in list(M.items()) + list(E.items()):
        if not m.is_watertight:
            print('NOT WATERTIGHT', k)
    print('\n=== part vs electronics (mm^3 overlap) ===')
    for pk, pm in M.items():
        row = []
        for ek, em in E.items():
            if pk.startswith('wheel') and ek == 'wheels':
                continue
            v = inter_vol(pm, em)
            if v > 0.05 or v != v:
                tag = ' (intended)' if (pk, ek) in INTENDED else ''
                row.append(f'{ek}={v:.2f}{tag}')
        print(f'{pk:13s}', ', '.join(row) if row else 'clear')
    print('\n=== part vs part ===')
    keys = list(M)
    for i in range(len(keys)):
        for j in range(i + 1, len(keys)):
            v = inter_vol(M[keys[i]], M[keys[j]])
            if v > 0.05 or v != v:
                print(f'{keys[i]} x {keys[j]} = {v:.2f}')
    print('\n=== envelope vs envelope (electronics among themselves) ===')
    ek = list(E)
    for i in range(len(ek)):
        for j in range(i + 1, len(ek)):
            if {ek[i], ek[j]} <= {'pcb', 'pcb_parts', 'pcb_pins'}:
                continue
            v = inter_vol(E[ek[i]], E[ek[j]])
            if v > 0.05:
                print(f'{ek[i]} x {ek[j]} = {v:.2f}')
    print('\n=== shell lowering (shell and what it carries, raised by dz) ===')
    stack = trimesh.util.concatenate([M['base'], M['wheel_r'], M['wheel_l'], E['pcb'], E['pcb_parts'],
                                      E['battery'], E['motors'], E['speaker'], E['usb_plug']])
    carried = trimesh.util.concatenate([M['shell'], M['face_bracket'], M['servo_clip'], M['usb_bezel'], E['face'],
                                        E['servo'], E['usb_head']])
    bad = []
    for dz in [0.5, 1, 2, 3, 5, 8, 12, 16, 20, 25, 30, 40, 50, 60]:
        moved = carried.copy(); moved.apply_translation((0, 0, dz))
        v = 0.0
        for part in stack.split(only_watertight=False):
            v += max(inter_vol(moved, part), 0)
        if v > 0.05:
            bad.append((dz, round(v, 2)))
    print('collisions while lowering:', bad if bad else 'none')
    print('\n=== mass (PLA 1.24 g/cm3) ===')
    tot = 0
    for k, m in M.items():
        g = m.volume / 1000 * 1.24
        tot += g
        print(f'{k:13s} {g:6.1f} g')
    print(f'printed total {tot:.1f} g')
    allb = np.array([m.bounds for k, m in M.items()])
    print('overall X %.1f..%.1f (%.1f)  Y %.1f..%.1f (%.1f)  Z %.1f..%.1f (%.1f)' % (
        allb[:, 0, 0].min(), allb[:, 1, 0].max(), allb[:, 1, 0].max() - allb[:, 0, 0].min(),
        allb[:, 0, 1].min(), allb[:, 1, 1].max(), allb[:, 1, 1].max() - allb[:, 0, 1].min(),
        allb[:, 0, 2].min(), allb[:, 1, 2].max(), allb[:, 1, 2].max() - allb[:, 0, 2].min()))
    for k, m in M.items():
        b = m.bounds
        print(f'{k:13s} bbox X {b[0][0]:7.1f}..{b[1][0]:7.1f}  Y {b[0][1]:7.1f}..{b[1][1]:7.1f}  Z {b[0][2]:6.1f}..{b[1][2]:6.1f}')
