#!/usr/bin/env python3
"""Render the maintained, logic-only documentation diagrams without external software."""

import argparse
from html import escape
from pathlib import Path
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
INK = "#244535"


class Diagram:
    def __init__(self, title, subtitle, height=760):
        self.parts = [f'''<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1200 {height}" role="img" aria-labelledby="title desc">
<title id="title">{escape(title)}</title><desc id="desc">{escape(subtitle)}</desc>
<defs><marker id="arrow" markerWidth="8" markerHeight="8" refX="7" refY="4" orient="auto"><path d="M0 0L8 4L0 8Z" fill="#70876a"/></marker></defs>
<rect width="1200" height="{height}" fill="#f7f7ef"/>
<g font-family="Arial, sans-serif" fill="{INK}"><text x="60" y="58" font-size="28" font-weight="700">{escape(title)}</text>
<text x="60" y="88" font-size="14" fill="#687d60">{escape(subtitle)}</text>''']

    def box(self, x, y, w, h, title, *lines, warning=False):
        fill = "#fae9de" if warning else "#fff"
        stroke = "#cba28a" if warning else "#b7c9ac"
        self.parts.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="14" fill="{fill}" stroke="{stroke}"/>')
        self.parts.append(f'<text x="{x+18}" y="{y+30}" font-size="17" font-weight="700">{escape(title)}</text>')
        for index, text in enumerate(lines):
            self.parts.append(f'<text x="{x+18}" y="{y+56+index*21}" font-size="13" fill="#65795c">{escape(text)}</text>')

    def arrow(self, path, label="", x=0, y=0, dashed=False):
        dash = ' stroke-dasharray="7 5"' if dashed else ""
        self.parts.append(f'<path d="{path}" fill="none" stroke="#70876a" stroke-width="2" marker-end="url(#arrow)"{dash}/>')
        if label:
            self.parts.append(f'<text x="{x}" y="{y}" font-size="12" fill="#677b5e">{escape(label)}</text>')

    def note(self, x, y, text):
        self.parts.append(f'<text x="{x}" y="{y}" font-size="13" fill="#7f6d50">{escape(text)}</text>')

    def finish(self):
        return "\n".join(self.parts) + "\n</g></svg>\n"


