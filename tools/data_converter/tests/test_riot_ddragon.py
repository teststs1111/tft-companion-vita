import importlib.util
import unittest
from pathlib import Path

MODULE_PATH = Path(__file__).resolve().parents[1] / "import_riot_ddragon.py"
SPEC = importlib.util.spec_from_file_location("import_riot_ddragon", MODULE_PATH)
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


class CommunityDragonImportTests(unittest.TestCase):
    def test_normalizes_current_set_and_filters_non_shop_units(self):
        root = {
            "version": "16.24",
            "setData": [
                {
                    "number": 19,
                    "mutator": "TFTSet19",
                    "name": "Prismatic Tour",
                    "traits": [
                        {"apiName": "DA_19_KDA", "name": "K/DA", "desc": "Trait description",
                         "effects": [{"minUnits": 3}, {"minUnits": 5}]}
                    ],
                    "champions": [
                        {"apiName": "DA_19_Ahri", "name": "アーリ", "cost": 4,
                         "traits": ["K/DA"], "ability": {"desc": "Ability text"}},
                        {"apiName": "DA_19_Baron", "name": "バロン", "cost": 5,
                         "traits": ["K/DA"], "ability": {"desc": "Boss"}}
                    ],
                    "items": ["TFT_Item_Sword", "TFT_Item_Completed"],
                    "augments": ["TFT_Augment_Test"]
                },
                {
                    "number": 19,
                    "mutator": "TFTSet19_PVEMODE",
                    "name": "PVE",
                    "traits": [],
                    "champions": [],
                    "items": [],
                    "augments": []
                }
            ],
            "items": [
                {"apiName": "TFT_Item_Sword", "name": "剣", "desc": "素材", "composition": [], "tags": ["component"]},
                {"apiName": "TFT_Item_Completed", "name": "完成品", "desc": "説明",
                 "composition": ["TFT_Item_Sword"], "tags": []},
                {"apiName": "TFT_Augment_Test", "name": "強化", "desc": "強化説明",
                 "composition": [], "tags": ["Augment"]}
            ]
        }
        planner = {"TFTSet19": [{"character_id": "DA_19_Ahri", "display_name": "アーリ", "tier": 4}]}
        result = MODULE.normalize(root, planner)
        self.assertEqual(result["set_id"], "SET19")
        self.assertEqual(len(result["champions"]), 1)
        self.assertEqual(result["champions"][0]["name"], "アーリ")
        self.assertEqual(result["champions"][0]["traits"], ["DA_19_KDA"])
        self.assertEqual(result["traits"][0]["breakpoints"], [3, 5])
        self.assertEqual(result["items"][1]["components"], ["TFT_Item_Sword"])
        self.assertEqual(result["augments"][0]["name"], "強化")
        self.assertEqual(result["compositions"], [])

    def test_refuses_missing_teamplanner_data(self):
        with self.assertRaises(ValueError):
            MODULE.normalize({"setData": [], "items": []}, {})


if __name__ == "__main__":
    unittest.main()
