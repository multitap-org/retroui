#pragma once

// Controls drawn inside a window, and the row they sit in, with no ImGui in
// their signatures: plain ids, labels, values and flags. A frontend's windows
// draw with these and leave the layout (widths, spacing, alignment, IDs,
// greying out) to retroui. Another GUI toolkit would reimplement these
// (retro_ui_controls_*.cpp). Use inside the theme (retro_ui_push_theme).
//
// The declarations are in the order of the files that define them, each section
// named by its file: retro_ui_controls_fields.cpp, _choice.cpp, _lists.cpp, _buttons.cpp,
// _windows.cpp, _layout.cpp and _canvas.cpp.
//
// A row:
//
//   M LABEL           [ control                         ] [END]
//
//   M      the override boxes: a square per layer (core, folder, game), filled
//          while it holds a value (or one glyph, `marker`), with tooltips. Its
//          space is kept when there's none, so rows line up.
//   LABEL  in a column `label_width` wide, so the controls line up.
//   END    a button at the right edge (e.g. RESET). The controls leave room
//          for it when the row has one, shown or hidden.
//
// Ids are separate from labels: a label can change (the language) and the
// control stays the same one.
//
// On a page (page mode: a phone, a console, a TV) a row is a card instead
// (Andrés, 2026-12-20, one panel version 2), one shape for every row:
//
//   LABEL
//   [ control, the card's whole width                       ] [END]
//   ■ □ □                                             ↺ RESET
//
// The bottom row only on a row with the override boxes: a square per layer,
// filled with its color while the layer holds a value (a tap clears it, as a
// click on a box), and the row's end button, its RESET. A row without boxes
// keeps its end button at the end of the control's line. On a phone the
// first tap picks the card (outlined, its help in the help bar), the next
// acts in it.

#include <cstddef>
#include <cstdint>

#include "ui_icons.h"

struct ImGuiInputTextCallbackData;   // (imgui.h: retro_ui_max_characters_callback)

// --- retro_ui_controls_fields.cpp: a row and the controls that fill it ------

struct RetroUiRow
{
    const char* id            = nullptr;   // unique among the window's rows
    bool        marker_column = false;     // the marker's space (the boxes' too) without boxes
    const char* marker        = nullptr;   // nullptr: none
    uint32_t    marker_color  = 0;         // 0xAARRGGBB
    const char* marker_help   = nullptr;
    // Or the override boxes (Andrés, 2026-12-17; squares everywhere 2026-12-22):
    // three small squares, one per layer (core, folder, game), each filled with
    // its color (the palette's override_*) while that layer holds a value, else only outlined in it.
    // The marker column is always their width; a row without boxes (one no
    // scope overrides) has none, at the left (Andres, 2026-12-17).
    bool        marker_boxes          = false;
    bool        box_set[3]            = {};   // that layer holds a value: its square filled
    const char* box_help[3]           = {};
    const char* label         = nullptr;   // nullptr: none (a checkbox carries its own)
    const char* help          = nullptr;   // the label's tooltip; nullptr: none
    const char* label_note    = nullptr;   // dim after the label, "LABEL · NOTE" (what runs now); nullptr: none
    float       label_width   = 0.0f;      // the label column; 0: the control follows the label
    bool        clip_label    = false;     // a label wider than its column is cut there, not
                                           // drawn under the control (give the whole one in `help`)
    bool        enabled       = true;      // false: greyed out, `disabled_help` as the tooltip
    const char* disabled_help = nullptr;
    const char* end_button    = nullptr;   // nullptr: none, and no room kept
    bool        end_button_hidden = false; // drawn greyed out, not pressable: the controls
                                           // keep their width and every row ends at the edge
    bool        end_button_blank = false;  // ...or not drawn at all while hidden, its room kept
    const char* end_button_help = nullptr;
    float       end_button_hold = 0.0f;    // seconds: held this long it's another action
                                           // (retro_ui_row_end_held), with the hold's ring; 0: none
};

// The row starts: marker, label, then the controls follow on the same line.
void retro_ui_row_begin(const RetroUiRow* row);
// The room the marker column takes before a label (the boxes and the space
// after them): a row without it adds this to its label_width, so that its
// controls start where those of the rows with boxes do.
float retro_ui_marker_column_width();
// The override box (0 core, 1 folder, 2 game) a click on the row just begun asked to clear, once; -1: none.
int retro_ui_row_box_clicked();
// After its end: the keys' focus was on something in it.
bool retro_ui_row_focused();
// Rows one retro pixel apart, so that more of them are seen.
void retro_ui_push_close_rows();
void retro_ui_pop_close_rows();
// Rows in a narrow column: each control under its label, as on an upright page.
void retro_ui_set_rows_stacked(bool on);

// A card of a list (CORE MANAGER's, one per core): what is drawn between these
// sits on a face of its own (the panel's color), as wide as the list and as
// tall as its contents. `focused`: the keys' focus is on one of its buttons:
// the card is outlined, and the list shows all of it. No rows
// (retro_ui_row_begin) inside: on a page they are cards themselves.
void retro_ui_begin_card();
void retro_ui_end_card(bool focused);

// The row ends: the end button, when it has one, isn't hidden and the row is
// enabled. True when it was pressed.
bool retro_ui_row_end(const RetroUiRow* row);
// After retro_ui_row_end: its end button was held its end_button_hold (once a
// hold; letting go of it after that isn't a press).
bool retro_ui_row_end_held();

// The next control leaves room after it for a button with this label (drawn
// with retro_ui_row_button). Inside or outside a row.
void retro_ui_reserve_button(const char* label);

