# Purrceptron design data: every part, its value, footprint, sheet, position and pin->net map.
# Net names follow the build sheet. Rails use KiCad power symbols: GND, +3V3, +5V, VBUS.
# None = pin intentionally unconnected (gets a no-connect flag).

R0805 = "Resistor_SMD:R_0805_2012Metric"
C0805 = "Capacitor_SMD:C_0805_2012Metric"
C1206 = "Capacitor_SMD:C_1206_3216Metric"
TANT = "Capacitor_Tantalum_SMD:CP_EIA-7343-31_Kemet-D"
IND = "Inductor_SMD:L_Wuerth_MAPI-4030"
LED = "LED_SMD:LED_0603_1608Metric"
SW6 = "Button_Switch_THT:SW_PUSH_6mm"
HDR = "Connector_PinHeader_2.54mm:PinHeader_1x{:02d}_P2.54mm_Vertical"
TP = "TestPoint:TestPoint_Keystone_5010-5014_Multipurpose"
JSTPH = "Connector_JST:JST_PH_B2B-PH-K_1x02_P2.00mm_Vertical"
JSTSH = "Connector_JST:JST_SH_BM06B-SRSS-TB_1x06-1MP_P1.00mm_Vertical"

SHEETS = [
    ("charger", "Power: USB, charger, battery"),
    ("regulators", "Power: on/off, 3.3 V and 5 V"),
    ("control", "Control: ESP32-S3, RTC, I2C"),
    ("sensing", "Sensing: IMU and touch electrodes"),
    ("display_audio", "Expression: LED face and audio"),
    ("motion", "Expression: motors and tail servo"),
]

parts = []
notes = []  # (sheet, x, y, text)


def part(ref, lib, value, fp, sheet, x, y, nets, mpn="", kind=None, fields=None):
    parts.append(dict(ref=ref, lib=lib, value=value, fp=fp, sheet=sheet, x=x, y=y,
                      nets=nets, mpn=mpn, kind=kind, fields=fields))


def r(ref, value, top, bot, sheet, x, y, fp=R0805, mpn=""):
    part(ref, "Device:R", value, fp, sheet, x, y, {"1": top, "2": bot}, mpn, "vert")


def c(ref, value, top, bot, sheet, x, y, fp=C0805, mpn=""):
    part(ref, "Device:C", value, fp, sheet, x, y, {"1": top, "2": bot}, mpn, "vert")


def cp(ref, value, top, bot, sheet, x, y, mpn=""):
    part(ref, "Device:C_Polarized", value, TANT, sheet, x, y, {"1": top, "2": bot}, mpn, "vert")


def strip(sheet, x0, y, items, pitch=15.24):
    """items: list of (fn, args...) placed left to right."""
    x = x0
    for it in items:
        fn, args = it[0], it[1:]
        fn(args[0], args[1], args[2], args[3], sheet, x, y, *args[4:])
        x += pitch


# ---------------- Sheet: charger ----------------
S = "charger"
part("J1", "Connector:USB_C_Receptacle_USB2.0_16P", "USB4105-GF-A",
     "Connector_USB:USB_C_Receptacle_GCT_USB4105-xx-A_16P_TopMnt_Horizontal", S, 35.56, 63.5,
     {"A1": "GND", "B1": "GND", "A12": "GND", "B12": "GND", "S1": "GND",
      "A4": "VBUS", "A9": "VBUS", "B4": "VBUS", "B9": "VBUS",
      "A5": "CC1", "B5": "CC2", "A6": "USB_C_DP", "B6": "USB_C_DP", "A7": "USB_C_DN", "B7": "USB_C_DN",
      "A8": None, "B8": None}, "GCT USB4105-GF-A", fields="tl")
strip(S, 76.2, 58.42, [(r, "R1", "5.1k", "CC1", "GND"), (r, "R2", "5.1k", "CC2", "GND"),
                       (r, "R33", "0R", "USB_C_DP", "USB_DP"), (r, "R34", "0R", "USB_C_DN", "USB_DN")])

