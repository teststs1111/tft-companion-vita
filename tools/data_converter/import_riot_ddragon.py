#!/usr/bin/env python3
"""Import the live Japanese TFT static exports from Riot Data Dragon."""
from __future__ import annotations

import argparse
import json
import re
import urllib.request
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

BASE = "https://ddragon.leagueoflegends.com"


def fetch_json(url: str) -> Any:
    request = urllib.request.Request(
        url,
        headers={
            "User-Agent": "Mozilla/5.0 TFT-Companion-Vita/0.1",
            "Accept": "application/json",
            "Accept-Charset": "UTF-8",
        },
    )
    with urllib.request.urlopen(request, timeout=60) as response:
        return json.load(response)


def entries(payload: dict[str, Any], label: str) -> list[tuple[str, dict[str, Any]]]:
    data = payload.get("data")
    if not isinstance(data, dict):
        raise ValueError(f"{label}: missing data object")
    return [(str(key), value) for key, value in data.items() if isinstance(value, dict)]


def reference_ids(values: Any, *, deduplicate: bool = True) -> list[str]:
    """Extract stable IDs from string or object references without guessing names."""
    if not isinstance(values, list):
        return []
    result = []
    for value in values:
        candidate = value
        if isinstance(value, dict):
            candidate = value.get("id") or value.get("apiName") or value.get("api_name")
        if isinstance(candidate, str) and candidate.strip():
            result.append(candidate.strip())
    return list(dict.fromkeys(result)) if deduplicate else result


def description_text(value: dict[str, Any], *keys: str) -> str:
    for key in keys:
        candidate = value.get(key)
        if isinstance(candidate, str) and candidate.strip():
            return candidate.strip()
        if isinstance(candidate, dict):
            for nested_key in ("desc", "description", "name"):
                nested = candidate.get(nested_key)
                if isinstance(nested, str) and nested.strip():
                    return nested.strip()
    return ""


def fetch_bundle(version: str, locale: str) -> dict[str, dict[str, Any]]:
    result = {}
    for key, filename in (
        ("champions", "tft-champion.json"),
        ("traits", "tft-trait.json"),
        ("items", "tft-item.json"),
        ("augments", "tft-augments.json"),
    ):
        url = f"{BASE}/cdn/{version}/data/{locale}/{filename}"
        payload = fetch_json(url)
        if not isinstance(payload, dict):
            raise ValueError(f"Unexpected JSON shape from {url}")
        result[key] = payload
    return result


