"""Purrceptron shell and chassis v2.1, parametric CadQuery model.

Frame: X forward (face), Y to the pet's left, Z up, ground at z = 0, origin at
the body center. All sizes in mm.

Parts
  shell        top shell: body, head, ears, eye windows, servo seat, USB-C port, plunger guide
  base         base plate: N20 face-mount brackets, wheel notches, PCB clips, battery and
               speaker seats with strap loops, skid mount
  wheel        32 mm wheel for the N20 3 mm D shaft, O-ring groove
  tire         optional TPU ring for the wheel groove
  skid         rear skid
  tail         tail glued to the servo horn, curls forward over the back
  servo_clip   holds the servo against the rear wall (one M3 screw)
  usb_bezel    outside cover of the USB-C port, holes for the cable's own two screws
  plunger      power button plunger
  face_bracket clamps the 16x8 LED backpack behind the eye windows

Source of every part dimension is listed next to the number. Numbers marked
"not published" are ranges the design tolerates, not single assumed values.
"""
import math
import numpy as np
import cadquery as cq

# ----------------------------------------------------------------- global layout
WALL = 2.0                 # shell wall
PLATE_Z0, PLATE_Z1 = 9.0, 11.0   # base plate bottom / top (ground clearance 9 mm)
RIM_Z = PLATE_Z0           # shell rim sits flush with the plate bottom
FIT = 0.25                 # plate-to-shell clearance per side

# v2: body is 7 mm longer at the back so a 90 degree USB-C plug fits behind J1
BODY = dict(x0=-73.0, x1=66.0, hy=57.0, roof=62.0,
            r_front=10.0, r_rear=22.0,         # plan corners
            r_top_front=18.0, r_top_rear=6.0,  # side profile, top corners
            r_top_side=20.0)                    # front profile, top corners
HEAD = dict(x0=8.0, x1=66.0, hy=49.0, top=80.0,
            r_front=12.0, r_rear=18.0,
            r_top_front=11.0, r_top_rear=18.0, r_top_side=18.0)
X_IN_REAR = BODY['x0'] + WALL      # -71
X_IN_FRONT = BODY['x1'] - WALL     # 64
ROOF_IN = BODY['roof'] - WALL      # 60

# PCB (90 x 80, no holes, from the KiCad file). Board-local u along +X, v along +Y.
PCB_X0, PCB_Y0 = -61.0, -43.0
PCB_W, PCB_H, PCB_T = 90.0, 80.0, 1.6
PCB_ZB = 26.0
PCB_ZT = PCB_ZB + PCB_T

def pcb_xy(u, v):
    return (PCB_X0 + u, PCB_Y0 + v)

# ------------------------------------------------- drive: SparkFun ROB-28633 N20
AXLE_X, AXLE_Z = 21.0, 16.0
MOTOR_W, MOTOR_H = 12.0, 10.0      # SparkFun: 12 x 10 mm gearbox profile
SHAFT_LEN, SHAFT_D = 10.0, 3.0     # SparkFun: 10 mm long 3 mm D shaft
MOTOR_LEN_NOM = 31.5               # SparkFun lists 41.5 mm overall; 41.5 - 10 shaft
MOTOR_LEN_MAX = 41.5               # room is kept for 41.5 behind the face as well
GEARBOX_FACE = 42.5                # |Y| of the gearbox face = inner face of the bracket
MB_T = 3.0                         # bracket plate
MB_UNDER_HEAD = 1.6                # plastic under each M1.6 head (Pololu sells M1.6 x 3 for this face)
M16_PITCH = 9.0                    # Pololu N20 drawing: 2 x M1.6 at 4.5 + 4.5 mm
M16_SLOT = 0.6                     # holes are slots +-0.6 mm, so 7.8 .. 10.2 mm pitch fits
M16_CLEAR = 2.0                    # printed clearance hole for M1.6
M16_HEAD = 3.8                     # counterbore, ISO 7045 M1.6 pan head is 3.2 mm max
SHAFT_HOLE = 5.4                   # clears the gearbox bushing
WHEEL_D, WHEEL_W = 32.0, 7.0
WHEEL_IN = 46.5                    # |Y| of the wheel's inner face (1 mm from the bracket)

# battery (Adafruit 328): page 50 x 60 x 7.3, Adafruit CAD 47.7 x 61 x 7.9. Seat fits the larger of each.
BATT = dict(x0=-38.0, x1=12.0, hy=30.5, z0=PLATE_Z1, z1=PLATE_Z1 + 7.9)
BATT_LOOP_X = (BATT['x0'] + BATT['x1']) / 2

# speaker (Adafruit 3351): datasheet 70 x 30 +-0.3, height 16.5 +-0.5; Adafruit CAD 70 x 30 x 19.7,
# ears 1.0 mm above the cone face, holes 3.0 on 64 x 24 (product page: 3.4 on 63 x 24). Face down.
SPK_CX = 48.3
SPK_L, SPK_W, SPK_H = 70.0, 30.0, 19.7
SPK_EAR_Z = 1.0
SPK_SO = 2.5                        # ears rest on 2.5 mm pads, so the cone face is 1.5 mm off the plate
SPK_CONE_Z = PLATE_Z1 + SPK_SO - SPK_EAR_Z
SPK = dict(x0=SPK_CX - SPK_W / 2, x1=SPK_CX + SPK_W / 2, hy=SPK_L / 2, z0=SPK_CONE_Z, z1=SPK_CONE_Z + SPK_H)
SPK_PEGS = [(SPK_CX + sx * 12.0, sy * 31.75) for sx in (-1, 1) for sy in (-1, 1)]   # fits 63 and 64 spacing
SPK_LOOP_X = 42.0                    # strap runs over the speaker here, clear of the face bracket