// A button right after the last control, on the same line.
bool retro_ui_row_button(const char* id, const char* label);

// Controls. Each fills the width left on its line (less the end button's
// room inside a row, and a reserved button's). True when the value changed.

// The next control is `width` wide instead (a field sized for what it holds).
void retro_ui_next_width(float width);

bool retro_ui_check(const char* id, const char* label, bool* value);
// A setting that is on or off, for a finger or a pad: `label` at the left and a
// switch at the right end of the line; a press anywhere on the line flips it.
bool retro_ui_switch(const char* id, const char* label, bool* value);
bool retro_ui_number_field(const char* id, int32_t* value, int32_t step);
// The same, `fast_step` at a time while Ctrl is held on its - / + buttons
// (retro_ui_number_field's is 8).
bool retro_ui_number_field_steps(const char* id, int32_t* value, int32_t step, int32_t fast_step);
// The same, the number shown with its unit (`format` e.g. "%d MIN").
bool retro_ui_number_field_unit(const char* id, int32_t* value, int32_t step, const char* format);
// A number with a fraction, as the whole numbers' field: - and + move it by
// `step` (a page's ◀ ▶), what's typed is rounded to `step` and kept between
// `min` and `max`; `format` e.g. "%.1f S". Numbers are fields, not sliders
// (Andrés, 2026-12-20).
bool retro_ui_real_field(const char* id, float* value, float min, float max, float step, const char* format);
// The width of a number field that shows up to `widest` (e.g. "9999"), its
// - and + buttons included: a field sized for what it holds (retro_ui_next_width).
float retro_ui_number_field_width(const char* widest);
bool retro_ui_slider(const char* id, float* value, float min, float max, const char* format);
// ... by steps from `min`: the keys move it one step each. `text`: its value, written.
bool retro_ui_slider_steps(const char* id, float* value, float min, float max, float step, const char* text);
// The same for whole numbers (`format` e.g. "%d%%").
bool retro_ui_slider_int(const char* id, int32_t* value, int32_t min, int32_t max, const char* format);

// A swatch (a click opens a color picker) and the value as #RRGGBB.
bool retro_ui_color_field(const char* id, uint32_t* argb);

// A text field showing `value` (or `hint` while empty). True once, when an
// edit ends; the new text is then in `edited`.
bool retro_ui_text_field(const char* id, const char* hint, const char* value, char* edited, size_t edited_size);
// The same keeping at most `max_characters` UTF-8 characters (0: as many as
// `edited` holds): what is typed or pasted past them is cut. A value already
// longer is shown whole until it is edited.
bool retro_ui_text_field_max(const char* id, const char* hint, const char* value, char* edited, size_t edited_size,
                             uint32_t max_characters);

// For a frontend's own ImGui text field: ImGuiInputTextFlags_CallbackEdit's
// callback that cuts the text to *(const uint32_t*)UserData UTF-8 characters
// (the same rule as max_characters above).
int retro_ui_max_characters_callback(ImGuiInputTextCallbackData* data);

// A text field that edits `buffer` in place (the caller keeps the text while
// it's typed). True when Enter was pressed in it (the caller acts on the text:
// OK). Lengths are counted in UTF-8 characters, not bytes, as a core asking
// for text counts them.
struct RetroUiEditField
{
    bool     digits_only    = false;   // only 0-9 can be typed (a number)
    bool     decimal        = false;   // 0-9 and . + - * / can be typed (a number, the way the
                                       // pairing code fields always took it)
    uint32_t max_characters = 0;       // 0: as many as `buffer` holds
    bool     focus          = false;   // the keyboard focus goes to it now (typing starts at once)
    bool     read_only      = false;   // shown (selected, scrolled) but not edited: a link to copy
    bool     uppercase      = false;   // letters typed come out in capitals (a name the pixel font shows so)
    const char* hint        = nullptr; // shown dimmed while it's empty; nullptr: none
};
bool retro_ui_edit_field(const char* id, char* buffer, size_t buffer_size, const RetroUiEditField* field);

// A code of digits (a pairing code) in boxes that split the line's width
// equally, one group of digits each, in a font one size bigger than the
// window's: the same look whether it's shown or typed. Digits still missing
// show as "_".
//
//   [  482  ]  [  193  ]  [  _ _ _  ]
//
// `editable`: typed into (digits only, `groups` x `group_digits` at most;
// the box the next digit goes in is edged while it has the keyboard; typing
// always goes at the end, the caret can't be moved), and true when Enter was
// pressed in it. Shown only: never true.
struct RetroUiCodeBoxes
{
    uint32_t groups       = 3;
    uint32_t group_digits = 3;
    bool     editable     = false;
    bool     focus        = false;   // editable: the keyboard focus goes to it now
};
bool retro_ui_code_boxes(const char* id, char* digits, size_t digits_size, const RetroUiCodeBoxes* boxes);
// The boxes' height (a panel of fixed height leaves room for them).
float retro_ui_code_boxes_height();

// A read-only field showing `value` (or `hint` while empty) and "..." after
// it. True when either was clicked (the caller opens a picker).
bool retro_ui_picker_field(const char* id, const char* hint, const char* value, const char* help);

