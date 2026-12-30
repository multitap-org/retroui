#pragma once

// The retro-style UI shared by multitap's frontends (piccolo, piccoletto),
// built from themed Dear ImGui widgets with the pixel font (decided by
// Andrés, 2026-11-12, after comparing with a software-drawn version: ImGui
// gives navigation and widgets for free).
//
// "Retro pixels": everything is laid out in units of the 5x5 font's pixels,
// times `scale` window pixels, so the UI stays crisp at any whole-number scale.
//
// The declarations are in the order of the files that define them, each section
// named by its file (retro_ui_internal.h is the files' own, never a frontend's):
// retro_ui_palette.cpp, retro_ui_color.cpp, retro_ui_screen.cpp,
// retro_ui_menu_bar.cpp, retro_ui_layer.cpp, retro_ui_window.cpp,
// retro_ui_widgets.cpp and retro_ui_frame_end.cpp.

#include <cstddef>
#include <cstdint>

#include "retro_ui_font.h"
struct ImVec4;

// --- retro_ui_palette.cpp: the palette and its themes -----------------------

// The colors of the whole UI (0xAARRGGBB; alpha is always FF). Themes are
// palettes (decided by Andrés, 2026-11-14): RetroUiTheme lists them. Every
// color can also be set on its own in SETTINGS > INTERFACE.
struct RetroUiPalette
{
    uint32_t background;       // behind the game and the menu
    bool     shadows;          // drop shadows under windows, open menus and menu text
    uint32_t bar_face;         // the menu bar, top and bottom...
    uint32_t bar_center;       // ...and its middle (a vertical gradient; the same = flat)
    uint32_t bar_light;        // the bar's raised edge
    uint32_t bar_dark;
    bool     menu_boxes;       // a box behind each menu title on the bar
    uint32_t menu_box_face;
    uint32_t menu_box_light;   // also an open menu's raised edge
    uint32_t menu_box_dark;
    uint32_t menu_face;        // a dropdown menu's background
    uint32_t panel_face;       // windows
    uint32_t panel_light;
    uint32_t panel_dark;
    uint32_t field_face;       // fields, lists, inactive tabs
    uint32_t field_hover;
    uint32_t highlight;        // hovered / selected / pressed
    uint32_t text;
    uint32_t text_highlight;
    uint32_t text_disabled;
    uint32_t text_shadow;      // menu text's shadow; window shadows are it at 25% opacity
    uint32_t title_top;        // window title bars, top...
    uint32_t title_bottom;     // ...and bottom (a vertical gradient; the same = flat)
    uint32_t check;            // check marks
    uint32_t section;          // section titles in windows
    uint32_t button_face;      // buttons, check boxes and scroll bar grips, raised: top...
    uint32_t button_light;
    uint32_t button_dark;
    uint32_t button_text;
    uint32_t field_text;       // text in fields and combo boxes
    bool     theme_cursor;     // draw our own mouse cursor (the system's is hidden)
    uint32_t cursor;           // its color (the theme's: player 1's); its edge is a shade of it
    bool     hd_font;          // the pixel font drawn rounded and smooth (hd_font_imgui.h) instead of the 5x5 pixel font (same 6x8 grid)
    uint32_t button_bottom;    // ...and bottom of buttons (a vertical gradient; the same = flat)
    // The full-screen widgets' pads and pickers (Andrés, 2026-12-05): a lit
    // part (the button asked, just pressed, picked) and one already mapped,
    // less intense. Never a fixed yellow.
    uint32_t lit;
    uint32_t lit_done;
    // The general border (Andrés, r2a066 / r2a067 / r2a070): the focus
    // outline and PORT MANAGER's targets, near-white on a dark theme.
    uint32_t edge;
    // An unselected button's face and label (r2a071's experiment: the
    // theme's second button color; only buttons, r2a076). The selected one
    // keeps the highlight.
    uint32_t button_idle;
    uint32_t button_idle_text;
    // The RetroPad's face buttons A (east), B (south), X (north), Y (west)
    // wherever a button glyph is drawn (the button guide; r2a074). The
    // label on one is retro_ui_color_on's.
    uint32_t face_a;
    uint32_t face_b;
    uint32_t face_x;
    uint32_t face_y;
    // Non-button controls (scroll bars' grips, check marks, sliders; r2a077):
    // a lighter color of the same palette (16-BIT GRAY A: the faint purple).
    uint32_t control;
    // A setting changed for the CORE, the FOLDER or the GAME, however that is
    // shown (Andrés, 2026-12-23). A theme with colored buttons uses theirs;
    // the others, three tones of their one color.
    uint32_t override_core;
    uint32_t override_folder;
    uint32_t override_game;
    // Players 1 to 4, wherever players are told apart by color (Andrés,
    // 2026-12-25). As the overrides': A, B, X and Y where the theme has four
    // colored buttons; with two, those and a lighter tone of each; with one,
    // four tones of it. 5 to 8: retro_ui_player_color.
    uint32_t player_1;
    uint32_t player_2;
    uint32_t player_3;
    uint32_t player_4;
    // The touch gamepad (pad_layout), every part kind with its own colors:
    // face, face while held (*_held) and label (*_text). pad_background is the
    // empty space around the picture while the pad shows; pad_border outlines
    // every part; a stick's nub is pad_stick_nub. pad_center is SELECT, START,
    // the menu button and the action button. How see-through each is: the
    // levels below, then the frontend's (PadLook).
    uint32_t pad_background;
    uint32_t pad_dpad;
    uint32_t pad_dpad_held;
    uint32_t pad_dpad_text;
    uint32_t pad_a;
    uint32_t pad_a_held;
    uint32_t pad_a_text;
    uint32_t pad_b;
    uint32_t pad_b_held;
    uint32_t pad_b_text;
    uint32_t pad_x;
    uint32_t pad_x_held;
    uint32_t pad_x_text;
    uint32_t pad_y;
    uint32_t pad_y_held;
    uint32_t pad_y_text;
    uint32_t pad_shoulder;
    uint32_t pad_shoulder_held;
    uint32_t pad_shoulder_text;
    uint32_t pad_stick;
    uint32_t pad_stick_held;
    uint32_t pad_stick_nub;
    uint32_t pad_center;
    uint32_t pad_center_held;
    uint32_t pad_center_text;
    uint32_t pad_border;
    // How much of the game shows through `background` while the menu or a
    // window is up over it, in percent (0: the background color covers it,
    // 100: no background over the game). The frontend draws that layer.
    uint32_t background_transparency;
    // The pad's starting opacities in percent, used until the user moves a
    // slider: faces, outlines, labels and the pad_background layer.
    uint32_t pad_fill;
    uint32_t pad_border_opacity;
    uint32_t pad_labels;
    uint32_t pad_background_opacity;
    // Rounded corners on buttons, cards, chips and focus outlines, in retro
    // pixels (0 = square). Backdrops, bars and title bars stay square.
    uint32_t corner_radius;
};

