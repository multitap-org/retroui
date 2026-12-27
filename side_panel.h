#pragma once

// A panel from the right edge over the game, for every input (piccolo's
// QUICK MENU; Andrés, 2026-12-01, B19): one tall list a mouse, the keyboard,
// a gamepad and a finger all drive. Built on the touch UI (touch_ui.h: retro
// pixels, its buttons are reachable by the gamepad) and the sidebar's header
// (touch_sidebar.h).
//
// How wide: by how many retro pixels the area drawn in has (the window, the
// page's canvas), worked out every frame (Andrés, 2026-12-02): 90% when it's
// taller than wide; else what SIDE_PANEL_WIDTH_WANTED is of it, from 60% to 90%
// (from 70% on a phone, so its help bar takes fewer lines: Andrés, 2026-12-21).
//
// Help is never inside a control (Andrés, 2026-12-01):
//   mouse     a tooltip on the item under the pointer;
//   keyboard / gamepad   the help bar at the panel's bottom explains the
//             focused item (a greyed one says why, in amber);
//   touch     a first tap picks an item and the help bar explains it; a second
//             tap on it uses it (items marked `first_tap_acts` act at once).
// The help bar's space is always kept, empty when there's nothing to explain
// (the mouse too), so the list never moves; its text is one step smaller than
// the panel's, never below 2x (TouchText::smaller; Andrés, 2026-12-01). It is
// in the list's column, right of the strip, which goes down to the row kept
// under both for the button guide (B6).
// Except a finger on a screen wider than tall, which has no room to spare: the
// bar takes no space there. It comes over the list while an item is picked, at
// the end the item isn't in, so the list never moves either (2026-12-03).
//
// Two columns at most: a strip of tabs at the left and the list. The arrows
// and the d-pad move by side_panel_move, not by ImGui's nearest item: UP /
// DOWN stay in their column; LEFT and RIGHT go to the neighbour on the same
// row first, in either column, then LEFT to the open tab and RIGHT to the list
// (Andrés, 2026-12-02).
//
//   SidePanel panel;                       // kept by the caller
//   side_panel_open(&panel, now_ms);       // when it opens
//   ...each frame while it's open:
//   SidePanelFrame frame;
//   if (side_panel_begin(&ui, "##quick", &panel, now_ms, touch, &frame)) close it;   // a tap outside
//   side_panel_header(&ui, &frame, "QUICK MENU", false) ...
//   float y = side_panel_list_begin(&ui, &panel, &frame, top);
//   ... side_panel_item(&ui, &panel, &frame, "##id", x, y, width, height, &item) ...
//   side_panel_list_end(&ui, &panel, &frame, y_after_last);
//   side_panel_help_bar(&ui, &panel, &frame);
//   side_panel_end();

#include <cstdint>

#include "touch_list.h"   // TouchDrag
#include "touch_sidebar.h"
#include "touch_ui.h"
#include "ui_icons.h"

constexpr float SIDE_PANEL_WIDTH_WANTED   = 230.0f;   // retro pixels: every label of the QUICK MENU fits
constexpr float SIDE_PANEL_SHARE_PORTRAIT = 0.9f;
constexpr float SIDE_PANEL_SHARE_MIN      = 0.6f;
constexpr float SIDE_PANEL_SHARE_MIN_PHONE = 0.7f;
constexpr float SIDE_PANEL_SHARE_MAX      = 0.9f;

constexpr float SIDE_PANEL_MARGIN = 8.0f;    // inside the panel's edges
constexpr float SIDE_PANEL_ROW    = 20.0f;   // an item's height
constexpr float SIDE_PANEL_VALUE_ROW = 30.0f;   // an item with its value under its label
constexpr float SIDE_PANEL_GAP    = 4.0f;    // between items
constexpr float SIDE_PANEL_TEXT_INSET = 8.0f;   // a label from the item's left edge (a window's items too: retro_ui_item_button)
constexpr float SIDE_PANEL_GUIDE  = 16.0f;   // the row under the help bar (the button guide's, B6; on touch only with SidePanel::touch_guide)
constexpr uint32_t SIDE_PANEL_WHY = 0xFFE8B840u;   // a greyed item's help: why it's greyed (amber)

// Its width in retro pixels on a screen that size (whole pixels); `phone`: the phone UI.
float side_panel_width(float screen_width, float screen_height, bool phone);

