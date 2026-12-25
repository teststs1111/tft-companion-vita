#include "tft/app_state.hpp"
#include "tft/catalog.hpp"
#include "tft/user_store.hpp"

#include <SDL.h>
#include <SDL_ttf.h>

#include <algorithm>
#include <cctype>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace {
// vita-elf-create appends SCE import metadata to LOAD segment 0. Keep a small
// referenced read-only pad so the segment does not end too close to the next
// 64 KiB boundary (a known Vita ELF conversion edge case).
[[gnu::used, gnu::section(".rodata.vita_padding")]]
const volatile unsigned char kVitaElfPadding[32 * 1024] = {0x54};

constexpr int kWidth = 960;
constexpr int kHeight = 544;
constexpr SDL_Color kBackground{15, 20, 32, 255};
constexpr SDL_Color kPanel{27, 36, 53, 255};
constexpr SDL_Color kCard{37, 49, 70, 255};
constexpr SDL_Color kText{235, 240, 248, 255};
constexpr SDL_Color kMuted{151, 166, 188, 255};
constexpr SDL_Color kAccent{91, 173, 235, 255};
constexpr SDL_Color kGreen{91, 199, 151, 255};
constexpr SDL_Color kWarning{238, 177, 91, 255};

struct CachedText {
    SDL_Texture* texture = nullptr;
    int width = 0;
    int height = 0;
};
std::map<int, TTF_Font*> gFonts;
std::map<std::string, CachedText> gTextCache;
std::map<SDL_JoystickID, SDL_GameController*> gControllers;

void open_controller(int device_index) {
    if (!SDL_IsGameController(device_index)) return;
    SDL_GameController* controller = SDL_GameControllerOpen(device_index);
    if (!controller) return;
    SDL_Joystick* joystick = SDL_GameControllerGetJoystick(controller);
    const SDL_JoystickID instance_id = SDL_JoystickInstanceID(joystick);
    const auto existing = gControllers.find(instance_id);
    if (existing != gControllers.end()) SDL_GameControllerClose(existing->second);
    gControllers[instance_id] = controller;
}

void close_controller(SDL_JoystickID instance_id) {
    const auto found = gControllers.find(instance_id);
    if (found == gControllers.end()) return;
    SDL_GameControllerClose(found->second);
    gControllers.erase(found);
}

TTF_Font* font_for(int size) {
    const auto found = gFonts.find(size);
    if (found != gFonts.end()) return found->second;
    TTF_Font* font = TTF_OpenFont("app0:/data/fonts/NotoSansJP-Regular.otf", size);
    if (font != nullptr) {
        TTF_SetFontHinting(font, TTF_HINTING_LIGHT);
        gFonts.emplace(size, font);
    }
    return font;
}

std::string color_key(SDL_Color c) {
    return std::to_string(c.r) + "," + std::to_string(c.g) + "," +
           std::to_string(c.b) + "," + std::to_string(c.a);
}

void clear_text_cache() {
    for (auto& pair : gTextCache) {
        if (pair.second.texture) SDL_DestroyTexture(pair.second.texture);
    }
    gTextCache.clear();
}

void drawText(SDL_Renderer* renderer, int x, int y, const std::string& text,
              int size, SDL_Color color) {
    if (text.empty()) return;
    TTF_Font* font = font_for(size);
    if (!font) return;

    const std::string key = std::to_string(size) + "|" + color_key(color) + "|" + text;
    auto it = gTextCache.find(key);
    if (it == gTextCache.end()) {
        SDL_Surface* surface = TTF_RenderUTF8_Blended(font, text.c_str(), color);
        if (!surface) return;
        CachedText cached;
        cached.width = surface->w;
        cached.height = surface->h;
        cached.texture = SDL_CreateTextureFromSurface(renderer, surface);
        SDL_FreeSurface(surface);
        if (!cached.texture) return;
        SDL_SetTextureBlendMode(cached.texture, SDL_BLENDMODE_BLEND);
        if (gTextCache.size() > 400) clear_text_cache();
        it = gTextCache.emplace(key, cached).first;
    }
    const SDL_Rect destination{x, y, it->second.width, it->second.height};
    SDL_RenderCopy(renderer, it->second.texture, nullptr, &destination);
}

int drawTextWrapped(SDL_Renderer* renderer, int x, int y, const std::string& text,
                     int max_width, int size, SDL_Color color, int max_lines = 4) {
    if (text.empty() || max_lines <= 0) return 0;
    TTF_Font* font = font_for(size);
    if (!font) return 0;
    std::string line;
    int rendered_lines = 0;
    const int line_height = TTF_FontLineSkip(font);
    auto flush_line = [&]() {
        if (line.empty() || rendered_lines >= max_lines) return;
        drawText(renderer, x, y + rendered_lines * line_height, line, size, color);
        ++rendered_lines;
        line.clear();
    };
    for (std::size_t i = 0; i < text.size();) {
        const unsigned char lead = static_cast<unsigned char>(text[i]);
        std::size_t count = lead < 0x80 ? 1 : (lead & 0xE0) == 0xC0 ? 2 :
                            (lead & 0xF0) == 0xE0 ? 3 : (lead & 0xF8) == 0xF0 ? 4 : 1;
        count = std::min(count, text.size() - i);
        const std::string glyph = text.substr(i, count);
        i += count;
        if (glyph == "\n") {
            flush_line();
            if (rendered_lines >= max_lines) break;
            continue;
        }
        const std::string candidate = line + glyph;
        int width = 0, height = 0;
        if (!line.empty() && TTF_SizeUTF8(font, candidate.c_str(), &width, &height) == 0 &&
            width > max_width) {
            flush_line();
            if (rendered_lines >= max_lines) break;
        }
        line += glyph;
    }
    if (rendered_lines < max_lines) flush_line();
    return rendered_lines * line_height;
}

void rect(SDL_Renderer* renderer, int x, int y, int w, int h, SDL_Color color) {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    const SDL_Rect r{x, y, w, h};
    SDL_RenderFillRect(renderer, &r);
}

std::string page_name(tft::Page page) {
    switch (page) {
        case tft::Page::Home: return "ホーム";
        case tft::Page::Compositions: return "構成一覧";
        case tft::Page::Items: return "アイテム";
        case tft::Page::Augments: return "オーグメント";
        case tft::Page::Champions: return "チャンピオン";
        case tft::Page::Traits: return "特性";
        case tft::Page::Favorites: return "お気に入り";
        case tft::Page::Compare: return "構成比較";
        case tft::Page::Detail: return "詳細";
    }
    return "TFT コンパニオン";
}