enum class RetroUiTheme
{
    blue,
    purple,
    zsnes,
    black,
    gray8,
    red8,
    gray16a,
    gray16b,
    xenon_white,
    acid_black,
    dolphin_white,
    dolphin_black,
    gray32,
    monolith_black,
    black_hd,
    spice,
    count,
};

// The built-in palette of a theme.
const RetroUiPalette* retro_ui_theme_palette(RetroUiTheme theme);

// A theme's key colors, shown beside its name wherever themes are listed, in
// this order everywhere: BACKGROUND, BUTTONS, the highlight (ARGB).
constexpr uint32_t RETRO_UI_SWATCHES = 3;
void retro_ui_palette_swatches(const RetroUiPalette* palette, uint32_t out[RETRO_UI_SWATCHES]);

// The palette everything is drawn with from now on (copied). Modals don't
// dim the screen behind them: the frontend draws one backdrop of its own.
void retro_ui_set_palette(const RetroUiPalette* palette);

// `base`'s red twin, for a warning window (piccolo's UNSIGNED BUILD dialog,
// Andrés 2026-11-25): every face, edge and highlight keeps its lightness and
// moves to red (with at least some color, so a grey theme turns red too);
// text, shadows and the cursor stay as they are. Draw the window between
// retro_ui_set_palette(&red) and setting the palette back.
void retro_ui_danger_palette(const RetroUiPalette* base, RetroUiPalette* out);

