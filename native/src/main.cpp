#include "tft/app_state.hpp"
#include "tft/catalog.hpp"

#include <SDL.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>
#include <string>
#include <vector>

namespace {
constexpr int kWidth = 960;
constexpr int kHeight = 544;
constexpr SDL_Color kBackground{15, 20, 32, 255};
constexpr SDL_Color kPanel{27, 36, 53, 255};
constexpr SDL_Color kCard{37, 49, 70, 255};
constexpr SDL_Color kText{235, 240, 248, 255};
constexpr SDL_Color kMuted{151, 166, 188, 255};
constexpr SDL_Color kAccent{91, 173, 235, 255};
constexpr SDL_Color kGreen{91, 199, 151, 255};

using Glyph = std::array<unsigned char, 7>;

Glyph glyph(char input) {
    const char c = static_cast<char>(std::toupper(static_cast<unsigned char>(input)));
    switch (c) {
        case 'A': return {14,17,17,31,17,17,17};
        case 'B': return {30,17,17,30,17,17,30};
        case 'C': return {14,17,16,16,16,17,14};
        case 'D': return {30,17,17,17,17,17,30};
        case 'E': return {31,16,16,30,16,16,31};
        case 'F': return {31,16,16,30,16,16,16};
        case 'G': return {14,17,16,23,17,17,15};
        case 'H': return {17,17,17,31,17,17,17};
        case 'I': return {14,4,4,4,4,4,14};
        case 'J': return {7,2,2,2,18,18,12};
        case 'K': return {17,18,20,24,20,18,17};
        case 'L': return {16,16,16,16,16,16,31};
        case 'M': return {17,27,21,21,17,17,17};
        case 'N': return {17,25,21,19,17,17,17};
        case 'O': return {14,17,17,17,17,17,14};
        case 'P': return {30,17,17,30,16,16,16};
        case 'Q': return {14,17,17,17,21,18,13};
        case 'R': return {30,17,17,30,20,18,17};
        case 'S': return {15,16,16,14,1,1,30};
        case 'T': return {31,4,4,4,4,4,4};
        case 'U': return {17,17,17,17,17,17,14};
        case 'V': return {17,17,17,17,17,10,4};
        case 'W': return {17,17,17,21,21,21,10};
        case 'X': return {17,17,10,4,10,17,17};
        case 'Y': return {17,17,10,4,4,4,4};
        case 'Z': return {31,1,2,4,8,16,31};
        case '0': return {14,17,19,21,25,17,14};
        case '1': return {4,12,4,4,4,4,14};
        case '2': return {14,17,1,2,4,8,31};
        case '3': return {30,1,1,14,1,1,30};
        case '4': return {2,6,10,18,31,2,2};
        case '5': return {31,16,16,30,1,1,30};
        case '6': return {14,16,16,30,17,17,14};
        case '7': return {31,1,2,4,8,8,8};
        case '8': return {14,17,17,14,17,17,14};
        case '9': return {14,17,17,15,1,1,14};
        case '-': return {0,0,0,31,0,0,0};
        case '.': return {0,0,0,0,0,12,12};
        case ':': return {0,12,12,0,12,12,0};
        case '/': return {1,2,2,4,8,8,16};
        case '%': return {17,2,4,8,17,0,0};
        case '+': return {0,4,4,31,4,4,0};
        case '?': return {14,17,1,2,4,0,4};
        case ' ': return {0,0,0,0,0,0,0};
        default: return {31,17,21,21,21,17,31};
    }
}

void drawText(SDL_Renderer* renderer, int x, int y, const std::string& text,
              int scale, SDL_Color color) {
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    int cursor = x;
    for (char c : text) {
        const Glyph bits = glyph(c);
        for (int row = 0; row < 7; ++row) {
            for (int col = 0; col < 5; ++col) {
                if ((bits[static_cast<std::size_t>(row)] & (1U << (4 - col))) != 0) {
                    SDL_Rect pixel{cursor + col * scale, y + row * scale, scale, scale};
                    SDL_RenderFillRect(renderer, &pixel);
                }
            }
        }
        cursor += 6 * scale;
    }
}

void rect(SDL_Renderer* renderer, int x, int y, int w, int h, SDL_Color color) {
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    SDL_Rect r{x, y, w, h};
    SDL_RenderFillRect(renderer, &r);
}

std::string page_name(tft::Page page) {
    switch (page) {
        case tft::Page::Home: return "HOME";
        case tft::Page::Compositions: return "COMPOSITIONS";
        case tft::Page::Items: return "ITEMS";
        case tft::Page::Augments: return "AUGMENTS";
        case tft::Page::Champions: return "CHAMPIONS";
        case tft::Page::Favorites: return "FAVORITES";
        case tft::Page::Compare: return "COMPARE";
        case tft::Page::Detail: return "DETAIL";
    }
    return "TFT COMPANION";
}

std::vector<std::string> list_for(const tft::Catalog& data, const tft::AppState& state) {
    std::vector<std::string> result;
    const std::string q = state.search_query;
    auto matches = [&q](const std::string& value) {
        if (q.empty()) return true;
        std::string a = value, b = q;
        std::transform(a.begin(), a.end(), a.begin(), [](unsigned char c){ return static_cast<char>(std::tolower(c)); });
        std::transform(b.begin(), b.end(), b.begin(), [](unsigned char c){ return static_cast<char>(std::tolower(c)); });
        return a.find(b) != std::string::npos;
    };

    if (state.page == tft::Page::Compositions || state.page == tft::Page::Favorites || state.page == tft::Page::Compare) {
        for (const auto& c : data.compositions) {
            const bool favorite = std::find(state.favorite_composition_ids.begin(), state.favorite_composition_ids.end(), c.id) != state.favorite_composition_ids.end();
            const bool compared = std::find(state.compare_composition_ids.begin(), state.compare_composition_ids.end(), c.id) != state.compare_composition_ids.end();
            if (state.page == tft::Page::Favorites && !favorite) continue;
            if (state.page == tft::Page::Compare && !compared) continue;
            if (matches(c.name)) result.push_back(c.name);
        }
    } else if (state.page == tft::Page::Items) {
        for (const auto& v : data.items) if (matches(v.name)) result.push_back(v.name);
    } else if (state.page == tft::Page::Augments) {
        for (const auto& v : data.augments) if (matches(v.name)) result.push_back(v.name);
    } else if (state.page == tft::Page::Champions) {
        for (const auto& v : data.champions) if (matches(v.name)) result.push_back(v.name);
    }
    return result;
}

void draw_header(SDL_Renderer* renderer, const tft::AppState& state) {
    rect(renderer, 0, 0, kWidth, 82, kPanel);
    drawText(renderer, 28, 18, "TFT COMPANION", 3, kText);
    drawText(renderer, 700, 24, page_name(state.page), 2, kAccent);
    rect(renderer, 0, 82, kWidth, 3, kAccent);
}

void draw_home(SDL_Renderer* renderer, const tft::AppState& state) {
    const std::array<std::string, 6> labels{
        "COMPS", "ITEMS", "AUGMENTS", "CHAMPIONS", "FAVORITES", "COMPARE"
    };
    const std::array<SDL_Color, 6> colors{
        SDL_Color{83,156,230,255}, SDL_Color{237,177,73,255},
        SDL_Color{178,119,235,255}, SDL_Color{87,190,145,255},
        SDL_Color{225,112,126,255}, SDL_Color{100,164,220,255}
    };
    for (int i = 0; i < 6; ++i) {
        const int x = 35 + (i % 3) * 300;
        const int y = 125 + (i / 3) * 158;
        rect(renderer, x, y, 275, 132, kCard);
        rect(renderer, x, y, 8, 132, colors[static_cast<std::size_t>(i)]);
        if (state.selected_index == static_cast<std::size_t>(i)) {
            SDL_SetRenderDrawColor(renderer, 245, 248, 255, 255);
            SDL_Rect outline{x - 3, y - 3, 281, 138};
            SDL_RenderDrawRect(renderer, &outline);
        }
        drawText(renderer, x + 26, y + 52, labels[static_cast<std::size_t>(i)], 2, kText);
    }
    drawText(renderer, 32, 465, "ARROWS: MOVE   ENTER: OPEN   ESC: QUIT", 2, kMuted);
}

void draw_list(SDL_Renderer* renderer, const tft::Catalog& data, tft::AppState& state) {
    const auto entries = list_for(data, state);
    rect(renderer, 28, 105, 420, 390, kPanel);
    rect(renderer, 468, 105, 464, 390, kPanel);
    drawText(renderer, 48, 124, "ENTRIES", 2, kAccent);
    drawText(renderer, 490, 124, "DETAIL / ACTIONS", 2, kAccent);

    if (entries.empty()) {
        drawText(renderer, 52, 175, "NO DATA - DEMO CATALOG", 2, kMuted);
    }
    for (std::size_t i = 0; i < entries.size() && i < 9; ++i) {
        const int y = 164 + static_cast<int>(i) * 34;
        if (i == state.selected_index) rect(renderer, 42, y - 7, 390, 29, SDL_Color{54,77,105,255});
        drawText(renderer, 55, y, entries[i], 1, i == state.selected_index ? kText : kMuted);
    }

    if (!entries.empty() && state.selected_index < entries.size()) {
        const std::string selected = entries[state.selected_index];
        drawText(renderer, 492, 168, selected, 2, kText);
        int y = 208;
        if (state.page == tft::Page::Compositions || state.page == tft::Page::Favorites || state.page == tft::Page::Compare) {
            const auto& c = data.compositions.front();
            drawText(renderer, 492, y, "CARRY: " + c.carry, 1, kMuted); y += 28;
            drawText(renderer, 492, y, "UNITS: " + std::to_string(c.units.size()), 1, kMuted); y += 28;
            drawText(renderer, 492, y, "AVG PLACE: " + std::to_string(c.statistics.average_placement), 1, kMuted); y += 28;
            drawText(renderer, 492, y, "TOP4: " + std::to_string(static_cast<int>(c.statistics.top_four_rate * 100)) + "%", 1, kMuted); y += 28;
            drawText(renderer, 492, y, "SAMPLE: " + std::to_string(c.statistics.sample_size), 1, kMuted); y += 28;
            drawText(renderer, 492, y, "DEMO VALUES - NOT LIVE DATA", 1, SDL_Color{238,177,91,255});
            drawText(renderer, 492, 420, "F: FAVORITE   C: COMPARE", 1, kGreen);
        } else if (state.page == tft::Page::Items) {
            const auto& item = data.items[std::min(state.selected_index, data.items.size() - 1)];
            drawText(renderer, 492, y, item.description, 1, kMuted); y += 30;
            drawText(renderer, 492, y, "COMPONENTS: " + std::to_string(item.components.size()), 1, kMuted);
        } else if (state.page == tft::Page::Augments) {
            const auto& a = data.augments[std::min(state.selected_index, data.augments.size() - 1)];
            drawText(renderer, 492, y, "TIER: " + a.tier, 1, kMuted); y += 30;
            drawText(renderer, 492, y, a.description, 1, kMuted);
            drawText(renderer, 492, 420, "STATISTICS: PROVIDER/POLICY CHECK", 1, SDL_Color{238,177,91,255});
        } else if (state.page == tft::Page::Champions) {
            const auto& c = data.champions[std::min(state.selected_index, data.champions.size() - 1)];
            drawText(renderer, 492, y, "COST: " + std::to_string(c.cost), 1, kMuted); y += 30;
            drawText(renderer, 492, y, c.ability, 1, kMuted); y += 30;
            drawText(renderer, 492, y, "TRAITS: " + std::to_string(c.traits.size()), 1, kMuted);
        }
    }
    drawText(renderer, 35, 510, "UP/DOWN: SELECT   F: FAVORITE   C: COMPARE   /: SEARCH   B: BACK", 1, kMuted);
}

tft::Page page_for_index(std::size_t index) {
    switch (index) {
        case 0: return tft::Page::Compositions;
        case 1: return tft::Page::Items;
        case 2: return tft::Page::Augments;
        case 3: return tft::Page::Champions;
        case 4: return tft::Page::Favorites;
        default: return tft::Page::Compare;
    }
}

void toggle_id(std::vector<std::string>& values, const std::string& id) {
    const auto it = std::find(values.begin(), values.end(), id);
    if (it == values.end()) values.push_back(id);
    else values.erase(it);
}
} // namespace