# face: Adafruit 16x8 1.2" backpack. Eagle board: 72.39 x 32.0, 2.0 mm holes at (+-34.29, +-13.97).
# Adafruit 1.2" 8x8 CAD: matrix front face 8.0 mm in front of the backpack PCB.
FACE_ZC = 53.0
MATRIX_T, BP_T = 8.0, 1.57
BP_X1 = X_IN_FRONT - MATRIX_T              # backpack PCB front face, X = 56.0
BP_X0 = BP_X1 - BP_T                       # backpack PCB back face, X = 54.43
BP_HOLES = [(sy * 34.29, FACE_ZC + sz * 13.97) for sy in (-1, 1) for sz in (-1, 1)]
BRK_T = 2.5
BRK_X1 = BP_X0 - 2.9                       # bracket front face
BRK_X0 = BRK_X1 - BRK_T
BRK_BOSS_GAP = 1.8                          # bosses stop short: clamps a 6.5 to 9.5 mm matrix stack
BRK_SCREWS = [(-42.0, FACE_ZC), (42.0, FACE_ZC)]
WINDOW = dict(hy=31.2, z0=FACE_ZC - 15.2, z1=FACE_ZC + 15.2, r=2.0)

# servo (TowerPro SG92R configure table: A 34.5 base to shaft top, B 22.8 case length, C 26.7 base to
# gear-tower top, D 12.6 case width, E 32.5 over the ears, F 16.0 base to ear underside; headline
# 23 x 12.2 x 27). Hole spacing, ear thickness and shaft position are not published, so the mount
# does not use them: the gear-tower top sits on the rear wall, the shaft centers it in a hole, and a
# clip presses the case bottom. Shaft-to-near-end distance tolerated: 4 to 8 mm.
SERVO_Z = 51.0
SV_A, SV_C, SV_E, SV_F = 34.5, 26.7, 32.5, 16.0
SV_B_MAX, SV_D_MAX = 23.0, 12.6
SV_S_RANGE = (4.0, 8.0)
SV_TOWER_X = X_IN_REAR                     # gear-tower top against the wall
SV_BASE_X = X_IN_REAR + SV_C               # case bottom, X = -44.3
SV_SHAFT_TOP_X = X_IN_REAR - (SV_A - SV_C)  # X = -78.8
SV_Y0 = -(SV_B_MAX - SV_S_RANGE[0])        # case extends toward -Y from the shaft (away from the plunger)
SV_Y1 = SV_S_RANGE[1]
SV_HOLE = 7.5                              # shaft hole in the rear wall
SV_RECESS_D, SV_RECESS_T = 16.0, 1.0       # outside recess around the hole for horn room
SV_GUIDE_TOP = SERVO_Z - SV_D_MAX / 2 - 0.2  # top of the guide under the case
SV_CLIP_Y = (-10.0, 1.0)                   # inside the case bottom for every shaft position
SV_CLIP_SCREW = (SV_BASE_X + 2.7, -4.5)    # (X, Y) of the clip screw
SV_GUIDE_Y = (-15.5, 9.0)

# tail
TAIL_TI = SV_SHAFT_TOP_X + 2.5             # tail inner face, 2.5 mm into the horn arm
TAIL_TO = TAIL_TI - 4.7                    # tail base outer face
TAIL_TH = 11.0                             # thickness along Y (flat profile)

# power button SW1 (6x6 tactile, 5 mm tall) and plunger
SW1_X, SW1_Y = pcb_xy(5.36, 71.15)
SW1_TOP = PCB_ZT + 5.0
PLUNGER_D, PLUNGER_HOLE = 5.0, 5.8
PLUNGER_PROUD = 1.5

# USB-C panel-mount extension (90 degree male end into J1). The female head sits inside the rear
# wall; its two screws go through a small printed bezel and the wall into the head's ears. Sellers do
# not publish the head's dimensions, so the shell has a generic opening (screw spacing 18 to 28 mm)
# and only the bezel carries the cable-specific numbers below. SparkFun CAB-15455 publishes 18 mm.
USB_Y, USB_Z = -17.5, 37.5
USB_OPEN = (16.0, 10.0, 2.0)               # generic window in the shell: w, h, corner r
USB_SLOT = (9.0, 14.0, 3.6)                # screw slot offsets from center (18..28 mm spacing), width
USB_HOLE_SPACING = 18.0                    # bezel: center distance of the head's two screws
USB_NOSE = (12.4, 7.0)                     # bezel: front of the head (window = this + 0.4)
USB_BEZEL = (34.0, 15.0, 3.0, 1.5)         # bezel outline w, h, corner r, thickness
USB_HEAD_ZONE = dict(x0=X_IN_REAR, x1=-43.0, y0=USB_Y - 6.5, y1=USB_Y + 6.5, z0=USB_Z - 4.25, z1=USB_Z + 4.25)
J1_PLUG_ZONE = dict(x0=X_IN_REAR, x1=-61.6, y0=11.0, y1=25.0, z0=PLATE_Z1, z1=35.0)

