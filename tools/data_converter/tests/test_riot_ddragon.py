import importlib.util
import unittest
from pathlib import Path

MODULE_PATH = Path(__file__).resolve().parents[1] / "import_riot_ddragon.py"
SPEC = importlib.util.spec_from_file_location("import_riot_ddragon", MODULE_PATH)
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


class RiotDataDragonImportTests(unittest.TestCase):
    def test_normalizes_current_unreal_schema(self):
        files = {
            "champions": {"version": "16.23.1", "data": {
                "DA_19_Ahri": {"id": "DA_19_Ahri", "name": "アーリ", "cost": 4, "tier": 4}
            }},
            "traits": {"version": "16.23.1", "data": {
                "DA_19_KDA": {"id": "DA_19_KDA", "name": "K/DA"}
            }},
            "items": {"version": "16.23.1", "data": {
                "DA_Item_Example": {"id": "DA_Item_Example", "name": "テストアイテム"}
            }},
            "augments": {"version": "16.23.1", "data": {
                "DA_Augment_Example": {"id": "DA_Augment_Example", "name": "テスト強化", "description": "説明"}
            }},
        }
        result = MODULE.normalize("16.23.1", "ja_JP", files)
        self.assertEqual(result["patch"], "unknown")
        self.assertEqual(result["static_data_version"], "16.23.1")
        self.assertEqual(result["set_id"], "SET19")
        self.assertEqual(result["champions"][0]["cost"], 4)
        self.assertEqual(result["champions"][0]["name"], "アーリ")
        self.assertEqual(result["traits"][0]["name"], "K/DA")
        self.assertEqual(result["augments"][0]["description"], "説明")
        self.assertEqual(result["compositions"], [])

    def test_preserves_curated_compositions_and_synergies(self):
        curated = {
            "compositions": [{"id": "manual_comp", "tier": "S"}],
            "synergies": [{"composition_id": "manual_comp", "augment_id": "manual_augment"}],
        }
        imported = {"compositions": [], "synergies": []}
        result = MODULE.preserve_curated_data(imported, curated)
        self.assertEqual(result["compositions"], curated["compositions"])
        self.assertEqual(result["synergies"], curated["synergies"])

    def test_preserves_game_patch_separately_from_data_dragon_version(self):
        curated = {"compositions": [{"id": "manual_comp", "statistics": {"patch": "19.2b", "set_id": "SET19"}}], "synergies": []}
        imported = {"patch": "unknown", "static_data_version": "16.24.1", "set_id": "SET19", "compositions": [], "synergies": []}
        result = MODULE.preserve_curated_data(imported, curated)
        self.assertEqual(result["patch"], "19.2b")
        self.assertEqual(result["static_data_version"], "16.24.1")
        self.assertEqual(result["set_id"], "SET19")

    def test_rejects_incomplete_export(self):
        files = {key: {"data": {}} for key in ("champions", "traits", "items", "augments")}
        with self.assertRaises(ValueError):
            MODULE.normalize("16.23.1", "ja_JP", files)

    def test_imports_champion_traits_item_recipe_and_breakpoints(self):
        files = {
            "champions": {"version": "16.23.1", "data": {
                "TFT19_Ahri": {"id": "TFT19_Ahri", "name": "アーリ", "cost": 4,
                    "ability": {"name": "オーブ", "desc": "敵に魔法ダメージ"},
                    "traits": ["TFT19_KDA"]}
            }},
            "traits": {"version": "16.23.1", "data": {
                "TFT19_KDA": {"id": "TFT19_KDA", "name": "K/DA",
                    "desc": "特性説明", "effects": [{"minUnits": 3}, {"minUnits": 5}, {"minUnits": 3}]}
            }},
            "items": {"version": "16.23.1", "data": {
                "TFT_Item_BFSword": {"id": "TFT_Item_BFSword", "name": "B.F.ソード"},
                "TFT_Item_Deathblade": {"id": "TFT_Item_Deathblade", "name": "デスブレード",
                    "from": ["TFT_Item_BFSword", "TFT_Item_BFSword"]}
            }},
            "augments": {"version": "16.23.1", "data": {
                "TFT_Augment_Example": {"id": "TFT_Augment_Example", "name": "テスト強化",
                    "description": "説明", "tier": "GOLD"}
            }},
        }
        result = MODULE.normalize("16.23.1", "ja_JP", files)
        self.assertEqual(result["champions"][0]["ability"], "敵に魔法ダメージ")
        self.assertEqual(result["champions"][0]["traits"], ["TFT19_KDA"])
        self.assertEqual(result["traits"][0]["breakpoints"], [3, 5])
        self.assertEqual(result["items"][1]["components"], ["TFT_Item_BFSword", "TFT_Item_BFSword"])
        self.assertEqual(result["augments"][0]["tier"], "GOLD")

    def test_normalizes_nested_references_and_alternate_text_fields(self):
        files = {
            "champions": {"version": "16.23.1", "data": {
                "DA_19_Ahri": {"id": "DA_19_Ahri", "name": "アーリ",
                    "traits": [{"id": "DA_19_KDA"}, {"apiName": "DA_19_MAGE"}]}
            }},
            "traits": {"version": "16.23.1", "data": {
                "DA_19_KDA": {"id": "DA_19_KDA", "name": "K/DA"},
                "DA_19_MAGE": {"id": "DA_19_MAGE", "name": "魔法使い"}
            }},
            "items": {"version": "16.23.1", "data": {
                "DA_Item_Sword": {"id": "DA_Item_Sword", "name": "剣"},
                "DA_Item_Combined": {"id": "DA_Item_Combined", "name": "合成剣",
                    "desc": "素材から作る", "composition": [{"id": "DA_Item_Sword"}]}
            }},
            "augments": {"version": "16.23.1", "data": {
                "DA_Augment_Example": {"id": "DA_Augment_Example", "name": "強化",
                    "desc": "説明文", "tierName": "GOLD"}
            }},
        }
        result = MODULE.normalize("16.23.1", "ja_JP", files)
        champion = next(x for x in result["champions"] if x["id"] == "DA_19_Ahri")
        item = next(x for x in result["items"] if x["id"] == "DA_Item_Combined")
        augment = result["augments"][0]
        self.assertEqual(champion["traits"], ["DA_19_KDA", "DA_19_MAGE"])
        self.assertEqual(item["components"], ["DA_Item_Sword"])
        self.assertEqual(item["description"], "素材から作る")
        self.assertEqual(augment["description"], "説明文")
        self.assertEqual(augment["tier"], "GOLD")


if __name__ == "__main__":
    unittest.main()
