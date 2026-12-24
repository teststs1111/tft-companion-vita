#include "tft/catalog.hpp"

namespace tft {

Catalog make_demo_catalog() {
    Catalog data;
    data.set_id = "DEMO";
    data.patch = "DEMO";

    data.items = {
        {"item_bfsword", "B.F. Sword", "Component item", {}},
        {"item_recurve", "Recurve Bow", "Component item", {}},
        {"item_rod", "Needlessly Large Rod", "Component item", {}},
        {"item_ie", "Infinity Edge", "Critical strike damage", {"item_bfsword", "item_bfsword"}},
        {"item_rageblade", "Guinsoo's Rageblade", "Attack speed stacking", {"item_recurve", "item_rod"}},
        {"item_giant_slayer", "Giant Slayer", "Bonus damage against durable targets", {"item_bfsword", "item_recurve"}}
    };

    data.traits = {
        {"trait_demo_frontline", "Frontline", "Durability-focused trait (demo data)", {2, 4, 6}},
        {"trait_demo_carry", "Marksman", "Damage-focused trait (demo data)", {2, 4, 6}}
    };

    data.champions = {
        {"champion_demo_1", "Demo Carry", 4, "Ranged damage ability (demo data)", {"trait_demo_carry"}, {"item_ie", "item_rageblade"}},
        {"champion_demo_2", "Demo Tank", 3, "Defensive ability (demo data)", {"trait_demo_frontline"}, {"item_giant_slayer"}},
        {"champion_demo_3", "Demo Support", 2, "Utility ability (demo data)", {"trait_demo_carry"}, {"item_rageblade"}}
    };

    data.augments = {
        {"augment_demo_1", "Combat Caster", "Gain a combat-focused bonus (demo description).", "Gold", true},
        {"augment_demo_2", "Patient Study", "Gain a progression-focused bonus (demo description).", "Silver", true},
        {"augment_demo_3", "Prismatic Crown", "Gain a powerful team-wide bonus (demo description).", "Prismatic", true}
    };

    Statistics sample;
    sample.average_placement = 4.20F;
    sample.top_four_rate = 0.54F;
    sample.first_rate = 0.12F;
    sample.pick_rate = 0.065F;
    sample.sample_size = 12000;
    sample.set_id = "DEMO";
    sample.patch = "DEMO";
    sample.rank_filter = "All ranks";
    sample.region = "All regions";
    sample.source = "Illustrative sample only";
    sample.updated_at = "Not real data";

    Composition comp;
    comp.id = "composition_demo";
    comp.name = "Demo Standard Composition";
    comp.carry = "Demo Carry";
    comp.summary = "Placeholder composition used only to test navigation and layout.";
    comp.units = {
        {"champion_demo_1", {"item_ie", "item_rageblade"}, "Carry"},
        {"champion_demo_2", {"item_giant_slayer"}, "Main tank"},
        {"champion_demo_3", {}, "Support"}
    };
    comp.traits = {"trait_demo_carry", "trait_demo_frontline"};
    comp.statistics = sample;
    data.compositions.push_back(comp);

    data.synergies = {
        {"composition_demo", "augment_demo_1", 4.05F, 0.58F, 1500, "DEMO", "All ranks", "Illustrative sample only"},
        {"composition_demo", "augment_demo_2", 4.35F, 0.52F, 900, "DEMO", "All ranks", "Illustrative sample only"}
    };

    return data;
}

} // namespace tft
