"""Preview images for the v2 build guide."""
import sys, os, pickle
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import numpy as np, trimesh
from PIL import Image, ImageDraw, ImageFont
import assembly as A, purr_cad as P, render as R

OUT = os.path.join(HERE, 'out', 'Purrceptron_Shell_v2.1', 'images')
os.makedirs(OUT, exist_ok=True)
if os.path.exists(os.path.join(HERE, 'meshes.pkl')) and '--rebuild' not in sys.argv:
    M, E = pickle.load(open(os.path.join(HERE, 'meshes.pkl'), 'rb'))
else:
    env = A.envelopes(); pr = A.parts()
    M = {k: A.to_mesh(v) for k, v in pr.items()}
    E = {k: A.to_mesh(v) for k, v in env.items()}
    pickle.dump((M, E), open(os.path.join(HERE, 'meshes.pkl'), 'wb'))

SHELL = (0.98, 0.90, 0.76); BASE = (0.66, 0.75, 0.86); SMALL = (1.0, 0.60, 0.36); DARK = (0.22, 0.22, 0.24)
PCB = (0.12, 0.45, 0.22); PARTS = (0.25, 0.25, 0.27); BATT = (0.78, 0.78, 0.82); FACE = (0.08, 0.08, 0.08)
SERVO = (0.18, 0.32, 0.8); COPPER = (0.85, 0.45, 0.2); MOTOR = (0.6, 0.6, 0.62); SPK = (0.15, 0.15, 0.17)
USB = (0.35, 0.35, 0.38); HORN = (0.92, 0.92, 0.92)
FONT = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf', 24)


def label(path, items, world_to_px):
    im = Image.open(path).convert('RGB'); d = ImageDraw.Draw(im)
    for txt, p, q in items:
        p = world_to_px(*p); q = world_to_px(*q)
        d.line([p, q], fill=(60, 60, 60), width=2)
        d.ellipse([p[0] - 4, p[1] - 4, p[0] + 4, p[1] + 4], fill=(200, 60, 30))
        w = d.textlength(txt, font=FONT); qx = q[0] - w / 2
        d.rectangle([qx - 6, q[1] - 16, qx + w + 6, q[1] + 16], fill=(255, 255, 255))
        d.text((qx, q[1] - 13), txt, fill=(20, 20, 20), font=FONT)
    im.save(path)


ext = [(M['shell'], SHELL, 1), (M['tail'], SHELL, 1), (M['plunger'], SMALL, 1), (M['wheel_r'], DARK, 1),
       (M['wheel_l'], DARK, 1), (M['skid'], DARK, 1), (E['face'], FACE, 1), (M['usb_bezel'], SMALL, 1)]
R.render(ext, f'{OUT}/01_front.png', view=(1, -0.85, 0.42), zoom=1.25, size=(1400, 1050))
R.render(ext + [(E['horn'], HORN, 1)], f'{OUT}/02_rear.png', view=(-1, -0.75, 0.38), zoom=1.25, size=(1400, 1050))


def moved(m, dz=0, dx=0, dy=0):
    c = m.copy(); c.apply_translation((dx, dy, dz)); return c


ex = [(moved(M['shell'], 100), SHELL, 1), (moved(M['tail'], 100, -14), SHELL, 1), (moved(M['plunger'], 140), SMALL, 1),
      (moved(E['face'], 100), FACE, 1), (moved(M['face_bracket'], 100, -18), SMALL, 1),
      (moved(E['servo'], 100, 16), SERVO, 1), (moved(M['servo_clip'], 100, 30), SMALL, 1),
      (moved(E['usb_head'], 100, 22), USB, 1), (moved(M['usb_bezel'], 100, -26), SMALL, 1),
      (moved(E['pcb'], 40), PCB, 1), (moved(E['pcb_parts'], 40), PARTS, 1),
      (E['motors'], MOTOR, 1), (moved(M['wheel_r'], 0, 0, -12), DARK, 1), (moved(M['wheel_l'], 0, 0, 12), DARK, 1),
      (E['battery'], BATT, 1), (E['speaker'], SPK, 1),
      (M['base'], BASE, 1), (moved(M['skid'], -14), DARK, 1)]
R.render(ex, f'{OUT}/03_exploded.png', view=(1, -1.0, 0.55), zoom=1.15, size=(1300, 1500))


# side section through the middle, with labels
def cut(m, y):
    try:
        r = m.slice_plane((0, y, 0), (0, 1, 0), cap=True)
        return r if r is not None and len(r.faces) else None
    except Exception:
        return None


cols = {'usb_bezel': SMALL, 'shell': SHELL, 'tail': SHELL, 'base': BASE, 'wheel_r': DARK, 'wheel_l': DARK, 'skid': DARK, 'plunger': SMALL,
        'face_bracket': SMALL, 'servo_clip': SMALL}
ecol = {'pcb': PCB, 'pcb_parts': PARTS, 'pcb_pins': (0.8, 0.7, 0.2), 'battery': BATT, 'motors': MOTOR, 'speaker': SPK,
        'face': FACE, 'servo': SERVO, 'horn': HORN}
items, pts = [], []
for k, m in list(M.items()) + [(k, m) for k, m in E.items() if k in ecol]:
    c = cut(m, -3.0)
    if c is not None:
        items.append((c, cols.get(k, ecol.get(k, (0.8, 0.8, 0.8))), 1)); pts.append(c.bounds)
