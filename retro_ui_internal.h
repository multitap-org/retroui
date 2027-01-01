#pragma once

// What the library's own files share (retro_ui_internal.cpp and the constants
// below). Private: never included by a frontend.

#include <cstddef>
#include <cstdint>

#include "imgui.h"

// The scroll bar's width and the gap before it, in retro pixels.
constexpr float RETRO_UI_SCROLLBAR_WIDTH = 5.0f;
constexpr float RETRO_UI_SCROLLBAR_GAP = 4.0f;

// Window and widget colors, all from the palette (pushed in this order;
// RETRO_UI_INTERNAL_THEME_COLOR_COUNT of them).
constexpr int RETRO_UI_INTERNAL_THEME_COLOR_COUNT = 34;

// retro_ui_internal.cpp: The pixel font and the sampler
void retro_ui_internal_push_pixel_font(ImFont* pixel_font, float block);
void retro_ui_internal_push_true_pixel_font(ImFont* pixel_font, float block);   // the pixel font under every theme, the HD ones too
void retro_ui_internal_true_pixel_sampler();                                    // and the sampler it needs
ImFont* retro_ui_internal_font(ImFont* pixel_font);   // the HD font while the palette asks for it, else `pixel_font`
// The sampler text needs: nearest for the pixel font, linear for the HD font.
// Every place that begins a draw list for text (or goes back to text after a
// picture) calls this, never the nearest callback itself (what stays in the
// pixel font under an HD theme: retro_ui_internal_true_pixel_sampler).
void retro_ui_internal_text_sampler(ImDrawList* draw_list);

// A palette indicator (a theme's key colors, retro_ui_palette_swatches): the
// chips side by side from (x, y), window pixels, each `block` * 6 wide and
// `height` tall, with a one-block edge around them in the disabled text's
// color so a color like the window's own still shows. The desktop's choice
// lists (retro_ui_next_choice_swatches) and the touch UI's
// (touch_ui_swatches) draw it this one way. Returns the width, edge left out.
constexpr float RETRO_UI_SWATCH_WIDTH = 6.0f;   // retro pixels each
float retro_ui_internal_swatches(ImDrawList* draw_list, float x, float y, float block, float height, const uint32_t* colors,
                                 uint32_t count);
void retro_ui_internal_use_linear_sampler();

// retro_ui_palette.cpp: Text on a card. A card's face is button_idle, so
// what is written on it takes button_idle_text, and its greyed text the
// color halfway between those two, for every theme (a light card, as
// INDIGO's, would hide the window's light text). Between begin and end the
// palette's text and text_disabled (and ImGui's) are those; end puts the
// window's back.
void retro_ui_internal_card_text_begin();
void retro_ui_internal_card_text_end();
// The palette's greyed text, on a card too: for what has a face of its own there (a greyed button).
uint32_t retro_ui_internal_window_text_disabled();

// retro_ui_internal.cpp: Bevel and shadow. The theme's corner radius in window
// pixels (0: square); a bevel with `sides` is a window's or a dropdown's whole
// edge, rounded with it (in `dark`: a bevel's square corners would show).
float retro_ui_internal_corner(float block);
void retro_ui_internal_draw_bevel(ImVec2 position, ImVec2 size, float block, uint32_t light, uint32_t dark, bool sides);
void retro_ui_internal_draw_window_shadow(float block);
// The square edge alone, four strips `block` thick inside the rectangle:
// `light` at the top and left, then `dark` at the bottom and right (a sunken
// edge: the two swapped).
void retro_ui_internal_bevel_strips(ImDrawList* draw_list, ImVec2 min, ImVec2 max, float block, uint32_t light, uint32_t dark);

// retro_ui_frame_end.cpp: Each window's own scale. retro_ui_window_begin
// keeps the block it was given in the window's storage; the passes after the
// windows (scroll bars, text shadows) draw each window at its own, so a window
// drawn smaller than the rest (piccolo's DEBUG at 1x) gets them at its size.
struct ImGuiWindow;
void retro_ui_internal_keep_window_scale(int32_t scale);                      // the window being drawn
float retro_ui_internal_window_block(const ImGuiWindow* window, int32_t fallback);   // its root's, else fallback

// retro_ui_palette.cpp: The palette as ImGui's colors
void retro_ui_internal_push_theme_colors();

// retro_ui_internal.cpp: A button's `label`, just drawn `at` in `font` at
// `size` on `face`: a hold ring at its start (retro_ui_hold_label) again over
// itself in the accent color (the same glyph covers it exactly).
void retro_ui_internal_ring_over(ImDrawList* draw_list, ImFont* font, float size, ImVec2 at, const char* label, uint32_t face);

// retro_ui_internal.cpp: One retro pixel in window pixels, whole and at least
// 1, from the current font's size: the theme's scale without passing it around.
float retro_ui_internal_block();

// retro_ui_controls_fields.cpp: a layer's square (0 core, 1 folder, 2 game),
// its top left at `at` in window pixels: filled with the theme's color for it
// while the layer holds a value, else its outline. Greyed while not `enabled`.
constexpr float RETRO_UI_LAYER_SQUARE = 6.0f;       // its edge included (retro pixels)
constexpr float RETRO_UI_LAYER_SQUARE_GAP = 3.0f;   // between two
void retro_ui_internal_layer_square(ImDrawList* draw, ImVec2 at, float block, int layer, bool set, bool enabled);