// A list to pick one from (on a page, its list is a page of its own in the
// page's place, with ◀ back: retro_ui_controls_choice.cpp, begin_page_choice):
//   if (retro_ui_begin_choice("id", preview)) {
//       for each item: if (retro_ui_choice_item(i, label, i == current)) picked = i;
//       retro_ui_end_choice();
//   }
// retro_ui_choice_item is true when that item was picked.
bool retro_ui_begin_choice(const char* id, const char* preview);
bool retro_ui_choice_item(uint32_t index, const char* label, bool selected);
// On a page (page mode) the next retro_ui_begin_choice is drawn ◀ value ▶: a tap
// on an arrow, or LEFT / RIGHT with the focus on it, moves one value; a press
// on the value still opens its list. `less` / `more`: there is one on that side
// (else its arrow is greyed). Nothing changes on a desktop's window.
void retro_ui_next_choice_arrows(bool less, bool more);
// After retro_ui_begin_choice (true or false): -1 or 1 when an arrow moved it, once.
int32_t retro_ui_choice_step();
// The same, also true when the item already selected is picked again (it
// does something then: a shared folder picked again goes back to its top).
bool retro_ui_choice_item_repick(uint32_t index, const char* label, bool selected);
void retro_ui_end_choice();
// The next choice item shows these colors before its name (ARGB, at most
// RETRO_UI_SWATCHES; a theme's from retro_ui_palette_swatches), in a combo and
// in a page's list alike, sized in retro pixels.
void retro_ui_next_choice_swatches(const uint32_t* colors, uint32_t count);
// The next choice item shows an activity LED before its name (a port LED's
// look: port_indicators.h), lit while its device is used (Andrés,
// 2026-12-15: which mouse is which).
void retro_ui_next_choice_led(bool lit);
// The next choice item has this icon before its name (kept until it's drawn),
// 16 retro pixels a side; nullptr: its room only.
void retro_ui_next_choice_picture(const UiIconPicture* picture);
// Inside a choice: its list opened this frame (read what it lists afresh).
bool retro_ui_choice_opened();
// The next choice opens its list now, as if its field were pressed (MENU >
// DEBUG shows a page's choice page so).
void retro_ui_next_choice_open();

// --- retro_ui_controls_lists.cpp: list rows, clipped lists, tables ----------

// `text` copied into `out` (cut to `out_size`, always ends in '\0') with a
// space put between every two '#' in a row, so ImGui does not read "##" as an
// id marker and hide the rest. The list-style rows (retro_ui_choice_item*,
// retro_ui_list_item*, retro_ui_table_row) call it on their label: it is
// shown text there, whatever the caller got it from. The ids stay the row
// index / "###item", so they do not change.
void retro_ui_shown_text(const char* text, char* out, size_t out_size);

// An item of a list (retro_ui_begin_list): `label`, highlighted while
// `selected`, and `note` (nullptr: none) dimmed at the list's right end (e.g.
// PAIRED). True when it was clicked or activated, selected or not.
bool retro_ui_list_item(uint32_t index, const char* label, bool selected, const char* note);

// The same (no note), telling a double click apart: `twice` on its second
// click (it opens or loads the item; the first one was `once`).
enum class RetroUiClick
{
    none,
    once,   // clicked or activated
    twice,  // double-clicked
};
RetroUiClick retro_ui_list_item_click(uint32_t index, const char* label, bool selected);

// An item with `detail` against the right edge of the list's contents (a
// file's size or date; it moves left of a scroll bar), in the item's color.
// `dim`: both greyed out (the item can still be picked). True when clicked
// or activated, selected or not.
bool retro_ui_list_item_detail(uint32_t index, const char* label, bool selected, const char* detail, bool dim);
// The same `height` window pixels tall (a phone's or a TV's list: a finger's
// size, read from the couch), its label and `detail` (nullptr: none) in the
// row's middle.
bool retro_ui_list_item_tall(uint32_t index, const char* label, bool selected, const char* detail, bool dim,
                             float height);

// The height of a list (retro_ui_begin_list) for `rows` rows of controls,
// its padding included.
float retro_ui_list_height(uint32_t rows);

// A long list (thousands of files) where only the items in view are drawn;
// keyboard / gamepad navigation still reaches all of them:
//   retro_ui_begin_clipped(count);
//   while (retro_ui_clipped_step(&first, &end)) { draw items first..end-1 }
// One at a time (not nested); the steps end it.
void retro_ui_begin_clipped(uint32_t count);
bool retro_ui_clipped_step(uint32_t* first, uint32_t* end);

// A table with a row of headers, e.g. in a list (retro_ui_begin_list):
//   if (retro_ui_begin_table("id", columns, count, padding)) {
//       for each row: if (retro_ui_table_row(i, first, i == selected)) selected = i;
//                     retro_ui_table_cell(second); ...
//       retro_ui_end_table();
//   }
// `cell_padding`: the room on each side of a cell's text, across (a gap
// between columns, so a long text doesn't run into the next one).
struct RetroUiColumn
{
    const char* label = nullptr;   // its header
    float       width = 0.0f;      // 0: what the other columns leave
};
bool retro_ui_begin_table(const char* id, const RetroUiColumn* columns, uint32_t count, float cell_padding);
// A row starts: its first cell is `label`, selectable across the whole row.
// True when clicked or activated, selected or not.
bool retro_ui_table_row(uint32_t index, const char* label, bool selected);
// The row's next cell.
void retro_ui_table_cell(const char* text);
// The same for anything else (ping bars and a text beside them): what is drawn next goes in it.
void retro_ui_table_next_cell();
void retro_ui_end_table();
// A table in parts, each under a title of its own: the headers once, then a
// table without them per part. With the same columns and width they line up.
void retro_ui_table_headers(const char* id, const RetroUiColumn* columns, uint32_t count, float cell_padding);
bool retro_ui_begin_table_part(const char* id, const RetroUiColumn* columns, uint32_t count, float cell_padding);