# M3 screws: all eight are M3 x 10 flat-head (countersunk) Phillips, free in the ECE 445 self-service
# drawers (Cabinet 3, Drawer 15). Every head sits in a 90 degree countersink. A flat-head screw's
# length includes the head, so the tip always ends 10 mm from the surface the head is flush with.
M3_PILOT, M3_CLEAR = 2.7, 3.4
M3_CSK = 6.3                       # countersink top diameter = ISO 7046 M3 head theoretical max, so heads sit flush
# shell-to-base screws: up through the base plate into bosses in the shell
SHELL_SCREWS = [(55.0, 51.0), (55.0, -51.0), (-61.0, 48.0), (-61.0, -48.0)]
SHELL_BOSS_D = [8.5, 8.5, 9.5, 9.5]   # sized so each boss fuses with the side wall
SHELL_BOSS_H = 10.5                   # boss from the plate top up; pilot 9.5 deep (tip lands 1.5 short)

# skid
SKID_X = -61.0

# PCB retention (board-local u positions)
CLIPS = [(38.0, 0.0, -1), (58.0, 0.0, -1), (30.0, PCB_H, +1), (59.0, PCB_H, +1)]  # (u, v_edge, dir)
FRONT_STOPS_V = [28.0, 48.0]
REAR_STOPS_V = [11.5, 77.7]

# touch pads (inner pockets, 0.4 mm deep, leaves 1.6 mm wall)
PAD_DEPTH = 0.4
BACK_PADS_X = [(-12.0, 4.0), (-32.0, -16.0), (-52.0, -36.0)]   # back 1 (front) .. back 3 (rear)
# --------------------------------------------------------------------- helpers

def wp(plane='XY', origin=(0, 0, 0)):
    return cq.Workplane(plane, origin=origin)


def box(x0, x1, y0, y1, z0, z1):
    x0, x1 = sorted((x0, x1)); y0, y1 = sorted((y0, y1)); z0, z1 = sorted((z0, z1))
    return (cq.Workplane('XY')
            .box(x1 - x0, y1 - y0, z1 - z0, centered=False)
            .translate((x0, y0, z0)))


def cyl_z(x, y, z0, z1, d):
    return wp('XY', (x, y, z0)).circle(d / 2).extrude(z1 - z0)


def cyl_x(y, z, x0, x1, d):
    # YZ plane normal is +X
    return wp('YZ', (x0, 0, 0)).center(y, z).circle(d / 2).extrude(x1 - x0)


def cyl_y(x, z, y0, y1, d):
    # XZ plane normal is -Y, so extrude from y1 toward y0
    y0, y1 = sorted((y0, y1))
    return wp('XZ', (0, y1, 0)).center(x, z).circle(d / 2).extrude(y1 - y0)


def csk(x, y, z, direction, d_top=None, d_hole=None):
    """90 degree countersink at the surface point (x, y, z). direction points out of the material,
    toward where the screw head comes from."""
    d_top = M3_CSK if d_top is None else d_top
    d_hole = M3_CLEAR if d_hole is None else d_hole
    h = (d_top - d_hole) / 2
    dv = cq.Vector(*direction).normalized()
    base = cq.Vector(x, y, z) - dv * h
    cone = cq.Solid.makeCone(d_hole / 2, d_top / 2 + 1.0, h + 1.0, base, dv)
    return cq.Workplane('XY').add(cone)


def slot_y(x, z, y0, y1, length, width):
    """Slot along X (length incl. round ends), extruded through Y from y0 to y1."""
    y0, y1 = sorted((y0, y1))
    return wp('XZ', (0, y1, 0)).center(x, z).slot2D(length, width).extrude(y1 - y0)


def slot_x(y, z, x0, x1, length, width):
    """Slot along Y, extruded through X from x0 to x1."""
    return wp('YZ', (x0, 0, 0)).center(y, z).slot2D(length, width).extrude(x1 - x0)


def rrect_sk(cx, cy, w, h, r):
    sk = cq.Sketch().push([(cx, cy)]).rect(w, h)
    if r > 0:
        sk = sk.reset().vertices().fillet(r)
    return sk


def plan_sketch(x0, x1, hy, r_front, r_rear):
    sk = cq.Sketch().push([((x0 + x1) / 2, 0)]).rect(x1 - x0, 2 * hy)
    sk = sk.reset().vertices('>X').fillet(r_front)
    sk = sk.reset().vertices('<X').fillet(r_rear)
    return sk


def side_sketch(x0, x1, z0, z1, r_tf, r_tr):
    sk = cq.Sketch().push([((x0 + x1) / 2, (z0 + z1) / 2)]).rect(x1 - x0, z1 - z0)
    sk = sk.reset().vertices('>Y and >X').fillet(r_tf)
    sk = sk.reset().vertices('>Y and <X').fillet(r_tr)
    return sk


def front_sketch(hy, z0, z1, r_top):
    sk = cq.Sketch().push([(0, (z0 + z1) / 2)]).rect(2 * hy, z1 - z0)
    sk = sk.reset().vertices('>Y').fillet(r_top)
    return sk


def rounded_block(d, off=0.0, z_bottom=None):
    """Intersection of plan, side and front prisms, optionally offset inward."""
    x0, x1, hy = d['x0'] + off, d['x1'] - off, d['hy'] - off
    top = d.get('roof', d.get('top')) - off
    zb = (RIM_Z if z_bottom is None else z_bottom)
    big = 300
    plan = wp('XY', (0, 0, zb)).placeSketch(
        plan_sketch(x0, x1, hy, max(d['r_front'] - off, 0.5), max(d['r_rear'] - off, 0.5))).extrude(top - zb)
    side = wp('XZ').placeSketch(
        side_sketch(x0, x1, zb, top, max(d['r_top_front'] - off, 0.5), max(d['r_top_rear'] - off, 0.5))
    ).extrude(big, both=True)
    front = wp('YZ').placeSketch(front_sketch(hy, zb, top, max(d['r_top_side'] - off, 0.5))).extrude(big, both=True)
    return plan.intersect(side).intersect(front)