W, H = 1600, 1000
R.render(items, f'{OUT}/04_section.png', view=(0, -1, 0), parallel=True, zoom=1.1, size=(W, H))
b = np.array(pts); wx0, wx1 = b[:, 0, 0].min(), b[:, 1, 0].max(); wz0, wz1 = b[:, 0, 2].min(), b[:, 1, 2].max()
a = np.asarray(Image.open(f'{OUT}/04_section.png').convert('RGB')).astype(int)
ys, xs = np.nonzero(a.sum(axis=2) < 740); px0, px1, py0, py1 = xs.min(), xs.max(), ys.min(), ys.max()


def to_px(x, z):
    return (px0 + (x - wx0) / (wx1 - wx0) * (px1 - px0), py1 - (z - wz0) / (wz1 - wz0) * (py1 - py0))


label(f'{OUT}/04_section.png', [
    ('LED matrix + face bracket', (60, 53), (72, 96)), ('speaker, facing down', (48, 22), (78, 3)),
    ('N20 motor', (21, 17), (36, -6)), ('battery', (-13, 15), (-18, -6)), ('PCB on snap clips', (-20, 27), (-6, 46)),
    ('tail servo', (-58, 51), (-45, 75)), ('servo clip', (-42, 50), (-22, 62)), ('skid', (-61, 4), (-82, -6)),
    ('tail', (-79, 80), (-98, 92))], to_px)

lay = [(M['base'], BASE, 1), (M['wheel_r'], DARK, 1), (M['wheel_l'], DARK, 1), (E['motors'], MOTOR, 1),
       (E['battery'], BATT, 0.9), (E['speaker'], SPK, 1)]
R.render(lay, f'{OUT}/05_base_layout.png', view=(0.35, -0.55, 1.0), zoom=1.25, size=(1400, 1050))
R.render([(M['base'], BASE, 1)], f'{OUT}/06_base_only.png', view=(0.45, -0.6, 1.0), zoom=1.25, size=(1400, 1050))
R.render(lay + [(E['pcb'], PCB, 1), (E['pcb_parts'], PARTS, 1), (E['usb_plug'], USB, 1)], f'{OUT}/07_base_with_pcb.png',
         view=(0.45, -0.6, 1.0), zoom=1.25, size=(1400, 1050))

# touch pad map
pads = []


def patch(x0, x1, y0, y1, z0, z1):
    bx = trimesh.creation.box(extents=(x1 - x0, y1 - y0, z1 - z0)); bx.apply_translation(((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2))
    return bx


roof_o = P.BODY['roof']; head_o = P.HEAD['top']
for (xa, xb) in P.BACK_PADS_X:
    pads.append(patch(xa, xb, -13, 13, roof_o, roof_o + 0.6))
pads.append(patch(26, 50, -12, 12, head_o, head_o + 0.6))
pads.append(patch(-42, -16, -P.BODY['hy'] - 0.6, -P.BODY['hy'], 22, 44))
pads.append(patch(-42, -16, P.BODY['hy'], P.BODY['hy'] + 0.6, 22, 44))
pads.append(patch(P.BODY['x1'], P.BODY['x1'] + 0.6, -13, 13, 14, 32))
pads.append(patch(P.SKID_X - 8.0, P.SKID_X + 9.5, -20, 20, P.PLATE_Z0 - 0.6, P.PLATE_Z0))
padmesh = trimesh.util.concatenate(pads)
R.render([(M['shell'], SHELL, 0.55), (padmesh, COPPER, 1), (M['base'], BASE, 0.5)], f'{OUT}/08_touch_pads.png',
         view=(0.9, -0.9, 0.7), zoom=1.25, size=(1400, 1050))

# motor bracket close-ups
R.render([(M['base'], BASE, 1)], f'{OUT}/09_motor_bracket_outside.png', view=(0.25, -1.0, 0.35),
         focal=(21, -44, 17), dist=70, size=(1200, 900))
R.render([(M['base'], BASE, 1), (E['motors'], MOTOR, 1), (M['wheel_r'], DARK, 0.25)], f'{OUT}/10_motor_mounted.png',
         view=(0.35, -1.0, 0.75), focal=(21, -40, 16), dist=110, size=(1200, 900))

# rear port and servo seat
R.render([(M['shell'], SHELL, 1), (M['tail'], SHELL, 1), (E['horn'], HORN, 1), (M['usb_bezel'], SMALL, 1)], f'{OUT}/11_rear_port.png',
         view=(-1.0, -0.35, 0.15), focal=(-73, -8, 45), dist=150, size=(1200, 900))
R.render([(M['shell'], SHELL, 1), (M['servo_clip'], SMALL, 1), (E['servo'], SERVO, 1), (E['usb_head'], USB, 1),
          (M['plunger'], SMALL, 1)],
         f'{OUT}/12_shell_inside_servo_and_port.png', view=(0.9, -0.25, -0.9), focal=(-55, -8, 45), dist=150,
         size=(1200, 900))
R.render([(M['shell'], SHELL, 1), (M['face_bracket'], SMALL, 1), (M['plunger'], SMALL, 1), (M['servo_clip'], SMALL, 1)],
         f'{OUT}/13_shell_inside.png', view=(0.25, -0.55, -1.0), up=(1, 0, 0), zoom=1.2, size=(1400, 1050))
print('images done')
