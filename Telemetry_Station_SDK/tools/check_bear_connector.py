#!/usr/bin/env python3
"""Compare a local KiCad XML schematic netlist with the SDK's BEAR J1 map."""

import argparse
from pathlib import Path
import re
import sys
import xml.etree.ElementTree as ET


PORT_HEADER = Path(__file__).resolve().parents[1] / "ports/msp430f169/ts_f169_port.h"


def expected_pins(header):
    pins = {"1": "VIN_RAW", "2": "VIN_RAW", "3": "GND", "4": "GND",
            "9": "HOST_TX_ACTIVE", "10": "NC"}
    for signal in ("ENABLE", "BOOTED", "RXD", "TXD"):
        pin = re.search(rf"^#define TS_F169_BEAR_J1_{signal} ([1-9][0-9]*)$",
                        header, re.MULTILINE)
        if not pin or pin[1] in pins:
            raise ValueError(f"missing or duplicate SDK J1 pin for {signal}")
        pins[pin[1]] = f"HOST_{signal}"
    return pins


def connector_pins(root):
    if root.tag != "export" or root.find("nets") is None:
        raise ValueError("expected a KiCad XML schematic netlist")
    pins = {}
    for net in root.findall("./nets/net"):
        nodes = net.findall("node")
        for node in nodes:
            if node.get("ref") != "J1":
                continue
            pin, name = node.get("pin"), net.get("name")
            if not pin or not name or pin in pins:
                raise ValueError(f"missing or duplicate net assignment for J1.{pin}")
            if (len(nodes) == 1 and name.startswith("unconnected-(")
                    and node.get("pintype", "").endswith("+no_connect")):
                pins[pin] = "NC"
            else:
                pins[pin] = name.rsplit("/", 1)[-1]
                if not any(other.get("ref") != "J1" for other in nodes):
                    pins[pin] += " (no connection beyond J1)"
                elif pins[pin] == "NC":
                    pins[pin] = f"net {name} (not a no-connect)"
    if not pins:
        raise ValueError("J1 has no net assignments in this export")
    return pins


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("netlist", type=Path, help="KiCad schematic export in kicadxml format")
    args = parser.parse_args()
    try:
        expected = expected_pins(PORT_HEADER.read_text(encoding="utf-8"))
        actual = connector_pins(ET.parse(args.netlist).getroot())
    except (OSError, ET.ParseError, ValueError) as error:
        print(f"J1 check failed: {error}", file=sys.stderr)
        return 2
    drift = False
    for pin in sorted(expected.keys() | actual.keys(), key=lambda value: (len(value), value)):
        want = expected.get(pin, "<not in SDK map>")
        got = actual.get(pin, "<missing>")
        if want != got:
            print(f"J1.{pin}: expected {want}, found {got}", file=sys.stderr)
            drift = True
    if drift:
        return 1
    print("J1 pin/net map matches the SDK. Power, sequencing and hardware approval are not checked.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
