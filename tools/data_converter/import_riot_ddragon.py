#!/usr/bin/env python3
"""Import the current Japanese TFT static catalog from Riot Data Dragon.

This intentionally imports only Riot-published static metadata. Composition
rankings and match statistics are separate datasets and are never fabricated.
"""
from __future__ import annotations

import argparse
import json
import urllib.request
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

BASE = "https://ddragon.leagueoflegends.com"


def fetch_json(url: str) -> Any:
    request = urllib.request.Request(
        url,
        headers={"User-Agent": "TFT-Companion-Vita/0.1 (static-data-import)"},
    )
    with urllib.request.urlopen(request, timeout=45) as response:
        return json.load(response)


def data_entries(payload: dict[str, Any], label: str) -> list[tuple[str, dict[str, Any]]]:
    data = payload.get("data")
    if not isinstance(data, dict):
        raise ValueError(f"{label}: missing object field 'data'")
    result = []
    for key, value in data.items():
        if isinstance(value, dict):
            result.append((str(key), value))
    return result


def normalize(version: str, locale: str, files: dict[str, dict[str, Any]]) -> dict[str, Any]:
    champion_file = files["champion"]
    patch = str(champion_file.get("version") or version)
    set_number = patch.split(".", 1)[0]
    champions = []
    for key, value in data_entries(champion_file, "champion"):
        champion_id = str(value.get("id") or key)
        name = str(value.get("name") or "").strip()
        if not name:
            continue
        champions.append({
            "id": champion_id,
            "name": name,
            "cost": int(value.get("cost") or value.get("tier") or 0),
            "ability": "",
            "traits": [],
            "recommended_items": [],
        })

    traits = []
    for key, value in data_entries(files["trait"], "trait"):
        trait_id = str(value.get("id") or key)
        name = str(value.get("name") or "").strip()
        if name:
            traits.append({
                "id": trait_id,
                "name": name,
                "description": "",
                "breakpoints": [],
            })

    items = []
    for key, value in data_entries(files["item"], "item"):
        item_id = str(value.get("id") or key)
        name = str(value.get("name") or "").strip()
        if name:
            items.append({
                "id": item_id,
                "name": name,
                "description": "",
                "components": [],
            })

    augments = []
    for key, value in data_entries(files["augment"], "augment"):
        augment_id = str(value.get("id") or key)
        name = str(value.get("name") or "").strip()
        if name:
            augments.append({
                "id": augment_id,
                "name": name,
                "description": str(value.get("description") or ""),
                "tier": str(value.get("tier") or ""),
                "statistics_allowed": False,
            })

    if not champions:
        raise ValueError("Riot Data Dragon returned no champions; refusing to replace catalog")

    return {
        "schema_version": 1,
        "set_id": f"SET{set_number}",
        "patch": patch,
        "locale": locale,
        "generated_at": datetime.now(timezone.utc).isoformat(timespec="seconds"),
        "source_attribution": "Static game data: Riot Games Data Dragon. No composition statistics included.",
        "items": items,
        "traits": traits,
        "champions": champions,
        "augments": augments,
        "compositions": [],
        "synergies": [],
    }


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--version", default="latest", help="Data Dragon version or latest")
    parser.add_argument("--locale", default="ja_JP")
    parser.add_argument("--output", default="data/catalog.json")
    args = parser.parse_args()

    versions = fetch_json(f"{BASE}/api/versions.json") if args.version == "latest" else None
    if versions is not None and (not isinstance(versions, list) or not versions):
        raise ValueError("Data Dragon versions endpoint did not return a non-empty version list")
    version = str(versions[0]) if versions is not None else args.version
    files = {}
    for key, filename in (
        ("champion", "tft-champion.json"),
        ("trait", "tft-trait.json"),
        ("item", "tft-item.json"),
        ("augment", "tft-augment.json"),
    ):
        url = f"{BASE}/cdn/{version}/data/{args.locale}/{filename}"
        payload = fetch_json(url)
        if not isinstance(payload, dict):
            raise ValueError(f"Expected a JSON object from {url}")
        files[key] = payload

    catalog = normalize(version, args.locale, files)
    output = Path(args.output)
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(json.dumps(catalog, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(
        f"Wrote {output}: {catalog['patch']} / {catalog['set_id']} — "
        f"{len(catalog['champions'])} champions, {len(catalog['traits'])} traits, "
        f"{len(catalog['items'])} items, {len(catalog['augments'])} augments."
    )


if __name__ == "__main__":
    main()