// --- retro_ui_controls_buttons.cpp: buttons outside a row, tiles ------------

// A button where the cursor is, its id kept while its label changes (the
// language): focus and keyboard navigation stay on it.
bool retro_ui_id_button(const char* id, const char* label);

// A square button as tall as a control with a triangle pointing up (or
// down): moves an item along a list.
bool retro_ui_move_button(const char* id, bool up);

// Buttons at the right end of a line, in order. `same_line`: on the line of
// the last item (e.g. after a check box); otherwise on a line of their own.
// Returns the index of the one pressed, or -1.
struct RetroUiEndButton
{
    const char* id      = nullptr;
    const char* label   = nullptr;
    bool        shown   = true;    // false: not drawn, and no room kept
    bool        enabled = true;    // false: greyed out
};
int32_t retro_ui_end_buttons(const RetroUiEndButton* buttons, uint32_t count, bool same_line);

// Buttons sharing the width of a line equally, whatever their labels: a row
// of `count` columns `width` wide (0: the width left on the line), the
// spacing between them included, so rows of different counts over the same
// width line up at both ends (QUICK MENU's actions, four a row, and SAVE /
// LOAD / GAME DVR, three). Returns the index of the one pressed, or -1.
struct RetroUiRowButton
{
    const char* id      = nullptr;   // stable while the label changes (the language)
    const char* label   = nullptr;
    bool        enabled = true;      // false: greyed out
    const char* help    = nullptr;   // its tooltip, shown also while greyed out (nullptr: none)
};
int32_t retro_ui_equal_buttons(const RetroUiRowButton* buttons, uint32_t count, float width);
// The width a row of `columns` equal buttons needs so the widest of these
// `count` labels fits in a column (the spacing between columns included).
float retro_ui_equal_buttons_width(const RetroUiRowButton* buttons, uint32_t count, uint32_t columns);
// Equal buttons over the width left, in one row while every label fits whole in
// its column (closer to its edges than usual, if need be), else in rows of half as many, down to one under the other (a
// narrow portrait phone, a longer translation). Each needs its `id`. Returns the
// index of the one pressed, or -1.
int32_t retro_ui_fitting_buttons(const RetroUiRowButton* buttons, uint32_t count);

// A button of a set where one is chosen (QUICK MENU's save slots): `label`
// on a `width` x `height` button. True when pressed, and while it has the
// keyboard focus: the arrows move the choice along the set.
//
// With a picture (`picture_height` > 0): a black area that tall across the
// top, the label under it. `texture` (the toolkit's texture id; 0: none,
// `empty` dimmed in the middle instead) is drawn `image_width` x
// `image_height` in the middle of that area, [0, u_max] x [0, v_max] of it,
// sampled bilinear (a thumbnail smaller than its picture).
struct RetroUiTile
{
    float    width  = 0.0f;
    float    height = 0.0f;
    uint32_t face   = 0;       // 0xAARRGGBB; 0: the theme's (another color sets it apart, e.g. a slot in use)
    bool     chosen = false;   // edged, `edge` pixels wide, in the theme's light color (over the picture)
    float    edge   = 0.0f;
    bool     focus  = false;   // the keyboard focus goes to it now (one chosen otherwise: 1-9, opening)
    // The focus on it picks it, as a click does (a grid of slots). False: only
    // a click or A (a tile that moves what's shown, RECENT GAMES' shelf).
    bool     pick_on_focus = true;

    float       picture_height = 0.0f;
    uint64_t    texture        = 0;
    float       image_width    = 0.0f;
    float       image_height   = 0.0f;
    float       u_max          = 1.0f;
    float       v_max          = 1.0f;
    const char* empty          = nullptr;   // shown without a texture (nullptr: nothing)
};
bool retro_ui_tile(const char* id, const char* label, const RetroUiTile* tile);

// --- retro_ui_controls_windows.cpp: windows, tabs, areas, modals, keys ------

// The window's frame is the theme's (light edge, pixel X); positions and sizes
// are in window pixels.

// A page drawn inside a side panel, as a level of it (a phone's SETTINGS
// pages, Andrés 2026-12-21: one panel, "todo es un solo stack"): the panel
// draws its header, strip, help bar and button guide around it
// (side_panel_host); the window is the list's place, with no title bar, no
// background and no help bar of its own. Its help is handed out for the
// panel's bar. ◀, B and Escape are the app's (its back rule), × the panel's.
constexpr size_t RETRO_UI_HOST_NAME = 128;
constexpr size_t RETRO_UI_HOST_TEXT = 512;
struct RetroUiHost
{
    bool  on = false;          // filled by the panel this frame: the window goes here
    float x = 0.0f;            // the list's place, window pixels
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
    float panel_x = 0.0f;      // the panel's left edge and its header's height above `y`: a
    float header = 0.0f;       // choice's page covers them (the strip showing through, as on a page)
    bool  take_focus = false;  // the page takes the focus this frame (RIGHT from the strip)
    // What the window hands out at its end:
    bool  focused = false;     // it has the focus
    bool  left_edge = false;   // LEFT was pressed in it and found nothing (to the strip, then)
    bool  help_why = false;    // its focused row's help (as its help bar would say it), greyed: why
    char  help_name[RETRO_UI_HOST_NAME] = {};
    char  help_text[RETRO_UI_HOST_TEXT] = {};
};