part("U1", "Battery_Management:BQ24074RGT", "BQ24074RGT",
     "Package_DFN_QFN:VQFN-16-1EP_3x3mm_P0.5mm_EP1.6x1.6mm_ThermalVias", S, 157.48, 63.5,
     {"1": "TS", "2": "BAT", "3": "BAT", "4": "GND", "5": "GND", "6": "EN1", "7": "PG_LED",
      "8": "GND", "9": "CHG_LED", "10": "SYS", "11": "SYS", "12": "ILIM", "13": "VBUS",
      "14": "TMR", "15": None, "16": "ISET", "17": "GND"}, "TI BQ24074RGTR")
strip(S, 71.12, 130.81, [
    (c, "C1", "1uF 16V", "VBUS", "GND", C1206),
    (c, "C2", "10uF 16V", "SYS", "GND", C0805, "Samsung CL21A106KOQNNNE"),
    (c, "C3", "10uF 16V", "BAT", "GND", C0805, "Samsung CL21A106KOQNNNE"),
    (r, "R3", "1.0k", "ISET", "GND"),
    (r, "R4", "2.2k", "ILIM", "GND"),
    (r, "R30", "100k", "VBUS", "EN1"),
    (r, "R31", "100k", "EN1", "GND"),
    (r, "R32", "68k 1%", "TMR", "GND"),
    (lambda ref, v, t, b, sh, x, y: part(ref, "Device:Thermistor_NTC", v, "Resistor_SMD:R_0603_1608Metric", sh, x, y,
                                         {"1": t, "2": b}, "Murata NCP18XH103F03RB", "vert"),
     "RT1", "10k NTC", "TS", "GND"),
])

part("D1", "Device:LED", "Green", LED, S, 99.06, 167.64, {"1": "PG_LED", "2": "PG_LED_A"},
     "Lite-On LTST-C190GKT", "horiz")
r("R5", "1k", "SYS", "PG_LED_A", S, 121.92, 162.56)
part("D2", "Device:LED", "Red", LED, S, 147.32, 167.64, {"1": "CHG_LED", "2": "CHG_LED_A"},
     "Lite-On LTST-C190EKT", "horiz")
r("R6", "1k", "SYS", "CHG_LED_A", S, 170.18, 162.56)

part("J2", "Connector_Generic:Conn_01x02", "BATT", JSTPH, S, 30.48, 121.92,
     {"1": "BAT", "2": "GND"}, "JST B2B-PH-K-S(LF)(SN)", "conn")
strip(S, 223.52, 130.81, [
    (r, "R12", "1M 1%", "BAT", "VBAT_SENSE"),
    (r, "R13", "1M 1%", "VBAT_SENSE", "GND"),
    (c, "C15", "0.1uF", "VBAT_SENSE", "GND"),
])
for i, (ref, net) in enumerate([("TP1", "BAT"), ("TP2", "SYS"), ("TP3", "+3V3"), ("TP4", "+5V"), ("TP5", "GND")]):
    part(ref, "Connector:TestPoint", net.lstrip("+"), TP, S, 205.74 + 15.24 * i, 76.2, {"1": net},
         "Keystone 5011" if net == "GND" else "Keystone 5010", "tp")
part("#FLG01", "power:PWR_FLAG", "PWR_FLAG", "", S, 0, 0, {}, kind="flag:GND:27.94:160.02")
part("#FLG02", "power:PWR_FLAG", "PWR_FLAG", "", S, 0, 0, {}, kind="flag:VBUS:48.26:160.02")

# ---------------- Sheet: regulators ----------------
S = "regulators"
part("U2", "Purrceptron:LTC2955-1", "LTC2955ITS8-1", "Package_TO_SOT_SMD:TSOT-23-8", S, 55.88, 55.88,
     {"1": "GND", "2": "PWR_KILL", "3": "PWR_TMR", "4": "GND", "5": "PWR_PB", "6": "SYS",
      "7": "EN_3V3", "8": "PWR_INT"}, "ADI LTC2955ITS8-1#TRMPBF")
