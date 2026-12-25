#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace tft {

enum class Page {
    Home,
    Compositions,
    Items,
    Augments,
    Champions,
    Traits,
    Favorites,
    Compare,
    Detail
};

enum class SortMode { AveragePlacement, TopFourRate, FirstPlaceRate, PickRate };

struct AppState {
    Page page = Page::Home;
    Page previous_page = Page::Home;
    std::size_t selected_index = 0;
    SortMode sort_mode = SortMode::AveragePlacement;
    std::size_t detail_index = 0;
    int expanded_index = -1;
    std::vector<std::string> favorite_composition_ids;
    std::vector<std::string> compare_composition_ids;
    std::string search_query;
    bool search_active = false;
    std::size_t search_key_index = 0;
    bool running = true;
};

} // namespace tft
