#pragma once

// Lists on a touch screen (both apps' phone HOME, its sidebar): a list a
// finger drags to scroll, the gamepad's focus kept in view while it scrolls,
// and its rows (a card with one or two lines). Retro pixels, like touch_ui.
//
// A list is drawn inside touch_ui_push_clip / pop_clip: every row is
// submitted (the ones scrolled away too, clipped) so the gamepad can move onto
// them, with a TouchFocus in the TouchUi they're drawn with; then
// touch_ui_keep_focus_in_view and touch_ui_drag_scroll, in that order.

#include <cstdint>

#include "touch_ui.h"

constexpr float TOUCH_DRAG_START = 3.0f;    // retro pixels a finger moves before a press is a drag
constexpr float TOUCH_WHEEL_STEP = 16.0f;   // retro pixels a mouse wheel's notch scrolls

// A list's drag, kept by the caller from frame to frame.
struct TouchDrag
{
    bool  armed    = false;   // pressed inside the list
    bool  dragging = false;   // moved TOUCH_DRAG_START: scrolling
    float moved    = 0.0f;    // retro pixels since the press
};

// One frame of the finger (the mouse) over a list, in retro pixels.
struct TouchDragInput
{
    bool  pressed = false;   // it went down this frame
    bool  down    = false;   // it is down
    bool  inside  = false;   // it is over the list
    float delta_y = 0.0f;    // how far it moved down this frame
    float wheel   = 0.0f;    // mouse wheel notches this frame (> 0: away from the user)
};

// The largest scroll of a list `height` tall holding `content_height`: 0
// when it fits.
float touch_scroll_max(float height, float content_height);

// The drag alone (no ImGui): a press inside arms it; once it moved
// TOUCH_DRAG_START it scrolls with the finger. The wheel scrolls while over
// it. *scroll ends clamped to [0, touch_scroll_max]. True on the frame the
// press became a drag: the row under the finger must let go then, so lifting
// the finger doesn't tap it.
bool touch_drag_step(TouchDrag* drag, const TouchDragInput* input, float height, float content_height, float* scroll);

// Drag to scroll the list in (x, y, width, height), `content_height` its
// whole height. Call after the list's rows: a press on a row that becomes a
// drag scrolls instead, and the row lets go (its tap is dropped).
void touch_ui_drag_scroll(const TouchUi* ui, TouchDrag* drag, float x, float y, float width, float height,
                          float content_height, float* scroll);

// The gamepad's focus brought into view in a list whose visible part starts
// at `top`, `height` tall, on the frame it comes to a row (`focus`, from the
// rows' TouchUi): the scroll moves for the next frame, TOUCH_UI_GAP past the
// row. Scrolled by the wheel or a finger later, the list stays put, as
// ImGui's own lists do. Call before touch_ui_drag_scroll, which clamps the scroll.
void touch_ui_keep_focus_in_view(const TouchFocus* focus, float top, float height, float* scroll);

// --- Rows -------------------------------------------------------------------

constexpr float TOUCH_ROW_TWO_LINES = 34.0f;   // a row's height with a detail line
constexpr float TOUCH_ROW_ONE_LINE  = 24.0f;   // ... without
constexpr float TOUCH_ROW_PADDING   = 10.0f;   // the text from the row's left edge

// A row: a card you can tap, its name over a dim detail line (piccolo's
// recent games, its ☰ sidebar's menus and items).
struct TouchRow
{
    const char* name     = "";
    const char* detail   = nullptr;   // the second, dim line; nullptr: the name alone, centered
    bool        selected = false;     // outlined in the highlight color
    // While selected: a primary button at its right inside the row (RESUME).
    // nullptr: none.
    const char* action   = nullptr;
    const char* second   = nullptr;   // while selected: another button, at the action's left (BROWSE)
    bool        focus_action = false; // the action takes the gamepad's focus this frame
    bool        checkbox = false;     // a box at its right, with a check when `checked`
    bool        checked  = false;
    bool        opens    = false;     // ▶ at its right: it opens another list
    bool        enabled  = true;      // false: drawn dim, takes no taps
    bool        dim      = false;     // drawn dim, and still takes them
};

enum class TouchRowTap
{
    none,
    row,      // the row (a tap only selects it, if the caller says so)
    action,   // its action button
    second,   // its second button
};

// Draws the row; returns what was tapped. `id` must be unique on the screen
// (the row's and its button's ids are under it). A name too long is cut at
// the row's edge (the button's, when it has one).
TouchRowTap touch_ui_row(const TouchUi* ui, const char* id, float x, float y, float width, float height,
                         const TouchRow* row);
