"""Export print files, STEP files, the reference assembly, and 3MF plates (v2)."""
import os, sys, shutil, json, math
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import numpy as np
import cadquery as cq
import trimesh
import purr_cad as P
import assembly as A

OUT = os.path.join(HERE, 'out', 'Purrceptron_Shell_v2.1')
for sub in ['stl', 'step', 'images', 'source', '3mf']:
    os.makedirs(os.path.join(OUT, sub), exist_ok=True)

pr = A.parts()
env = A.envelopes()


# ------------------------------------------------------------------ fit test coupon
def fit_test():
    """Checks every fit that depends on a purchased part before the long prints."""
    t0, t1 = 0.0, 2.0                                   # slab
    c = P.box(0, 78, 0, 50, t0, t1)
    # 1. N20 face bracket replica: same plate, slots, counterbores and shaft hole as the base
    ax, az = 14.0, t1 + (P.AXLE_Z - P.PLATE_Z1)         # same height above the plate as in the base
    yi, yo = 26.0, 26.0 + P.MB_T                         # motor side at yi, screw heads at yo
    c = c.union(P.box(ax - 9.0, ax + 9.0, yi, yo, t1, az + 8.5))
    cut = P.cyl_y(ax, az, yi - 1, yo + 1, P.SHAFT_HOLE)
    for sx in (-1, 1):
        xc = ax + sx * P.M16_PITCH / 2
        cut = cut.union(P.slot_y(xc, az, yi - 1, yo + 1, 2 * P.M16_SLOT + P.M16_CLEAR, P.M16_CLEAR))
        cut = cut.union(P.slot_y(xc, az, yi + P.MB_UNDER_HEAD, yo + 1, 2 * P.M16_SLOT + P.M16_HEAD, P.M16_HEAD))
    c = c.cut(cut)
    c = c.cut(P.box(ax - 6.5, ax + 6.5, 0, yi, t1 - 0.3, t1 + 0.01))      # same 0.3 relief under the motor
    # 2. wheel D bore
    c = c.union(P.cyl_z(34, 12, t1, t1 + P.WHEEL_W, 9.0))
    c = c.cut(P.wp().center(34, 12).circle(1.5).extrude(20).translate((0, 0, -1)).cut(P.box(35, 37, 0, 30, -2, 20)))
    # 3. M3 thread-forming hole
    c = c.union(P.cyl_z(46, 12, t1, t1 + 8.0, 7.0)).cut(P.cyl_z(46, 12, t1 - 1, t1 + 9, P.M3_PILOT))
    # 4. LED backpack peg and 5. plunger hole
    c = c.union(P.cyl_z(56, 12, t1, t1 + 4.0, 1.7))
    c = c.cut(P.cyl_z(66, 12, -1, t1 + 1, P.PLUNGER_HOLE))
    # 4b. flat-head M3 seat: countersunk clearance hole in the 2 mm slab, same as under the base plate
    c = c.cut(P.cyl_z(74, 12, -1, t1 + 1, P.M3_CLEAR)).cut(P.csk(74, 12, t1, (0, 0, 1)))
    # 6. rear wall sample with the shell's generic USB-C opening (bezel prints on the same plate)
    wy0, wy1 = 40.0, 40.0 + P.WALL
    uc_x, uc_z = 22.0, t1 + 9.0
    c = c.union(P.box(1.0, 43.0, wy0, wy1, t1, t1 + 18.0))
    w, h, r = P.USB_OPEN
    c = c.cut(P.wp('XZ', (0, wy1 + 1, 0)).placeSketch(P.rrect_sk(uc_x, uc_z, w, h, r)).extrude(P.WALL + 2))
    smin, smax, sw = P.USB_SLOT
    for sx in (-1, 1):
        c = c.cut(P.slot_y(uc_x + sx * (smin + smax) / 2, uc_z, wy0 - 1, wy1 + 1, smax - smin + sw, sw))
    # 7. rear wall sample with the servo shaft hole and the horn recess (outside face toward +Y)
    sc_x, sc_z = 61.0, t1 + 10.0
    c = c.union(P.box(50.0, 72.0, wy0, wy1, t1, t1 + 20.0))
    c = c.cut(P.cyl_y(sc_x, sc_z, wy1 - P.SV_RECESS_T, wy1 + 1, P.SV_RECESS_D))
    c = c.cut(P.cyl_y(sc_x, sc_z, wy0 - 1, wy1 + 1, P.SV_HOLE))
    return c


