#!/usr/bin/env python3
"""Import current Japanese TFT static data from CommunityDragon."""
from __future__ import annotations

import argparse
import json
import urllib.request
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

BASE = "https://raw.communitydragon.org/latest"
TFT_URL = f"{BASE}/cdragon/tft/ja_jp.json"
PLANNER_URL = f"{BASE}/plugins/rcp-be-lol-game-data/global/default/v1/tftchampions-teamplanner.json"


def fetch_json(url: str) -> Any:
    request = urllib.request.Request(
        url,
        headers={
            "User-Agent": "TFT-Companion-Vita/0.1",
            "Accept": "application/json",
        },
    )
    with urllib.request.urlopen(request, timeout=90) as response:
        return json.load(response)


def normalize(root: dict[str, Any], planner: dict[str, Any]) -> dict[str, Any]:
    set_data = root.get("setData")
    if not isinstance(set_data, list):
        raise ValueError("CommunityDragon payload is missing setData[]")

    base_sets = [
        entry for entry in set_data
        if isinstance(entry, dict)
        and isinstance(entry.get("number"), int)
        and entry.get("mutator") == f"TFTSet{entry.get('number')}"
    ]
    if not base_sets:
        raise ValueError("No base TFT set found in setData[]")
    current = max(base_sets, key=lambda entry: entry["number"])
    set_number = int(current["number"])
    mutator = f"TFTSet{set_number}"

    planner_units = planner.get(mutator)
    if not isinstance(planner_units, list) or not planner_units:
        raise ValueError(f"Team planner has no playable-unit list for {mutator}")
    playable_ids = {
        str(unit.get("character_id"))
        for unit in planner_units
        if isinstance(unit, dict) and unit.get("character_id")
    }

    raw_traits = current.get("traits", [])
    trait_by_name: dict[str, str] = {}
    traits = []
    for trait in raw_traits:
        if not isinstance(trait, dict):
            continue
        trait_id = str(trait.get("apiName") or "")
        name = str(trait.get("name") or "").strip()
        if not trait_id or not name:
            continue
        effects = trait.get("effects") if isinstance(trait.get("effects"), list) else []
        breakpoints = sorted({
            int(effect["minUnits"])
            for effect in effects
            if isinstance(effect, dict) and isinstance(effect.get("minUnits"), (int, float))
            and int(effect["minUnits"]) > 0
        })
        if not breakpoints:
            continue
        traits.append({
            "id": trait_id,
            "name": name,
            "description": str(trait.get("desc") or ""),
            "breakpoints": breakpoints,
        })
        trait_by_name.setdefault(name, trait_id)

    champions = []
    for champion in current.get("champions", []):
        if not isinstance(champion, dict):
            continue
        champion_id = str(champion.get("apiName") or "")
        name = str(champion.get("name") or "").strip()
        cost = champion.get("cost")
        if champion_id not in playable_ids or not name or not isinstance(cost, (int, float)):
            continue
        ability = champion.get("ability") if isinstance(champion.get("ability"), dict) else {}
        trait_ids = []
        for trait_name in champion.get("traits", []):
            trait_id = trait_by_name.get(str(trait_name))
            if trait_id and trait_id not in trait_ids:
                trait_ids.append(trait_id)
        champions.append({
            "id": champion_id,
            "name": name,
            "cost": int(cost),
            "ability": str(ability.get("desc") or ability.get("name") or ""),
            "traits": trait_ids,
            "recommended_items": [],
        })

    raw_items = root.get("items")
    if not isinstance(raw_items, list):
        raise ValueError("CommunityDragon payload is missing items[]")
    all_items = {
        str(item.get("apiName")): item
        for item in raw_items
        if isinstance(item, dict) and item.get("apiName")
    }

    set_item_ids = {
        str(item_id) for item_id in current.get("items", [])
        if isinstance(item_id, str)
    }
    augment_ids = {
        str(item_id) for item_id in current.get("augments", [])
        if isinstance(item_id, str)
    }

    # Keep all current-set items plus any recipe components they depend on.
    included_item_ids = set(set_item_ids)
    for item_id in list(set_item_ids):
        item = all_items.get(item_id, {})
        composition = item.get("composition", [])
        if isinstance(composition, list):
            included_item_ids.update(str(component) for component in composition if component)

    items = []
    for item_id in sorted(included_item_ids):
        item = all_items.get(item_id)
        if not item:
            continue
        name = str(item.get("name") or "").strip()
        if not name:
            continue
        composition = item.get("composition") if isinstance(item.get("composition"), list) else []
        components = [str(component) for component in composition if str(component) in included_item_ids]
        items.append({
            "id": item_id,
            "name": name,
            "description": str(item.get("desc") or ""),
            "components": components,
        })

    augments = []
    for augment_id in sorted(augment_ids):
        item = all_items.get(augment_id)
        if not item:
            continue
        name = str(item.get("name") or "").strip()
        if not name:
            continue
        augments.append({
            "id": augment_id,
            "name": name,
            "description": str(item.get("desc") or ""),
            "tier": str(item.get("tier") or ""),
            "statistics_allowed": False,
        })

    if not champions or not traits or not items or not augments:
        raise ValueError(
            "Incomplete current-set export; refusing to replace the installed catalog "
            f"(champions={len(champions)}, traits={len(traits)}, items={len(items)}, augments={len(augments)})"
        )

    return {
        "schema_version": 1,
        "set_id": f"SET{set_number}",
        "patch": str(root.get("version") or "CommunityDragon latest"),
        "locale": "ja_JP",
        "generated_at": datetime.now(timezone.utc).isoformat(timespec="seconds"),
        "source_attribution": "Static game data extracted by CommunityDragon from Riot game client files; not endorsed by Riot Games.",
        "items": items,
        "traits": traits,
        "champions": champions,
        "augments": augments,
        "compositions": [],
        "synergies": [],
    }


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--output", default="data/catalog.json")
    args = parser.parse_args()

    root = fetch_json(TFT_URL)
    planner = fetch_json(PLANNER_URL)
    if not isinstance(root, dict) or not isinstance(planner, dict):
        raise ValueError("CommunityDragon endpoints returned an unexpected JSON shape")

    catalog = normalize(root, planner)
    output = Path(args.output)
    output.parent.mkdir(parents=True, exist_ok=True)
    temporary = output.with_suffix(output.suffix + ".tmp")
    temporary.write_text(json.dumps(catalog, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    temporary.replace(output)
    print(
        f"Wrote {output}: {catalog['set_id']} / {catalog['patch']} — "
        f"{len(catalog['champions'])} champions, {len(catalog['traits'])} traits, "
        f"{len(catalog['items'])} items, {len(catalog['augments'])} augments."
    )


if __name__ == "__main__":
    main()