struct RetroUiWindow
{
    const char* id        = nullptr;   // stable: the window stays the same one when its title changes
    const char* title     = nullptr;   // shown in the title bar
    float       width     = 0.0f;      // 0: as wide as its contents
    float       height    = 0.0f;      // 0: as tall as its contents
    bool        centered  = false;     // kept in the middle of the screen (not movable)
    bool        centered_on_open = false;   // in the middle when it opens, movable afterwards
    float       x         = 0.0f;      // neither centered: where it first opens
    float       y         = 0.0f;
    bool        closable  = true;      // the X in the title bar
    bool        resizable = false;
    bool        focus     = false;     // given the focus every frame (a question that must be answered)
    bool        focus_on_open = false; // given the focus when it opens (keys reach it at once)
    bool        scrolls   = true;      // false: never scrolls itself, no scroll bar (its parts
                                       // that need to scroll do it in their own areas)
    bool        modal     = false;     // on a page (page mode): over the dark screen, the title's row with the X
                                       // at its right (see retro_ui_modal_buttons). Elsewhere: as any window
    bool        no_help_bar = false;   // its rows have no help: no bar, and the keys show no tooltip in its place
    bool        full_screen = false;   // a page's modal on every platform (a widget)
    float       page_left = 0.0f;      // a page: what it leaves free of the screen, window pixels
    float       page_top  = 0.0f;
    bool        page_backdrop = false; // a page: the QUICK MENU's background, the game showing through
    bool        strip     = false;     // on a page (page mode): a strip along the bottom, edge to edge and as tall
                                       // as its contents, over the game, which shows through it (every widget's backdrop).
                                       // Elsewhere: as any window
    RetroUiHost* host     = nullptr;   // drawn inside a side panel when it's on (nullptr: no)
};

// Draws the window's frame. True while its contents show; call
// retro_ui_window_end() either way. *closed is set when the X was pressed
// (may be nullptr).
bool retro_ui_window_begin(const RetroUiWindow* window, int32_t scale, bool* closed);
// The next window begun comes back: another one was shown over it, or in its
// place, and it wasn't drawn meanwhile. It keeps its place and its focus,
// instead of opening in the middle on its first entry.
void retro_ui_window_returns(bool returns);
// The thin scrollbar of a page's lists and the side panel (Andrés,
// 2026-12-21): indicator and scrollbar at once, in a column the rows leave.
constexpr float RETRO_UI_THIN_SCROLL = 2.0f;              // its width, in blocks
constexpr float RETRO_UI_THIN_SCROLL_GAP = 1.0f;          // each side of it
constexpr float RETRO_UI_THIN_SCROLL_THUMB_LEAST = 8.0f;  // the thumb's least height

// The × of a choice's page over a page in a side panel was pressed: everything
// closes, back to the game.
bool retro_ui_window_closed_all();
// The same, once: true for the frame whose × was pressed, then cleared (for
// the app, after every window was drawn).
bool retro_ui_window_take_closed_all();
void retro_ui_window_end();

// The window being drawn opened this frame (or reopened after being closed).
bool retro_ui_window_appearing();

// The glyph tabs of the side panel's strip (side_panel_glyph_tab). Window
// pixels; `block` is the window pixels in a retro pixel.
constexpr float RETRO_UI_STRIP_TAB_GAP   = 2.0f;   // retro pixels between two tabs
constexpr float RETRO_UI_STRIP_FOOT_LINE = 2.0f;   // the line above the foot's tabs
constexpr float RETRO_UI_STRIP_FOOT_PAD  = 4.0f;   // between that line and the first of them
// The tab's background: lit with a bar at its left when it's the open one
// (nothing otherwise: the strip's own shows). Before the tab's item.
void  retro_ui_glyph_tab_back(float x, float y, float width, float height, float block, bool open);
// Its glyph, centered in it. After the tab's item.
void  retro_ui_glyph_tab_glyph(float x, float y, float width, float height, float block, UiIcon glyph,
                               bool open, bool enabled);
// The foot's height for `count` tabs `tab_height` tall, retro pixels: its line, the pad under it, the tabs.
float retro_ui_strip_foot_height(float tab_height, int count);
// Its line, at the top of that height.
void  retro_ui_strip_foot_line(float x, float y, float width, float block);

// The window being drawn's place on the screen, window pixels.
void retro_ui_window_rect(float* x, float* y, float* width, float* height);

// The window being drawn, or a part of it, has the keyboard focus: keys it
// reacts to on its own (retro_ui_key_pressed) are meant for it.
bool retro_ui_window_focused();

// The window being drawn goes above every other one, now (an editor that
// must not hide under the menus). Any window: retroui's or an overlay
// (touch_ui_begin_overlay).
void retro_ui_bring_window_to_front();

// What a window adds around its contents: the padding on both sides
// (`width`), and the padding and the title bar (`height`). A window sized to
// fit something adds these.
void retro_ui_window_chrome(float* width, float* height);

// A section of a window that can be folded away: its header, a bar with an
// arrow and `label`. True while it's open (draw its contents then).
// `open_at_first`: open the first time it's drawn.
bool retro_ui_section_header(const char* id, const char* label, bool open_at_first);
// The same, open or closed as `open` says every frame (the caller decides:
// one section of several open at a time). True while it's open: false once
// its header was clicked to close it.
bool retro_ui_section_header_open(const char* id, const char* label, bool open);
// retro_ui_section_header with `side` at the bar's right end (what the section
// is about now), cut short when it doesn't fit beside the label.
bool retro_ui_section_header_side(const char* id, const char* label, const char* side, bool open_at_first);

