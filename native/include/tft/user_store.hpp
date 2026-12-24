#pragma once

#include "tft/app_state.hpp"

namespace tft {

void load_user_state(AppState& state);
void save_user_state(const AppState& state);

} // namespace tft