// Inside a theme (retro_ui_push_theme): what's drawn between push and pop uses
// `palette` (a dialog in retro_ui_danger_palette's red, say), colors and
// edges alike; pop puts the palette from before back. Pair them, never nested.
void retro_ui_push_palette(const RetroUiPalette* palette);
void retro_ui_pop_palette();

// The palette everything is drawn with now.
const RetroUiPalette* retro_ui_palette();

// The HD font (hd_font_imgui.h), set once by the frontend after it loads it.
// While the palette's hd_font is on and a font is set, every place that
// pushes the pixel font gets this one instead, sampled linear (anti-aliased).
// nullptr (the file is missing): the pixel font stays, whatever the palette says.
void retro_ui_set_hd_font(RetroUiFont* font);
bool retro_ui_hd_font_active();

// --- retro_ui_color.cpp: colors and the ease-out curve ----------------------

// Colors (0xAARRGGBB, as in the palette) for ImGui and for fading. Every
// frontend and view used to keep its own copy of these.
ImVec4   retro_ui_color_vec4(uint32_t argb);    // ImGui's float color (styles, ColorEdit)
uint32_t retro_ui_color_imgui(uint32_t argb);   // ImGui's packed color (ImU32, for ImDrawList)
// The color at `alpha` (0..1) of its own alpha: fading something in or out.
uint32_t retro_ui_color_with_alpha(uint32_t argb, float alpha);
// The color with its alpha replaced: `alpha` is the top byte (0xAA000000).
uint32_t retro_ui_color_set_alpha(uint32_t argb, uint32_t alpha);
// The color at 70% brightness, same alpha (a button's lip, a pressed face).
uint32_t retro_ui_color_darker(uint32_t argb);
// Halfway between two colors, opaque.
uint32_t retro_ui_color_between(uint32_t a, uint32_t b);
// Which RetroPad face button a key is (r2a074): A east, B south, X north, Y
// west; none: a key, a shoulder, START...
enum class RetroUiFace
{
    none,
    a,
    b,
    x,
    y,
};
// Its color in the palette (a button's plain face for none).
uint32_t retro_ui_face_color(RetroUiFace face);
// Player `player`'s (0..7) in the palette: 5 to 8 are 1 to 4, lighter.
uint32_t retro_ui_player_color(uint32_t player);
// A label on `face` (a button glyph's, r2a074; white on dark, dark on light,
// r2a069): the palette's text_highlight or panel_dark, whichever reads better.
uint32_t retro_ui_color_on(uint32_t face);
// Text on `surface` (a card, a field, a header; r2a069): of the theme's
// text_highlight, text and panel_dark, the first that reads (WCAG 4.5), else
// the one that reads best. Dark themes keep their white; white themes go dark.
uint32_t retro_ui_text_on(uint32_t surface);
uint32_t retro_ui_text_on_palette(const RetroUiPalette* palette, uint32_t surface);
// A check mark on its box: the palette's control, or what reads there (as
// retro_ui_text_on) when that is too close to the box (INDIGO's lilac on light grey).
uint32_t retro_ui_check_on(uint32_t box);
uint32_t retro_ui_check_on_palette(const RetroUiPalette* palette, uint32_t box);
// The ring of a held action on `face`: the accent (the palette's check), or
// what reads there when that is too close to it, as a check mark.
uint32_t retro_ui_ring_on(uint32_t face);
uint32_t retro_ui_ring_on_palette(const RetroUiPalette* palette, uint32_t face);
// A menu item that can't be picked: halfway from the text to the menu's face.
// text_disabled is also the windows' secondary text, for reading, and in some
// themes (INDIGO) it's nearly the text's own color (Andrés, 2026-12-30).
uint32_t retro_ui_menu_disabled_on_palette(const RetroUiPalette* palette);
// A button's text: at rest the idle face's own (when the theme has an idle
// face), `pressed` the button's.
uint32_t retro_ui_rest_text(const RetroUiPalette* palette, bool pressed);
// Whether `text` reads on `surface` (WCAG 4.5, as retro_ui_text_on).
bool retro_ui_color_reads_on(uint32_t text, uint32_t surface);
// The chosen tab's color: the title bar's, or a chosen list row's in a theme
// whose title bar looks like the other tabs (`bar_dark`): in BLACK both were
// the same color (Andrés, 2026-12-29).
uint32_t retro_ui_chosen_tab_color(const RetroUiPalette* palette);
// Every widget's own backdrop over the game (Andrés, r2a073): the theme's
// title-bar color (bar_face) at 80 %.
uint32_t retro_ui_widget_backdrop();
// The sidebar's (the side panel and its levels): the same color, opaque (Andrés, 2026-12-21).
uint32_t retro_ui_panel_backdrop();
// A widget's cards over the game (PORT MANAGER's; Andrés, 2026-12-14: the
// SCREEN MANAGER strip's too): their face at this alpha, the lit one opaquer.
constexpr uint32_t RETRO_UI_CARD_ALPHA = 0xB0000000u;
constexpr uint32_t RETRO_UI_LIT_ALPHA  = 0xD8000000u;