// Tabs: a bar of tabs, one shown at a time, its contents below:
//   if (retro_ui_begin_tabs("id")) {
//       if (retro_ui_begin_tab("a", label, select_a)) { ...; retro_ui_end_tab(); }
//       ...
//       retro_ui_end_tabs();
//   }
// `select`: the tab is chosen now (PAGE LEFT / RIGHT, retro_ui_tab_switch, or
// a window opened on it); otherwise the user's click chooses. Bars can nest
// (a tab with tabs of its own). Ids stay while the labels change (the language).
// The tabs split the bar's full width equally, whatever their labels.
bool retro_ui_begin_tabs(const char* id);
void retro_ui_end_tabs();        // only when retro_ui_begin_tabs was true
bool retro_ui_begin_tab(const char* id, const char* label, bool select);   // true while it's the one shown
void retro_ui_end_tab();         // only when retro_ui_begin_tab was true

// A part of the window, `width` x `height` (0: what's left), that scrolls on
// its own when its contents are taller; no background or edge of its own (the
// window's shows through). True while its contents show; call
// retro_ui_end_scroll_area() either way.
bool retro_ui_begin_scroll_area(const char* id, float width, float height);
void retro_ui_end_scroll_area();
// The same for one part of a window that a finger scrolls: dragging up or down
// scrolls it, its sliders only follow one that went sideways first, and what
// was pressed lets go. The d-pad crosses its edges as a scroll area's.
bool retro_ui_begin_finger_area(const char* id, float width, float height);
void retro_ui_end_finger_area();
// The next finger area takes the keys' focus, on its first item.
void retro_ui_focus_finger_area_first();
// The focus a window asks for when it opens (or loses it) skips what was
// drawn so far in it: a search field on top isn't focused at first (LOAD
// GAME's FILTER, CORE and FOLDER: its list of files takes it).
void retro_ui_focus_past_here();
// The next entry takes the gamepad's focus now (a screen's shortcut to it); a text field isn't typed in.
void retro_ui_focus_next();
// The same with the field color behind it (no edge, no padding): a block of
// rows set apart from the rest of the window (the running core's options).
// Ended by retro_ui_end_scroll_area() too.
bool retro_ui_begin_scroll_field(const char* id, float width, float height);

// A question that must be answered: a modal window in the middle of the
// screen over everything, `text` wrapped, then the YES and NO buttons. Call
// it every frame; it opens while `asking` and closes once answered. Escape
// (B on a gamepad) answers NO.
enum class RetroUiAnswer
{
    none,   // not answered (yet)
    yes,
    no,
};
// A question's or a modal's usual width: this share of the screen's.
constexpr float RETRO_UI_MODAL_SHARE = 0.4f;

struct RetroUiQuestion
{
    const char* id    = nullptr;   // stable while the title changes
    const char* title = nullptr;
    const char* text  = nullptr;
    const char* yes   = nullptr;   // the buttons' labels
    const char* no    = nullptr;
    float       width = 0.0f;      // set when it opens; 0: width_share's
    float       width_share = 0.0f;   // ... a share of the screen's (RETRO_UI_MODAL_SHARE); 0 too: as wide as its contents
    bool        no_first = false;  // NO is picked (and seen to be) when it opens: a stray press changes nothing
};
RetroUiAnswer retro_ui_question(const RetroUiQuestion* question, bool asking);

// A page's modal (page mode, Andrés 2026-12-02): its screen is dark, 90%, over
// what is behind, whatever BACKGROUND TRANSPARENCY says; its answers are big
// buttons low on the screen: one under the other held upright (two in a row
// when there are more than two), in a row
// sideways (one alone keeps the width of one of two).
constexpr uint32_t RETRO_UI_MODAL_DARK_ALPHA = 0xE6000000u;
constexpr float    RETRO_UI_MODAL_BUTTON = 24.0f;   // retro pixels tall

struct RetroUiModalButton
{
    const char* id      = nullptr;   // stable while the label counts down
    const char* label   = nullptr;
    bool        enabled = true;
    bool        primary = false;     // the highlight color: the answer that comes by itself
    const char* help    = nullptr;
};

// The button pressed (its index), or -1. Last in the modal; only in page mode.
int32_t retro_ui_modal_buttons(const RetroUiModalButton* buttons, uint32_t count);
// A modal's answers, everywhere: retro_ui_modal_buttons in page mode, else
// plain buttons, two in a line. The button pressed (its index), or -1.
int32_t retro_ui_answer_buttons(const RetroUiModalButton* buttons, uint32_t count);
// The room they take at the modal's bottom (window pixels), for what goes over them.
float retro_ui_modal_buttons_height(uint32_t count);

// A modal window like the question's with contents of its own (more than
// two answers). Call it every frame; it opens while `open`, and stays open
// until retro_ui_close_modal (the caller decides when it's answered):
//   if (retro_ui_begin_modal(&modal, open)) {
//       ...; if (answered) retro_ui_close_modal();
//       retro_ui_end_modal();
//   }
// Escape isn't handled: check retro_ui_modal_escape_pressed (B on a gamepad sends it).
struct RetroUiModal
{
    const char* id    = nullptr;   // stable while the title changes
    const char* title = nullptr;
    float       width_share = 0.0f;   // the share of the screen's width, set when it opens; 0: as wide as its contents
    float       width = 0.0f;         // ... or window pixels (0: width_share's)
    float       height = 0.0f;     // set when it opens; 0: as tall as its contents (one size for
                                   // contents that come and go keeps it from jumping)
};
bool retro_ui_begin_modal(const RetroUiModal* modal, bool open);
void retro_ui_close_modal();   // inside it: it closes (gone next frame)
void retro_ui_end_modal();     // only when retro_ui_begin_modal was true
// Inside a modal, first thing every frame: Escape pressed for the modal
// itself, not for a choice's list (or another popup) over it. ImGui closes
// that list on the same Escape before the modal runs, so a list open over
// it last frame counts too (SAVE THEME closed with its THEME list, W27).
bool retro_ui_modal_escape_pressed();