strip(S, 25.4, 107.95, [
    (c, "C4", "0.1uF", "SYS", "GND"),
    (c, "C5", "1uF", "PWR_TMR", "GND"),
    (r, "R7", "10k", "+3V3", "PWR_INT"),
    (r, "R8", "10k", "+3V3", "PWR_KILL"),
])
part("SW1", "Switch:SW_Push", "PWR", SW6, S, 35.56, 152.4, {"1": "PWR_PB", "2": "GND"},
     "TE 1825910-6", "horiz")
part("J3", "Connector_Generic:Conn_01x02", "PWR_BTN", HDR.format(2), S, 71.12, 149.86,
     {"1": "PWR_PB", "2": "GND"}, "Panel button TP11J81ZQE22 on wires", "conn")

part("U3", "Purrceptron:TPS63021", "TPS63021DSJR",
     "Package_DFN_QFN:DFN-14-1EP_3x4mm_P0.5mm_EP1.7x3.3mm", S, 132.08, 55.88,
     {"1": "SYS", "2": "GND", "3": "+3V3", "4": "+3V3", "5": "+3V3", "6": "SW_3V3B", "7": "SW_3V3B",
      "8": "SW_3V3A", "9": "SW_3V3A", "10": "SYS", "11": "SYS", "12": "EN_3V3", "13": "SYS",
      "14": None, "15": "GND"}, "TI TPS63021DSJR")
strip(S, 91.44, 107.95, [
    (lambda ref, v, t, b, sh, x, y: part(ref, "Device:L", v, IND, sh, x, y, {"1": t, "2": b},
                                         "Wurth 74438357015", "vert"),
     "L1", "1.5uH", "SW_3V3A", "SW_3V3B"),
    (c, "C6", "10uF 16V", "SYS", "GND", C0805, "Samsung CL21A106KOQNNNE"),
    (c, "C7", "10uF 16V", "SYS", "GND", C0805, "Samsung CL21A106KOQNNNE"),
    (c, "C8", "0.1uF", "SYS", "GND"),
    (c, "C9", "22uF 16V", "+3V3", "GND", C1206, "Murata GRM31CR61C226KE15L"),
    (c, "C10", "22uF 16V", "+3V3", "GND", C1206, "Murata GRM31CR61C226KE15L"),
    (c, "C11", "22uF 16V", "+3V3", "GND", C1206, "Murata GRM31CR61C226KE15L"),
])

part("U4", "Purrceptron:TPS61023", "TPS61023DRLR", "Package_TO_SOT_SMD:SOT-563", S, 228.6, 55.88,
     {"1": "FB_5V", "2": "EN5", "3": "BAT", "4": "GND", "5": "SW_5V", "6": "+5V"}, "TI TPS61023DRLR")
strip(S, 200.66, 107.95, [
    (lambda ref, v, t, b, sh, x, y: part(ref, "Device:L", v, IND, sh, x, y, {"1": t, "2": b},
                                         "Wurth 74438357010", "vert"),
     "L2", "1.0uH", "BAT", "SW_5V"),
    (c, "C12", "10uF 16V", "BAT", "GND", C0805, "Samsung CL21A106KOQNNNE"),
    (c, "C13", "22uF 16V", "+5V", "GND", C1206, "Murata GRM31CR61C226KE15L"),
    (c, "C14", "22uF 16V", "+5V", "GND", C1206, "Murata GRM31CR61C226KE15L"),
])
strip(S, 200.66, 146.05, [
    (r, "R9", "732k 1%", "+5V", "FB_5V"),
    (r, "R10", "100k 1%", "FB_5V", "GND"),
    (r, "R11", "100k", "EN5", "GND"),
])

