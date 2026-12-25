"""Rooftop solar monitor board for its own indoor case. x and y are the case's own (as in case.part.txt)."""
import re, uuid
import boardkit
from boardkit import Board, run

def with_flags(write, nets):
    """Tells KiCad's check that these nets are fed, although their supply comes through a resistor."""
    def flagged(board, folder):
        write(board, folder)
        path = folder / f"{board.name}.kicad_sch"; text = path.read_text()
        flag = re.search(r'\(symbol \(lib_id "power:PWR_FLAG"\) \(at ([\d.]+) ([\d.]+) .*?\(unit 1\)\)\)\)\)', text, re.S)
        x, y, extra = float(flag[1]), float(flag[2]), ""
        for i, net in enumerate(nets, 1):
            nx, ny = x, y + 12.7 * i
            one = flag[0].replace("#FLG01", f"#FLG{i + 1:02d}").replace(f"(at {x:.2f} {y:.2f} 0)", f"(at {nx:.2f} {ny:.2f} 0)")
            one = re.sub(r'\(uuid "[^"]*"\)', f'(uuid "{uuid.uuid5(uuid.NAMESPACE_URL, board.name + net)}")', one, count=1)
            one = re.sub(r'(\(property "Value" "PWR_FLAG") \(at [^)]*\)', rf'\1 (at {nx:.2f} {ny - 4:.2f} 0)', one)
            extra += one + f'\n(label "{net}" (at {nx:.2f} {ny:.2f} 0) (effects (font (size 1.27 1.27)) (justify left bottom)) (uuid "{uuid.uuid5(uuid.NAMESPACE_URL, board.name + net + "label")}"))\n'
        path.write_text(text.replace("(sheet_instances", extra + "(sheet_instances", 1))
    return flagged
boardkit.write_schematic = with_flags(boardkit.write_schematic, ["ADC_V", "ADC_GND"])

b = Board("solar_monitor", "Rooftop solar monitor board",
          outline=[(-32.4, 41.7), (-31.2, 41.7, .5), (-31.2, 44.2), (-25.2, 44.2), (-25.2, 41.7, .5), (32.4, 41.7), (32.4, 77.4), (-32.4, 77.4)],
          radius=0.6, holes=[(29.6, 43.9, 2.2), (-21.0, 43.9, 2.2), (-20.2, 59.6, 2.2), (25.0, 74.0, 2.2)],
          texts=[("CLAMPS: AC ONLY", -18.2, 75.8, {"size": 1.0}), ("1", -26.9, 73.8, {"size": 1.2}), ("2", -19.9, 73.8, {"size": 1.2}), ("3", -12.9, 73.8, {"size": 1.2}), ("C", 19.6, 75.6, {"size": 1.2}), ("E", 19.6, 71.2, {"size": 1.2})],
          notes=["Pins as in the firmware: D0 light sensor (lit = low), D6 SDA, D7 SCL.",
                 "Clamps with a 1 V output only (SCT-013-030 or -060), on the AC side of the inverter. Never on the panels' DC wires.",
                 "Without clamps, leave out U3, J2, C3, C4 and R3 to R11."])
b.core(xiao=(4.5, 57.0), wio=(23.1, 57.0), rot=0, d0="LIGHT", d6="SDA", d7="SCL")
b.battery(plug=(-29.2, 48.0), fet=(19.6, 64.2), res=(24.4, 64.2))
b.radio_caps(c10u=(19.6, 60.4), c100n=(24.4, 60.4))
T = "TerminalBlock_Phoenix:TerminalBlock_Phoenix_PT-1,5-%d-3.5-H_1x0%d_P3.50mm_Horizontal"
B = "Light sensor on the solar meter (TEPT5700)"
b.add("J3", "Connector:Screw_Terminal_01x02", T % (2, 2), "LIGHT", {1: "LIGHT", 2: "GND"}, (15.0, 75.0), 270, "Phoenix 1984617", "Screw terminal 3.5 mm, 2-way", B)
b.res("R2", "220k", {1: "+3V3", 2: "LIGHT"}, (0.0, 74.4), 0, block=B)
b.cap("C5", "47nF", {1: "LIGHT", 2: "GND"}, (0.0, 71.4), 0, block=B)
B = "Current clamps, only for way B"
b.add("J2", "Connector:Screw_Terminal_01x06", T % (6, 6), "CLAMPS", {1: "MID", 2: "CLAMP3", 3: "MID", 4: "CLAMP2", 5: "MID", 6: "CLAMP1"}, (-11.15, 67.4), 180, "Phoenix 1984659", "Screw terminal 3.5 mm, 6-way", B)
b.res("R3", "1k", {1: "CLAMP1", 2: "A0"}, (-26.6, 60.4), 90, block=B)
b.res("R4", "1k", {1: "CLAMP2", 2: "A1"}, (-15.6, 60.4), 90, block=B)
b.res("R5", "1k", {1: "CLAMP3", 2: "A2"}, (-12.2, 60.4), 90, block=B)
b.res("R6", "470k", {1: "+3V3", 2: "MID"}, (-7.6, 61.2), 0, block=B)
b.res("R7", "470k", {1: "MID", 2: "ADC_GND"}, (-7.6, 58.4), 0, block=B)
b.cap("C3", "10uF", {1: "MID", 2: "ADC_GND"}, (-7.6, 55.6), 0, "0805", "X5R 10 V", B)
b.add("U3", "Analog_ADC:ADS1115IDGS", "Package_SO:VSSOP-10_3x3mm_P0.5mm", "ADS1115", {1: "ADC_GND", 2: None, 3: "ADC_GND", 4: "A0", 5: "A1", 6: "A2", 7: "MID", 8: "ADC_V", 9: "SDA", 10: "SCL"},
      (-16.0, 52.6), 180, "ADS1115IDGSR", "16-bit converter ADS1115, VSSOP-10", B)
b.cap("C4", "100nF", {1: "ADC_V", 2: "ADC_GND"}, (-22.4, 52.6), 90, block=B)
# The converter has its own quiet supply and ground, each joined to the rest at one place
b.res("R10", "10", {1: "+3V3", 2: "ADC_V"}, (-21.4, 48.6), 0, block=B)
b.res("R11", "0", {1: "GND", 2: "ADC_GND"}, (-8.4, 52.4), 0, block=B)
b.res("R8", "10k", {1: "+3V3", 2: "SDA"}, (-15.4, 47.6), 0, block=B)
b.res("R9", "10k", {1: "+3V3", 2: "SCL"}, (-9.0, 47.6), 0, block=B)
run(b)
