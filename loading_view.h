#pragma once

// A loading screen: the whole display in the theme's background, a title
// (the program's name), a line of text ("PREPARING FILES...") and a bar.
// piccolo shows it while a first start after an install or update copies
// its bundled files out (Andrés, 2026-12-04: "en esos casos sería bueno
// mostrar un loading"). Touch UI retro pixels (touch_ui.h).

#include <cstdint>

#include "touch_ui.h"

struct LoadingViewState
{
    const char* title = nullptr;   // big, centered
    const char* text  = nullptr;   // under it; nullptr: none
    // 0..1: how much is done (the bar fills). Below 0: unknown (a block
    // slides along the bar instead).
    float       progress = -1.0f;
    uint64_t    now_ms   = 0;      // for the sliding block
};

constexpr float LOADING_VIEW_BAR_WIDTH  = 120.0f;
constexpr float LOADING_VIEW_BAR_HEIGHT = 6.0f;
constexpr float LOADING_VIEW_BLOCK      = 24.0f;   // the sliding block's width (progress unknown)
constexpr uint64_t LOADING_VIEW_SLIDE_MS = 1200;  // the block's trip across and back

// What of the bar's inside (`width` retro pixels) is lit: from *x, *lit
// wide. No GUI, so it can be tested.
void loading_view_bar_fill(float progress, uint64_t now_ms, float width, float* x, float* lit);

// The screen, between nothing else: begins and ends its own touch_ui screen.
void loading_view_draw(const TouchUi* ui, const LoadingViewState* state);