def prism_x(pts_yz, x0, x1):
    """Polygon in (Y, Z) extruded along +X from x0 to x1."""
    return wp('YZ', (x0, 0, 0)).polyline(pts_yz).close().extrude(x1 - x0)


def prism_y(pts_xz, y0, y1):
    """Polygon in (X, Z) extruded from y0 to y1."""
    y0, y1 = sorted((y0, y1))
    return wp('XZ', (0, y1, 0)).polyline(pts_xz).close().extrude(y1 - y0)


# ------------------------------------------------------------------------ shell

def ear(side):
    s = 1 if side > 0 else -1
    base_z = HEAD['top'] - 2.0
    e = (wp('XY', (36.0, s * 27.0, base_z)).rect(22.0, 15.0)
         .workplane(offset=HEAD['top'] + 17.5 - base_z).center(-3.0, s * 4.0).rect(3.0, 2.2)
         .loft(combine=True))
    try:
        e = e.edges('not(<Z)').fillet(0.9)
    except Exception:
        pass
    return e


def shell_body():
    outer = rounded_block(BODY).union(rounded_block(HEAD))
    outer = outer.union(ear(1)).union(ear(-1))
    inner = rounded_block(BODY, off=WALL, z_bottom=RIM_Z - 5).union(
        rounded_block(HEAD, off=WALL, z_bottom=RIM_Z - 5))
    return outer.cut(inner)


def servo_seat():
    """Guide under the servo case, with a block for the clip screw. Part of the shell."""
    zt = SV_GUIDE_TOP
    g = box(X_IN_REAR - 0.5, SV_BASE_X + 5.7, SV_GUIDE_Y[0], SV_GUIDE_Y[1], zt - 2.5, zt)
    # stiffening web from the wall along the guide
    g = g.union(box(X_IN_REAR - 0.5, SV_BASE_X - 0.3, 4.0, 6.0, zt - 6.0, zt))
    # clip block: clip stands on it, one M3 from below; a lip behind the clip takes the load
    g = g.union(box(SV_BASE_X - 0.3, SV_BASE_X + 5.7, SV_CLIP_Y[0] - 0.5, SV_CLIP_Y[1] + 0.5, zt - 4.0, zt))
    g = g.union(box(SV_BASE_X + 5.7, SV_BASE_X + 6.9, SV_CLIP_Y[0] - 0.5, SV_CLIP_Y[1] + 0.5, zt - 4.0, zt + 1.5))
    # clearance over J6 (speaker plug) on the PCB
    jx0, jy0 = pcb_xy(1.9 + 0.25, 36.4 + 0.25)
    jx1, jy1 = pcb_xy(7.4 - 0.25, 43.3 - 0.25)
    g = g.cut(box(jx0 - 0.6, jx1 + 0.6, jy0 - 0.6, jy1 + 0.6, 0, zt - 0.8))
    g = g.cut(cyl_z(SV_CLIP_SCREW[0], SV_CLIP_SCREW[1], zt - 7, zt + 1, M3_CLEAR))
    g = g.cut(csk(SV_CLIP_SCREW[0], SV_CLIP_SCREW[1], zt - 4.0, (0, 0, -1)))
    return g