def render():
    files = {}
    d = Diagram("AgriDry · full system", "Logic and data flow only. Independent protection is outside the MCU; no installed hardware is represented.")
    d.box(60, 150, 300, 130, "Air instruments", "SHT30/31 chamber primary", "DHT11 inside fallback + outdoor", "3.3 V-safe logic and calibrated placement")
    d.box(60, 335, 300, 110, "Mass + interlocks", "HX711 / stable calibrated mass", "Door closed + external airflow proof")
    d.box(450, 240, 300, 145, "ESP8266 OR ESP32-S3", "Portable session + PI / ventilation", "Scale / model / rolling regression", "Explicit resume; faults latch")
    d.box(850, 150, 290, 130, "Engineered load interfaces", "BTS7960 heater PWM + enable", "L298N exhaust enable", "Commands only; outputs default OFF")
    d.box(850, 335, 290, 110, "Local interface", "PCF8574 keypad + driven buzzer", "ILI9341 write-only status display")
    d.box(60, 505, 300, 110, "Time + retained history", "DS3231 / optional NTP / manual UTC", "AT24C32 dual-bank compacted journal")
    d.box(450, 505, 300, 110, "Trusted local browser", "Offline assets; relative HTTP API", "Read only / fresh token for controls")
    d.box(850, 505, 290, 110, "Circulation fan 2", "Externally powered, unmonitored", "Independent airflow proof required")
    d.arrow("M360 215H400V270H450", "readings", 380, 204)
    d.arrow("M360 390H405V335H450")
    d.arrow("M750 270H800V215H850", "gated requests", 756, 202, True)
    d.arrow("M750 340H790V390H850", "local UI", 775, 330)
    d.arrow("M360 555H410V365H450")
    d.arrow("M600 385V505", "status / authorized actions", 617, 463)
    d.box(60, 665, 1080, 65, "Independent thermal / door / power isolation + physical emergency disconnect", "Software, an airflow switch or a fan command alone is not a safety system. No crop or food-safety certification.", warning=True)
    files["design-system.svg"] = d.finish()

    d = Diagram("AgriDry · code architecture", "One portable control core. Arduino and the desktop demonstration use the same session, scale and journal sources.")
    d.box(60, 145, 255, 110, "main.cpp / exported .ino", "Arduino.h entry declarations", "Shared full/lite build selection")
    d.box(405, 145, 305, 110, "device.cpp · Application", "Safety checks / shared dispatch", "Transitions / alarm / storage cadence")
    d.box(800, 145, 340, 110, "Arduino I/O adapters", "hardware.cpp · sensors / PCF / TFT", "network.cpp · token / station / AP")
    d.arrow("M315 195H405")
    d.arrow("M710 195H800")
    for x, title, lines in [
        (60, "session.*", ["States / PI / safety", "Mass model / OLS ETA"]),
        (335, "scale.*", ["Raw filter / stability", "Tare / reference slope"]),
        (610, "journal.*", ["CRC / bank commits", "Recovery / compaction"]),
        (885, "commands.* / status.*", ["State/range validation", "Bounded JSON / CSV"])
    ]:
        d.box(x, 350, 255, 110, title, *lines)
    d.arrow("M555 255V305H190V350", "portable C++11 · no GPIO or network calls", 350, 293)
    d.arrow("M555 305H462V350")
    d.arrow("M555 305H737V350")
    d.arrow("M555 305H1012V350")
    d.box(60, 550, 455, 110, "Desktop test / demonstration", "full_simulator.cpp + run_dashboard.py", "Synthetic I/O only; no physical output permission")
    d.box(610, 550, 530, 110, "Maintained web/ assets", "index.html + styles.css + app.js → embed_dashboard.py", "Flash dashboard.h · no CDN, analytics or runtime framework")
    d.arrow("M285 550V485H190V460", "same core", 296, 508)
    d.arrow("M960 550V485H1155V195H1140", "served by adapter", 995, 507)
    d.note(60, 715, "Host tests, browser checks and ESP cross-builds are distinct from physical commissioning. Full and lite maps/protocols differ.")
    files["design-code.svg"] = d.finish()

    d = Diagram("AgriDry · batch workflow", "Target reached is a mass-balance estimate. Finished is an operator action, never a food-safety certificate.")
    nodes = [
        ("setup", 60, 160, 270, 110, "SETUP", ["Recipe / empty tare / calibration", "Fresh stable load + interlocks"]),
        ("drying", 455, 160, 285, 110, "DRYING", ["Locked W0; PI/fan requests", "Mass model + forecast"]),
        ("target", 865, 160, 275, 110, "TARGET REACHED", ["60 s continuous stable target", "Heat off; verify actual product"]),
        ("fault", 60, 385, 270, 110, "FAULT · latched", ["Heat off; resolve cause", "Fresh / cool / valid before reset"]),
        ("paused", 455, 385, 285, 110, "PAUSED", ["Operator / door / reset / reboot", "Heat off; explicit resume only"]),
        ("finished", 865, 385, 275, 110, "FINISHED", ["Export CSV before new batch", "Early finish does not force 100%"]),
    ]
    for key, x, y, w, h, title, lines in nodes:
        d.box(x, y, w, h, title, *lines, warning=key == "fault")
    d.arrow("M330 210H455", "start", 370, 198)
    d.arrow("M740 210H865", "confirmed", 769, 198)
    d.arrow("M597 270V385", "pause / door", 610, 330)
    d.arrow("M695 385V270", "resume", 704, 340)
    d.arrow("M455 235H380V440H330", "fault", 345, 330)
    d.arrow("M330 440H455", "safe reset", 357, 428)
    d.arrow("M1002 270V385", "finish", 1015, 335)
    d.arrow("M740 440H865", "finish", 775, 428)
    d.arrow("M1002 160V120H597V160", "continue to lower FM", 720, 111)
    d.arrow("M1002 495V585H195V270", "new batch · clears retained history", 400, 575)
    d.box(455, 630, 685, 80, "Power restoration", "Interrupted batches recover PAUSED and wait for fresh live readings; never automatic heat.")
    d.note(60, 740, "Faults can also occur outside drying; this diagram simplifies crossing paths.")
    files["design-workflow.svg"] = d.finish()

    d = Diagram("AgriDry · ESP32-S3 logic wiring", "Logic nets only — NOT a mains/heater power schematic. Verify exact carrier, levels, buffers and independent protection.", 900)
    d.box(60, 145, 355, 160, "Shared I²C instruments", "SHT30/31 0x44 · DS3231 0x68", "AT24C32 0x57 · verify actual straps", "PCF1 keypad 0x20 / PCF2 I/O 0x21", "100 kHz bus; pull-ups to 3.3 V only")
    d.box(495, 145, 310, 160, "ESP32-S3 · full profile", "GPIO8 SDA / GPIO9 SCL", "GPIO5 heater RPWM", "GPIO16 HX DOUT / GPIO15 HX SCK", "GPIO4 inside / GPIO6 outside DHT11")
    d.arrow("M415 220H495", "SDA/SCL", 425, 208)
    d.box(890, 145, 250, 160, "PCF1 · keypad", "P0–P3 rows", "P4–P7 columns", "4×4 matrix", "No held-key repeat")
    d.arrow("M805 220H890", "I²C", 835, 207)
    d.box(60, 390, 355, 150, "Write-only TFT + scale", "TFT MOSI11 / CLK12 / DC10", "TFT CS13 / RESET14; NO MISO", "Backlight: reviewed supply, not GPIO", "HX711 signal must be 3.3 V safe")
    d.arrow("M495 280H455V460H415", "direct nets", 457, 370)
    d.box(495, 390, 310, 170, "PCF2 · I/O 0x21", "P0: heater enable HIGH", "P1: exhaust enable HIGH", "P2: buzzer LOW", "P3 door closed LOW / P4 airflow LOW", "P5–P7 unused, released HIGH")
    d.arrow("M650 305V390", "I²C", 661, 355)
    d.box(890, 390, 250, 170, "Reviewed buffers/drivers", "BTS7960 RPWM + enables", "LPWM held inactive", "L298N fixed direction + enable", "Buzzer via suitable driver", "Never drive loads from a PCF")
    d.arrow("M805 470H890", "gate nets", 813, 458, True)
    d.arrow("M805 270H850V405H890", "PWM5", 854, 334, True)
    d.box(60, 630, 745, 100, "Inactive latch 0xFC is applied AFTER firmware starts", "PCF power-up HIGH can assert enables. Use external fail-low gating and verify boot/reset/brownout.", "Door / airflow inputs must rise HIGH on broken wire. Do not bridge proof contacts.", warning=True)
    d.box(890, 630, 250, 100, "Fan 2 · external", "Permanent protected supply", "MCU does not command it")
    d.box(60, 785, 1080, 80, "Independent thermal / door / airflow / emergency power isolation is mandatory", "NodeMCU has a DIFFERENT map including bootstrap/RX constraints. Read PIN-MAP.md before connecting anything.", warning=True)
    files["wiring-diagram.svg"] = d.finish()

    # Editable diagrams.net source for the same six-state workflow (not a screenshot).
    mx = ET.Element("mxfile", host="app.diagrams.net", version="24.7.17")
    diagram = ET.SubElement(mx, "diagram", id="agridry-workflow", name="Full batch workflow")
    model = ET.SubElement(diagram, "mxGraphModel", dx="1200", dy="760", grid="1", gridSize="10", page="1", pageWidth="1200", pageHeight="760")
    root = ET.SubElement(model, "root")
    ET.SubElement(root, "mxCell", id="0")
    ET.SubElement(root, "mxCell", id="1", parent="0")
    for key, x, y, w, h, title, lines in nodes:
        cell = ET.SubElement(root, "mxCell", id=key, value=title + "\n" + "\n".join(lines),
                             style="rounded=1;whiteSpace=wrap;html=0;fillColor=#eff3e5;strokeColor=#70876a;", vertex="1", parent="1")
        ET.SubElement(cell, "mxGeometry", x=str(x), y=str(y), width=str(w), height=str(h), **{"as": "geometry"})
    edges = [("setup", "drying", "explicit start"), ("drying", "target", "continuous stable target 60 s"),
             ("drying", "paused", "pause / door"), ("paused", "drying", "explicit resume"),
             ("drying", "fault", "fault: heat off"), ("fault", "paused", "safe reset with batch"),
             ("target", "drying", "continue lower FM"), ("target", "finished", "finish"),
             ("paused", "finished", "finish"), ("finished", "setup", "new batch; clear log")]
    for index, (source, target, label) in enumerate(edges):
        cell = ET.SubElement(root, "mxCell", id=f"edge-{index}", value=label, edge="1", parent="1",
                             source=source, target=target, style="edgeStyle=orthogonalEdgeStyle;endArrow=block;html=0;")
        ET.SubElement(cell, "mxGeometry", relative="1", **{"as": "geometry"})
    files["design-workflow.drawio"] = ET.tostring(mx, encoding="unicode") + "\n"
    return files


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    for name, content in render().items():
        path = ROOT / "docs" / name
        ET.fromstring(content)
        if args.check:
            if not path.exists() or path.read_text(encoding="utf-8") != content:
                parser.exit(1, f"Diagram out of date: {path}\n")
        else:
            path.write_text(content, encoding="utf-8")
    print("Documentation diagrams match sources." if args.check else "Rendered four SVGs and editable workflow source.")


if __name__ == "__main__":
    main()