// An animation's progress, eased out (fast, then settling: a cubic): 0 at
// `started_ms`, 1 once `duration_ms` passed (and 1 when now_ms is before
// started_ms or duration_ms is 0, so a missed start never hides anything).
// For things that slide or fade in: QUICK MENU, HUD boxes, the DEVICES board.
float retro_ui_ease_out(uint64_t now_ms, uint64_t started_ms, uint64_t duration_ms);

// --- retro_ui_screen.cpp: scale, page mode, PAGE LEFT / RIGHT ---------------

// The scale for a window: the biggest whole block that leaves at least
// 640 x 360 retro pixels, at least 1 (3 on a 1920 x 1080 window). An upright
// window needs 360 x 640 instead (3 on a 1080 x 2340 phone, either way up).
int32_t retro_ui_scale_for_window(float window_width, float window_height);

// UI SIZE: the automatic scale (retro_ui_scale_for_window) moved by `offset`
// whole steps, never below 1 (offset -1 on a 640 x 360 window stays 1).
int32_t retro_ui_scale_with_offset(int32_t automatic, int32_t offset);

// The window changed size (a phone turned on its side): every window that's
// up goes back to the middle. Most windows are centered only when they
// appear, so after a turn they'd keep the old middle, half off the screen.
// Call between NewFrame and the first window. Windows placed every frame
// (menu bar, slide-outs) are placed again by their own code anyway.
void retro_ui_center_windows(void);

