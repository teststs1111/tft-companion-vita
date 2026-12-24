#!/usr/bin/env python3
"""Verify VPK structure, catalog and Vita LiveArea PNG constraints."""
import json, struct, sys, zipfile
from pathlib import PurePosixPath
REQUIRED={"eboot.bin","sce_sys/param.sfo","sce_sys/icon0.png","sce_sys/pic0.png","sce_sys/livearea/contents/startup.png","data/splash.bmp","data/catalog.json","data/fonts/NotoSansJP-Regular.otf","data/fonts/OFL.txt"}
PNG_LIMITS={"sce_sys/icon0.png":(128,128,128*1024),"sce_sys/pic0.png":(960,544,256*1024),"sce_sys/livearea/contents/startup.png":(280,158,64*1024)}
def main(path):
    try:
        with zipfile.ZipFile(path) as z:
            names={str(PurePosixPath(n)) for n in z.namelist()}
            missing=sorted(REQUIRED-names)
            if missing: raise SystemExit("VPK is missing: "+", ".join(missing))
            catalog=json.loads(z.read("data/catalog.json").decode("utf-8"))
            if catalog.get("schema_version")!=1 or not str(catalog.get("set_id","")).startswith("SET") or catalog.get("locale")!="ja_JP": raise SystemExit("Invalid Japanese live-set catalog")
            for key in ("champions","traits","items","augments"):
                if not isinstance(catalog.get(key),list) or not catalog[key]: raise SystemExit(f"No {key}")
            font_size=z.getinfo("data/fonts/NotoSansJP-Regular.otf").file_size
            if font_size<1_000_000: raise SystemExit("Japanese font payload looks incomplete")
            for name,(width,height,max_size) in PNG_LIMITS.items():
                data=z.read(name)
                if len(data)>max_size: raise SystemExit(f"{name}: {len(data)} bytes exceeds {max_size}")
                if data[:8]!=(bytes([137])+b"PNG\\r\\n\\x1a\\n"): raise SystemExit(f"{name}: invalid PNG")
                depth,ctype=struct.unpack(">BB",data[24:26]); dims=struct.unpack(">II",data[16:24])
                if depth!=8 or ctype!=3: raise SystemExit(f"{name}: must be 8-bit indexed PNG (depth={depth}, type={ctype})")
                if dims!=(width,height): raise SystemExit(f"{name}: expected {width}x{height}, got {dims}")
            print(f"VPK valid: {len(names)} entries; all LiveArea PNGs meet Vita constraints.")
    except zipfile.BadZipFile as e: raise SystemExit(f"Invalid VPK: {e}") from e
if __name__=="__main__":
    if len(sys.argv)!=2: raise SystemExit("usage: check_vpk.py path/to/app.vpk")
    main(sys.argv[1])
