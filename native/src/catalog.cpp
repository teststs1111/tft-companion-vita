#include "tft/catalog.hpp"

namespace tft {

Catalog make_demo_catalog() {
    Catalog data;
    data.set_id = "DEMO";
    data.patch = "DEMO";

    data.items = {
        {"item_bfsword", "B.F.ソード", "素材アイテム（仮データ）", {}},
        {"item_recurve", "リカーブボウ", "素材アイテム（仮データ）", {}},
        {"item_rod", "ムダニデカイロッド", "素材アイテム（仮データ）", {}},
        {"item_ie", "インフィニティ エッジ", "クリティカル関連アイテム（仮データ）", {"item_bfsword", "item_bfsword"}},
        {"item_rageblade", "グインソー レイジブレード", "攻撃速度関連アイテム（仮データ）", {"item_recurve", "item_rod"}},
        {"item_giant_slayer", "ジャイアント スレイヤー", "耐久力の高い敵へのダメージ（仮データ）", {"item_bfsword", "item_recurve"}}
    };

    data.traits = {
        {"trait_demo_frontline", "前衛", "耐久力を重視した特性（仮データ）", {2, 4, 6}},
        {"trait_demo_carry", "マークスマン", "火力を重視した特性（仮データ）", {2, 4, 6}}
    };

    data.champions = {
        {"champion_demo_1", "デモキャリー", 4, "遠距離攻撃スキル（仮データ）", {"trait_demo_carry"}, {"item_ie", "item_rageblade"}},
        {"champion_demo_2", "デモタンク", 3, "防御系スキル（仮データ）", {"trait_demo_frontline"}, {"item_giant_slayer"}},
        {"champion_demo_3", "デモサポート", 2, "補助系スキル（仮データ）", {"trait_demo_carry"}, {"item_rageblade"}}
    };

    data.augments = {
        {"augment_demo_1", "戦闘強化（サンプル）", "戦闘向けのボーナスを獲得する（仮説明）。", "ゴールド", true},
        {"augment_demo_2", "成長促進（サンプル）", "進行を助けるボーナスを獲得する（仮説明）。", "シルバー", true},
        {"augment_demo_3", "プリズマティックの王冠（サンプル）", "チーム全体に強力なボーナスを獲得する（仮説明）。", "プリズマティック", true}
    };

    Statistics sample;
    sample.average_placement = 4.20F;
    sample.top_four_rate = 0.54F;
    sample.first_rate = 0.12F;
    sample.pick_rate = 0.065F;
    sample.sample_size = 12000;
    sample.set_id = "DEMO";
    sample.patch = "DEMO";
    sample.rank_filter = "全ランク";
    sample.region = "全地域";
    sample.source = "画面確認用の仮データ";
    sample.updated_at = "実データではありません";

    Composition comp;
    comp.id = "composition_demo";
    comp.name = "デモ構成（仮）";
    comp.carry = "デモキャリー";
    comp.summary = "画面遷移とレイアウト確認専用の仮構成です。";
    comp.units = {
        {"champion_demo_1", {"item_ie", "item_rageblade"}, "キャリー"},
        {"champion_demo_2", {"item_giant_slayer"}, "メインタンク"},
        {"champion_demo_3", {}, "サポート"}
    };
    comp.traits = {"trait_demo_carry", "trait_demo_frontline"};
    comp.statistics = sample;
    data.compositions.push_back(comp);

    data.synergies = {
        {"composition_demo", "augment_demo_1", 4.05F, 0.58F, 1500, "DEMO", "全ランク", "画面確認用の仮データ"},
        {"composition_demo", "augment_demo_2", 4.35F, 0.52F, 900, "DEMO", "全ランク", "画面確認用の仮データ"}
    };

    return data;
}

} // namespace tft