// retro_ui_internal.cpp: The thin scroll bar's thumb (a page's lists, the side
// panel): its place on a track for a `view` tall window on `content`, at least
// `least` tall, on whole pixels. All in the same unit, whichever it is.
struct RetroUiInternalThumb
{
    float top = 0.0f;
    float height = 0.0f;
};
RetroUiInternalThumb retro_ui_internal_thumb(float track_top, float track_height, float view, float content, float scroll,
                                             float least);
// The scroll (0..`most`) that puts the thumb's middle under a finger at `pointer`.
float retro_ui_internal_thumb_scroll(float pointer, float track_top, float track_height, float thumb_height, float most);

// retro_ui_internal.cpp: Clicks
bool retro_ui_internal_clicked_in(float x, float y, float width, float height);
// The pointer is down inside the rect, and went down there (a held STOP,
// touch or mouse): a finger sliding onto it holds nothing.
bool retro_ui_internal_held_in(float x, float y, float width, float height);

// retro_ui_internal.cpp: The focus to the next item, only the focus: a text
// field that gets it isn't typed in (Android's keyboard).
void retro_ui_internal_focus_next();

// retro_ui_internal.cpp: ImGui labels
void retro_ui_internal_label_with_id(char* out, size_t out_size, const char* label, const char* id);

// retro_ui_window.cpp: A page's modal
void retro_ui_internal_modal_page(bool modal);   // the page being begun is one (its header, its X)
uint32_t retro_ui_internal_modal_dark();         // its screen's color, ARGB
void retro_ui_internal_modal_header_plain();     // a popup's: its title alone
bool retro_ui_internal_begin_page_list(const char* id, float width, float height);   // a list box on a page (retro_ui_begin_list)
bool retro_ui_internal_finger_waits();           // in a finger area: the finger hasn't gone sideways
// A choice's page (retro_ui_begin_choice on a page; retro_ui_controls_windows.cpp):
// over the page that holds it, in its place; BeginPopupModal's rules (end it
// with retro_ui_internal_end_choice_page when true). *back: its ◀ (or the
// panel's ×) was pressed, close it.
bool retro_ui_internal_begin_choice_page(const char* title, const char* name, bool* back);
void retro_ui_internal_end_choice_page();
// Its header (retro_ui_window.cpp): the title, ◀, and × on a panel's level.
void retro_ui_internal_choice_header(bool panel, bool* back, bool* close_all);
// retro_ui_controls_fields.cpp: no card is picked in the window being drawn (a page that opens).
void retro_ui_internal_forget_picked_card();
// ... the width the next control fills (retro_ui_next_width is used up)
float retro_ui_internal_take_control_width();
// retro_ui_controls_fields.cpp: LEFT / RIGHT on a control that has the focus and owns them: -1, 0 or 1, repeating while held
int retro_ui_internal_arrow_slide(ImGuiID control);

// retro_ui_controls_layout.cpp: the text of the label last drawn (a page's list is named after it), taken once
const char* retro_ui_internal_take_label();
void retro_ui_internal_set_label(const char* label);
// `text` in `out`, cut short with "…" (whole UTF-8 characters, no space before
// it) when it's wider than `width` in `font` at `size`. True when it was cut.
// The one rule for a text that doesn't fit; nothing allocated.
bool retro_ui_internal_fit_font(ImFont* font, float size, const char* text, float width, char* out, size_t out_size);
bool retro_ui_internal_fit(const char* text, float width, char* out, size_t out_size);   // in the current font

// retro_ui_help_bar.cpp: A window's help bar (retro_ui_set_help_bar). The
// window's begin / end call height, begin and end; the tooltip calls and the
// rows hand it their text. `item` and `greyed_row`: true when the bar has it
// (no tooltip).
// The bar itself, drawn the same for a window and for the side panel: its face
// and lines, then "NAME: text" broken at words (retro_ui_help_lines), the name
// in the highlight color; a greyed item's all amber (`why`).
struct RetroUiInternalHelpBar
{
    ImVec2      min;                   // its place, window pixels
    ImVec2      max;
    float       block = 1.0f;
    bool        line_left = false;     // a line at its left too (between it and a strip)
    const char* name = "";             // "": the text alone
    const char* text = nullptr;        // nullptr: nothing to say, its space stays empty
    bool        why = false;
    float       corner = 0.0f;         // its bottom corners' radius: the window's
};
void  retro_ui_internal_help_bar_draw(ImDrawList* draw_list, ImFont* font, const RetroUiInternalHelpBar* bar);
float retro_ui_internal_help_height(const char* imgui_title, float block);   // what the bar adds to a set size
// `hosted`: a window drawn inside a side panel (RetroUiHost): its help is
// collected, no bar drawn; its end hands it to `host`.
void  retro_ui_internal_help_begin(const char* imgui_title, float block, bool visible, bool no_bar, bool hosted = false);
struct RetroUiHost;
void  retro_ui_internal_help_end(RetroUiHost* host = nullptr);   // `host`: its focused row's name and help ("" when none)
const char* retro_ui_internal_help_drawn();      // the last bar drawn's text (its test), "": empty
float retro_ui_internal_help_current_height();   // the window being drawn's, 0: none
bool  retro_ui_internal_help_item(const char* name, const char* text);   // the last item's
void  retro_ui_internal_help_row_begin();
void  retro_ui_internal_help_row_end(const char* name, const char* help);
bool  retro_ui_internal_help_greyed_row(ImVec2 corner, const char* name, const char* why);
// A card a finger picked (page mode): its help, whatever has the keys' focus. `why`: it's greyed.
void  retro_ui_internal_help_picked(const char* name, const char* help, bool why);

// retro_ui_internal.cpp: Equal columns
float retro_ui_internal_equal_column(float total, float gap, uint32_t count, uint32_t index);