// The help bar's text lines for that width (retro pixels) and letter width
// (with its gap): room for the longest help, the same whatever is explained.
int32_t side_panel_help_lines(float text_width, float letter_width);

// One item as drawn last frame, for the arrows.
struct SidePanelSpot
{
    uint32_t id = 0;
    bool     tab = false;    // in the strip of tabs, else in the list
    bool     open = false;   // the open tab
    float    x = 0.0f;
    float    y = 0.0f;
    float    width = 0.0f;
    float    height = 0.0f;
};

constexpr uint32_t SIDE_PANEL_SPOTS = 256;

enum class SidePanelMove
{
    none,
    up,
    down,
    left,
    right,
};

// Where an arrow goes from `focused` (0: nothing has the focus): an item's
// id, 0 when it stays. `remembered`: the list's item that had the focus before
// the tabs took it (0: none; one that isn't drawn any more counts as none).
// No ImGui here: tests/side_panel_test.cpp.
uint32_t side_panel_move(const SidePanelSpot* spots, uint32_t count, uint32_t focused, uint32_t remembered,
                         SidePanelMove move);

// Who drives it this frame.
enum class SidePanelInput
{
    mouse,   // tooltips, no help bar
    nav,     // the keyboard or a gamepad: the help bar
    touch,   // first tap picks, second uses: the help bar
};

// Kept by the caller while it's open.
struct SidePanel
{
    uint64_t  opened_ms = 0;
    bool      just_opened = false;   // opened since the last frame drawn (keys: the focus shows at once)
    uint32_t  picked = 0;       // touch: the item a first tap picked (its id); 0: none
    bool      touch_guide = false;   // on touch: the row for the button guide too (a gamepad is there)
    float     scroll = 0.0f;    // the list, retro pixels
    TouchDrag drag;
    float     strip_scroll = 0.0f;   // the tabs' strip, retro pixels
    TouchDrag strip_drag;
    SidePanelSpot spots[SIDE_PANEL_SPOTS];   // last frame's items, in the order drawn
    uint32_t  spot_count = 0;
    uint32_t  focused = 0;           // the item with the focus last frame (0: none)
    uint32_t  list_focused = 0;      // the list's item that had it last (RIGHT from the tabs goes back to it)
    uint32_t  move_to = 0;           // an arrow's target: takes the focus when drawn
    bool      bar_up = false;        // touch, sideways: where the bar was drawn over the list last frame
    float     bar_y = 0.0f;
    float     bar_height = 0.0f;
    float     picked_y = 0.0f;       // the picked item, as drawn
    bool      focused_slider = false;   // `focused` is a slider: LEFT / RIGHT change it
    int32_t   slide = 0;             // ... this frame: -1 / +1
    uint32_t  hold_id = 0;           // the item held down with A / Enter (SidePanelItem::hold_ms), 0: none
    uint64_t  hold_since_ms = 0;
    uint32_t  hold_spent = 0;        // a finger's hold fired on this item: not again until it's lifted
    bool      focus_first = false;   // the next item drawn with `focus_now` takes the focus (opening, a page change)
    bool      host = false;          // set by the caller before begin: a page is drawn in the list's place
                                     // this frame (side_panel_host)
    bool      host_leave = false;    // the page's LEFT found nothing: the open tab takes the focus (side_panel_host_leave)
};

// One frame's: filled by begin, the items and the bar.
struct SidePanelFrame
{
    SidePanelInput input = SidePanelInput::mouse;
    float x = 0.0f;              // the panel's left edge and width
    float width = 0.0f;
    float list_top = 0.0f;       // the list's visible part
    float list_bottom = 0.0f;    // (above the help bar)
    float strip_bottom = 0.0f;   // the strip's: down to the button guide, the help bar
                                 // being in the list's column (Andrés, 2026-12-21)
    float help_height = 0.0f;    // the help bar's space, kept always
    float guide_height = 0.0f;   // the button guide's row under it (0 on touch)
    uint64_t now_ms = 0;
    bool  help_over = false;     // the bar takes no space: over the list
    bool  whole_rows = false;    // set by the caller: a key's list never shows half a row
    bool  more_above = false;    // ... and has rows it doesn't show
    bool  more_below = false;
    float clip_top = 0.0f;       // the column being drawn
    float clip_bottom = 0.0f;
    bool  in_strip = false;      // between strip_begin and strip_end (and the foot's begin and end)
    float strip_width = 0.0f;    // the strip at its left (strip_begin): the list's drag starts right of it
    float strip_foot = 0.0f;     // set by the caller before strip_begin: the room kept at the strip's
                                 // bottom for its foot (side_panel_strip_foot_height), 0: none
    bool  item_active = false;   // the last item drawn: pressed now, has the focus
    bool  item_focused = false;
    bool  held = false;          // the last item drawn was held its hold_ms (this frame only)
    TouchFocus focus;            // the gamepad's, so the list scrolls to it
    const char* help_name = nullptr;   // the focused or picked item's, for the bar
    const char* help_text = nullptr;
    bool        help_why = false;      // it's greyed: amber
    bool        picked_drawn = false;  // the picked item was drawn this frame (else the pick is dropped)
};