# ------------------------------------------------------------------ print orientation
def orient(name, w):
    if name in ('shell', 'base'):
        return w.translate((0, 0, -P.PLATE_Z0))
    if name == 'wheel':
        return w.rotate((0, 0, 0), (1, 0, 0), 180).translate((0, 0, P.WHEEL_W))
    if name == 'skid':
        return w.rotate((0, 0, 0), (1, 0, 0), 180).translate((-P.SKID_X, 0, P.PLATE_Z0))
    if name == 'plunger':
        z1 = P.BODY['roof'] + P.PLUNGER_PROUD + 2.5
        return w.translate((-P.SW1_X, -P.SW1_Y, 0)).rotate((0, 0, 0), (1, 0, 0), 180).translate((0, 0, z1))
    if name == 'face_bracket':
        w = w.rotate((0, 0, 0), (0, 1, 0), -90)
    elif name == 'usb_bezel':
        w = w.rotate((0, 0, 0), (0, 1, 0), 90)
    elif name in ('tail', 'servo_clip'):
        w = w.rotate((0, 0, 0), (1, 0, 0), 90)
    else:
        return w
    bb = w.val().BoundingBox()
    return w.translate((-(bb.xmin + bb.xmax) / 2, -(bb.ymin + bb.ymax) / 2, -bb.zmin))


def mesh_of(w):
    return A.to_mesh(w, tol=0.02)


printables = {
    'shell': pr['shell'],
    'base': pr['base'],
    'wheel': P.wheel(),
    'tail': pr['tail'],
    'face_bracket': pr['face_bracket'],
    'servo_clip': pr['servo_clip'],
    'usb_bezel': pr['usb_bezel'],
    'plunger': pr['plunger'],
    'skid': pr['skid'],
    'tire_TPU_optional': P.tire(),
    'fit_test': fit_test(),
}
orient_key = {'tire_TPU_optional': 'tire', 'fit_test': 'fit'}

meshes = {}
report = {}
for name, w in printables.items():
    ow = orient(orient_key.get(name, name), w)
    m = mesh_of(ow)
    bb = m.bounds
    assert m.is_watertight, name
    assert abs(bb[0][2]) < 1e-3, (name, bb)
    m.export(os.path.join(OUT, 'stl', f'{name}.stl'))
    meshes[name] = m
    report[name] = dict(size_mm=[round(float(x), 1) for x in (bb[1] - bb[0])], grams=round(m.volume / 1000 * 1.24, 1),
                        watertight=bool(m.is_watertight))
    cq.exporters.export(w, os.path.join(OUT, 'step', f'{name}.step'))
    print(name, report[name])
json.dump(report, open(os.path.join(OUT, 'report.json'), 'w'), indent=1)

# ------------------------------------------------------------------ reference assembly (STEP)
asm = cq.Assembly(name='purrceptron_v2_1')
col = {'shell': (1.0, 0.92, 0.78), 'base': (0.70, 0.78, 0.88), 'small': (1.0, 0.6, 0.38), 'dark': (0.2, 0.2, 0.22)}
asm.add(pr['shell'], name='shell', color=cq.Color(*col['shell']))
asm.add(pr['base'], name='base', color=cq.Color(*col['base']))
asm.add(pr['wheel_r'], name='wheel_right', color=cq.Color(*col['dark']))
asm.add(pr['wheel_l'], name='wheel_left', color=cq.Color(*col['dark']))
asm.add(pr['tail'], name='tail', color=cq.Color(*col['shell']))
asm.add(pr['face_bracket'], name='face_bracket', color=cq.Color(*col['small']))
asm.add(pr['servo_clip'], name='servo_clip', color=cq.Color(*col['small']))
asm.add(pr['usb_bezel'], name='usb_bezel', color=cq.Color(*col['small']))
asm.add(pr['plunger'], name='plunger', color=cq.Color(*col['small']))
asm.add(pr['skid'], name='skid', color=cq.Color(*col['dark']))
ecol = {'pcb': (0.1, 0.45, 0.2), 'pcb_parts': (0.25, 0.25, 0.27), 'battery': (0.75, 0.75, 0.8), 'motors': (0.6, 0.6, 0.62),
        'speaker': (0.15, 0.15, 0.17), 'face': (0.1, 0.1, 0.1), 'servo': (0.2, 0.3, 0.8), 'horn': (0.9, 0.9, 0.9),
        'usb_plug': (0.3, 0.3, 0.3), 'usb_head': (0.3, 0.3, 0.3)}