# ---------------- Sheet: control ----------------
S = "control"
esp = {"1": "GND", "40": "GND", "41": "GND", "2": "+3V3", "3": "ESP_EN", "4": "VBAT_SENSE",
       "5": "PWR_INT", "6": "PWR_KILL", "7": "TOUCH_E1", "8": "I2S_BCLK", "9": "I2S_LRCLK",
       "10": "I2S_DIN", "11": "IMU_INT1", "12": "TOUCH_E2", "13": "USB_DN", "14": "USB_DP",
       "15": "SERVO_PWM", "16": "EN5", "17": "TOUCH_E3", "18": "TOUCH_E4", "19": "TOUCH_E5",
       "20": "TOUCH_E6", "21": "TOUCH_E7", "22": "TOUCH_E8", "23": "MOT_AIN1", "24": "MOT_AIN2",
       "25": "MOT_BIN1", "26": "MOT_nSLEEP", "27": "BOOT", "28": None, "29": None, "30": None,
       "31": "MOT_BIN2", "32": "ENC_L_A", "33": "ENC_L_B", "34": "ENC_R_A", "35": "ENC_R_B",
       "36": None, "37": None, "38": "I2C_SCL", "39": "I2C_SDA"}
part("U5", "RF_Module:ESP32-S3-WROOM-1", "ESP32-S3-WROOM-1-N16R8", "RF_Module:ESP32-S3-WROOM-1",
     S, 88.9, 88.9, esp, "Espressif ESP32-S3-WROOM-1-N16R8")
strip(S, 30.48, 152.4, [
    (c, "C16", "22uF 16V", "+3V3", "GND", C1206, "Murata GRM31CR61C226KE15L"),
    (c, "C17", "0.1uF", "+3V3", "GND"),
    (r, "R14", "10k", "+3V3", "ESP_EN"),
    (c, "C18", "1uF", "ESP_EN", "GND"),
    (r, "R15", "10k", "+3V3", "BOOT"),
])
part("SW2", "Switch:SW_Push", "RESET", SW6, S, 111.76, 147.32, {"1": "ESP_EN", "2": "GND"},
     "TE 1825910-6", "horiz")
part("SW3", "Switch:SW_Push", "BOOT", SW6, S, 111.76, 165.1, {"1": "BOOT", "2": "GND"},
     "TE 1825910-6", "horiz")
part("U6", "Timer_RTC:DS3231MZ", "DS3231MZ+", "Package_SO:SOIC-8_3.9x4.9mm_P1.27mm", S, 203.2, 68.58,
     {"1": None, "2": "+3V3", "3": None, "4": None, "5": "GND", "6": ("BAT", "L"), "7": "I2C_SDA",
      "8": "I2C_SCL"}, "ADI DS3231MZ+TRL")
strip(S, 190.5, 116.84, [
    (c, "C19", "0.1uF", "+3V3", "GND"),
    (c, "C30", "0.1uF", "BAT", "GND"),
    (r, "R16", "2.2k", "+3V3", "I2C_SDA"),
    (r, "R17", "2.2k", "+3V3", "I2C_SCL"),
])

# ---------------- Sheet: sensing ----------------
S = "sensing"
part("U7", "Purrceptron:LSM6DSO32", "LSM6DSO32TR", "Package_LGA:LGA-14_3x2.5mm_P0.5mm_LayoutBorder3x4y",
     S, 68.58, 76.2,
     {"1": "GND", "2": "GND", "3": "GND", "4": "IMU_INT1", "5": "+3V3", "6": "GND", "7": "GND",
      "8": "+3V3", "9": None, "10": None, "11": None, "12": "+3V3", "13": "I2C_SCL", "14": "I2C_SDA"},
     "ST LSM6DSO32TR")
