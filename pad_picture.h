#pragma once

// A controller drawn as blocks (MAP CONTROLLER, the quick menu's remap):
// only the parts its layout has, one of them lit; a stick lights for its
// click and its axes, with a mark on the side to push it. A layout with a
// six-button face (Genesis, Saturn) gets two rows of three.

#include "input_layouts.h"

enum class PadView
{
    front,
    back,              // the back, seen from behind (left on the right): two paddles under each hand
    extra_shoulders,   // the front with L4 / R4 next to L / R
};

// At the cursor, centered, 100 x 46 units big. `layout` nullptr = every part;
// `lit` count = none; `minus`: a lit stick is pushed left / up (else right / down).
// A lit paddle shows the back; a lit L4 / R4, the extra shoulders.
void pad_picture_draw_view(const InputLayout* layout, PadView view, InputMapControl lit, bool minus, float unit);

// The same with its left edge at the cursor (lined up with the text above
// and under it: piccolo's remapper wizard).
void pad_picture_draw_view_left(const InputLayout* layout, PadView view, InputMapControl lit, bool minus, float unit);

// On a page's dark screen, with no panel behind it: at the cursor, centered in
// `width` window pixels. The shoulders and triggers, outside the body, take
// its color (theirs can't be seen on the dark).
void pad_picture_draw_on_dark(const InputLayout* layout, PadView view, InputMapControl lit, bool minus, float unit, float width);

// Several parts lit at once (the remapper widget: a row bound to X + RB, a
// combo's buttons), and a second set drawn in the highlight color: the steps
// already answered while the current one is yellow. A control in both: lit.
struct PadPictureLit
{
    bool lit[INPUT_MAP_CONTROL_COUNT] = {};
    bool minus[INPUT_MAP_CONTROL_COUNT] = {};   // a lit stick axis pushed left / up
    bool done[INPUT_MAP_CONTROL_COUNT] = {};
};
void pad_picture_lit_add(PadPictureLit* set, InputMapControl control, bool minus);   // (count: nothing)
void pad_picture_done_add(PadPictureLit* set, InputMapControl control);
// pad_picture_draw_on_dark with a set.
void pad_picture_draw_on_dark_set(const InputLayout* layout, PadView view, const PadPictureLit* set, float unit, float width);

// Over everything, in the screen's bottom right corner (no window, no
// background), slightly see-through but its lit part solid: the binding
// tables keep their width.
void pad_picture_draw_floating(const InputLayout* layout, InputMapControl lit, bool minus, float unit);
