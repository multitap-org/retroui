#pragma once

// A sheet from the bottom of the screen, over the game, for the widgets that
// change something the game shows while it stays in sight: PORT MANAGER
// (ports_view's board) and piccolo's SCREEN MANAGER, drawn the same
// (Andrés, 2026-12-16: "el screen manager debe seguir el layout").
//
//   +------------------------------------------------------------------+
//   | ############ TITLE ############################################# |   <- the dark title band
//   |                                                                  |
//   |  +--------+  +--------+  +--------+  +--------+                  |   <- cards: one subtle face each,
//   |  |        |  |        |  |########|  |        |                  |      the picked one outlined
//   |  +--------+  +--------+  +--------+  +--------+                  |
//   +------------------------------------------------------------------+
//    (the button guide's line, under it, uncovered)
//
// Every widget's backdrop across the whole width, 40% of the screen tall
// (more only if the contents need it, up to 70%), sliding up when it opens.
// Sizes are in retro pixels unless they say window pixels.
//
// Drawn in a layer (retro_ui_begin_layer: PORT MANAGER reads its own
// buttons), or in bottom_sheet_begin_window's window, whose cards ImGui's
// focus reaches (the keys and a pad move through them as through any window).

#include <cstdint>

#include "retro_ui_font.h"

constexpr float BOTTOM_SHEET_MARGIN = 8.0f;   // inside the sheet's edges
constexpr float BOTTOM_SHEET_HEADER = 15.0f;  // the title band
constexpr float BOTTOM_SHEET_GAP    = 4.0f;   // between the band and the cards, and between cards
constexpr float BOTTOM_SHEET_CARD_PADDING = 5.0f;   // a card's contents from its edges

// Kept by the caller while it's open.
struct BottomSheet
{
    float    rise = 0.0f;      // how far it has slid up (0..1; animated)
    float    top = 0.0f;       // its top edge as last placed (window pixels): what stays over the game goes above
    uint64_t last_ms = 0;
    bool     pressed_over = false;   // a press over it, still down (bottom_sheet_tapped_over)
};

// It opens: it slides up from the bottom again.
void bottom_sheet_open(BottomSheet* sheet);

// Where everything goes this frame, window pixels.
struct BottomSheetPlace
{
    float block = 1.0f;          // window pixels per retro pixel
    float top = 0.0f;            // the sheet (as far as it has risen)
    float height = 0.0f;
    float width = 0.0f;          // the screen's
    float margin = 0.0f;
    float gap = 0.0f;
    float inner_width = 0.0f;    // from `margin` to the other margin
    float header_y = 0.0f;       // the title band
    float header_height = 0.0f;
    float content_y = 0.0f;      // the cards' room: under the band, down to the bottom margin
    float content_height = 0.0f;
};

// Places it (and moves its rise on): `needed` is everything inside it, the
// band and the margins included (retro pixels); `bottom_room` is kept free
// under it (the button guide's line, retro pixels).
void bottom_sheet_place(BottomSheet* sheet, float needed, float bottom_room, int32_t scale, uint64_t now_ms,
                        BottomSheetPlace* place);

// A click or a tap over the sheet, on the game: the caller closes it (Andrés,
// 2026-12-26). After bottom_sheet_place, once a frame. On letting go, so the
// finger that closes it presses nothing under it; not while it slides up (the
// tap that opened it), nor for a drag or the menu bar.
bool bottom_sheet_tapped_over(BottomSheet* sheet);

// Inside a layer or bottom_sheet_begin_window: the backdrop (every widget's).
void bottom_sheet_draw_backdrop(const BottomSheetPlace* place);

// The dark title band from the left margin, `width` wide (the rest of the
// row is the caller's: PORT MANAGER's buttons), its title clipped at its end;
// `hint` at its right when it fits (nullptr: none).
void bottom_sheet_draw_title(const BottomSheetPlace* place, float width, const char* title, const char* hint);

// A card (window pixels): one subtle face over the game; the picked one
// outlined in the theme's edge.
void bottom_sheet_draw_card(float x, float y, float width, float height, bool picked, float block);

// A card's button (PORT MANAGER's START and STOP, SAVE SLOTS' SAVE and LOAD):
// a face with a lip, its label from the left, cut at its end.
struct BottomSheetButton
{
    float       x = 0.0f;       // window pixels
    float       y = 0.0f;
    float       width = 0.0f;
    float       height = 0.0f;
    const char* label = "";
    bool        primary = false;    // in the highlight
    bool        usable = true;      // else greyed
    bool        focused = false;    // outlined
    bool        hold = false;       // it acts when held: its ring before the label...
    float       held = 0.0f;        // ...filling with this (0..1)
};
constexpr float BOTTOM_SHEET_BUTTON = 15.0f;   // its height (retro pixels; taller for touch)
void bottom_sheet_draw_button(const BottomSheetButton* button, float block);
// The width its label needs, ring and padding included (window pixels).
float bottom_sheet_button_width(const BottomSheetButton* button, float block);

// A window over the sheet with no frame: its cards (bottom_sheet_card) take
// the keyboard's and a pad's focus and the clicks. `focus`: it takes the
// focus now (it opens). Draw in it with the layer functions (retro_ui.h).
// Pair with bottom_sheet_end_window. With the help bar on (a pad or the keys,
// retro_ui_set_help_bar), the cards' help (retro_ui_item_help after
// bottom_sheet_card) is its help line: a row of its own at the sheet's
// bottom, above the button guide's line; `place`'s content_height ends above
// it. With the mouse, the help is a tooltip.
void bottom_sheet_begin_window(const char* id, BottomSheetPlace* place, RetroUiFont* pixel_font, int32_t scale,
                               bool focus);
void bottom_sheet_end_window();

// A card's input there (window pixels), nothing drawn: `focus_now` gives it
// the focus. Its answer: it has the focus, it was pressed (ACCEPT, a click).
struct BottomSheetCardInput
{
    bool focused = false;
    bool pressed = false;
};
void bottom_sheet_card(const char* id, float x, float y, float width, float height, bool focus_now,
                       BottomSheetCardInput* input);

// On a card: `text` centered in (x, width), from x when it doesn't fit (the
// caller's clip cuts it).
// Rows that may not fit: a list `height` tall at (x, y) that scrolls with the
// focus, a finger or the wheel. Returns where its first row goes, down from
// the screen's top, and the rows' width (`row_width`: a scroll bar takes
// some); they are drawn between the two, `contents` tall in all.
float bottom_sheet_begin_list(const char* id, float x, float y, float width, float height, float* row_width);
void bottom_sheet_end_list(float contents);

void bottom_sheet_text_centered(float x, float y, float width, const char* text, uint32_t color);