strip(S, 55.88, 132.08, [(c, "C20", "0.1uF", "+3V3", "GND"), (c, "C21", "0.1uF", "+3V3", "GND")])
part("J4", "Connector_Generic:Conn_01x08", "ELECTRODES", HDR.format(8), S, 266.7, 76.2,
     {str(i): f"ELEC{i}" for i in range(1, 9)}, "", "conn")
strip(S, 119.38, 81.28, [(r, f"R{17 + i}", "470", f"TOUCH_E{i}", f"ELEC{i}") for i in range(1, 9)])

# ---------------- Sheet: display_audio ----------------
S = "display_audio"
part("U8", "Interface:PCA9306", "PCA9306DCUR", "Package_SO:VSSOP-8_2.3x2mm_P0.5mm", S, 55.88, 63.5,
     {"1": "GND", "2": "+3V3", "3": "I2C_SCL", "4": "I2C_SDA", "5": "SDA_5V", "6": "SCL_5V",
      "7": "PCA_EN", "8": "PCA_EN"}, "TI PCA9306DCUR")
strip(S, 43.18, 114.3, [
    (r, "R26", "200k 1%", "+5V", "PCA_EN"),
    (c, "C22", "100pF C0G", "PCA_EN", "GND"),
])
part("J5", "Connector_Generic:Conn_01x04", "LED_FACE", HDR.format(4), S, 111.76, 63.5,
     {"1": "SCL_5V", "2": "SDA_5V", "3": "GND", "4": "+5V"}, "", "conn")
part("U9", "Audio:MAX98357A", "MAX98357AETE+T", "Package_DFN_QFN:TQFN-16-1EP_3x3mm_P0.5mm_EP1.23x1.23mm_ThermalVias",
     S, 190.5, 63.5,
     {"1": "I2S_DIN", "2": None, "3": "GND", "4": "AMP_SD", "5": None, "6": None, "7": "SYS",
      "8": "SYS", "9": "SPK_P", "10": "SPK_N", "11": "GND", "12": None, "13": None,
      "14": "I2S_LRCLK", "15": "GND", "16": "I2S_BCLK", "17": "GND"}, "ADI MAX98357AETE+T")
strip(S, 177.8, 114.3, [
    (c, "C23", "10uF 16V", "SYS", "GND", C0805, "Samsung CL21A106KOQNNNE"),
    (c, "C24", "0.1uF", "SYS", "GND"),
    (r, "R27", "33k", "+3V3", "AMP_SD"),
])
part("J6", "Connector_Generic:Conn_01x02", "SPEAKER", JSTPH, S, 256.54, 63.5,
     {"1": "SPK_P", "2": "SPK_N"}, "JST B2B-PH-K-S(LF)(SN)", "conn")

# ---------------- Sheet: motion ----------------
S = "motion"
part("U10", "Driver_Motor:DRV8833PWP", "DRV8833PWPR",
     "Package_SO:HTSSOP-16-1EP_4.4x5mm_P0.65mm_EP3.4x5mm_Mask2.46x2.31mm_ThermalVias", S, 78.74, 68.58,
     {"1": "MOT_nSLEEP", "2": "MOTL_P", "3": "GND", "4": "MOTL_N", "5": "MOTR_N", "6": "GND",
      "7": "MOTR_P", "8": None, "9": "MOT_BIN1", "10": "MOT_BIN2", "11": "VCP", "12": "+5V",
      "13": "GND", "14": "VINT", "15": "MOT_AIN2", "16": "MOT_AIN1", "17": "GND"}, "TI DRV8833PWPR")
strip(S, 45.72, 127.0, [
    (c, "C26", "10uF 16V", "+5V", "GND", C0805, "Samsung CL21A106KOQNNNE"),
    (cp, "C27", "100uF 16V", "+5V", "GND", "KEMET T491D107K016AT or drawer part"),
    (c, "C28", "0.01uF 50V", "+5V", "VCP"),
    (c, "C29", "2.2uF 16V", "VINT", "GND"),
    (r, "R29", "100k", "MOT_nSLEEP", "GND"),
])
part("J8", "Connector_Generic:Conn_01x06", "MOTOR_L", JSTSH, S, 152.4, 60.96,
     {"1": "GND", "2": "ENC_L_A", "3": "ENC_L_B", "4": "+3V3", "5": "MOTL_N", "6": "MOTL_P"},
     "JST BM06B-SRSS-TB(LF)(SN)", "conn")
