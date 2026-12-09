# Project-local symbols drawn from the datasheet pin tables.
# Each pin: (number, name, electrical_type, x, y, angle). Pin length 2.54.
# Angle 0 = pin on the left side (points right into the body), 180 = right side,
# 270 = top side, 90 = bottom side. Stacked pins share a position; extra copies are hidden.

CUSTOM = {
    # TI TPS63021 (DSJ VSON-14 + exposed pad as pin 15), fixed 3.3 V buck-boost
    "TPS63021": dict(
        body=(-7.62, 12.7, 7.62, -10.16),
        desc="3.3V fixed buck-boost converter, 1.8-5.5V in, VSON-14 (DSJ)",
        ds="https://www.ti.com/lit/ds/symlink/tps63021.pdf",
        pins=[
            ("10", "VIN", "power_in", -10.16, 7.62, 0), ("11", "VIN", "passive", -10.16, 7.62, 0),
            ("1", "VINA", "power_in", -10.16, 5.08, 0),
            ("12", "EN", "input", -10.16, 0, 0),
            ("13", "PS/SYNC", "input", -10.16, -2.54, 0),
            ("4", "VOUT", "power_out", 10.16, 7.62, 180), ("5", "VOUT", "passive", 10.16, 7.62, 180),
            ("3", "FB", "input", 10.16, 5.08, 180),
            ("14", "PG", "open_collector", 10.16, 0, 180),
            ("8", "L1", "passive", -2.54, 15.24, 270), ("9", "L1", "passive", -2.54, 15.24, 270),
            ("6", "L2", "passive", 2.54, 15.24, 270), ("7", "L2", "passive", 2.54, 15.24, 270),
            ("2", "GND", "power_in", 0, -12.7, 90), ("15", "PGND", "passive", 0, -12.7, 90),
        ]),
    # TI TPS61023 (DRL SOT-563) adjustable boost with true disconnect
    "TPS61023": dict(
        body=(-7.62, 7.62, 7.62, -7.62),
        desc="Synchronous boost converter, true load disconnect, SOT-563 (DRL)",
        ds="https://www.ti.com/lit/ds/symlink/tps61023.pdf",
        pins=[
            ("3", "VIN", "power_in", -10.16, 2.54, 0),
            ("2", "EN", "input", -10.16, -2.54, 0),
            ("6", "VOUT", "power_out", 10.16, 2.54, 180),
            ("1", "FB", "input", 10.16, -2.54, 180),
            ("5", "SW", "passive", 0, 10.16, 270),
            ("4", "GND", "power_in", 0, -10.16, 90),
        ]),
    # ADI LTC2955-1 TSOT-23-8. Pin order from the datasheet drawing; its footnote says
    # "PIN 7 IS EN FOR LTC2955-1".
    "LTC2955-1": dict(
        body=(-7.62, 7.62, 7.62, -5.08),
        desc="Pushbutton on/off controller, active-high EN, TSOT-23-8",
        ds="https://www.analog.com/media/en/technical-documentation/data-sheets/2955fa.pdf",
        pins=[
            ("6", "VIN", "power_in", -10.16, 5.08, 0),
            ("5", "PB", "input", -10.16, 2.54, 0),
            ("1", "ON", "input", -10.16, 0, 0),
            ("3", "TMR", "passive", -10.16, -2.54, 0),
            ("7", "EN", "output", 10.16, 5.08, 180),
            ("8", "~{INT}", "open_collector", 10.16, 2.54, 180),
            ("2", "KILL", "input", 10.16, 0, 180),
            ("4", "GND", "power_in", 0, -7.62, 90),
        ]),
    # ST LSM6DSO32, LGA-14 (same pinout as LSM6DSO / LSM6DS3; pins 10, 11 unused)
    "LSM6DSO32": dict(
        body=(-12.7, 12.7, 12.7, -12.7),
        desc="6-axis IMU, I2C/SPI, LGA-14 2.5x3mm",
        ds="https://www.st.com/resource/en/datasheet/lsm6dso32.pdf",
        pins=[
            ("1", "SDO/SA0", "bidirectional", -15.24, 7.62, 0),
            ("2", "SDX", "bidirectional", -15.24, 5.08, 0),
            ("3", "SCX", "input", -15.24, 2.54, 0),
            ("12", "CS", "input", -15.24, -2.54, 0),
            ("13", "SCL", "input", -15.24, -5.08, 0),
            ("14", "SDA", "bidirectional", -15.24, -7.62, 0),
            ("4", "INT1", "output", 15.24, 7.62, 180),
            ("9", "INT2", "output", 15.24, 5.08, 180),
            ("10", "OCS_AUX", "passive", 15.24, -2.54, 180),
            ("11", "SDO_AUX", "passive", 15.24, -5.08, 180),
            ("5", "VDDIO", "power_in", -2.54, 15.24, 270),
            ("8", "VDD", "power_in", 2.54, 15.24, 270),
            ("6", "GND", "power_in", 0, -15.24, 90), ("7", "GND", "passive", 0, -15.24, 90),
        ]),
}


def sym_sexpr(name, d, prefix=""):
    full = f"{prefix}{name}"
    x1, y1, x2, y2 = d["body"]
    out = [f'  (symbol "{full}" (in_bom yes) (on_board yes)']
    out.append(f'    (property "Reference" "U" (at {x2 + 1.27:.2f} {y1 + 2.54:.2f} 0) (effects (font (size 1.27 1.27)) (justify left)))')
    out.append(f'    (property "Value" "{name}" (at {x2 + 1.27:.2f} {y1 + 5.08:.2f} 0) (effects (font (size 1.27 1.27)) (justify left)))')
    out.append(f'    (property "Footprint" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))')
    out.append(f'    (property "Datasheet" "{d["ds"]}" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))')
    out.append(f'    (property "ki_description" "{d["desc"]}" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))')
    out.append(f'    (symbol "{name}_0_1"')
    out.append(f'      (rectangle (start {x1} {y1}) (end {x2} {y2}) (stroke (width 0.254) (type default)) (fill (type background)))')
    out.append('    )')
    out.append(f'    (symbol "{name}_1_1"')
    seen = set()
    for num, pname, et, x, y, a in d["pins"]:
        hide = " hide" if (x, y) in seen else ""
        seen.add((x, y))
        out.append(f'      (pin {et} line (at {x} {y} {a}) (length 2.54){hide} (name "{pname}" (effects (font (size 1.27 1.27)))) (number "{num}" (effects (font (size 1.27 1.27)))))')
    out.append('    )')
    out.append('  )')
    return "\n".join(out)


def pin_table(name):
    return [(num, pname, et, x, y, a) for num, pname, et, x, y, a in CUSTOM[name]["pins"]]
