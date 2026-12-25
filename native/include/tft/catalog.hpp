#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace tft {

struct Statistics {
    float average_placement = 0.0F;
    float top_four_rate = 0.0F;
    float first_rate = 0.0F;
    float pick_rate = 0.0F;
    std::uint32_t sample_size = 0;
    std::string set_id;
    std::string patch;
    std::string rank_filter;
    std::string region;
    std::string source;
    std::string updated_at;
};

struct Item {
    std::string id;
    std::string name;
    std::string description;
    std::vector<std::string> components;
};

struct Champion {
    std::string id;
    std::string name;
    std::uint8_t cost = 0;
    std::string ability;
    std::vector<std::string> traits;
    std::vector<std::string> recommended_items;
};

struct Trait {
    std::string id;
    std::string name;
    std::string description;
    std::vector<std::uint8_t> breakpoints;
};

struct Augment {
    std::string id;
    std::string name;
    std::string description;
    std::string tier;
    bool statistics_allowed = false;
    Statistics statistics;
};

struct CompositionUnit {
    std::string champion_id;
    std::vector<std::string> item_ids;
    std::string role;
    int board_x = -1;
    int board_y = -1;
};

struct CompositionLevel {
    int level = 0;
    std::vector<std::string> champion_ids;
};

struct Composition {
    std::string id;
    std::string name;
    std::string carry;
    std::string summary;
    std::string tier;
    std::string early_game;
    std::string mid_game;
    std::string late_game;
    std::string item_priority;
    std::vector<CompositionUnit> units;
    std::vector<std::string> traits;
    std::vector<CompositionLevel> level_progression;
    Statistics statistics;
};

struct CompositionAugmentSynergy {
    std::string composition_id;
    std::string augment_id;
    float average_placement = 0.0F;
    float top_four_rate = 0.0F;
    std::uint32_t sample_size = 0;
    std::string patch;
    std::string rank_filter;
    std::string region;
    std::string set_id;
    std::string source;
    std::string updated_at;
};

struct Catalog {
    std::string set_id;
    std::string patch;
    std::vector<Champion> champions;
    std::vector<Trait> traits;
    std::vector<Item> items;
    std::vector<Augment> augments;
    std::vector<Composition> compositions;
    std::vector<CompositionAugmentSynergy> synergies;
};

Catalog make_demo_catalog();
Catalog load_catalog_file(const std::string& path);

} // namespace tft
