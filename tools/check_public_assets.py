#!/usr/bin/env python3
"""Screen tracked filenames for common hardware design and fabrication assets."""

import pathlib
import subprocess
import sys


HARDWARE_SUFFIXES = {
    ".kicad_pcb", ".kicad_sch", ".kicad_pro", ".schdoc", ".pcbdoc",
    ".gbr", ".ger", ".gtl", ".gbl", ".gts", ".gbs", ".gto", ".gbo",
    ".drl", ".stl", ".step", ".stp",
}
EXCLUDED_PATHS = {
    "bear-module-9704-by-telemetry-station.pdf",
    "marketing/bear-9704/bear-module-9704-by-telemetry-station.pdf",
}


def is_excluded(path):
    normalized = path.casefold()
    return (
        normalized.startswith("bear_module/hardware/")
        or normalized in EXCLUDED_PATHS
        or pathlib.PurePosixPath(normalized).suffix in HARDWARE_SUFFIXES
    )


def main():
    result = subprocess.run(
        ["git", "ls-files", "-z"], check=True, stdout=subprocess.PIPE
    )
    paths = [p.decode("utf-8", "surrogateescape") for p in result.stdout.split(b"\0") if p]
    excluded = [path for path in paths if is_excluded(path)]
    if excluded:
        print("Hardware assets are not permitted in the public SDK:", file=sys.stderr)
        for path in excluded:
            print(f"  {path}", file=sys.stderr)
        return 1
    print("No tracked filenames match the hardware asset denylist.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
