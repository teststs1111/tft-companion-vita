#!/usr/bin/env python3
"""Validate a normalized TFT catalog before it is packaged for Vita."""
import json
import sys
from pathlib import Path


def fail(message: str) -> None:
    raise SystemExit(f"catalog validation failed: {message}")


def records(data, key):
    value = data.get(key, [])
    if not isinstance(value, list):
        fail(f"{key} must be an array")
    seen = set()
    for index, record in enumerate(value):
        if not isinstance(record, dict):
            fail(f"{key}[{index}] must be an object")
        record_id = record.get("id")
        if not isinstance(record_id, str) or not record_id:
            fail(f"{key}[{index}] has no stable id")
        if record_id in seen:
            fail(f"duplicate id in {key}: {record_id}")
        seen.add(record_id)
    return value, seen


def main(path: str) -> None:
    data = json.loads(Path(path).read_text(encoding="utf-8"))
    if data.get("schema_version") != 1:
        fail("unsupported schema_version")
    for key in ("set_id", "patch", "locale"):
        if not isinstance(data.get(key), str) or not data[key]:
            fail(f"missing {key}")

    items, item_ids = records(data, "items")
    traits, trait_ids = records(data, "traits")
    champions, champion_ids = records(data, "champions")
    augments, augment_ids = records(data, "augments")
    compositions, composition_ids = records(data, "compositions")

    for item in items:
        for component in item.get("components", []):
            if component not in item_ids:
                fail(f"item {item['id']} references missing component {component}")
    for champion in champions:
        for trait in champion.get("traits", []):
            if trait not in trait_ids:
                fail(f"champion {champion['id']} references missing trait {trait}")
        for item in champion.get("recommended_items", []):
            if item not in item_ids:
                fail(f"champion {champion['id']} references missing item {item}")
    for augment in augments:
        stats = augment.get("statistics", {})
        if stats and not augment.get("statistics_allowed", False):
            fail(f"augment {augment['id']} has statistics but is not marked eligible")
        if stats:
            for key in ("set_id", "patch", "rank_filter", "source", "updated_at"):
                if not stats.get(key):
                    fail(f"augment {augment['id']} statistics missing {key}")

    for comp in compositions:
        for trait in comp.get("traits", []):
            if trait not in trait_ids:
                fail(f"composition {comp['id']} references missing trait {trait}")
        for unit in comp.get("units", []):
            if unit.get("champion_id") not in champion_ids:
                fail(f"composition {comp['id']} references missing champion")
            for item in unit.get("item_ids", []):
                if item not in item_ids:
                    fail(f"composition {comp['id']} references missing item {item}")
            x, y = unit.get("board_x"), unit.get("board_y")
            if (x is None) != (y is None):
                fail(f"composition {comp['id']} board position must include both coordinates")
            if x is not None and (not isinstance(x, int) or not isinstance(y, int) or
                                  x < 0 or x > 6 or y < 0 or y > 3):
                fail(f"composition {comp['id']} has an invalid 7x4 board position")
        progression = comp.get("level_progression", [])
        if not isinstance(progression, list):
            fail(f"composition {comp['id']} level_progression must be an array")
        for stage in progression:
            if not isinstance(stage, dict) or not isinstance(stage.get("level"), int) or stage["level"] < 1:
                fail(f"composition {comp['id']} has an invalid progression level")
            for champion_id in stage.get("champion_ids", []):
                if champion_id not in champion_ids:
                    fail(f"composition {comp['id']} progression references missing champion")
        stats = comp.get("statistics", {})
        if stats:
            for key in ("set_id", "patch", "rank_filter", "source", "updated_at"):
                if not stats.get(key):
                    fail(f"composition {comp['id']} statistics missing {key}")
            if stats.get("sample_size", 0) < 0:
                fail(f"composition {comp['id']} has negative sample_size")

    for synergy in data.get("synergies", []):
        if synergy.get("composition_id") not in composition_ids:
            fail("augment synergy references missing composition")
        if synergy.get("augment_id") not in augment_ids:
            fail("augment synergy references missing augment")
        for key in ("patch", "rank_filter", "source"):
            if not synergy.get(key):
                fail(f"augment synergy missing {key}")
        if synergy.get("patch") != "DEMO":
            for key in ("set_id", "updated_at"):
                if not synergy.get(key):
                    fail(f"augment synergy missing {key}")

    print(
        "Catalog valid:",
        f"{len(champions)} champions, {len(traits)} traits,",
        f"{len(items)} items, {len(augments)} augments,",
        f"{len(compositions)} compositions."
    )


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("usage: validate_catalog.py path/to/catalog.json")
    main(sys.argv[1])
