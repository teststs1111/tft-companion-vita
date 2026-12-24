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
        self.assertEqual(result["patch"], "16.23.1")
        self.assertEqual(result["set_id"], "SET19")
        self.assertEqual(result["champions"][0]["cost"], 4)
        self.assertEqual(result["champions"][0]["name"], "アーリ")
        self.assertEqual(result["traits"][0]["name"], "K/DA")
        self.assertEqual(result["augments"][0]["description"], "説明")
        self.assertEqual(result["compositions"], [])

    def test_rejects_incomplete_export(self):
        files = {key: {"data": {}} for key in ("champions", "traits", "items", "augments")}
        with self.assertRaises(ValueError):
            MODULE.normalize("16.23.1", "ja_JP", files)


if __name__ == "__main__":
    unittest.main()
