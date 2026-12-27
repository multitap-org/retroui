#pragma once

// A controller drawn as blocks (MAP CONTROLLER, the quick menu's remap):
// only the parts its layout has, one of them lit; a stick lights for its
// click and its axes, with a mark on the side to push it. A layout with a
// six-button face (Genesis, Saturn) gets two rows of three.

#include "input_layouts.h"

constexpr float PAD_PICTURE_HEIGHT = 46.0f;   // a pad's, in units: a drawing is 100 wide

// How tall a layout is drawn, in units: a pad's, or its console's when it names
// one (its `picture`: gb, gba, gg, lynx, ngp, ws, vb, gravis), which
// pad_picture_draw_on_dark_set and pad_picture_draw_on_card draw in its place.
float pad_picture_height(const InputLayout* layout);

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

// On a page's dark screen, with no panel behind it: at the cursor, centered in
// `width` window pixels. The shoulders and triggers, outside the body, take
// its color (theirs can't be seen on the dark).
void pad_picture_draw_on_dark(const InputLayout* layout, PadView view, InputMapControl lit, bool minus, float unit, float width);

// Several parts lit at once (the remapper widget: a row bound to X + RB, a
// combo's buttons), and a second set drawn less intense: the steps already
// answered. Colors: the palette's lit and lit_done. A control in both: lit.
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

// A Nintendo DS drawn the same way (the remapper for a DS core), open: its two
// screens, the D-pad, A B X Y, SELECT and START, L and R by the hinge, the
// microphone in it, and slot 2 with a light sensor (a Boktai's cartridge;
// nothing lights it until piccolo has actions for the light). What a DS has
// no button for lights its part as melonDS DS uses the pad: the right stick
// and R2 the touch screen (the stylus), L2 the lid (with Y, it closes it),
// L3 the microphone, R3 both screens (their layout). In a box as wide as the pad's (100 units) and
// PAD_PICTURE_DS_HEIGHT units tall, its body narrower (70; Andrés,
// 2026-12-25), centered in `width` pixels.
constexpr float PAD_PICTURE_DS_HEIGHT = 63.0f;
void pad_picture_draw_ds_on_dark(const PadPictureLit* set, float unit, float width);

// A mouse drawn the same way (the remapper for a core's mouse, e.g. Snes9x's
// SNES Mouse): a blocky body, two buttons on top split by a line, a cable that
// goes up and turns right. More kinds (a lightgun) will get their own call.
// Lit (the palette's lit) and done (lit_done) per part; lit wins.
struct PadPictureMouseLit
{
    bool left_lit = false;
    bool right_lit = false;
    bool move_lit = false;
    bool left_done = false;
    bool right_done = false;
    bool move_done = false;
};
// On a page's dark screen like pad_picture_draw_on_dark_set: at the cursor, in
// the same 100 x 46 unit box as the pad (so it takes the pad's place), centered in `width` pixels.
void pad_picture_draw_mouse_on_dark(const PadPictureMouseLit* lit, float unit, float width);

// On a card of a list (retro_ui_begin_card: CORE MANAGER's), nothing lit, at the
// cursor: 100 units wide and pad_picture_height (the DS: PAD_PICTURE_DS_HEIGHT)
// tall. In the dim text's color, which reads on a panel in every theme (a
// button's face is too close to it in many).
void pad_picture_draw_on_card(const InputLayout* layout, float unit);
void pad_picture_draw_ds_on_card(float unit);