def shell():
    s = shell_body()
    x_in_front = X_IN_FRONT
    x_in_rear = X_IN_REAR
    roof_in = ROOF_IN
    head_in = HEAD['top'] - WALL

    # --- screw bosses for the base (M3 thread-forming)
    for (x, y), d in zip(SHELL_SCREWS, SHELL_BOSS_D):
        s = s.union(cyl_z(x, y, PLATE_Z1, PLATE_Z1 + SHELL_BOSS_H, d))
    for (x, y) in SHELL_SCREWS:
        s = s.cut(cyl_z(x, y, PLATE_Z1 - 1, PLATE_Z1 + SHELL_BOSS_H - 1.0, M3_PILOT))

    # --- face bracket bosses, horizontal, with a 45 degree gusset underneath.
    # They stop BRK_BOSS_GAP short of the bracket, so the bracket clamps the backpack.
    boss_end = BRK_X1 + BRK_BOSS_GAP
    for (y, z) in BRK_SCREWS:
        s = s.union(cyl_x(y, z, boss_end, x_in_front + 0.5, 7.0))
        gus = prism_y([(boss_end, z - 3.4), (x_in_front + 0.5, z - 3.4),
                       (x_in_front + 0.5, z - 3.4 - (x_in_front - boss_end))], y - 1.5, y + 1.5)
        s = s.union(gus)
        s = s.cut(cyl_x(y, z, boss_end - 1, boss_end + 10.0, M3_PILOT))

    # --- servo: seat inside, shaft hole and horn recess in the rear wall
    s = s.union(servo_seat())
    s = s.cut(cyl_x(0.0, SERVO_Z, BODY['x0'] - 2, BODY['x0'] + SV_RECESS_T, SV_RECESS_D))
    s = s.cut(cyl_x(0.0, SERVO_Z, BODY['x0'] - 2, x_in_rear + 1, SV_HOLE))

    # --- plunger guide tube with a web to the rear wall
    tube_bot = SW1_TOP + 3.4
    s = s.union(cyl_z(SW1_X, SW1_Y, tube_bot, roof_in + 0.5, 9.0))
    s = s.union(box(x_in_rear - 0.5, SW1_X - 4.0, SW1_Y - 0.8, SW1_Y + 0.8, tube_bot, roof_in + 0.5))
    s = s.cut(cyl_z(SW1_X, SW1_Y, tube_bot - 1, BODY['roof'] + 1, PLUNGER_HOLE))

    # --- wheel hoods: 45 degree slanted plates from the side walls over each wheel
    for sgn in (1, -1):
        y_w = sgn * (BODY['hy'] - WALL + 0.5)
        y_i = sgn * 45.0
        pts = [(y_w, 31.5), (y_w, 33.5), (y_i, 33.5 + (abs(y_w) - 45.0)), (y_i, 31.5 + (abs(y_w) - 45.0))]
        s = s.union(prism_x(pts, AXLE_X - 19.0, AXLE_X + 19.0))

    # --- openings
    # face window: two eye openings, one per 8x8 matrix, split by a 1.2 mm bar over the seam
    for sy in (-1, 1):
        wy = (WINDOW['hy'] - 0.6) / 2 + 0.6
        s = s.cut(wp('YZ', (x_in_front - 2, 0, 0)).placeSketch(
            rrect_sk(sy * wy, FACE_ZC, WINDOW['hy'] - 0.6, WINDOW['z1'] - WINDOW['z0'], WINDOW['r'])).extrude(6))
    # USB-C port: generic opening, covered from outside by the printed bezel
    w, h, r = USB_OPEN
    s = s.cut(wp('YZ', (BODY['x0'] - 2, 0, 0)).placeSketch(rrect_sk(USB_Y, USB_Z, w, h, r)).extrude(2 + WALL + 0.5))
    smin, smax, sw = USB_SLOT
    for sy in (-1, 1):
        yc = USB_Y + sy * (smin + smax) / 2
        s = s.cut(slot_x(yc, USB_Z, BODY['x0'] - 2, x_in_rear + 0.5, smax - smin + sw, sw))

    # whiskers: three shallow grooves on each cheek, beside the eyes
    x_face = BODY['x1']
    for sy in (-1, 1):
        for k, (dz, ang) in enumerate([(4.0, 10.0), (0.0, 0.0), (-4.0, -10.0)]):
            zc = FACE_ZC - 9.0 + dz
            yc = sy * 40.0
            g = (wp('YZ', (x_face - 0.6, 0, 0)).center(yc, zc)
                 .slot2D(11.0, 0.9, angle=sy * ang).extrude(2.0))
            s = s.cut(g)

    # --- touch pad pockets, 0.4 mm deep on the inside
    pads = []
    for (xa, xb) in BACK_PADS_X:
        pads.append(wp('XY', (0, 0, roof_in - 1.0)).placeSketch(
            rrect_sk((xa + xb) / 2, 0, xb - xa, 26.0, 2.0)).extrude(1.0 + PAD_DEPTH))
    pads.append(wp('XY', (0, 0, head_in - 1.0)).placeSketch(
        rrect_sk(38.0, 0, 24.0, 24.0, 2.0)).extrude(1.0 + PAD_DEPTH))     # head
    for sgn in (1, -1):                                                    # sides
        y_in = sgn * (BODY['hy'] - WALL)
        y0 = y_in - sgn * 1.0
        pads.append(wp('XZ', (0, max(y0, y_in + sgn * PAD_DEPTH), 0)).placeSketch(
            rrect_sk(-29.0, 33.0, 26.0, 22.0, 2.0)).extrude(1.0 + PAD_DEPTH))
    pads.append(wp('YZ', (x_in_front - 1.0, 0, 0)).placeSketch(
        rrect_sk(0, 23.0, 26.0, 18.0, 2.0)).extrude(1.0 + PAD_DEPTH))     # chest
    for p in pads:
        s = s.cut(p)
    return s


# ------------------------------------------------------------------------- base

def base_outline_sketch():
    inner = BODY['hy'] - WALL - FIT
    return plan_sketch(BODY['x0'] + WALL + FIT, BODY['x1'] - WALL - FIT, inner,
                       BODY['r_front'] - WALL - FIT, BODY['r_rear'] - WALL - FIT)


def clip(xc, y_edge, d):
    """Cantilever snap clip at a board edge. d = +1 for the +Y edge, -1 for -Y."""
    g = 0.25                       # gap to the board edge
    t = 1.6                        # arm thickness
    w = 5.0                        # arm width along X
    y_in = y_edge + d * g          # arm inner face
    y_out = y_in + d * t
    hook_z0 = PCB_ZT + 0.15
    top = hook_z0 + 1.2 + 1.2
    arm = box(xc - w / 2, xc + w / 2, min(y_in, y_out), max(y_in, y_out), PLATE_Z1, top)
    hook = prism_x([(y_in, hook_z0), (y_in - d * 1.2, hook_z0), (y_in - d * 1.2, hook_z0 + 1.2),
                    (y_in, top)], xc - w / 2, xc + w / 2)
    post = cyl_z(xc, y_edge - d * 2.6, PLATE_Z1, PCB_ZB, 3.5)
    return arm.union(hook).union(post)