// It opens now: slides in from `now_ms`, nothing picked, the first item takes the focus.
void side_panel_open(SidePanel* panel, uint64_t now_ms);
// The same, already in: it takes the place of another panel that was up (a
// phone's one panel changing level, Andrés 2026-12-21: the panel stays, only
// what is in it changes), so nothing slides.
void side_panel_open_in_place(SidePanel* panel, uint64_t now_ms);

// A new page inside it (◀ / a sub list): nothing picked, list at the top, the focus on its first item.
void side_panel_page(SidePanel* panel);

// Opens its overlay over the whole screen and draws its panel where it has
// slid to. `touch`: a finger can drive it (the phone UI); an arrow or a
// gamepad's d-pad takes over until the next tap (SidePanelFrame::input). True when the part of
// the screen outside it was tapped (close it). End with side_panel_end().
bool side_panel_begin(const TouchUi* ui, const char* id, SidePanel* panel, uint64_t now_ms, bool touch,
                      SidePanelFrame* frame);
void side_panel_end();

// Its header (the sidebar's: title, ◀ when `back`, › to close).
TouchSidebarTap side_panel_header(const TouchUi* ui, const SidePanelFrame* frame, const char* title, bool back);

// Under the header: where the list starts.
float side_panel_top(const TouchUi* ui);

// The list between `top` and the help bar: clipped, scrolled by dragging, the
// wheel and the gamepad's focus. Returns the y to draw its first item at.
float side_panel_list_begin(const TouchUi* ui, SidePanel* panel, SidePanelFrame* frame, float top);
// `bottom`: the y under its last item.
void side_panel_list_end(const TouchUi* ui, SidePanel* panel, SidePanelFrame* frame, float bottom);

// A strip of tabs down the panel's left edge, right of its border, from `top`
// to the help bar: its background, clipped, scrolled as the list is and on its
// own. Returns the y of its first tab; `bottom`: the y under its last one
// (small arrows then say there are more above or below).
float side_panel_strip_begin(const TouchUi* ui, SidePanel* panel, SidePanelFrame* frame, float top, float width);
void side_panel_strip_end(const TouchUi* ui, SidePanel* panel, SidePanelFrame* frame, float width, float bottom);

// The strip's foot (a phone's one panel, Andrés 2026-12-20: MAIN MENU,
// SETTINGS and TOOLS, always there): `count` tabs at the strip's bottom,
// after a line, which never scroll. Its height, to set SidePanelFrame::strip_foot:
float side_panel_strip_foot_height(float tab_height, int32_t count);
// After strip_end: draws the line and returns the y of its first tab. End with
// side_panel_strip_foot_end().
float side_panel_strip_foot_begin(const TouchUi* ui, SidePanelFrame* frame, float width);
void side_panel_strip_foot_end(SidePanelFrame* frame);

