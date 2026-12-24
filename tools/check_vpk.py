#!/usr/bin/env python3
"""Verify that the generated VPK contains its executable and runtime assets."""
import json
import sys
import zipfile
from pathlib import PurePosixPath


REQUIRED = {
    "eboot.bin",
    "sce_sys/param.sfo",
    "sce_sys/icon0.png",
    "sce_sys/pic0.png",
    "sce_sys/livearea/contents/startup.png",
    "data/splash.bmp",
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
            if not str(catalog.get("set_id", "")).startswith("SET"):
                raise SystemExit("VPK does not contain a live-set catalog")
            if catalog.get("locale") != "ja_JP":
                raise SystemExit("VPK catalog is not Japanese")
            for key in ("champions", "traits", "items", "augments"):
                if not isinstance(catalog.get(key), list) or not catalog[key]:
                    raise SystemExit(f"VPK catalog has no {key}")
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