def normalize(version: str, locale: str, files: dict[str, dict[str, Any]]) -> dict[str, Any]:
    champions = []
    for key, value in entries(files["champions"], "champions"):
        champion_id = str(value.get("id") or key)
        name = str(value.get("name") or "").strip()
        if not name:
            continue
        cost = value.get("cost") or value.get("tier") or 0
        ability_data = value.get("ability")
        if isinstance(ability_data, dict):
            ability_text = ability_data.get("desc") or ability_data.get("name") or ""
        else:
            ability_text = ability_data or value.get("desc") or ""
        champions.append({
            "id": champion_id,
            "name": name,
            "cost": int(cost) if isinstance(cost, (int, float)) else 0,
            "ability": str(ability_text),
            "traits": reference_ids(value.get("traits")),
            "recommended_items": [],
        })

    traits = []
    for key, value in entries(files["traits"], "traits"):
        trait_id = str(value.get("id") or key)
        name = str(value.get("name") or "").strip()
        if name:
            effects = value.get("effects") or value.get("breakpoints") or []
            breakpoints = []
            if isinstance(effects, list):
                for effect in effects:
                    if not isinstance(effect, dict):
                        continue
                    count = effect.get("minUnits") or effect.get("min_units") or effect.get("units")
                    if isinstance(count, (int, float)) and int(count) > 0:
                        breakpoints.append(int(count))
            traits.append({"id": trait_id, "name": name, "description": str(value.get("desc") or value.get("description") or ""), "breakpoints": sorted(set(breakpoints))})

    items = []
    for key, value in entries(files["items"], "items"):
        item_id = str(value.get("id") or key)
        name = str(value.get("name") or "").strip()
        if name:
            items.append({
                "id": item_id,
                "name": name,
                "description": description_text(value, "description", "desc"),
                "components": reference_ids(value.get("from") or value.get("components") or value.get("composition"), deduplicate=False),
            })

    augments = []
    for key, value in entries(files["augments"], "augments"):
        augment_id = str(value.get("id") or key)
        name = str(value.get("name") or "").strip()
        if name:
            augments.append({
                "id": augment_id,
                "name": name,
                "description": description_text(value, "description", "desc"),
                "tier": str(value.get("tier") or value.get("rarity") or value.get("tierName") or ""),
                "statistics_allowed": False,
            })

    if not champions or not traits or not items or not augments:
        raise ValueError(
            "Incomplete Riot Data Dragon export; refusing to replace catalog "
            f"(champions={len(champions)}, traits={len(traits)}, "
            f"items={len(items)}, augments={len(augments)})"
        )

    set_number = None
    for champion in champions:
        match = re.search(r"(?:DA_|TFT)(\d+)_", champion["id"])
        if match:
            set_number = match.group(1)
            break
    return {
        "schema_version": 1,
        "set_id": f"SET{set_number}" if set_number else "CURRENT",
        "patch": "unknown",
        "static_data_version": version,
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


def preserve_curated_data(catalog: dict[str, Any], existing: dict[str, Any]) -> dict[str, Any]:
    """Keep curated data and game-patch metadata during static-data refreshes."""
    for key in ("compositions", "synergies"):
        curated = existing.get(key)
        if isinstance(curated, list):
            catalog[key] = curated

    # Data Dragon version (e.g. 16.24.1) is not the TFT game patch.
    compositions = catalog.get("compositions", [])
    patches = {str(c.get("statistics", {}).get("patch")) for c in compositions
               if isinstance(c, dict) and isinstance(c.get("statistics"), dict)
               and c["statistics"].get("patch")}
    set_ids = {str(c.get("statistics", {}).get("set_id")) for c in compositions
               if isinstance(c, dict) and isinstance(c.get("statistics"), dict)
               and c["statistics"].get("set_id")}
    catalog["patch"] = next(iter(patches)) if len(patches) == 1 else "unknown"
    if len(set_ids) == 1:
        catalog["set_id"] = next(iter(set_ids))
    return catalog

def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--version", default="latest")
    parser.add_argument("--fallback-version", default="16.23.1")
    parser.add_argument("--locale", default="ja_JP")
    parser.add_argument("--output", default="data/catalog.json")
    args = parser.parse_args()

    if args.version == "latest":
        versions = fetch_json(f"{BASE}/api/versions.json")
        if not isinstance(versions, list) or not versions:
            raise ValueError("Data Dragon versions endpoint returned no versions")
        candidates = [str(versions[0]), args.fallback_version]
    else:
        candidates = [args.version]
    candidates = list(dict.fromkeys(candidates))

    errors = []
    for version in candidates:
        try:
            files = fetch_bundle(version, args.locale)
            catalog = normalize(version, args.locale, files)
            output = Path(args.output)
            if output.exists():
                existing = json.loads(output.read_text(encoding="utf-8"))
                if not isinstance(existing, dict):
                    raise ValueError("Existing catalog is not a JSON object; refusing to discard curated data")
                catalog = preserve_curated_data(catalog, existing)
            output.parent.mkdir(parents=True, exist_ok=True)
            temporary = output.with_suffix(output.suffix + ".tmp")
            temporary.write_text(
                json.dumps(catalog, ensure_ascii=False, indent=2) + "\n",
                encoding="utf-8",
            )
            temporary.replace(output)
            print(
                f"Wrote {output}: {catalog['set_id']} / Data Dragon {version} — "
                f"{len(catalog['champions'])} champions, {len(catalog['traits'])} traits, "
                f"{len(catalog['items'])} items, {len(catalog['augments'])} augments."
            )
            return
        except Exception as error:
            errors.append(f"{version}: {error}")

    raise RuntimeError("No usable Data Dragon version found: " + " | ".join(errors))


if __name__ == "__main__":
    main()