for k, cc in ecol.items():
    asm.add(env[k], name=f'REF_{k}', color=cq.Color(*cc))
asm.save(os.path.join(OUT, 'step', 'purrceptron_v2.1_assembly_with_electronics.step'))


# ------------------------------------------------------------------ 3MF plates for Bambu Studio
def place(m, x, y, rz=0):
    m = m.copy()
    if rz:
        m.apply_transform(trimesh.transformations.rotation_matrix(math.radians(rz), (0, 0, 1)))
    b = m.bounds
    m.apply_translation((x - (b[0][0] + b[1][0]) / 2, y - (b[0][1] + b[1][1]) / 2, -b[0][2]))
    return m


def save_3mf(objs, path):
    sc = trimesh.Scene()
    for n, m in objs:
        sc.add_geometry(m, node_name=n, geom_name=n)
    sc.export(path)


def check_plate(objs, label):
    for i, (n, m) in enumerate(objs):
        b = m.bounds
        assert b[0][0] > 2 and b[0][1] > 2 and b[1][0] < 254 and b[1][1] < 254, (label, n, b)
        for (n2, m2) in objs[i + 1:]:
            b2 = m2.bounds
            ov = not (b[1][0] + 3 < b2[0][0] or b2[1][0] + 3 < b[0][0] or b[1][1] + 3 < b2[0][1] or b2[1][1] + 3 < b[0][1])
            assert not ov, (label, n, n2)


p1 = [('shell', place(meshes['shell'], 128, 128))]
p2 = [('base', place(meshes['base'], 74, 66)),
      ('wheel_1', place(meshes['wheel'], 168, 24)), ('wheel_2', place(meshes['wheel'], 206, 24)),
      ('skid', place(meshes['skid'], 238, 24)),
      ('servo_clip', place(meshes['servo_clip'], 170, 62)),
      ('plunger', place(meshes['plunger'], 196, 62)),
      ('usb_bezel', place(meshes['usb_bezel'], 196, 104, rz=90)),
      ('tail', place(meshes['tail'], 228, 78)),
      ('face_bracket', place(meshes['face_bracket'], 74, 150, rz=90))]
p0 = [('fit_test', place(meshes['fit_test'], 118, 128)), ('usb_bezel', place(meshes['usb_bezel'], 196, 128, rz=90))]
pt = [('tire_1', place(meshes['tire_TPU_optional'], 108, 128)), ('tire_2', place(meshes['tire_TPU_optional'], 148, 128))]
for objs, lab in [(p1, 'plate1'), (p2, 'plate2'), (p0, 'plate0'), (pt, 'tires')]:
    check_plate(objs, lab)
save_3mf(p1, os.path.join(OUT, '3mf', 'plate1_shell_PLA_tree_supports.3mf'))
save_3mf(p2, os.path.join(OUT, '3mf', 'plate2_base_and_small_parts_PLA_no_supports.3mf'))
save_3mf(p0, os.path.join(OUT, '3mf', 'plate0_fit_test.3mf'))
save_3mf(pt, os.path.join(OUT, '3mf', 'optional_tires_TPU.3mf'))

# ------------------------------------------------------------------ source
os.makedirs(os.path.join(OUT, 'source', 'ref'), exist_ok=True)
for f in ['purr_cad.py', 'assembly.py', 'export.py', 'render.py', 'docimages.py', 'pcbpads.py', 'courtyards.json', 'pads.json']:
    shutil.copy(os.path.join(HERE, f), os.path.join(OUT, 'source', f))
for f in ['speaker_3351.step', 'matrix_1048.step', 'LICENSE_Adafruit_CAD_Parts.txt']:
    shutil.copy(os.path.join(HERE, 'ref', f), os.path.join(OUT, 'source', 'ref', f))
print('done')