// Page mode (a phone, piccolo's PICCOLO_MOBILE or --mobile): every window
// drawn with retro_ui_window_begin fills the whole screen, like piccoletto's
// pages. Its title bar becomes a header: a back arrow at the left (what the
// X does: the window closes) and the title after it; no edge, no shadow,
// not movable. Upright, rows (retro_ui_row_begin) put their label above the
// control instead of in a column beside it, so the controls get the whole
// width; sideways they keep the desktop's label column.
// The windows' own code doesn't change: the same widgets, laid out for a
// touch screen. Off by default; set before the frame's first window. (One
// switch for the whole UI, kept here like the palette: ImGui's widgets
// carry no context of ours.)
void retro_ui_set_page_mode(bool on);
bool retro_ui_page_mode();
// The device is a console (a TV...), not a phone: its full screen windows have no
// background behind the title (Andrés, 2026-12-02). Set once at the start: it's
// the device, never what was used last. Off by default.
void retro_ui_set_console(bool on);
bool retro_ui_console();
// The button guide's line, retro pixels tall (0: not shown; two lines on a
// screen held upright when one doesn't fit). The guide sets it as it draws
// (the frame after, others read it): full-screen widgets and PORT MANAGER's
// board leave that room at the bottom.
void  retro_ui_set_guide_height(float retro_pixels);
float retro_ui_guide_height();
// Window pixels kept free at the bottom of the screen for the button guide's
// line: full screen windows and the touch UI (touch_ui_height) end above it.
// 0 (the default): none. Set before the frame's first window.
void retro_ui_set_bottom_reserved(float pixels);
float retro_ui_bottom_reserved();
// The help line's floor, window pixels: every help line (a window's help bar,
// the bottom sheet's) ends here, on a row of its own above the button guide's
// line, never sharing it or drawn over it, at any screen size (Andrés,
// 2026-12-16). The screen's height less the larger of what's kept free at the
// bottom (retro_ui_bottom_reserved) and the guide's line (retro_ui_guide_height,
// `block` window pixels per retro pixel). No guide and nothing kept: the screen's bottom.
float retro_ui_help_floor_for(float screen_height, float bottom_reserved, float guide_height, float block);
float retro_ui_help_floor(float block);   // this frame's, for ImGui's screen
// A window `height` tall at `top`: its top, moved up only as far as it takes
// to end at `floor` (never above the screen's top).
float retro_ui_keep_above(float top, float height, float floor);
// Page mode on a screen taller than wide: panes that sit side by side on the
// desktop go one above the other (rows already stack by themselves).
bool retro_ui_page_upright();

// Tabs by PAGE LEFT / PAGE RIGHT (L / R on a gamepad, Page Up / Page Down on
// the keyboard): the frontend hands this frame's request (-1, +1 or 0), and each
// tab bar asks for the tab to select now. Only the focused window acts on
// it; the request is used once. Returns the index or -1.
void retro_ui_set_page_request(int delta);
int  retro_ui_tab_switch(int current, int count);

// --- retro_ui_menu_bar.cpp: the menu bar ----------------

// A menu on the bar: its title and its items. Picking an item makes the bar
// return that item's id (the frontend's own action numbers, >= 0); an item
// whose id is RETRO_UI_MENU_SEPARATOR is a line between items; one not
// `enabled` is greyed out and can't be picked (it shows where it is: CLOSE
// GAME while no game runs). A menu with no items shows `empty_label`
// (disabled) instead, if it has one.
constexpr int32_t RETRO_UI_MENU_NONE = -1;        // nothing picked
constexpr int32_t RETRO_UI_MENU_SEPARATOR = -2;

// Something drawn, for who points at it (a tour's arrow): window pixels.
struct RetroUiSpot
{
    bool  found = false;   // it was drawn this frame
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
};

struct RetroUiMenuItem
{
    const char* label;
    int32_t     id;
    bool        enabled = true;
    int32_t     submenu = 0;   // opens menus[submenu] (its id isn't picked); 0 = a plain item
};

struct RetroUiMenu
{
    const char*            label;
    const RetroUiMenuItem* items;
    int32_t                item_count;
    const char*            empty_label;   // nullptr = nothing when empty
};

// The menu bar at the top of the window. Call between ImGui::NewFrame() and
// rendering. Returns the id of the item picked this frame, or
// RETRO_UI_MENU_NONE. `open_menu`: open menus[open_menu] now, with the
// keyboard / gamepad focus on its first item (to start navigating without a
// mouse); RETRO_UI_MENU_NONE: nothing to open. `menus` may hold more than the bar's `menu_count`: the ones items
// open (RetroUiMenuItem::submenu), at any depth. `spot` (may be nullptr): where
// the item with `spot_id` is, if its menu is open.
int32_t retro_ui_menu_bar(RetroUiFont* pixel_font, int32_t scale, const RetroUiMenu* menus, int32_t menu_count,
                          int32_t open_menu, int32_t spot_id, RetroUiSpot* spot);

// The menu bar's height in window pixels at `scale` (what's below it is the
// screen's free area).
float retro_ui_menu_bar_height(int32_t scale);

