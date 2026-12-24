#!/usr/bin/env python3
"""Verify that the generated VPK contains its executable and runtime assets."""
import json
import sys
import zipfile
from pathlib import PurePosixPath


REQUIRED = {
    "eboot.bin",
    "sce_sys/param.sfo",
    "data/catalog.json",
    "data/fonts/NotoSansJP-Regular.otf",
    "data/fonts/OFL.txt",
}


def main(path: str) -> None:
    try:
        with zipfile.ZipFile(path) as archive:
            names = {str(PurePosixPath(name)) for name in archive.namelist()}
            missing = sorted(REQUIRED - names)
            if missing:
                raise SystemExit("VPK is missing: " + ", ".join(missing))
            catalog = json.loads(archive.read("data/catalog.json").decode("utf-8"))
            if catalog.get("schema_version") != 1:
                raise SystemExit("VPK catalog schema_version is not supported")
            font_size = archive.getinfo("data/fonts/NotoSansJP-Regular.otf").file_size
            if font_size < 1_000_000:
                raise SystemExit("Japanese font payload looks incomplete")
            print(f"VPK valid: {len(names)} entries, Japanese font {font_size:,} bytes.")
    except zipfile.BadZipFile as error:
        raise SystemExit(f"invalid VPK/ZIP archive: {error}") from error


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("usage: check_vpk.py path/to/app.vpk")
    main(sys.argv[1])