part("J9", "Connector_Generic:Conn_01x06", "MOTOR_R", JSTSH, S, 152.4, 106.68,
     {"1": "GND", "2": "ENC_R_A", "3": "ENC_R_B", "4": "+3V3", "5": "MOTR_N", "6": "MOTR_P"},
     "JST BM06B-SRSS-TB(LF)(SN)", "conn")
part("J7", "Connector_Generic:Conn_01x03", "TAIL_SERVO", HDR.format(3), S, 243.84, 60.96,
     {"1": "GND", "2": "+5V", "3": "SERVO_SIG"}, "", "conn")
strip(S, 208.28, 114.3, [
    (r, "R28", "1k", "SERVO_PWM", "SERVO_SIG"),
    (cp, "C25", "100uF 16V", "+5V", "GND", "KEMET T491D107K016AT or drawer part"),
])

notes += [
    ("charger", 17.78, 106.68, "J2: check which battery wire is + with a meter before plugging in."),
    ("charger", 17.78, 111.76, "R33/R34: 0 R pads in the USB data lines; place them near U5 (room for 22-33 R if USB is noisy)."),
    ("charger", 121.92, 96.52, "Charge current: ISET 0.89 A ceiling; EN1 high + EN2 low = 500 mA USB mode."),
    ("regulators", 17.78, 22.86, "U2 LTC2955-1: press = on; press while on pulls INT low; ESP32 pulls KILL low to turn off; hold 5 s = forced off."),
    ("regulators", 91.44, 132.08, "Place C6, C9-C11 and L1 tight to U3, per the TPS63021 layout."),
    ("regulators", 200.66, 91.44, "U4 output: 0.595 x (1 + 732k/100k) = 4.95 V. U4 runs from BAT, not SYS."),
    ("control", 17.78, 22.86, "IO35-IO37 left open so any 3.3 V-flash WROOM-1 module fits (N8, N16, N8R2, N16R8)."),
    ("control", 17.78, 27.94, "IO45 and IO46 are strapping pins: their pull-downs (R29, R11) keep them low at boot."),
    ("control", 17.78, 33.02, "C30 sits right at U6 pin 6 (VBAT)."),
    ("sensing", 17.78, 22.86, "Touch: R18-R25 (470 R) go right next to the ESP32 pins. Electrodes are copper tape behind the shell."),
    ("display_audio", 17.78, 22.86, "HT16K33 lives on the Adafruit LED backpack at the face; J5 carries 5 V I2C through the PCA9306."),
    ("display_audio", 17.78, 27.94, "J5 order matches the backpack header (C, D, -, +): 1 SCL, 2 SDA, 3 GND, 4 5V. Label it on the silkscreen."),
    ("display_audio", 160.02, 27.94, "R27 puts SD_MODE at about 2.4 V: amp plays the LEFT channel, shuts down when 3V3 is off."),
    ("motion", 17.78, 22.86, "J8/J9 pin order follows the SparkFun ROB-28633 cable (1 GND, 2 A, 3 B, 4 VCC, 5 M-, 6 M+). Verify before layout."),
    ("motion", 17.78, 27.94, "Solder a 0.1 uF cap across each motor's tabs. Only send servo pulses while EN5 is high."),
]

part("#FLG04", "power:PWR_FLAG", "PWR_FLAG", "", "motion", 0, 0, {}, kind="flag:VINT:124.46:127.0")
part("#FLG05", "power:PWR_FLAG", "PWR_FLAG", "", "display_audio", 0, 0, {}, kind="flag:PCA_EN:101.6:114.3")