struct SidePanelItem
{
    const char* label = "";
    const char* help = nullptr;      // its tooltip / help bar text (nullptr: none)
    const char* name = nullptr;      // the help bar's name for it (nullptr: `label`; a glyph has none)
    bool        enabled = true;      // false: dim; it still takes the focus (its help says why), never acts
    TouchButton style = TouchButton::normal;   // normal, primary (RESUME), ghost (CLOSE GAME) or plain (a glyph)
    bool        opens = false;       // ▶ at its right: a page inside the panel
    const char* detail = nullptr;    // dim text at its right ("SLOT 3 · 14:32")
    const char* value = nullptr;     // a second line under the label (SIDE_PANEL_VALUE_ROW tall), with ▼: a choice
    bool        value_beside = false;   // the value at the right of the label instead (SIDE_PANEL_ROW tall)
    bool        slider = false;         // the value at the right, a bar under (side_panel_slider)
    float       fraction = 0.0f;        // ... how far along it, 0..1
    bool        chosen = false;      // outlined: the one chosen of a set (a slot)
    bool        centered = false;    // the label centered (half of a pair, a slot number); else at the left
    bool        first_tap_acts = false;   // touch: acts on the first tap (RESUME, a slot number, a tab)
    bool        focus_now = false;   // takes the focus when the panel asks (side_panel_open / _page)
    bool        open_tab = false;    // in the strip: the open one (LEFT comes here)
    uint32_t    hold_ms = 0;         // held this long with A / Enter: side_panel_last_held (0: no hold)
    bool        hold_ring = true;    // ...its ring before the label, filling while held (false: a bar under it
                                     // instead, where a label has no room: a slot's number)
    bool        hold_pointer = false;   // ...and with a finger or the mouse (CLOSE GAME, HARD RESET: a tap does nothing)
    uint32_t    face = 0;            // 0: the style's; else this face color (an unreadable slot)
};

// Draws the item; true when it acts (a click, A / Enter, or touch's second
// tap; never while greyed).
bool side_panel_item(const TouchUi* ui, SidePanel* panel, SidePanelFrame* frame, const char* id, float x, float y,
                     float width, float height, const SidePanelItem* item);

// A tab of the strip (or of its foot): an icon (ui_icons.h), drawn
// with retro_ui_glyph_tab_*, the open one lit.
// `item`: its name and help (its label stays empty). True when it acts.
bool side_panel_glyph_tab(const TouchUi* ui, SidePanel* panel, SidePanelFrame* frame, const char* id, float x, float y,
                          float width, float height, UiIcon glyph, const SidePanelItem* item);

// A slider: its name and value, a bar under them. With the focus, LEFT and
// RIGHT move it a step (*steps -1 / +1); the mouse or a finger drags the bar
// (*fraction, 0..1). True when either did. `item`: its fraction and value.
constexpr float SIDE_PANEL_SLIDER_ROW = 30.0f;
// Its height: a name too long for the line takes as many as it needs.
float side_panel_slider_height(const TouchUi* ui, float width, const char* label, const char* value);
bool side_panel_slider(const TouchUi* ui, SidePanel* panel, SidePanelFrame* frame, const char* id, float x, float y,
                       float width, SidePanelItem* item, float* fraction, int32_t* steps);

// The last item drawn was held its hold_ms with A / Enter (true once a hold).
bool side_panel_last_held(const SidePanelFrame* frame);

// A page drawn in the list's place, as a level of the panel (a phone's
// SETTINGS pages, Andrés 2026-12-21: "todo es un solo stack"): with
// SidePanel::host set before begin, after strip_end and in place of
// list_begin / list_end. Its place is right of the strip, from `top` to the
// help bar (frame->x + frame->strip_width, frame->list_bottom); the caller
// draws the page there (a window of its own, over the panel) and fills the
// frame's help_name / help_text from it before side_panel_help_bar. RIGHT
// from the strip comes onto it: true then, the page takes the focus. While
// the page has the focus the arrows are the page's, not the panel's.
bool side_panel_host(SidePanel* panel, SidePanelFrame* frame, const char* id, float top);
// The page's LEFT found nothing to its left: on the next frame the open tab takes the focus.
void side_panel_host_leave(SidePanel* panel);

// The help bar at the panel's bottom (keyboard / gamepad, touch): the focused
// or picked item's name and help; nothing when there's none (its space stays).
void side_panel_help_bar(const TouchUi* ui, SidePanel* panel, SidePanelFrame* frame);

// The bar alone, for a screen that isn't a panel (piccoletto's SETTINGS): its
// height for that width, room for the longest help, and drawn with "NAME: help"
// (`name` nullptr: empty). `why`: a greyed item's, in amber. `line_left`: a line
// at its left too.
float side_panel_help_bar_height(const TouchUi* ui, float width);
void side_panel_help_bar_draw(const TouchUi* ui, float x, float y, float width, float height, const char* name,
                              const char* help, bool why, bool line_left);