def stop_post(x_face, y, d):
    """End stop at the front (d=+1) or rear (d=-1) board edge, with a ledge under the board."""
    t = 1.6
    xa = x_face + d * 0.25
    xb = xa + d * t
    p = box(min(xa, xb), max(xa, xb), y - 1.75, y + 1.75, PLATE_Z1, PCB_ZT + 1.4)
    ledge = box(min(xa, xa - d * 1.75), max(xa, xa - d * 1.75), y - 1.75, y + 1.75, PCB_ZB - 1.5, PCB_ZB)
    sup = prism_y([(xa, PCB_ZB - 1.5), (xa - d * 1.75, PCB_ZB - 1.5), (xa, PCB_ZB - 1.5 - 1.75)], y - 1.75, y + 1.75)
    return p.union(ledge).union(sup)


def strap_loop(xc, y_in, d, width=14.0):
    """Bridge on the plate that a 12 mm hook-and-loop strap passes under.
    y_in: face toward the part, d: +1 if the loop is on the +Y side."""
    post_w, bar_t, gap_h, bar_h = 2.0, 3.0, 2.6, 2.0
    ya, yb = sorted((y_in, y_in + d * bar_t))
    x0, x1 = xc - width / 2 - post_w, xc + width / 2 + post_w
    b = box(x0, x1, ya, yb, PLATE_Z1, PLATE_Z1 + gap_h + bar_h)
    return b.cut(box(xc - width / 2, xc + width / 2, ya - 1, yb + 1, PLATE_Z1 - 1, PLATE_Z1 + gap_h))


def motor_bracket(s):
    """Vertical plate the gearbox face screws to, with two gussets on the motor side."""
    y_in, y_out = s * GEARBOX_FACE, s * (GEARBOX_FACE + MB_T)
    x0, x1 = AXLE_X - 9.0, AXLE_X + 9.0
    z1 = AXLE_Z + 8.5
    br = box(x0, x1, y_in, y_out, PLATE_Z1, z1)
    for gx in (x0, x1 - 2.0):
        pts = [(y_in, PLATE_Z1), (y_in, z1 - 1.0), (y_in - s * 8.0, PLATE_Z1)]
        br = br.union(prism_x(pts, gx, gx + 2.0))
    return br


def motor_bracket_cuts(s):
    y_in, y_out = s * GEARBOX_FACE, s * (GEARBOX_FACE + MB_T)
    c = cyl_y(AXLE_X, AXLE_Z, y_in - s, y_out + s, SHAFT_HOLE)
    y_cb = s * (GEARBOX_FACE + MB_UNDER_HEAD)
    for sx in (-1, 1):
        xc = AXLE_X + sx * M16_PITCH / 2
        c = c.union(slot_y(xc, AXLE_Z, y_in - s, y_out + s, 2 * M16_SLOT + M16_CLEAR, M16_CLEAR))
        c = c.union(slot_y(xc, AXLE_Z, y_cb, y_out + s, 2 * M16_SLOT + M16_HEAD, M16_HEAD))
    return c


def base():
    b = wp('XY', (0, 0, PLATE_Z0)).placeSketch(base_outline_sketch()).extrude(PLATE_Z1 - PLATE_Z0)

    # --- N20 face-mount brackets
    for s in (1, -1):
        b = b.union(motor_bracket(s))

    # --- PCB: clips, end stops, support under SW1
    for (u, v_edge, d) in CLIPS:
        x, y = pcb_xy(u, v_edge)
        b = b.union(clip(x, y, d))
    for v in FRONT_STOPS_V:
        b = b.union(stop_post(PCB_X0 + PCB_W, PCB_Y0 + v, +1))
    for v in REAR_STOPS_V:
        b = b.union(stop_post(PCB_X0, PCB_Y0 + v, -1))
    b = b.union(cyl_z(SW1_X, SW1_Y, PLATE_Z1, PCB_ZB, 4.0))

    # --- battery corner guides (0.5 mm clearance) and strap loops
    g = 0.5
    for (x, sx) in [(BATT['x0'] - g, -1), (BATT['x1'] + g, 1)]:
        for sy in (1, -1):
            y = sy * (BATT['hy'] + g)
            b = b.union(box(x, x + sx * 1.6, y - sy * 8, y + sy * 1.6, PLATE_Z1, PLATE_Z1 + 6))
            b = b.union(box(x - sx * 8, x + sx * 1.6, y, y + sy * 1.6, PLATE_Z1, PLATE_Z1 + 6))
    for sy in (1, -1):
        b = b.union(strap_loop(BATT_LOOP_X, sy * (BATT['hy'] + 1.0), sy))

    # --- speaker: four ear pads with locating pegs, strap loops at both ends
    for (x, y) in SPK_PEGS:
        b = b.union(cyl_z(x, y, PLATE_Z1, PLATE_Z1 + SPK_SO, 6.0))
        b = b.union(cyl_z(x, y, PLATE_Z1 + SPK_SO, PLATE_Z1 + SPK_SO + 1.5, 2.4))
    for sy in (1, -1):
        b = b.union(strap_loop(SPK_LOOP_X, sy * (SPK['hy'] + 0.6), sy))

    # --- skid screw boss: lifts the head 2 mm so the screw stops 1.5 mm short of the skid's hole bottom
    b = b.union(cyl_z(SKID_X, 0, PLATE_Z1, PLATE_Z1 + 2.0, 8.0))

    # --- cuts
    for s in (1, -1):
        b = b.cut(motor_bracket_cuts(s))
        # 0.3 mm relief under the motor so only the bracket locates it
        ya, yb = sorted((s * 0.5, s * GEARBOX_FACE))
        b = b.cut(box(AXLE_X - 6.5, AXLE_X + 6.5, ya, yb, PLATE_Z1 - 0.3, PLATE_Z1 + 0.01))
    for (x, y) in SHELL_SCREWS:
        b = b.cut(cyl_z(x, y, PLATE_Z0 - 1, PLATE_Z1 + 1, M3_CLEAR))
        b = b.cut(csk(x, y, PLATE_Z0, (0, 0, -1)))
    b = b.cut(cyl_z(SKID_X, 0, PLATE_Z0 - 1, PLATE_Z1 + 3, M3_CLEAR))
    b = b.cut(csk(SKID_X, 0, PLATE_Z1 + 2.0, (0, 0, 1)))
    for sy in (-1, 1):
        b = b.cut(cyl_z(SKID_X, sy * 6.73, PLATE_Z0 - 1, PLATE_Z1 + 1, 2.3))     # Pololu 951 caster holes
    # speaker grille under the cone
    for i in range(5):
        x = SPK_CX - 8.0 + i * 4.0
        b = b.cut(wp('XY', (0, 0, PLATE_Z0 - 1)).placeSketch(rrect_sk(x, -3.5, 2.0, 40.0, 0.99)).extrude(4))
    # wheel notches
    for s in (1, -1):
        b = b.cut(box(AXLE_X - 17.5, AXLE_X + 17.5, s * 45.5, s * 60.0, PLATE_Z0 - 1, PLATE_Z1 + 0.01))
    # belly pad pocket with an island around the skid screw
    pocket = wp('XY', (0, 0, PLATE_Z1 - PAD_DEPTH)).placeSketch(
        rrect_sk(SKID_X + 0.75, 0, 17.5, 40.0, 2.0)).extrude(1.0)
    pocket = pocket.cut(cyl_z(SKID_X, 0, PLATE_Z0, PLATE_Z1 + 2, 11.0))
    b = b.cut(pocket)
    return b