// --- retro_ui_layer.cpp: layers over the game -------------------------------

// Drawing over the game without widgets (the ports' tabs, DEVICES): a
// full-screen layer that takes no input, with the pixel font at `scale`.
// `front`: above every window; otherwise behind them all (like the status
// line). Shapes and text in window pixels, colors ARGB (alpha used). A line
// of text is 7 retro pixels: the glyphs start one below `y`. Pair begin / end
// and clip / unclip.
void  retro_ui_begin_layer(const char* id, RetroUiFont* pixel_font, int32_t scale, bool front);
void  retro_ui_end_layer();
void  retro_ui_layer_rect(float x, float y, float width, float height, uint32_t argb);
// The same for what is a button, a card or a chip: corners rounded by the
// palette's corner_radius (square when it is 0). The lipped one is a face
// with a darker band `lip` pixels tall at the bottom. The outline is drawn
// inside the rectangle, `thickness` pixels thick. Backdrops, bars and title
// bars use retro_ui_layer_rect and stay square.
void  retro_ui_layer_face(float x, float y, float width, float height, uint32_t argb);
void  retro_ui_layer_lipped_face(float x, float y, float width, float height, float lip, uint32_t face, uint32_t lip_color);
void  retro_ui_layer_outline(float x, float y, float width, float height, float thickness, uint32_t argb);
bool  retro_ui_rounded();   // the palette's corner_radius is above 0
void  retro_ui_layer_text(float x, float y, const char* text, uint32_t argb);
float retro_ui_layer_text_width(const char* text);
// `text` cut to `width` with an ellipsis, whole characters at a time, in `out`; as it is when it fits.
void  retro_ui_layer_text_fit(const char* text, float width, char* out, size_t out_size);
// A texture (the GUI's handle, e.g. VideoTexture::ui_texture) stretched over the
// rectangle; [0, u_max] x [0, v_max] of it is drawn, tinted by `argb`
// (0xFFFFFFFF: as it is).
void  retro_ui_layer_image(uint64_t texture, float x, float y, float width, float height, float u_max, float v_max,
                           uint32_t argb);
void  retro_ui_layer_clip(float x, float y, float width, float height);
void  retro_ui_layer_clip_screen();   // no clip but the screen's, past the window's own edges too
void  retro_ui_layer_unclip();

// The button guide and what's drawn over it (Andrés, 2026-12-05). The guide is
// a front layer drawn last, so it covers every window: full widgets (the
// remapper, a page) stay under it and leave it room at the bottom
// (retro_ui_bottom_reserved). Temporary popups go over it: every open ImGui
// popup (a choice's list, a combo, a confirmation, a page's modal) and the
// layers marked with retro_ui_layer_is_popup (the ports' board).
// retro_ui_layer_is_popup: inside a layer (between begin and end), this frame.
// retro_ui_raise_popups: once a frame, after the guide's layer.
void  retro_ui_layer_is_popup();
void  retro_ui_raise_popups();

// --- retro_ui_window.cpp: the theme around windows and a window's frame -----

// The retro look for any window and widget between push and pop: palette,
// pixel font at `scale`, square corners, spacing in retro pixels. Pair them.
void retro_ui_push_theme(RetroUiFont* pixel_font, int32_t scale);
void retro_ui_pop_theme();

// Call right after ImGui::Begin() of a themed window: a light edge on all four sides and
// nearest-filtered text for that window. Call retro_ui_end_window() before End().
void retro_ui_begin_window(int32_t scale);

// The close button in the title bar, drawn with the pixel font's X instead of
// ImGui's line-drawn one. Begin() the window WITHOUT ImGui's (p_open =
// nullptr) and call this right after retro_ui_begin_window(). True when clicked.
bool retro_ui_close_button();
void retro_ui_end_window();

// --- retro_ui_widgets.cpp: themed widgets -----------------------------------

