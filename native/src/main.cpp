#include <SDL.h>

#include <array>
#include <cstdint>

namespace {
constexpr int kScreenWidth = 960;
constexpr int kScreenHeight = 544;

struct MenuEntry {
    SDL_Rect bounds;
    SDL_Color accent;
};

constexpr std::array<MenuEntry, 6> kMenu{{
    {{{42, 132, 278, 104}}, {83, 156, 230, 255}},
    {{{341, 132, 278, 104}}, {237, 177, 73, 255}},
    {{{640, 132, 278, 104}}, {178, 119, 235, 255}},
    {{{42, 252, 278, 104}}, {87, 190, 145, 255}},
    {{{341, 252, 278, 104}}, {225, 112, 126, 255}},
    {{{640, 252, 278, 104}}, {100, 164, 220, 255}},
}};

void fill(SDL_Renderer* renderer, const SDL_Rect& rect, SDL_Color color) {
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    SDL_RenderFillRect(renderer, &rect);
}

void drawMenu(SDL_Renderer* renderer, int selected) {
    SDL_SetRenderDrawColor(renderer, 17, 22, 34, 255);
    SDL_RenderClear(renderer);

    const SDL_Rect header{0, 0, kScreenWidth, 92};
    fill(renderer, header, {27, 36, 54, 255});

    // Six large touch targets; labels and Japanese font rendering are added
    // in the next UI milestone after the Vita font backend is integrated.
    for (int i = 0; i < static_cast<int>(kMenu.size()); ++i) {
        const auto& entry = kMenu[static_cast<std::size_t>(i)];
        SDL_Rect card = entry.bounds;
        fill(renderer, card, {35, 46, 66, 255});

        SDL_Rect stripe{card.x, card.y, 8, card.h};
        fill(renderer, stripe, entry.accent);

        if (i == selected) {
            SDL_SetRenderDrawColor(renderer, 245, 245, 255, 255);
            SDL_Rect outline{card.x - 3, card.y - 3, card.w + 6, card.h + 6};
            SDL_RenderDrawRect(renderer, &outline);
            SDL_RenderDrawRect(renderer, &card);
        }
    }

    const SDL_Rect footer{0, 492, kScreenWidth, 52};
    fill(renderer, footer, {27, 36, 54, 255});
    SDL_RenderPresent(renderer);
}
} // namespace

int main(int, char**) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) {
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "TFT Companion",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        kScreenWidth,
        kScreenHeight,
        SDL_WINDOW_SHOWN
    );
    if (window == nullptr) {
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(
        window, -1, SDL_RENDERER_ACCELERATED
    );
    if (renderer == nullptr) {
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    int selected = 0;
    bool running = true;
    SDL_Event event{};

    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            } else if (event.type == SDL_KEYDOWN) {
                switch (event.key.keysym.sym) {
                    case SDLK_ESCAPE:
                        running = false;
                        break;
                    case SDLK_LEFT:
                        selected = (selected + 5) % 6;
                        break;
                    case SDLK_RIGHT:
                        selected = (selected + 1) % 6;
                        break;
                    case SDLK_UP:
                        selected = (selected + 3) % 6;
                        break;
                    case SDLK_DOWN:
                        selected = (selected + 3) % 6;
                        break;
                    default:
                        break;
                }
            } else if (event.type == SDL_FINGERDOWN) {
                const int x = static_cast<int>(event.tfinger.x * kScreenWidth);
                const int y = static_cast<int>(event.tfinger.y * kScreenHeight);
                for (int i = 0; i < static_cast<int>(kMenu.size()); ++i) {
                    const auto& r = kMenu[static_cast<std::size_t>(i)].bounds;
                    if (x >= r.x && x < r.x + r.w &&
                        y >= r.y && y < r.y + r.h) {
                        selected = i;
                        break;
                    }
                }
            }
        }

        drawMenu(renderer, selected);
        SDL_Delay(16);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