std::string sort_label(tft::SortMode mode) {
    switch (mode) {
        case tft::SortMode::AveragePlacement: return "平均順位";
        case tft::SortMode::TopFourRate: return "TOP4率";
        case tft::SortMode::FirstPlaceRate: return "1位率";
        case tft::SortMode::PickRate: return "使用率";
    }
    return "平均順位";
}

const tft::Item* item_by_id(const tft::Catalog& data, const std::string& id);
const tft::Champion* champion_by_id(const tft::Catalog& data, const std::string& id);
const tft::Trait* trait_by_id(const tft::Catalog& data, const std::string& id);
const tft::Composition* composition_by_id(const tft::Catalog& data, const std::string& id);

std::vector<std::string> list_for(const tft::Catalog& data, const tft::AppState& state) {
    std::vector<std::string> result;
    std::string query = state.search_query;
    std::transform(query.begin(), query.end(), query.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    auto matches = [&query](const std::string& value) {
        if (query.empty()) return true;
        std::string candidate = value;
        std::transform(candidate.begin(), candidate.end(), candidate.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return candidate.find(query) != std::string::npos;
    };

    if (state.page == tft::Page::Compositions ||
        state.page == tft::Page::Favorites ||
        state.page == tft::Page::Compare) {
        for (const auto& comp : data.compositions) {
            const bool favorite = std::find(state.favorite_composition_ids.begin(),
                state.favorite_composition_ids.end(), comp.id) != state.favorite_composition_ids.end();
            const bool compared = std::find(state.compare_composition_ids.begin(),
                state.compare_composition_ids.end(), comp.id) != state.compare_composition_ids.end();
            if (state.page == tft::Page::Favorites && !favorite) continue;
            if (state.page == tft::Page::Compare && !compared) continue;
            bool related_match = false;
            for (const auto& trait_id : comp.traits) {
                const auto found = std::find_if(data.traits.begin(), data.traits.end(),
                    [&](const tft::Trait& trait) { return trait.id == trait_id; });
                if (found != data.traits.end() && matches(found->name)) related_match = true;
            }
            for (const auto& unit : comp.units) {
                const auto* champion = champion_by_id(data, unit.champion_id);
                if (champion && matches(champion->name)) related_match = true;
                for (const auto& item_id : unit.item_ids) {
                    const auto* item = item_by_id(data, item_id);
                    if (item && matches(item->name)) related_match = true;
                }
            }
            for (const auto& level : comp.level_progression) {
                for (const auto& champion_id : level.champion_ids) {
                    const auto* champion = champion_by_id(data, champion_id);
                    if (champion && matches(champion->name)) related_match = true;
                }
            }
            if (matches(comp.name) || matches(comp.carry) || matches(comp.summary) ||
                matches(comp.id) || related_match) result.push_back(comp.name);
        }
    } else if (state.page == tft::Page::Items) {
        for (const auto& item : data.items) {
            bool recipe_match = false;
            for (const auto& component_id : item.components) {
                const auto component = std::find_if(data.items.begin(), data.items.end(),
                    [&](const tft::Item& candidate) { return candidate.id == component_id; });
                if (component != data.items.end() && matches(component->name)) {
                    recipe_match = true;
                    break;
                }
            }
            if (matches(item.name) || matches(item.description) || matches(item.id) || recipe_match)
                result.push_back(item.name);
        }
    } else if (state.page == tft::Page::Augments) {
        for (const auto& augment : data.augments) {
            bool synergy_match = false;
            for (const auto& synergy : data.synergies) {
                if (synergy.augment_id != augment.id) continue;
                const auto* comp = composition_by_id(data, synergy.composition_id);
                if (comp && matches(comp->name)) synergy_match = true;
            }
            if (matches(augment.name) || matches(augment.description) ||
                matches(augment.tier) || synergy_match) result.push_back(augment.name);
        }
    } else if (state.page == tft::Page::Champions) {
        for (const auto& champion : data.champions) {
            bool related_match = false;
            for (const auto& trait_id : champion.traits) {
                const auto* trait = trait_by_id(data, trait_id);
                if (trait && matches(trait->name)) related_match = true;
            }
            for (const auto& item_id : champion.recommended_items) {
                const auto* item = item_by_id(data, item_id);
                if (item && matches(item->name)) related_match = true;
            }
            if (matches(champion.name) || matches(champion.ability) ||
                matches(champion.id) || related_match) result.push_back(champion.name);
        }
    } else if (state.page == tft::Page::Traits) {
        for (const auto& trait : data.traits) {
            bool champion_match = false;
            for (const auto& champion : data.champions) {
                if (std::find(champion.traits.begin(), champion.traits.end(), trait.id) !=
                    champion.traits.end() && matches(champion.name)) champion_match = true;
            }
            if (matches(trait.name) || matches(trait.description) ||
                matches(trait.id) || champion_match) result.push_back(trait.name);
        }
    }

    if (state.page == tft::Page::Compositions ||
        state.page == tft::Page::Favorites ||
        state.page == tft::Page::Compare) {
        std::stable_sort(result.begin(), result.end(), [&](const std::string& left, const std::string& right) {
            const tft::Composition* a = nullptr;
            const tft::Composition* b = nullptr;
            for (const auto& comp : data.compositions) {
                if (comp.name == left) a = &comp;
                if (comp.name == right) b = &comp;
            }
            if (!a || !b) return left < right;

            // Missing statistics must never outrank measured results just because
            // their default numeric fields are zero.
            const bool a_has_stats = a->statistics.sample_size > 0;
            const bool b_has_stats = b->statistics.sample_size > 0;
            if (a_has_stats != b_has_stats) return a_has_stats;
            if (!a_has_stats) return left < right;

            switch (state.sort_mode) {
                case tft::SortMode::AveragePlacement:
                    if (a->statistics.average_placement != b->statistics.average_placement)
                        return a->statistics.average_placement < b->statistics.average_placement;
                    break;
                case tft::SortMode::TopFourRate:
                    if (a->statistics.top_four_rate != b->statistics.top_four_rate)
                        return a->statistics.top_four_rate > b->statistics.top_four_rate;
                    break;
                case tft::SortMode::FirstPlaceRate:
                    if (a->statistics.first_rate != b->statistics.first_rate)
                        return a->statistics.first_rate > b->statistics.first_rate;
                    break;
                case tft::SortMode::PickRate:
                    if (a->statistics.pick_rate != b->statistics.pick_rate)
                        return a->statistics.pick_rate > b->statistics.pick_rate;
                    break;
            }
            return left < right;
        });
    }
    return result;
}

const tft::Composition* selected_composition(const tft::Catalog& data,
                                               const std::vector<std::string>& entries,
                                               std::size_t index) {
    if (index >= entries.size()) return nullptr;
    for (const auto& comp : data.compositions) {
        if (comp.name == entries[index]) return &comp;
    }
    return nullptr;
}

const tft::Item* item_by_id(const tft::Catalog& data, const std::string& id) {
    for (const auto& item : data.items) if (item.id == id) return &item;
    return nullptr;
}
const tft::Champion* champion_by_id(const tft::Catalog& data, const std::string& id) {
    for (const auto& champion : data.champions) if (champion.id == id) return &champion;
    return nullptr;
}
const tft::Trait* trait_by_id(const tft::Catalog& data, const std::string& id) {
    for (const auto& trait : data.traits) if (trait.id == id) return &trait;
    return nullptr;
}
const tft::Augment* augment_by_id(const tft::Catalog& data, const std::string& id) {
    for (const auto& augment : data.augments) if (augment.id == id) return &augment;
    return nullptr;
}
const tft::Composition* composition_by_id(const tft::Catalog& data, const std::string& id) {
    for (const auto& comp : data.compositions) if (comp.id == id) return &comp;
    return nullptr;
}
std::string join_names(const tft::Catalog& data, const std::vector<std::string>& ids, int kind) {
    std::string result;
    for (const auto& id : ids) {
        std::string name;
        if (kind == 0) { const auto* v = item_by_id(data, id); if (v) name = v->name; }
        if (kind == 1) { const auto* v = trait_by_id(data, id); if (v) name = v->name; }
        if (kind == 2) { const auto* v = augment_by_id(data, id); if (v) name = v->name; }
        if (name.empty()) continue;
        if (!result.empty()) result += "、";
        result += name;
    }
    return result.empty() ? "なし" : result;
}

void toggle_id(std::vector<std::string>& values, const std::string& id) {
    const auto it = std::find(values.begin(), values.end(), id);
    if (it == values.end()) values.push_back(id);
    else values.erase(it);
}


const std::vector<std::string>& search_keys() {
    static const std::vector<std::string> keys{
        "ア","イ","ウ","エ","オ","カ","キ","ク","ケ","コ",
        "サ","シ","ス","セ","ソ","タ","チ","ツ","テ","ト",
        "ナ","ニ","ヌ","ネ","ノ","ハ","ヒ","フ","ヘ","ホ",
        "マ","ミ","ム","メ","モ","ヤ","ユ","ヨ","ラ","リ",
        "ル","レ","ロ","ワ","ヲ","ン","ー","゛","゜","小",
        "削除","空白","全消","完了","","","","","",""
    };
    return keys;
}

std::string pop_last_utf8(std::string& value) {
    if (value.empty()) return {};
    std::size_t start = value.size() - 1;
    while (start > 0 && (static_cast<unsigned char>(value[start]) & 0xC0) == 0x80) --start;
    std::string last = value.substr(start);
    value.erase(start);
    return last;
}

void transform_last_kana(std::string& value, const std::vector<std::pair<std::string, std::string>>& table) {
    if (value.empty()) return;
    std::string last = pop_last_utf8(value);
    for (const auto& pair : table) {
        if (last == pair.first) {
            value += pair.second;
            return;
        }
    }
    value += last;
}

void apply_search_key(tft::AppState& state, const std::string& key) {
    if (key.empty()) return;
    if (key == "削除") {
        pop_last_utf8(state.search_query);
    } else if (key == "空白") {
        state.search_query += " ";
    } else if (key == "全消") {
        state.search_query.clear();
    } else if (key == "完了") {
        state.search_active = false;
        SDL_StopTextInput();
    } else if (key == "゛") {
        static const std::vector<std::pair<std::string, std::string>> dakuten{
            {"ウ","ヴ"},{"カ","ガ"},{"キ","ギ"},{"ク","グ"},{"ケ","ゲ"},{"コ","ゴ"},
            {"サ","ザ"},{"シ","ジ"},{"ス","ズ"},{"セ","ゼ"},{"ソ","ゾ"},
            {"タ","ダ"},{"チ","ヂ"},{"ツ","ヅ"},{"テ","デ"},{"ト","ド"},
            {"ハ","バ"},{"ヒ","ビ"},{"フ","ブ"},{"ヘ","ベ"},{"ホ","ボ"}
        };
        transform_last_kana(state.search_query, dakuten);
    } else if (key == "゜") {
        static const std::vector<std::pair<std::string, std::string>> handakuten{
            {"ハ","パ"},{"ヒ","ピ"},{"フ","プ"},{"ヘ","ペ"},{"ホ","ポ"}
        };
        transform_last_kana(state.search_query, handakuten);
    } else if (key == "小") {
        static const std::vector<std::pair<std::string, std::string>> small_kana{
            {"ア","ァ"},{"イ","ィ"},{"ウ","ゥ"},{"エ","ェ"},{"オ","ォ"},
            {"ツ","ッ"},{"ヤ","ャ"},{"ユ","ュ"},{"ヨ","ョ"},{"ワ","ヮ"}
        };
        transform_last_kana(state.search_query, small_kana);
    } else {
        state.search_query += key;
    }
}

void draw_search_keyboard(SDL_Renderer* renderer, const tft::AppState& state) {
    rect(renderer, 18, 300, 924, 222, SDL_Color{18,25,39,250});
    const auto& keys = search_keys();
    for (std::size_t i = 0; i < keys.size(); ++i) {
        if (keys[i].empty()) continue;
        const int row = static_cast<int>(i / 10);
        const int column = static_cast<int>(i % 10);
        const int x = 28 + column * 91;
        const int y = 310 + row * 34;
        rect(renderer, x, y, 85, 29,
            i == state.search_key_index ? SDL_Color{67,111,157,255} : kCard);
        drawText(renderer, x + 7, y + 5, keys[i], 15, kText);
    }
}

void draw_header(SDL_Renderer* renderer, const tft::AppState& state, const tft::Catalog& data, bool using_user_data) {
    rect(renderer, 0, 0, kWidth, 82, kPanel);
    drawText(renderer, 26, 17, "TFT コンパニオン", 28, kText);
    drawText(renderer, 760, 27, page_name(state.page), 20, kAccent);
    drawText(renderer, 26, 55, "データ： " + data.set_id + " / " + data.patch + (using_user_data ? "  (更新)" : "  (内蔵)"), 13, kMuted);
    rect(renderer, 0, 82, kWidth, 3, kAccent);
}

bool catalog_has_required_data(const tft::Catalog& data) {
    if (data.set_id.empty() || data.champions.empty() || data.traits.empty() ||
        data.items.empty() || data.augments.empty()) return false;

    const auto has_item = [&](const std::string& id) {
        return std::any_of(data.items.begin(), data.items.end(),
            [&](const tft::Item& value) { return value.id == id; });
    };
    const auto has_trait = [&](const std::string& id) {
        return std::any_of(data.traits.begin(), data.traits.end(),
            [&](const tft::Trait& value) { return value.id == id; });
    };
    const auto has_champion = [&](const std::string& id) {
        return std::any_of(data.champions.begin(), data.champions.end(),
            [&](const tft::Champion& value) { return value.id == id; });
    };
    const auto has_augment = [&](const std::string& id) {
        return std::any_of(data.augments.begin(), data.augments.end(),
            [&](const tft::Augment& value) { return value.id == id; });
    };

    for (const auto& item : data.items)
        for (const auto& component : item.components)
            if (!has_item(component)) return false;
    for (const auto& champion : data.champions) {
        for (const auto& trait : champion.traits)
            if (!has_trait(trait)) return false;
        for (const auto& item : champion.recommended_items)
            if (!has_item(item)) return false;
    }
    for (const auto& comp : data.compositions) {
        for (const auto& trait : comp.traits)
            if (!has_trait(trait)) return false;
        for (const auto& unit : comp.units) {
            if (!has_champion(unit.champion_id)) return false;
            for (const auto& item : unit.item_ids)
                if (!has_item(item)) return false;
        }
        for (const auto& level : comp.level_progression)
            for (const auto& champion : level.champion_ids)
                if (!has_champion(champion)) return false;
    }
    for (const auto& synergy : data.synergies)
        if (!composition_by_id(data, synergy.composition_id) ||
            !has_augment(synergy.augment_id)) return false;
    return true;
}

std::string user_catalog_path() {
    char* base = SDL_GetPrefPath("TFTCompanion", "TFTCompanion");
    if (!base) return {};
    std::string path(base);
    SDL_free(base);
    return path + "catalog.json";
}

tft::Catalog load_preferred_catalog(bool& using_user_data) {
    using_user_data = false;
    const std::string writable_path = user_catalog_path();
    if (!writable_path.empty()) {
        tft::Catalog user_catalog = tft::load_catalog_file(writable_path);
        if (catalog_has_required_data(user_catalog)) {
            using_user_data = true;
            return user_catalog;
        }
    }
    return tft::load_catalog_file("app0:/data/catalog.json");
}

SDL_Texture* gSplashTexture = nullptr;

void draw_home(SDL_Renderer* renderer, const tft::AppState& state, const tft::Catalog& data) {
    if (gSplashTexture) {
        SDL_SetTextureAlphaMod(gSplashTexture, 105);
        SDL_Rect full{0, 0, kWidth, kHeight};
        SDL_RenderCopy(renderer, gSplashTexture, nullptr, &full);
        rect(renderer, 0, 82, kWidth, kHeight - 82, SDL_Color{8, 13, 24, 150});
    }
    rect(renderer, 24, 94, 912, 55, SDL_Color{20, 27, 42, 225});
    drawText(renderer, 48, 105, "TEAMFIGHT TACTICS", 28, SDL_Color{246, 190, 91, 255});
    drawText(renderer, 690, 112, "COMPANION", 18, kText);
    const std::vector<std::string> labels{
        "構成一覧", "アイテム", "オーグメント",
        "チャンピオン", "特性図鑑", "お気に入り", "構成比較"
    };
    const std::vector<SDL_Color> colors{
        SDL_Color{83,156,230,255}, SDL_Color{237,177,73,255},
        SDL_Color{178,119,235,255}, SDL_Color{87,190,145,255},
        SDL_Color{225,112,126,255}, SDL_Color{91,173,235,255}, SDL_Color{100,164,220,255}
    };
    for (int i = 0; i < 7; ++i) {
        const int x = 35 + (i % 3) * 300;
        const int y = 166 + (i / 3) * 108;
        rect(renderer, x, y, 275, 92, SDL_Color{27, 36, 53, 235});
        rect(renderer, x, y, 8, 92, colors[static_cast<std::size_t>(i)]);
        if (state.selected_index == static_cast<std::size_t>(i)) {
            SDL_SetRenderDrawColor(renderer, 245, 248, 255, 255);
            SDL_Rect outline{x - 3, y - 3, 281, 98};
            SDL_RenderDrawRect(renderer, &outline);
        }
        drawText(renderer, x + 28, y + 34, labels[static_cast<std::size_t>(i)], 23, kText);
    }
    const std::string catalog_summary = "収録：チャンピオン " +
        std::to_string(data.champions.size()) + " / 特性 " +
        std::to_string(data.traits.size()) + " / アイテム " +
        std::to_string(data.items.size()) + " / オーグメント " +
        std::to_string(data.augments.size());
    drawText(renderer, 32, 478, catalog_summary, 13, kMuted);
    const std::string composition_summary = data.compositions.empty()
        ? "構成・統計データ：未収録（実データ連携待ち）"
        : "構成データ：" + std::to_string(data.compositions.size()) + "件";
    drawText(renderer, 32, 497, composition_summary, 13,
        data.compositions.empty() ? kWarning : kMuted);
    drawText(renderer, 32, 520, "十字キー：選択   ○：決定   ×：戻る   START：終了/ホーム", 14, kMuted);
}

void draw_list(SDL_Renderer* renderer, const tft::Catalog& data, tft::AppState& state) {
    const auto entries = list_for(data, state);
    if (state.selected_index >= entries.size()) state.selected_index = 0;

    rect(renderer, 28, 105, 420, 390, kPanel);
    rect(renderer, 468, 105, 464, 390, kPanel);
    drawText(renderer, 48, 120, "一覧", 21, kAccent);
    drawText(renderer, 490, 120, "詳細情報", 21, kAccent);

    if (entries.empty()) {
        const std::string message = state.page == tft::Page::Favorites
            ? "お気に入りはまだありません"
            : state.page == tft::Page::Compare
                ? "比較する構成を追加してください"
                : state.page == tft::Page::Compositions
                    ? "構成データ未収録（統計データ連携準備中）"
                    : "該当するデータがありません";
        drawText(renderer, 52, 178, message, 18, kMuted);
    }

    const std::size_t first_visible = state.selected_index >= 9 ? state.selected_index - 8 : 0;
    const std::size_t last_visible = std::min(entries.size(), first_visible + 9);
    for (std::size_t i = first_visible; i < last_visible; ++i) {
        const int row = static_cast<int>(i - first_visible);
        const int y = 164 + row * 35;
        if (i == state.selected_index) rect(renderer, 42, y - 7, 390, 31, SDL_Color{54,77,105,255});
        drawText(renderer, 55, y, entries[i], 17, i == state.selected_index ? kText : kMuted);
    }
    if (entries.size() > 9) {
        drawText(renderer, 365, 120, std::to_string(state.selected_index + 1) + "/" + std::to_string(entries.size()), 13, kMuted);
    }

    if (!entries.empty() && state.selected_index < entries.size()) {
        const std::string selected = entries[state.selected_index];
        drawText(renderer, 492, 165, selected, 23, kText);
        int y = 208;
        if (state.page == tft::Page::Compositions ||
            state.page == tft::Page::Favorites ||
            state.page == tft::Page::Compare) {
            if (state.page == tft::Page::Compare) {
                int column = 0;
                const int column_width = 144;
                for (const auto& id : state.compare_composition_ids) {
                    const auto* comp = composition_by_id(data, id);
                    if (!comp || column >= 3) continue;
                    const int x = 490 + column * column_width;
                    drawText(renderer, x, 205, comp->name, 12, kText);
                    drawText(renderer, x, 229, "主軸 " + comp->carry, 10, kMuted);
                    drawText(renderer, x, 250, "特性 " + join_names(data, comp->traits, 1), 10, kMuted);
                    drawText(renderer, x, 278, "盤面・装備", 11, kAccent);
                    int unit_y = 300;
                    for (std::size_t unit_index = 0; unit_index < comp->units.size() && unit_index < 5; ++unit_index) {
                        const auto& unit = comp->units[unit_index];
                        const auto* champion = champion_by_id(data, unit.champion_id);
                        const std::string unit_name = champion ? champion->name : unit.champion_id;
                        const std::string role_label = unit.role.empty()
                            ? unit_name : unit_name + "・" + unit.role;
                        drawTextWrapped(renderer, x, unit_y, role_label,
                            column_width - 8, 9, kMuted, 1);
                        if (!unit.item_ids.empty())
                            drawTextWrapped(renderer, x, unit_y + 12,
                                join_names(data, unit.item_ids, 0),
                                column_width - 8, 8, kAccent, 2);
                        unit_y += 29;
                    }
                    const auto& stats = comp->statistics;
                    if (stats.sample_size > 0) {
                        drawText(renderer, x, 450, "平均 " + std::to_string(stats.average_placement) +
                            " / TOP4 " + std::to_string(static_cast<int>(stats.top_four_rate * 100)) + "%", 10, kMuted);
                        drawText(renderer, x, 468, "1位 " + std::to_string(static_cast<int>(stats.first_rate * 100)) +
                            "% / 試合 " + std::to_string(stats.sample_size), 10, kMuted);
                        drawText(renderer, x, 486, stats.patch + " / " + stats.rank_filter, 9, kMuted);
                    } else {
                        drawText(renderer, x, 460, "統計データ未収録", 11, kWarning);
                    }
                    column++;
                }
                if (state.compare_composition_ids.size() < 2)
                    drawText(renderer, 492, 330, "構成一覧で △ を押して追加（最大3構成）", 15, kMuted);
                drawText(renderer, 492, 455, "△：選択中の比較対象を解除", 13, kAccent);
                bool has_demo_statistics = false;
                for (const auto& id : state.compare_composition_ids) {
                    const auto* compared = composition_by_id(data, id);
                    if (compared && (compared->statistics.set_id == "DEMO" ||
                                     compared->statistics.patch == "DEMO"))
                        has_demo_statistics = true;
                }
                if (has_demo_statistics)
                    drawText(renderer, 492, 478, "※ 仮データを含みます", 13, kWarning);
            } else {
                const auto* comp = selected_composition(data, entries, state.selected_index);
                if (comp) {
                    drawText(renderer, 492, y, "キャリー： " + comp->carry, 15, kMuted); y += 23;
                    drawText(renderer, 492, y, "特性： " + join_names(data, comp->traits, 1), 13, kMuted);
                    drawText(renderer, 492, 242, "最終盤面（7×4）", 14, kAccent);
                    constexpr int board_x = 492, board_y = 264, cell_w = 60, cell_h = 37;
                    for (int row = 0; row < 4; ++row) {
                        for (int column = 0; column < 7; ++column) {
                            rect(renderer, board_x + column * cell_w, board_y + row * cell_h,
                                 cell_w - 3, cell_h - 3, SDL_Color{24, 33, 49, 255});
                        }
                    }
                    for (std::size_t i = 0; i < comp->units.size(); ++i) {
                        const auto& unit = comp->units[i];
                        const int column = unit.board_x >= 0 && unit.board_x < 7
                            ? unit.board_x : static_cast<int>(i % 7);
                        const int row = unit.board_y >= 0 && unit.board_y < 4
                            ? unit.board_y : static_cast<int>((i / 7) % 4);
                        const auto* champion = champion_by_id(data, unit.champion_id);
                        const std::string name = champion ? champion->name : unit.champion_id;
                        const int px = board_x + column * cell_w + 3;
                        const int py = board_y + row * cell_h + 3;
                        rect(renderer, px, py, cell_w - 9, cell_h - 9, SDL_Color{54, 77, 105, 255});
                        if (!unit.role.empty())
                            drawTextWrapped(renderer, px + 3, py + 3,
                                name + "・" + unit.role, cell_w - 14, 8, kText, 1);
                        else
                            drawTextWrapped(renderer, px + 3, py + 3,
                                name, cell_w - 14, 9, kText, 1);
                        if (!unit.item_ids.empty())
                            drawTextWrapped(renderer, px + 3, py + 15,
                                join_names(data, unit.item_ids, 0), cell_w - 14, 7, kAccent, 2);
                    }
                    if (!comp->level_progression.empty()) {
                        drawText(renderer, 492, 418, "レベル別進行", 13, kAccent);
                        int px = 492;
                        for (const auto& level : comp->level_progression) {
                            const std::string label = "Lv" + std::to_string(level.level) +
                                "：" + std::to_string(level.champion_ids.size()) + "体";
                            drawText(renderer, px, 440, label, 12, kMuted);
                            px += 105;
                            if (px > 820) break;
                        }
                    } else {
                        drawText(renderer, 492, 418, "レベル別進行：データ未収録", 12, kMuted);
                    }
                    const auto& stats = comp->statistics;
                    if (stats.sample_size > 0) {
                        drawText(renderer, 492, 465, "平均 " + std::to_string(stats.average_placement) +
                            " / TOP4 " + std::to_string(static_cast<int>(stats.top_four_rate * 100)) +
                            "% / 試合 " + std::to_string(stats.sample_size), 12, kMuted);
                        drawText(renderer, 492, 485, stats.set_id + " / " + stats.patch + " / " +
                            stats.rank_filter + " / " + stats.region, 10, kMuted);
                        drawText(renderer, 492, 499, stats.source + " / " + stats.updated_at, 9, kMuted);
                    } else {
                        drawText(renderer, 492, 465, "統計データ未収録", 12, kMuted);
                    }
                    if (stats.set_id == "DEMO" || stats.patch == "DEMO")
                        drawText(renderer, 492, 505, "※ 画面確認用の仮データです", 11, kWarning);
                }
            }
        } else if (state.page == tft::Page::Items) {
            const auto item_it = std::find_if(data.items.begin(), data.items.end(),
                [&](const tft::Item& item) { return item.name == selected; });
            if (item_it != data.items.end()) {
                drawTextWrapped(renderer, 492, y, item_it->description, 420, 14, kMuted, 3); y += 58;
                if (item_it->components.empty())
                    drawText(renderer, 492, y, "合成レシピ：未収録", 15, kMuted);
                else
                    drawText(renderer, 492, y, "合成素材： " + join_names(data, item_it->components, 0), 15, kMuted);
                y += 30;
                std::vector<std::string> outputs;
                for (const auto& candidate : data.items) {
                    if (std::find(candidate.components.begin(), candidate.components.end(), item_it->id) != candidate.components.end())
                        outputs.push_back(candidate.name);
                }
                drawText(renderer, 492, y, "この素材を使う完成品：", 15, kMuted); y += 24;
                if (outputs.empty()) {
                    drawText(renderer, 510, y, "レシピ情報未収録", 14, kMuted);
                } else {
                    for (std::size_t i = 0; i < outputs.size() && i < 5; ++i) {
                        drawText(renderer, 510, y, outputs[i], 14, kMuted); y += 21;
                    }
                    if (outputs.size() > 5) drawText(renderer, 510, y, "ほか " + std::to_string(outputs.size() - 5) + " 件", 13, kMuted);
                }
            }
        } else if (state.page == tft::Page::Augments) {
            const auto augment_it = std::find_if(data.augments.begin(), data.augments.end(),
                [&](const tft::Augment& augment) { return augment.name == selected; });
            if (augment_it != data.augments.end()) {
            const auto& augment = *augment_it;
            drawText(renderer, 492, y, augment.tier.empty() ? "ティア：未収録" : "ティア： " + augment.tier, 16, kMuted); y += 28;
            drawTextWrapped(renderer, 492, y, augment.description, 420, 14, kMuted, 4); y += 76;
            if (augment.statistics_allowed && augment.statistics.sample_size > 0) {
                drawText(renderer, 492, y, "平均順位： " + std::to_string(augment.statistics.average_placement) +
                    " / TOP4： " + std::to_string(static_cast<int>(augment.statistics.top_four_rate * 100)) + "%", 14, kMuted); y += 22;
                drawText(renderer, 492, y, "1位率： " + std::to_string(static_cast<int>(augment.statistics.first_rate * 100)) +
                    "% / 試合数： " + std::to_string(augment.statistics.sample_size), 14, kMuted); y += 22;
                drawText(renderer, 492, y, "対象： " + augment.statistics.set_id + " / " + augment.statistics.patch +
                    " / " + augment.statistics.rank_filter + " / " + augment.statistics.region, 11, kMuted); y += 18;
                drawText(renderer, 492, y, augment.statistics.source + " / " + augment.statistics.updated_at, 10, kMuted); y += 18;
            }
            for (const auto& synergy : data.synergies) {
                if (synergy.augment_id != augment.id) continue;
                const auto* comp = composition_by_id(data, synergy.composition_id);
                if (!comp) continue;
                drawText(renderer, 492, y, "相性構成： " + comp->name, 14, kMuted); y += 22;
                drawText(renderer, 492, y, "平均 " + std::to_string(synergy.average_placement) +
                    " / TOP4 " + std::to_string(static_cast<int>(synergy.top_four_rate * 100)) + "%", 14, kMuted); y += 22;
                drawText(renderer, 492, y, "試合数 " + std::to_string(synergy.sample_size) + " / " +
                    synergy.set_id + " / " + synergy.patch + " / " + synergy.rank_filter, 11, kMuted); y += 18;
                drawText(renderer, 492, y, synergy.source + " / " + synergy.updated_at, 10, kMuted); y += 17;
            }
            bool has_demo_augment_data = augment.statistics.set_id == "DEMO" ||
                augment.statistics.patch == "DEMO";
            for (const auto& synergy : data.synergies) {
                if (synergy.augment_id == augment.id &&
                    (synergy.set_id == "DEMO" || synergy.patch == "DEMO"))
                    has_demo_augment_data = true;
            }
            if (has_demo_augment_data)
                drawText(renderer, 492, 415, "※ 仮データを含みます", 14, kWarning);
            }
        } else if (state.page == tft::Page::Champions) {
            const auto champion_it = std::find_if(data.champions.begin(), data.champions.end(),
                [&](const tft::Champion& champion) { return champion.name == selected; });
            if (champion_it != data.champions.end()) {
                const auto& champion = *champion_it;
                drawText(renderer, 492, y, "コスト： " + std::to_string(champion.cost), 16, kMuted); y += 30;
                drawTextWrapped(renderer, 492, y, champion.ability.empty() ? "スキル説明：未収録" : champion.ability, 420, 14, kMuted, 4); y += 76;
                drawText(renderer, 492, y, champion.traits.empty() ? "特性：未収録" : "特性： " + join_names(data, champion.traits, 1), 15, kMuted); y += 30;
                drawText(renderer, 492, y, champion.recommended_items.empty() ? "推奨装備：未収録" : "推奨装備： " + join_names(data, champion.recommended_items, 0), 14, kMuted);
            }
        } else if (state.page == tft::Page::Traits) {
            const auto trait_it = std::find_if(data.traits.begin(), data.traits.end(),
                [&](const tft::Trait& trait) { return trait.name == selected; });
            if (trait_it != data.traits.end()) {
                drawTextWrapped(renderer, 492, y, trait_it->description.empty() ? "特性説明：未収録" : trait_it->description, 420, 14, kMuted, 4); y += 76;
                std::string breakpoints = trait_it->breakpoints.empty() ? "発動人数：未収録" : "発動人数： ";
                for (std::size_t i = 0; i < trait_it->breakpoints.size(); ++i) {
                    if (i) breakpoints += " / ";
                    breakpoints += std::to_string(trait_it->breakpoints[i]);
                }
                drawText(renderer, 492, y, breakpoints, 16, kMuted);
                y += 30;
                std::vector<std::string> related_champions;
                for (const auto& champion : data.champions) {
                    if (std::find(champion.traits.begin(), champion.traits.end(), trait_it->id) !=
                        champion.traits.end())
                        related_champions.push_back(champion.name);
                }
                drawText(renderer, 492, y, "この特性を持つチャンピオン", 14, kAccent);
                y += 23;
                if (related_champions.empty()) {
                    drawText(renderer, 492, y, "関連情報未収録", 13, kMuted);
                } else {
                    std::string names;
                    for (std::size_t i = 0; i < related_champions.size() && i < 12; ++i) {
                        if (!names.empty()) names += "、";
                        names += related_champions[i];
                    }
                    drawTextWrapped(renderer, 492, y, names, 420, 13, kMuted, 3);
                    if (related_champions.size() > 12)
                        drawText(renderer, 492, y + 54, "ほか " +
                            std::to_string(related_champions.size() - 12) + "体", 12, kMuted);
                }
            }
        }
    }

    drawText(renderer, 492, 466, "並び順： " + sort_label(state.sort_mode) + "  L/Rで変更", 15, kAccent);
    drawText(renderer, 35, 510, "↑↓：選択   □：お気に入り   △：比較   SELECT：検索   ×：戻る", 16, kMuted);
    if (state.search_active) {
        rect(renderer, 230, 8, 500, 60, SDL_Color{45,62,87,255});
        drawText(renderer, 245, 20, "検索： " + state.search_query + "_", 21, kText);
        draw_search_keyboard(renderer, state);
    }
}

tft::Page page_for_index(std::size_t index) {
    switch (index) {
        case 0: return tft::Page::Compositions;
        case 1: return tft::Page::Items;
        case 2: return tft::Page::Augments;
        case 3: return tft::Page::Champions;
        case 4: return tft::Page::Traits;
        case 5: return tft::Page::Favorites;
        default: return tft::Page::Compare;
    }
}

} // namespace

int main(int, char**) {
    if (kVitaElfPadding[0] != 0x54) return 1;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER) != 0) return 1;
    SDL_GameControllerEventState(SDL_ENABLE);
    for (int i = 0; i < SDL_NumJoysticks(); ++i) open_controller(i);
    if (TTF_Init() != 0) { SDL_Quit(); return 1; }

    SDL_Window* window = SDL_CreateWindow("TFT Companion", SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED, kWidth, kHeight, SDL_WINDOW_SHOWN);
    if (!window) { TTF_Quit(); SDL_Quit(); return 1; }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) {
        SDL_DestroyWindow(window); TTF_Quit(); SDL_Quit(); return 1;
    }

    SDL_Surface* splash_surface = SDL_LoadBMP("app0:/data/splash.bmp");
    if (splash_surface) {
        gSplashTexture = SDL_CreateTextureFromSurface(renderer, splash_surface);
        SDL_FreeSurface(splash_surface);
        if (gSplashTexture) SDL_SetTextureBlendMode(gSplashTexture, SDL_BLENDMODE_BLEND);
    }

    bool using_user_data = false;
    const tft::Catalog loaded_catalog = load_preferred_catalog(using_user_data);
    const bool has_static_data = !loaded_catalog.set_id.empty() &&
        (!loaded_catalog.champions.empty() || !loaded_catalog.traits.empty() ||
         !loaded_catalog.items.empty() || !loaded_catalog.augments.empty());
    const tft::Catalog catalog = has_static_data ? loaded_catalog : tft::make_demo_catalog();
    tft::AppState state;
    tft::load_user_state(state);
    SDL_Event event{};

    while (state.running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) state.running = false;
            if (event.type == SDL_CONTROLLERDEVICEADDED) open_controller(event.cdevice.which);
            if (event.type == SDL_CONTROLLERDEVICEREMOVED) close_controller(event.cdevice.which);
            if (event.type == SDL_TEXTINPUT && state.search_active) state.search_query += event.text.text;
            if (event.type == SDL_CONTROLLERBUTTONDOWN) {
                SDL_Keycode translated = SDLK_UNKNOWN;
                switch (event.cbutton.button) {
                    case SDL_CONTROLLER_BUTTON_A: translated = SDLK_b; break; // Vita Cross: cancel/back
                    case SDL_CONTROLLER_BUTTON_B: translated = SDLK_RETURN; break; // Vita Circle: confirm
                    case SDL_CONTROLLER_BUTTON_X: translated = SDLK_f; break;
                    case SDL_CONTROLLER_BUTTON_Y: translated = SDLK_c; break;
                    case SDL_CONTROLLER_BUTTON_BACK: translated = SDLK_SLASH; break;
                    case SDL_CONTROLLER_BUTTON_DPAD_UP: translated = SDLK_UP; break;
                    case SDL_CONTROLLER_BUTTON_DPAD_DOWN: translated = SDLK_DOWN; break;
                    case SDL_CONTROLLER_BUTTON_DPAD_LEFT: translated = SDLK_LEFT; break;
                    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: translated = SDLK_RIGHT; break;
                    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: translated = SDLK_q; break;
                    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: translated = SDLK_e; break;
                    case SDL_CONTROLLER_BUTTON_START: translated = SDLK_ESCAPE; break;
                    default: break;
                }
                if (translated != SDLK_UNKNOWN) {
                    SDL_Event key_event{};
                    key_event.type = SDL_KEYDOWN;
                    key_event.key.keysym.sym = translated;
                    SDL_PushEvent(&key_event);
                }
            }
            if (event.type == SDL_FINGERDOWN && state.page != tft::Page::Home) {
                const int x = static_cast<int>(event.tfinger.x * kWidth);
                const int y = static_cast<int>(event.tfinger.y * kHeight);
                if (state.search_active) {
                    if (x >= 28 && x < 938 && y >= 310 && y < 514) {
                        const std::size_t row = static_cast<std::size_t>((y - 310) / 34);
                        const std::size_t column = static_cast<std::size_t>((x - 28) / 91);
                        const std::size_t index = row * 10 + column;
                        if (index < search_keys().size()) {
                            state.search_key_index = index;
                            apply_search_key(state, search_keys()[index]);
                        }
                    }
                } else if (x >= 42 && x < 432 && y >= 157 && y < 472) {
                    const std::size_t row = static_cast<std::size_t>((y - 157) / 35);
                    const std::size_t first_visible = state.selected_index >= 9 ? state.selected_index - 8 : 0;
                    const auto entries = list_for(catalog, state);
                    if (first_visible + row < entries.size()) state.selected_index = first_visible + row;
                }
            }
            if (event.type == SDL_KEYDOWN) {
                const auto key = event.key.keysym.sym;
                if (state.search_active) {
                    if (key == SDLK_BACKSPACE) {
                        pop_last_utf8(state.search_query);
                    } else if (key == SDLK_ESCAPE || key == SDLK_b) {
                        state.search_active = false;
                        SDL_StopTextInput();
                    } else if (key == SDLK_LEFT) {
                        state.search_key_index = (state.search_key_index + 59) % 60;
                    } else if (key == SDLK_RIGHT) {
                        state.search_key_index = (state.search_key_index + 1) % 60;
                    } else if (key == SDLK_UP) {
                        state.search_key_index = (state.search_key_index + 50) % 60;
                    } else if (key == SDLK_DOWN) {
                        state.search_key_index = (state.search_key_index + 10) % 60;
                    } else if (key == SDLK_RETURN || key == SDLK_KP_ENTER) {
                        apply_search_key(state, search_keys()[state.search_key_index]);
                    }
                } else if (key == SDLK_ESCAPE || key == SDLK_b) {
                    if (state.page != tft::Page::Home) {
                        state.page = tft::Page::Home; state.selected_index = 0;
                    } else state.running = false;
                } else if (key == SDLK_SLASH) {
                    state.search_active = true; state.search_query.clear(); state.search_key_index = 0; SDL_StartTextInput();
                } else if (state.page == tft::Page::Home) {
                    if (key == SDLK_LEFT) state.selected_index = (state.selected_index + 6) % 7;
                    if (key == SDLK_RIGHT) state.selected_index = (state.selected_index + 1) % 7;
                    if (key == SDLK_UP) state.selected_index = state.selected_index >= 3 ? state.selected_index - 3 : (state.selected_index == 0 ? 6 : state.selected_index + 3);
                    if (key == SDLK_DOWN) state.selected_index = state.selected_index + 3 < 7 ? state.selected_index + 3 : state.selected_index % 3;
                    if (key == SDLK_RETURN || key == SDLK_KP_ENTER) {
                        state.page = page_for_index(state.selected_index); state.selected_index = 0;
                    }
                    if (key == SDLK_SELECT) state.running = false;
                } else {
                    if (key == SDLK_q || key == SDLK_e) {
                        const int count = 4;
                        int mode = static_cast<int>(state.sort_mode);
                        mode = (mode + (key == SDLK_e ? 1 : count - 1)) % count;
                        state.sort_mode = static_cast<tft::SortMode>(mode);
                        state.selected_index = 0;
                    }
                    const auto entries = list_for(catalog, state);
                    if (key == SDLK_UP && !entries.empty()) state.selected_index = (state.selected_index + entries.size() - 1) % entries.size();
                    if (key == SDLK_DOWN && !entries.empty()) state.selected_index = (state.selected_index + 1) % entries.size();
                    const auto* comp = selected_composition(catalog, entries, state.selected_index);
                    if (comp && key == SDLK_f) { toggle_id(state.favorite_composition_ids, comp->id); tft::save_user_state(state); }
                    if (comp && key == SDLK_c) {
                        const bool already_selected = std::find(state.compare_composition_ids.begin(),
                            state.compare_composition_ids.end(), comp->id) != state.compare_composition_ids.end();
                        if (already_selected || state.compare_composition_ids.size() < 3) {
                            toggle_id(state.compare_composition_ids, comp->id);
                            tft::save_user_state(state);
                        }
                    }

                }
            }
            if (event.type == SDL_FINGERDOWN && state.page == tft::Page::Home) {
                const int x = static_cast<int>(event.tfinger.x * kWidth);
                const int y = static_cast<int>(event.tfinger.y * kHeight);
                for (int i = 0; i < 7; ++i) {
                    const int bx = 35 + (i % 3) * 300, by = 166 + (i / 3) * 108;
                    if (x >= bx && x < bx + 275 && y >= by && y < by + 92) {
                        state.selected_index = static_cast<std::size_t>(i);
                        state.page = page_for_index(state.selected_index);
                        state.selected_index = 0;
                    }
                }
            }
        }

        SDL_SetRenderDrawColor(renderer, kBackground.r, kBackground.g, kBackground.b, 255);
        SDL_RenderClear(renderer);
        draw_header(renderer, state, catalog, using_user_data);
        if (state.page == tft::Page::Home) draw_home(renderer, state, catalog);
        else draw_list(renderer, catalog, state);
        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    tft::save_user_state(state);
    clear_text_cache();
    for (auto& controller : gControllers) SDL_GameControllerClose(controller.second);
    gControllers.clear();
    if (gSplashTexture) SDL_DestroyTexture(gSplashTexture);
    gSplashTexture = nullptr;
    for (auto& pair : gFonts) TTF_CloseFont(pair.second);
    gFonts.clear();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    TTF_Quit();
    SDL_Quit();
    return 0;
}