// Keys a window reacts to on its own (Escape closes it, a number key picks a
// slot), beyond the interface keys the frame loop drives every window with.

enum class RetroUiKey
{
    escape,
    enter,
    space,
    tab,
    backspace,
    digit_0, digit_1, digit_2, digit_3, digit_4, digit_5, digit_6, digit_7, digit_8, digit_9,
    a, b, c, d, e, f, g, h, i, j, k, l, m, n, o, p, q, r, s, t, u, v, w, x, y, z,
    f2,           // RENAME in a file list
    delete_key,   // DELETE in a file list
};

// `key` went down this frame. `repeat`: also true again while it's held, at
// the keyboard's repeat rate (as a text field repeats a held key).
bool retro_ui_key_pressed(RetroUiKey key, bool repeat);
bool retro_ui_key_down(RetroUiKey key);   // held now

// Ctrl (Cmd on macOS) / Shift held now: a click that adds to what's picked
// in a list, or picks a range.
bool retro_ui_ctrl_held();
bool retro_ui_shift_held();

// --- retro_ui_controls_layout.cpp: text, spacing, ids, metrics, the clock ---

// What's drawn between these is one block: retro_ui_same_line() after it puts
// the next item right of all of it, at its top (a column beside another).
void retro_ui_begin_group();
void retro_ui_end_group();

void retro_ui_text(const char* text);
[[gnu::format(printf, 1, 2)]] void retro_ui_text_format(const char* format, ...);   // printf-style
void retro_ui_text_wrapped(const char* text);              // wraps at the window's edge
// Greyed out, wrapped `wrap_x` from the window's left edge (0: at the
// window's edge): a paragraph kept narrower than the window.
void retro_ui_dim_text_wrapped_at(const char* text, float wrap_x);
void retro_ui_text_wrapped_at(const char* text, float wrap_x);   // the same in the text's color
void retro_ui_text_colored(uint32_t argb, const char* text);
// A text that names keys (key_text.h), in lines as wide as what is left, in
// `argb`. `stop`: the keys' focus stops on it, so a long text scrolls with them.
void retro_ui_key_text(const char* id, const char* text, uint32_t argb, bool stop);
void retro_ui_text_wrapped_colored(uint32_t argb, const char* text);
// The same with room for one more letter and its space at the right of its
// first line: a retro_ui_hold_ring after it stays in the window.
void retro_ui_text_wrapped_before_ring(uint32_t argb, const char* text);
// An activity LED (a port LED's look, port_indicators.h) lined up with the
// controls, the next item after it on the same line: lit while the device
// named after it is used (Andrés, 2026-12-15).
void retro_ui_activity_led(bool lit);
void retro_ui_label(const char* text);                     // lined up with the controls beside it
void retro_ui_label_colored(uint32_t argb, const char* text);   // the same in a color of its own
// Text cut short with "…" (whole characters) when it's wider than `width`,
// all of it in the tooltip then. _label: lined up with the controls beside it.
void retro_ui_text_fit(const char* text, float width);
void retro_ui_label_fit(const char* text, float width);
void retro_ui_label_fit_colored(uint32_t argb, const char* text, float width);

void retro_ui_same_line();              // the next item goes on this line
void retro_ui_same_line_at(float x);    // ...starting `x` from the window's left edge (a column)
void retro_ui_set_cursor_x(float x);    // the next item starts `x` from the window's left edge
                                        // (on the line it's on: centered in a column, say)
void retro_ui_down_to(float y);         // the next item starts at least `y` down from the window's top
                                        // (no higher: something kept in one place, whatever is above it)
// Empty room `width` x `height` at the cursor, as an item that draws nothing
// (a line kept as tall as a control, a column kept as wide as its arrows).
void retro_ui_space(float width, float height);
void retro_ui_spacing();
void retro_ui_separator();
void retro_ui_indent();
void retro_ui_unindent();
void retro_ui_indent_by(float width);     // ...`width` instead of the theme's step (pair with the same width)
void retro_ui_unindent_by(float width);

// The scroll area (or window) scrolls so the last line is in its middle: a
// row waiting for a key stays in view while BIND ALL goes down the list.
void retro_ui_scroll_here();

// Text drawn until the matching end is in the greyed color when `dim`, and
// still works (a full room's row: it can be read, not joined).
void retro_ui_begin_dim(bool dim);
void retro_ui_end_dim();
// A bar filling from the left (`progress` 0..1), as wide as what is left and
// half a control tall.
void retro_ui_progress_bar(float progress);