int main(int, char**) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) return 1;

    SDL_Window* window = SDL_CreateWindow("TFT Companion", SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED, kWidth, kHeight, SDL_WINDOW_SHOWN);
    if (!window) { SDL_Quit(); return 1; }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) { SDL_DestroyWindow(window); SDL_Quit(); return 1; }

    const tft::Catalog catalog = tft::make_demo_catalog();
    tft::AppState state;
    SDL_Event event{};

    while (state.running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) state.running = false;
            if (event.type == SDL_TEXTINPUT && state.search_active) state.search_query += event.text.text;
            if (event.type == SDL_KEYDOWN) {
                const auto key = event.key.keysym.sym;
                if (state.search_active && key == SDLK_BACKSPACE && !state.search_query.empty()) state.search_query.pop_back();
                else if (key == SDLK_ESCAPE || key == SDLK_b) {
                    if (state.search_active) { state.search_active = false; SDL_StopTextInput(); }
                    else if (state.page != tft::Page::Home) { state.page = tft::Page::Home; state.selected_index = 0; }
                    else state.running = false;
                } else if (key == SDLK_SLASH) {
                    state.search_active = true; state.search_query.clear(); SDL_StartTextInput();
                } else if (state.page == tft::Page::Home) {
                    if (key == SDLK_LEFT) state.selected_index = (state.selected_index + 5) % 6;
                    if (key == SDLK_RIGHT) state.selected_index = (state.selected_index + 1) % 6;
                    if (key == SDLK_UP) state.selected_index = (state.selected_index + 3) % 6;
                    if (key == SDLK_DOWN) state.selected_index = (state.selected_index + 3) % 6;
                    if (key == SDLK_RETURN || key == SDLK_KP_ENTER) { state.page = page_for_index(state.selected_index); state.selected_index = 0; }
                } else {
                    const auto entries = list_for(catalog, state);
                    if (key == SDLK_UP && !entries.empty()) state.selected_index = (state.selected_index + entries.size() - 1) % entries.size();
                    if (key == SDLK_DOWN && !entries.empty()) state.selected_index = (state.selected_index + 1) % entries.size();
                    if ((key == SDLK_f || key == SDLK_c) && !catalog.compositions.empty()) {
                        if (key == SDLK_f) toggle_id(state.favorite_composition_ids, catalog.compositions.front().id);
                        if (key == SDLK_c) toggle_id(state.compare_composition_ids, catalog.compositions.front().id);
                    }
                    if (key == SDLK_RETURN || key == SDLK_KP_ENTER) {
                        if (state.page == tft::Page::Compositions && !catalog.compositions.empty())
                            toggle_id(state.favorite_composition_ids, catalog.compositions.front().id);
                    }
                }
            }
            if (event.type == SDL_FINGERDOWN && state.page == tft::Page::Home) {
                const int x = static_cast<int>(event.tfinger.x * kWidth);
                const int y = static_cast<int>(event.tfinger.y * kHeight);
                for (int i = 0; i < 6; ++i) {
                    const int bx = 35 + (i % 3) * 300, by = 125 + (i / 3) * 158;
                    if (x >= bx && x < bx + 275 && y >= by && y < by + 132) {
                        state.selected_index = static_cast<std::size_t>(i);
                        state.page = page_for_index(state.selected_index);
                        state.selected_index = 0;
                    }
                }
            }
        }

        SDL_SetRenderDrawColor(renderer, kBackground.r, kBackground.g, kBackground.b, 255);
        SDL_RenderClear(renderer);
        draw_header(renderer, state);
        if (state.page == tft::Page::Home) draw_home(renderer, state);
        else {
            draw_list(renderer, catalog, state);
            if (state.search_active) {
                rect(renderer, 250, 8, 420, 60, SDL_Color{45,62,87,255});
                drawText(renderer, 265, 20, "SEARCH: " + state.search_query + "_", 2, kText);
            }
        }
        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