// ImGui::Button, raised (the palette's button colors and edges) with its
// label drawn shadowed (with the palette's shadows). Same return value. Use
// inside the theme. _sized: a given size (0 = fit the label, like ImGui).
bool retro_ui_button(const char* label);
bool retro_ui_button_sized(const char* label, float width, float height);
bool retro_ui_grey_button_sized(const char* label, float width, float height);      // drawn greyed (a disabled one of a page's modal)
bool retro_ui_primary_button_sized(const char* label, float width, float height);   // in the highlight color

// Items: the side panel's look in a window (the desktop's QUICK MENU window,
// whose sections hold what the panel's pages hold). Between begin and end,
// items are as far apart as the panel's (SIDE_PANEL_GAP, both ways); an item
// is a button as tall as the panel's (SIDE_PANEL_ROW) with its label at the
// left (SIDE_PANEL_TEXT_INSET in), `width` across (0: the rest of the line);
// `primary`: in the highlight color (RESUME). Greyed inside
// retro_ui_begin_disabled. A held one's label carries its ring
// (retro_ui_hold_label). The separator is the panel's line between groups.
void  retro_ui_begin_items();
void  retro_ui_end_items();
bool  retro_ui_item_button(const char* label, float width, bool primary);
void  retro_ui_item_separator();
float retro_ui_item_height();   // an item's height
float retro_ui_item_step();     // ...and the gap under it (between begin and end): rows of items are this far apart

// A countdown (e.g. "REVERT (12)" until it acts by itself): the seconds left
// of `total_ms` started at `started_ms`, rounded up; all of them while
// now_ms is before started_ms (the clock went back: nothing acts yet, as
// shader_check_view's auto-REVERT doesn't, so the label doesn't say 0).
int retro_ui_seconds_left(uint64_t now_ms, uint64_t started_ms, uint64_t total_ms);

// A button whose label counts down: `format` has one %d for the seconds (a
// translation as a printf format: frontends-common's localization refuses
// one whose conversions differ from the English text's). Its
// id stays the same while the number changes, so a click on it isn't lost
// when the second ticks.
bool retro_ui_countdown_button(const char* format, int seconds, const char* id);

// A choice among a few values as a row of buttons (not a combo): the chosen
// one stays pressed in (sunken, the highlight color, its label down a pixel),
// the others raised. True when another one was clicked (*current changed).
// The buttons share `width` equally whatever their labels (0: the width left
// on the line), as far apart as a row of equal buttons (retro_ui_equal_buttons),
// so their edges line up with the rows around.
bool retro_ui_choice_buttons_equal(const char* id, const char* const* labels, uint32_t count, uint32_t* current,
                                   float width);
// The same, each button with a help of its own (shown while it's greyed out
// too: it says why); one that isn't `enabled` can't be chosen.
struct RetroUiChoiceButton
{
    const char* label   = nullptr;
    bool        enabled = true;
    const char* help    = nullptr;   // nullptr: none
};
bool retro_ui_choice_buttons_help(const char* id, const RetroUiChoiceButton* buttons, uint32_t count, uint32_t* current,
                                  float width);

// ImGui::Checkbox with the pixel font's check mark instead of ImGui's
// line-drawn one. Same return value. Use inside the theme.
bool retro_ui_checkbox(const char* label, bool* value);

// A scrolling list in a field-colored box (BeginChild / EndChild): sunken
// in a theme whose buttons have a raised edge, no edge in a flat theme.
// retro_ui_end_list() always goes with retro_ui_begin_list().
bool retro_ui_begin_list(const char* id, float width, float height);   // 0 = the space left
void retro_ui_end_list();
// The next list shows from its first item, wherever it was scrolled to (its items are others now).
void retro_ui_next_list_from_top();

// The raised edge of a button around the last item (e.g. a color swatch),
// in a theme whose buttons have one; nothing in a flat theme.
void retro_ui_raised_item_edge();

// ImGui::CollapsingHeader with the pixel font's arrows (right = closed, down
// = open) instead of ImGui's line-drawn triangle. Same return value. Use
// inside the theme.
bool retro_ui_collapsing_header(const char* label, int flags);

