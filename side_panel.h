#pragma once

// A panel from the right edge over the game, for every input (piccolo's
// QUICK MENU; Andrés, 2026-12-01, B19): one tall list a mouse, the keyboard,
// a gamepad and a finger all drive. Built on the touch UI (touch_ui.h: retro
// pixels, its buttons are reachable by the gamepad) and the sidebar's header
// (touch_sidebar.h).
//
// How wide: by the shape of the area drawn in (the window, the page's canvas),
// worked out every frame, so a resize moves between the cases live:
//
//   width / height   under 0.9   0.9 - 1.5   1.5 - 2.3   over 2.3
//   share            80%         60%         40%         20%
//
// and never under SIDE_PANEL_MIN_WIDTH retro pixels (the whole width when the
// screen is narrower than that).
//
// Help is never inside a control (Andrés, 2026-12-01):
//   mouse     a tooltip on the item under the pointer;
//   keyboard / gamepad   the help bar at the panel's bottom explains the
//             focused item (a greyed one says why, in amber);
//   touch     a first tap picks an item and the help bar explains it; a second
//             tap on it uses it (items marked `first_tap_acts` act at once).
// The help bar's space is always kept, empty when there's nothing to explain
// (the mouse too), so the list never moves; its text is one step smaller than
// the panel's (TouchText::smaller; Andrés, 2026-12-01).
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

// The shares by shape. Boundaries and shares are Andrés's (2.3 rather than
// 2.1, so phones held sideways, 19.5:9 to 20:9, stay wide).
constexpr float SIDE_PANEL_NARROW_BELOW    = 0.9f;
constexpr float SIDE_PANEL_SQUARE_BELOW    = 1.5f;
constexpr float SIDE_PANEL_WIDE_BELOW      = 2.3f;
constexpr float SIDE_PANEL_SHARE_NARROW    = 0.8f;
constexpr float SIDE_PANEL_SHARE_SQUARE    = 0.6f;
constexpr float SIDE_PANEL_SHARE_WIDE      = 0.4f;
constexpr float SIDE_PANEL_SHARE_ULTRAWIDE = 0.2f;
// The narrowest it reads: two buttons side by side (QUICK SAVE | QUICK
// LOAD), about 24 letters a line of help. 80% of a phone held upright (195
// retro pixels across: touch_ui.h) is 156, so the minimum stays under it.
constexpr float SIDE_PANEL_MIN_WIDTH = 150.0f;

constexpr float SIDE_PANEL_MARGIN = 8.0f;    // inside the panel's edges
constexpr float SIDE_PANEL_ROW    = 20.0f;   // an item's height
constexpr float SIDE_PANEL_GAP    = 4.0f;    // between items
constexpr uint32_t SIDE_PANEL_WHY = 0xFFE8B840u;   // a greyed item's help: why it's greyed (amber)

// Its width in retro pixels on a screen that size (whole pixels).
float side_panel_width(float screen_width, float screen_height);

// The help bar's text lines for that width (retro pixels) and letter width
// (with its gap): room for the longest help, the same whatever is explained.
int32_t side_panel_help_lines(float text_width, float letter_width);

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
    uint32_t  picked = 0;       // touch: the item a first tap picked (its id); 0: none
    float     scroll = 0.0f;    // the list, retro pixels
    TouchDrag drag;
    bool      focus_first = false;   // the next item drawn with `focus_now` takes the focus (opening, a page change)
};

// One frame's: filled by begin, the items and the bar.
struct SidePanelFrame
{
    SidePanelInput input = SidePanelInput::mouse;
    float x = 0.0f;              // the panel's left edge and width
    float width = 0.0f;
    float list_top = 0.0f;       // the list's visible part
    float list_bottom = 0.0f;    // (above the help bar)
    float help_height = 0.0f;    // the help bar's space, kept always
    TouchFocus focus;            // the gamepad's, so the list scrolls to it
    const char* help_name = nullptr;   // the focused or picked item's, for the bar
    const char* help_text = nullptr;
    bool        help_why = false;      // it's greyed: amber
    bool        picked_drawn = false;  // the picked item was drawn this frame (else the pick is dropped)
};

// It opens now: slides in from `now_ms`, nothing picked, the first item takes the focus.
void side_panel_open(SidePanel* panel, uint64_t now_ms);

// A new page inside it (◀ / a sub list): nothing picked, list at the top, the focus on its first item.
void side_panel_page(SidePanel* panel);

// Opens its overlay over the whole screen and draws its panel where it has
// slid to. `touch`: a finger drives it (the phone UI). True when the part of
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

struct SidePanelItem
{
    const char* label = "";
    const char* help = nullptr;      // its tooltip / help bar text (nullptr: none)
    const char* name = nullptr;      // the help bar's name for it (nullptr: `label`; a glyph has none)
    bool        enabled = true;      // false: dim; it still takes the focus (its help says why), never acts
    TouchButton style = TouchButton::normal;   // normal, primary (RESUME), ghost (CLOSE GAME) or plain (a glyph)
    bool        opens = false;       // ▶ at its right: a page inside the panel
    const char* detail = nullptr;    // dim text at its right ("SLOT 3 · 14:32")
    bool        chosen = false;      // outlined: the one chosen of a set (a slot)
    bool        centered = false;    // the label centered (half of a pair, a slot number); else at the left
    bool        first_tap_acts = false;   // touch: acts on the first tap (RESUME, a slot number, a tab)
    bool        focus_now = false;   // takes the focus when the panel asks (side_panel_open / _page)
    uint32_t    face = 0;            // 0: the style's; else this face color (an unreadable slot)
};

// Draws the item; true when it acts (a click, A / Enter, or touch's second
// tap; never while greyed).
bool side_panel_item(const TouchUi* ui, SidePanel* panel, SidePanelFrame* frame, const char* id, float x, float y,
                     float width, float height, const SidePanelItem* item);

// The last item drawn has the keyboard's or gamepad's focus (a slot number:
// the focus picks it).
bool side_panel_last_focused();

// The help bar at the panel's bottom (keyboard / gamepad, touch): the focused
// or picked item's name and help; nothing when there's none (its space stays).
void side_panel_help_bar(const TouchUi* ui, SidePanel* panel, SidePanelFrame* frame);