# -------------------------------------------------------------------- small parts

def wheel():
    """Wheel in its own frame: axis = Z, inner face (motor side) at z = 0."""
    r_rim = 30.6 / 2
    w = WHEEL_W
    rim = wp().circle(r_rim).circle(r_rim - 2.4).extrude(w)
    web = wp().circle(r_rim - 2.0).extrude(2.0).translate((0, 0, w - 2.0))
    hub = wp().circle(4.5).extrude(w)
    wh = rim.union(web).union(hub)
    for i in range(6):
        a = math.radians(i * 60)
        wh = wh.cut(wp().center(9.0 * math.cos(a), 9.0 * math.sin(a)).circle(2.6).extrude(w + 1))
    # O-ring groove: 2.2 wide, bottom diameter 28.0
    groove = (wp('XY', (0, 0, w / 2 - 1.1)).circle(r_rim + 1).circle(14.0).extrude(2.2))
    wh = wh.cut(groove)
    # D bore for the 3 mm shaft (flat at 2.5 mm)
    d_bore = (wp().circle(1.5).extrude(w + 2).translate((0, 0, -1))
              .cut(box(1.0, 3.0, -3, 3, -2, w + 3)))
    wh = wh.cut(d_bore)
    try:
        wh = wh.faces('>Z or <Z').edges('%CIRCLE').edges(cq.selectors.RadiusNthSelector(-1)).chamfer(0.4)
    except Exception:
        pass
    return wh


def tire():
    """Optional TPU ring for the wheel groove (or use a 28 x 2 mm O-ring)."""
    return wp().circle(16.0).circle(13.7).extrude(2.1)


def skid():
    """Skid in assembly position: flat top against the plate bottom."""
    top = PLATE_Z0
    sk = cyl_z(SKID_X, 0, top - 1.0, top, 16.0)
    sph = cq.Workplane('XY').sphere(8.0).translate((SKID_X, 0, top - 1.0))
    sph = sph.intersect(box(SKID_X - 9, SKID_X + 9, -9, 9, top - 9.5, top - 1.0))
    sk = sk.union(sph)
    sk = sk.cut(cyl_z(SKID_X, 0, 1.5, top + 1, M3_PILOT))
    return sk


def plunger():
    """Assembly position: tip resting on SW1."""
    z0 = SW1_TOP
    z1 = BODY['roof'] + PLUNGER_PROUD
    rod = cyl_z(SW1_X, SW1_Y, z0, z1 + 0.5, PLUNGER_D)
    head = cyl_z(SW1_X, SW1_Y, z1, z1 + 2.5, 9.0)
    p = rod.union(head)
    try:
        p = p.faces('>Z').edges().fillet(1.0)
    except Exception:
        pass
    return p


def face_bracket():
    br = wp('YZ', (BRK_X0, 0, 0)).placeSketch(rrect_sk(0, FACE_ZC, 93.0, 36.0, 9.0)).extrude(BRK_T)
    # center opening for the HT16K33 side of the backpack
    br = br.cut(wp('YZ', (BRK_X0 - 1, 0, 0)).placeSketch(rrect_sk(0, FACE_ZC, 60.0, 23.0, 2.0)).extrude(BRK_T + 2))
    # notches at both ends for the 4-pin header and its plug
    for sy in (-1, 1):
        br = br.cut(box(BRK_X0 - 1, BRK_X1 + 1, sy * 31.5, sy * 38.0, FACE_ZC - 8.0, FACE_ZC + 8.0))
    for (y, z) in BP_HOLES:
        br = br.union(cyl_x(y, z, BRK_X1 - 0.5, BP_X0, 3.8))     # shoulders press the backpack
        br = br.union(cyl_x(y, z, BP_X0 - 0.5, BP_X0 + 3.0, 1.7))  # pegs through the 2.0 mm holes
    for (y, z) in BRK_SCREWS:
        br = br.cut(cyl_x(y, z, BRK_X0 - 1, BRK_X1 + 1, M3_CLEAR))
        br = br.cut(csk(BRK_X0, y, z, (-1, 0, 0)))
    return br


