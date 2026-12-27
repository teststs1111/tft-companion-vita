#!/usr/bin/env python3
"""Download and package the exact TFT Set 19 champion/item icons used by catalog.json."""
import json
import re
import urllib.request
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / "assets" / "tft"
CATALOG = json.loads((ROOT / "data" / "catalog.json").read_text(encoding="utf-8"))
VERSION = CATALOG.get("static_data_version", "16.24.1")
CHAMPION_DATA = json.loads((ASSETS / "tft-champion.json").read_text(encoding="utf-8"))["data"]
ITEM_DATA = json.loads((ASSETS / "tft-item.json").read_text(encoding="utf-8"))["data"]
BASE = f"https://ddragon.leagueoflegends.com/cdn/{VERSION}"
CACHE = ASSETS / "download-cache"
CACHE.mkdir(parents=True, exist_ok=True)

def safe_id(value):
    return re.sub(r"[^A-Za-z0-9_.-]", "_", value)

def download(url, target):
    if not target.exists() or target.stat().st_size == 0:
        request = urllib.request.Request(url, headers={"User-Agent": "TFTCompanionVita/1.0"})
        with urllib.request.urlopen(request, timeout=30) as response, target.open("wb") as output:
            output.write(response.read())
    return target

def make_icon(entry, kind, target, size):
    image_meta = entry.get("image") or {}
    filename = image_meta.get("icon") if kind == "champion" else image_meta.get("full")
    filename = filename or image_meta.get("full")
    group = image_meta.get("group") or ("tft-champion" if kind == "champion" else "tft-item")
    if not filename:
        return False
    cached = download(f"{BASE}/img/{group}/{filename}", CACHE / (safe_id(kind + "_" + filename)))
    with Image.open(cached) as source:
        image = source.convert("RGBA")
        image.thumbnail((size, size), Image.Resampling.LANCZOS)
        canvas = Image.new("RGBA", (size, size), (18, 28, 44, 255))
        canvas.alpha_composite(image, ((size - image.width) // 2, (size - image.height) // 2))
        canvas.convert("RGB").save(target, format="BMP")
    return True

champion_dir = ASSETS / "champions"
item_dir = ASSETS / "items"
champion_dir.mkdir(parents=True, exist_ok=True)
item_dir.mkdir(parents=True, exist_ok=True)
champion_ok = 0
champion_missing = []
for champion in CATALOG.get("champions", []):
    champion_id = champion["id"]
    entry = CHAMPION_DATA.get(champion_id)
    target = champion_dir / (safe_id(champion_id) + ".bmp")
    if entry and make_icon(entry, "champion", target, 40):
        champion_ok += 1
    else:
        champion_missing.append(champion_id)
if CATALOG.get("champions") and champion_ok / len(CATALOG["champions"]) < 0.75:
    raise SystemExit(f"Champion icon coverage too low: {champion_ok}/{len(CATALOG['champions'])}; missing={champion_missing[:12]}")

item_ok = 0
for item in CATALOG.get("items", []):
    item_id = item["id"]
    entry = ITEM_DATA.get(item_id)
    target = item_dir / (safe_id(item_id) + ".bmp")
    if entry and make_icon(entry, "item", target, 24):
        item_ok += 1

print(f"Generated {champion_ok}/{len(CATALOG.get('champions', []))} champion icons and "
      f"{item_ok}/{len(CATALOG.get('items', []))} item icons for TFT Set 19.")
print(f"Champion IDs without exact TFT art: {', '.join(champion_missing[:20]) or 'none'}")
