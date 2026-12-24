#include "tft/user_store.hpp"

#include <SDL.h>
#include <nlohmann/json.hpp>

#include <cstdio>
#include <fstream>
#include <string>

namespace tft {
namespace {
using Json = nlohmann::json;

std::string user_file_path() {
    char* base = SDL_GetPrefPath("TFTCompanion", "TFTCompanion");
    if (!base) return {};
    std::string path(base);
    SDL_free(base);
    return path + "user.json";
}
} // namespace

void load_user_state(AppState& state) {
    const std::string path = user_file_path();
    if (path.empty()) return;
    std::ifstream input(path);
    if (!input) return;
    try {
        Json root;
        input >> root;
        if (root.contains("favorites") && root["favorites"].is_array())
            state.favorite_composition_ids = root["favorites"].get<std::vector<std::string>>();
        if (root.contains("compare") && root["compare"].is_array())
            state.compare_composition_ids = root["compare"].get<std::vector<std::string>>();
    } catch (const Json::exception&) {
        // Ignore a damaged preferences file and keep the app usable.
    }
}

void save_user_state(const AppState& state) {
    const std::string path = user_file_path();
    if (path.empty()) return;
    Json root;
    root["version"] = 1;
    root["favorites"] = state.favorite_composition_ids;
    root["compare"] = state.compare_composition_ids;
    const std::string temporary = path + ".tmp";
    {
        std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
        if (!output) return;
        output << root.dump(2);
        if (!output.good()) return;
    }
    // POSIX rename replaces the previous file atomically on the same volume.
    std::rename(temporary.c_str(), path.c_str());
}

} // namespace tft