// ImGui::BeginCombo with the pixel font's down arrow instead of ImGui's own
// triangle. Same return value and EndCombo() rule. Use inside the theme.
bool retro_ui_begin_combo(const char* label, const char* preview);
bool retro_ui_combo_field(const char* label, const char* preview, float width);   // its field alone: true when pressed

// Tooltips that wrap at about RETRO_UI_TOOLTIP_CHARACTERS characters
// instead of running in one line past the window. Use inside the theme.
// retro_ui_item_tooltip: when the last item is hovered (ImGui::SetItemTooltip);
// retro_ui_tooltip: now (ImGui::SetTooltip, the caller checked hovering).
//
// The help bar (retro_ui_help_bar.cpp): while `on` (a gamepad or the keyboard
// drives the UI) the focused item's help shows at the bottom of its window,
// edge to edge and one text size smaller (never under 2x), in place of the
// tooltip; the window is two lines taller. A greyed item can take the focus
// then: its bar says why. Every frame, before the windows; off by default.
void retro_ui_set_help_bar(bool on);
bool retro_ui_help_bar_on();   // keys or a gamepad drive the UI now
// UI HELP SIZE: the help bars (this one, the side panel's, TouchText::help)
// and the button guide, whole steps from the UI's scale (-1 at first).
void retro_ui_set_help_size_offset(int32_t offset);
int32_t retro_ui_help_scale(int32_t scale);   // the help's scale for a UI scale (the button guide's too)
constexpr float RETRO_UI_TOOLTIP_CHARACTERS = 40.0f;
void retro_ui_item_tooltip(const char* text);
void retro_ui_named_item_tooltip(const char* name, const char* text);   // the help bar shows "NAME: text"
void retro_ui_tooltip(const char* text);

// Text inside a field (InputText, InputInt...) in the palette's field color.
void retro_ui_push_field_text();
void retro_ui_pop_field_text();

// ImGui::SeparatorText in the palette's section color.
void retro_ui_separator_text(const char* label);

// Text that must stand out (the row being bound): the section title color
// (yellow in ZSNES), or the highlight color where that is the text color.
uint32_t retro_ui_section_color();   // ARGB, as retro_ui_push_section_text's
void retro_ui_push_section_text();
void retro_ui_pop_section_text();

// --- retro_ui_frame_end.cpp: what a frame draws after its windows -----------

// Every window's vertical scroll bar in the theme's style (a sunken track,
// a raised grip), drawn over ImGui's. Call once a frame after all windows,
// before the frame is drawn.
void retro_ui_scrollbars(int32_t scale);

// The theme's mouse cursor, when the palette has one: hides the system's and
// draws ours at the mouse. Call once per frame, after the UI; `visible`: the
// UI is up (while a game plays without it, the theme cursor isn't drawn).
void retro_ui_cursor(int32_t scale, bool visible);

// A player's mouse over the game: the same arrow in `color`, its tip at x, y
// (screen pixels). It hides the system's cursor this frame. One call each,
// after the UI.
void retro_ui_player_cursor(int32_t scale, float x, float y, uint32_t color);

// With the palette's shadows: a drop shadow under every letter ImGui will
// draw, `scale` pixels down and right, in the text shadow color. For
// debug_ui_set_draw_data_hook(), between finishing the frame and drawing it.
// Apps call retro_ui_start_text_shadows() instead of hooking it themselves.
struct ImDrawData;
void retro_ui_text_shadows(ImDrawData* draw_data, int32_t scale);

// Draws the palette's text shadows on every frame from now on (registers
// retro_ui_text_shadows as debug_ui's draw-data hook), so no app forgets them
// (a theme with `.shadows`, ZSNES, has none without it). Once, after
// app_shell_create. The shadows are retro_ui_set_text_shadow_scale's pixels
// down and right (1 until it is called).
void retro_ui_start_text_shadows();

// The UI's scale (window pixels per retro pixel) the text shadows follow.
// When it changes (the window resized, a phone turned).
void retro_ui_set_text_shadow_scale(int32_t scale);