// Greys out (and disables) what comes until the matching end, when `disabled`.
void retro_ui_begin_disabled(bool disabled);
void retro_ui_end_disabled();
// The last item's tooltip, shown also while it's greyed out (it says why).
void retro_ui_disabled_item_tooltip(const char* text);
// The last item is under the mouse, or has the focus while navigating with
// a gamepad or keys (a click focuses too, but that focus doesn't count once
// the mouse has left it): what a picture beside a list follows.
bool retro_ui_item_pointed();
// The last item's help with its name: the help bar's, else its tooltip.
void retro_ui_item_help(const char* name, const char* help);
// The keys' focus is on the last item.
bool retro_ui_item_focused();
// The last item (a button) held `seconds` with a gamepad, the keyboard, the mouse
// or a finger: how much of it is done (0..1), *done once when it's all. Let go
// before, or moved off it: from the start.
float retro_ui_item_hold(float seconds, bool* done);
// `label` with the hold's ring before it: at rest at 0 (the sign that it acts
// when held, where "(HOLD)" was), filling while held. A button draws that ring
// in the accent color (retro_ui_ring_on).
void retro_ui_hold_label(const char* label, float progress, char* out, size_t out_size);
// The last item is held down (a button).
bool retro_ui_item_held();
// The keys took a value: a slider or a field follows them until let go of.
bool retro_ui_value_taken();

// Ids for repeated controls (one per item of a list).
void retro_ui_push_id(const char* id);
void retro_ui_push_index(uint32_t index);
void retro_ui_pop_id();

float retro_ui_width_left();                 // the width left on this line
float retro_ui_height_left();                // the height left below the cursor (in a window or an area)
float retro_ui_cursor_y();                   // where the next item goes, down from the window's top
                                             // (what's between two of these is that tall)
float retro_ui_cursor_x();                   // ...and right from the window's left edge
float retro_ui_right_edge();                 // the right edge of the window's (or area's) contents,
                                             // from its left edge: retro_ui_same_line_at(edge - width)
                                             // ends an item `width` wide against it
float retro_ui_line_height();                // a control's height
float retro_ui_line_step();                  // ...and the spacing below it: rows of controls are this far apart
float retro_ui_text_line_step();             // a line of text and the spacing below it
float retro_ui_item_spacing();               // between two items on a line
float retro_ui_button_width(const char* label);
float retro_ui_font_size();                  // the current font's height (its glyphs are drawn this tall)
float retro_ui_bottom_line_y();              // where a control on the window's last line goes, down from
                                             // its top (buttons kept at the bottom: retro_ui_down_to it)
void  retro_ui_window_size(float* width, float* height);   // the window being drawn, its frame included (not its help bar)

// The toolkit's clock: seconds since it started (an animation, a COPIED shown
// for two seconds).
double retro_ui_seconds();

// The width of `text` in the current font.
float retro_ui_text_width(const char* text);
// The height of `text` wrapped in `width` (as retro_ui_text_wrapped_at draws it).
float retro_ui_text_height(const char* text, float width);

// The label column's width for labels up to `widest` wide (text and spacing).
float retro_ui_label_column_width(float widest);

// Greyed-out text with a tooltip (`help` may be nullptr).
void retro_ui_dim_text(const char* text, const char* help);
// The same, lined up with the controls beside it (as retro_ui_label).
void retro_ui_dim_label(const char* text, const char* help);

// --- retro_ui_controls_canvas.cpp: drawing in a window ----------------------

// Drawing in a window (a QR code, a picture with marks over it): a canvas
// takes `width` x `height` at the cursor, like a control would, and the
// retro_ui_canvas_* calls after it draw there, in window pixels from its top
// left corner, until the next canvas. Its corner is on a whole pixel. Colors
// are ARGB (alpha used).
void retro_ui_canvas(float width, float height);
// The canvas over the last item instead (a button with a picture drawn over it), taking no room.
void retro_ui_canvas_on_item();
void retro_ui_canvas_rect(float x, float y, float width, float height, uint32_t argb);
// An icon or the user's own picture (ui_icons.h) in a `side` square.
void retro_ui_canvas_picture(float x, float y, float side, const UiIconPicture* picture, uint32_t argb);
// A rectangle's outline, `thickness` pixels wide.
void retro_ui_canvas_outline(float x, float y, float width, float height, uint32_t argb, float thickness);
// A texture (as retro_ui_layer_image: the toolkit's texture id, e.g.
// VideoTexture::ui_texture) stretched over the rectangle; [0, u_max] x
// [0, v_max] of it is drawn, tinted by `argb` (0xFFFFFFFF: as it is).
void retro_ui_canvas_image(uint64_t texture, float x, float y, float width, float height, float u_max, float v_max,
                           uint32_t argb);
// The same, sampled bilinear instead of nearest (the rest of the window stays
// nearest). With a texture already scaled up by a whole number with nearest,
// this is sharp bilinear: sharp pixels, soft only where a pixel falls
// between two screen pixels.
void retro_ui_canvas_image_smooth(uint64_t texture, float x, float y, float width, float height, float u_max,
                                  float v_max, uint32_t argb);
// Text in the current font, its top left corner at (x, y).
void retro_ui_canvas_text(float x, float y, const char* text, uint32_t argb);
// A rectangle anywhere on the window being drawn, in pixels from the window's
// top left corner (its frame's), taking no room: a mark kept in one place
// whatever the contents (a page indicator above the buttons).
void retro_ui_window_rect(float x, float y, float width, float height, uint32_t argb);

// Ping bars (port_indicators.h) as an item on the line, as tall as a control,
// their bottoms two retro pixels above its bottom; all off while not `known`.
// `block`: window pixels per retro pixel. Unlit bars are the palette's
// panel_dark.
void retro_ui_ping_bars(bool known, uint32_t ping_ms, float block);

// The ring that closes while a button is held to bind it (`progress` 0 .. 1; at
// rest at 0), as text in the accent color after the last item on its line.
void retro_ui_hold_ring(float progress);
