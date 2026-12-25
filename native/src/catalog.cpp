#include "tft/catalog.hpp"

#include <fstream>
#include <utility>
#include <nlohmann/json.hpp>

namespace tft {
namespace {
using Json = nlohmann::json;

std::vector<std::string> strings(const Json& value, const char* key) {
    if (!value.contains(key) || !value[key].is_array()) return {};
    return value[key].get<std::vector<std::string>>();
}

Statistics read_statistics(const Json& value) {
    Statistics stats;
    if (!value.is_object()) return stats;
    stats.average_placement = value.value("average_placement", 0.0F);
    stats.top_four_rate = value.value("top_four_rate", 0.0F);
    stats.first_rate = value.value("first_rate", 0.0F);
    stats.pick_rate = value.value("pick_rate", 0.0F);
    stats.sample_size = value.value("sample_size", 0U);
    stats.set_id = value.value("set_id", std::string{});
    stats.patch = value.value("patch", std::string{});
    stats.rank_filter = value.value("rank_filter", std::string{});
    stats.region = value.value("region", std::string{});
    stats.source = value.value("source", std::string{});
    stats.updated_at = value.value("updated_at", std::string{});
    return stats;
}
} // namespace

Catalog load_catalog_file(const std::string& path) {
    std::ifstream input(path);
    if (!input) return {};

    try {
        Json root;
        input >> root;
        if (!root.is_object() || root.value("schema_version", 0) != 1) return {};

        Catalog data;
        data.set_id = root.value("set_id", std::string{});
        data.patch = root.value("patch", std::string{});

        if (root.contains("items") && root["items"].is_array()) {
            for (const auto& value : root["items"]) {
                Item item;
                item.id = value.value("id", std::string{});
                item.name = value.value("name", std::string{});
                item.description = value.value("description", std::string{});
                item.components = strings(value, "components");
                if (!item.id.empty() && !item.name.empty()) data.items.push_back(std::move(item));
            }
        }

        if (root.contains("traits") && root["traits"].is_array()) {
            for (const auto& value : root["traits"]) {
                Trait trait;
                trait.id = value.value("id", std::string{});
                trait.name = value.value("name", std::string{});
                trait.description = value.value("description", std::string{});
                if (value.contains("breakpoints") && value["breakpoints"].is_array())
                    trait.breakpoints = value["breakpoints"].get<std::vector<std::uint8_t>>();
                if (!trait.id.empty() && !trait.name.empty()) data.traits.push_back(std::move(trait));
            }
        }

        if (root.contains("champions") && root["champions"].is_array()) {
            for (const auto& value : root["champions"]) {
                Champion champion;
                champion.id = value.value("id", std::string{});
                champion.name = value.value("name", std::string{});
                champion.cost = value.value("cost", static_cast<std::uint8_t>(0));
                champion.ability = value.value("ability", std::string{});
                champion.traits = strings(value, "traits");
                champion.recommended_items = strings(value, "recommended_items");
                if (!champion.id.empty() && !champion.name.empty()) data.champions.push_back(std::move(champion));
            }
        }

        if (root.contains("augments") && root["augments"].is_array()) {
            for (const auto& value : root["augments"]) {
                Augment augment;
                augment.id = value.value("id", std::string{});
                augment.name = value.value("name", std::string{});
                augment.description = value.value("description", std::string{});
                augment.tier = value.value("tier", std::string{});
                augment.statistics_allowed = value.value("statistics_allowed", false);
                if (value.contains("statistics")) augment.statistics = read_statistics(value["statistics"]);
                if (!augment.id.empty() && !augment.name.empty()) data.augments.push_back(std::move(augment));
            }
        }

        if (root.contains("compositions") && root["compositions"].is_array()) {
            for (const auto& value : root["compositions"]) {
                Composition comp;
                comp.id = value.value("id", std::string{});
                comp.name = value.value("name", std::string{});
                comp.carry = value.value("carry", std::string{});
                comp.summary = value.value("summary", std::string{});
                comp.tier = value.value("tier", std::string{});
                comp.early_game = value.value("early_game", std::string{});
                comp.mid_game = value.value("mid_game", std::string{});
                comp.late_game = value.value("late_game", std::string{});
                comp.item_priority = value.value("item_priority", std::string{});
                comp.traits = strings(value, "traits");
                if (value.contains("level_progression") && value["level_progression"].is_array()) {
                    for (const auto& level_value : value["level_progression"]) {
                        CompositionLevel level;
                        level.level = level_value.value("level", 0);
                        level.champion_ids = strings(level_value, "champion_ids");
                        if (level.level > 0) comp.level_progression.push_back(std::move(level));
                    }
                }
                if (value.contains("units") && value["units"].is_array()) {
                    for (const auto& unit_value : value["units"]) {
                        CompositionUnit unit;
                        unit.champion_id = unit_value.value("champion_id", std::string{});
                        unit.item_ids = strings(unit_value, "item_ids");
                        unit.role = unit_value.value("role", std::string{});
                        unit.board_x = unit_value.value("board_x", -1);
                        unit.board_y = unit_value.value("board_y", -1);
                        comp.units.push_back(std::move(unit));
                    }
                }
                if (value.contains("statistics")) comp.statistics = read_statistics(value["statistics"]);
                if (!comp.id.empty() && !comp.name.empty()) data.compositions.push_back(std::move(comp));
            }
        }

        if (root.contains("synergies") && root["synergies"].is_array()) {
            for (const auto& value : root["synergies"]) {
                CompositionAugmentSynergy synergy;
                synergy.composition_id = value.value("composition_id", std::string{});
                synergy.augment_id = value.value("augment_id", std::string{});
                synergy.average_placement = value.value("average_placement", 0.0F);
                synergy.top_four_rate = value.value("top_four_rate", 0.0F);
                synergy.sample_size = value.value("sample_size", 0U);
                synergy.patch = value.value("patch", std::string{});
                synergy.rank_filter = value.value("rank_filter", std::string{});
                synergy.region = value.value("region", std::string{});
                synergy.set_id = value.value("set_id", std::string{});
                synergy.source = value.value("source", std::string{});
                synergy.updated_at = value.value("updated_at", std::string{});
                if (!synergy.composition_id.empty() && !synergy.augment_id.empty())
                    data.synergies.push_back(std::move(synergy));
            }
        }
        return data;
    } catch (const Json::exception&) {
        return {};
    }
}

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
    for (auto& augment : data.augments) augment.statistics = sample;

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
        {"composition_demo", "augment_demo_1", 4.05F, 0.58F, 1500, "DEMO", "全ランク", "全地域", "DEMO", "画面確認用の仮データ", "実データではありません"},
        {"composition_demo", "augment_demo_2", 4.35F, 0.52F, 900, "DEMO", "全ランク", "全地域", "DEMO", "画面確認用の仮データ", "実データではありません"}
    };

    return data;
}

} // namespace tft
