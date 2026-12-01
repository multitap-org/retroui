#pragma once

// A HUD chip you can tap: a small chip over the game in the HUD state icons'
// look (hud_view: highlight face, a darker lip at the bottom, the text in
// text_highlight), a tap-sized square or as wide as its text, that shows for
// a while and fades out at the end of it. piccolo's ROTATE (a ↻ for a few
// seconds when the phone is turned during a game) is one; piccoletto's
// overlay over the stream can show others.
//
// The chip is only the widget: why and when it shows (the device turned, a
// game playing...) is the caller's, who calls hud_chip_show() and, when its
// reason is gone, hud_chip_hide(). Its time runs out on its own.
//
// Drawn with touch_ui inside the caller's screen or overlay (retro pixels).
// Over the game, outside any screen, open one around it:
//
//   touch_ui_begin_overlay(&ui, "##rotate_overlay");
//   if (hud_chip_draw(&chip, &ui, "##rotate", PIXEL_FONT_UTF8_ROTATE, x, y, now_ms)) { ...turn... }
//   touch_ui_end_screen();

#include <cstdint>

#include "touch_header.h"
#include "touch_ui.h"

constexpr float    HUD_CHIP_SIZE = TOUCH_HEADER_ICON;   // retro pixels: its height and least width, a header icon's
constexpr float    HUD_CHIP_LIP = 2.0f;         // the darker bottom edge, gone while pressed
constexpr float    HUD_CHIP_PADDING = 6.0f;     // each side of a text wider than the square
constexpr uint64_t HUD_CHIP_FADE_MS = 500;      // the last part of its time, fading out

struct HudChip
{
    bool     shown = false;
    uint64_t since_ms = 0;   // when it appeared
    uint64_t for_ms = 0;     // how long it stays; 0: until hidden
};

// Shows it from `now_ms` for `for_ms` (0: until hud_chip_hide). Showing it
// again while it shows starts its time over.
void hud_chip_show(HudChip* chip, uint64_t now_ms, uint64_t for_ms);
void hud_chip_hide(HudChip* chip);

// Whether it shows at `now_ms`: hides it once its time is up (a clock that
// went back counts as up).
bool hud_chip_update(HudChip* chip, uint64_t now_ms);

// Its opacity at `now_ms`: 1, going to 0 over the last HUD_CHIP_FADE_MS.
float hud_chip_alpha(const HudChip* chip, uint64_t now_ms);

// Its width in retro pixels for `text` (HUD_CHIP_SIZE at least).
float hud_chip_width(const TouchUi* ui, const char* text);

// Draws it with its top left at (x, y) while it shows (hud_chip_update
// first). True when tapped; a tap hides it. `text` (a glyph such as
// PIXEL_FONT_UTF8_ROTATE, or a word) is drawn big and centered; `id` must be
// unique on the screen.
bool hud_chip_draw(HudChip* chip, const TouchUi* ui, const char* id, const char* text, float x, float y,
                   uint64_t now_ms);