def servo_clip():
    """Assembly position. Stands on the seat block behind the case bottom, a lip over the case."""
    zt = SV_GUIDE_TOP
    y0, y1 = SV_CLIP_Y
    x_leg0 = SV_BASE_X + 0.2
    leg = box(x_leg0, SV_BASE_X + 5.5, y0, y1, zt, SERVO_Z + SV_D_MAX / 2 + 0.2 + 1.6)
    lip = box(SV_BASE_X - 2.0, x_leg0 + 0.01, y0, y1, SERVO_Z + SV_D_MAX / 2 + 0.2, SERVO_Z + SV_D_MAX / 2 + 0.2 + 1.6)
    c = leg.union(lip)
    # thin leg above the block so it does not reach the PCB parts behind it
    c = c.cut(box(SV_BASE_X + 3.2, SV_BASE_X + 6.0, y0 - 1, y1 + 1, zt + 8.5, zt + 30))
    # two crush ribs on the face that touches the case bottom
    for yc in (y0 + 2.5, y1 - 2.5):
        c = c.union(box(x_leg0 - 0.4, x_leg0 + 0.01, yc - 0.6, yc + 0.6, zt + 1.5, SERVO_Z + SV_D_MAX / 2 - 0.5))
    c = c.cut(cyl_z(SV_CLIP_SCREW[0], SV_CLIP_SCREW[1], zt - 1, zt + 8.0, M3_PILOT))
    return c


def tail():
    """Tail in assembly position: one 11 mm thick profile, so it prints flat on its side.
    Base block sits over the horn, blade rises and curls forward over the back."""
    x_in, x_out = TAIL_TI, TAIL_TO
    th = TAIL_TH
    xc = (x_in + x_out) / 2
    cl = np.array([(xc, SERVO_Z + 4.0), (xc - 0.2, 64.0), (xc + 0.3, 73.0), (xc + 2.2, 80.5),
                   (xc + 6.0, 86.0), (xc + 11.5, 89.2), (xc + 17.5, 90.2)])
    wd = np.array([8.0, 7.2, 6.6, 6.0, 5.4, 4.9, 4.5])
    left, right = [], []
    for i in range(len(cl)):
        a = cl[max(i - 1, 0)]
        b = cl[min(i + 1, len(cl) - 1)]
        tx, tz = b - a
        n = np.array([-tz, tx]) / math.hypot(tx, tz)
        left.append(tuple(cl[i] + n * wd[i] / 2))
        right.append(tuple(cl[i] - n * wd[i] / 2))
    blade = (wp('XZ', (0, th / 2, 0)).moveTo(*left[0]).spline(left[1:], includeCurrent=True)
             .lineTo(*right[-1]).spline(right[::-1][1:], includeCurrent=True).close().extrude(th))
    tip = cyl_y(cl[-1][0], cl[-1][1], -th / 2, th / 2, wd[-1])
    blk = wp('XZ', (0, th / 2, 0)).placeSketch(rrect_sk(xc, SERVO_Z, x_in - x_out, 18.0, 2.0)).extrude(th)
    tl = blk.union(blade).union(tip)
    # keep the lower blade behind the base's inner face, clear of the horn hub and the wall
    tl = tl.cut(box(x_in, x_in + 12.0, -th, th, SERVO_Z - 12.0, 74.0))
    # horn socket on the inner face: hub circle + tapered arm pointing up the tail (filled with epoxy)
    depth = 3.0
    hub = cyl_x(0, SERVO_Z, x_in - depth, x_in + 1, 9.0)
    arm = prism_x([(-3.5, SERVO_Z), (3.5, SERVO_Z), (3.0, SERVO_Z + 19.0), (-3.0, SERVO_Z + 19.0)],
                  x_in - depth, x_in + 1)
    tl = tl.cut(hub).cut(arm)
    # access hole for the horn screw
    tl = tl.cut(cyl_x(0, SERVO_Z, x_out - 1, x_in + 1, 5.4))
    return tl


def usb_bezel():
    """Assembly position: on the outside of the rear wall over the USB opening."""
    w, h, r, t = USB_BEZEL
    x1 = BODY['x0']
    b = wp('YZ', (x1 - t, 0, 0)).placeSketch(rrect_sk(USB_Y, USB_Z, w, h, r)).extrude(t)
    try:
        b = b.faces('<X').edges().fillet(0.6)
    except Exception:
        pass
    nw, nh = USB_NOSE
    b = b.cut(wp('YZ', (x1 - t - 1, 0, 0)).placeSketch(rrect_sk(USB_Y, USB_Z, nw + 0.4, nh + 0.4, 1.5)).extrude(t + 2))
    for sy in (-1, 1):
        b = b.cut(cyl_x(USB_Y + sy * USB_HOLE_SPACING / 2, USB_Z, x1 - t - 1, x1 + 1, M3_CLEAR))
    return b
