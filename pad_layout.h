#pragma once

// The touch pad's parts (GAMEPAD, REMOTE PLAY): blocks like piccolo's pad
// picture (retroui's pad_picture), lit while held (yellow; with a PadLook, the
// theme's held color); a held stick's nub follows the finger.
//
// A layout is a table of parts in the mockups' dp (a 390 x 844 portrait
// phone, 844 x 390 landscape...), fitted to the real screen (PadFrame), plus
// what the user changed in EDIT LAYOUT: each group of parts (the d-pad, the
// face buttons, a stick...) moved and resized, and the whole layout's alpha
// (for overlays over the game). Saved per layout in settings/layouts.cfg.
//
// Multi-touch (touch_fingers.h): a button is held while any free finger is
// on it (sliding from one to the next works); a stick belongs to the finger
// that went down on it until that finger is lifted, and that finger presses
// nothing else. The d-pad is one area, its whole square, not five buttons: a
// finger presses the direction it sits in from the middle, two at once in the
// corners (pad_dpad_directions), so a thumb rolls round it without lifting.

#include <cstdint>

#include "pad_grace.h"
#include "touch_ui.h"

struct SettingsFile;

// --- Types ------------------------------------------------------------------

enum class PadPartKind
{
    button,   // a block with its label
    stick,    // a block with a nub in the middle
    action,   // the frontend's own button (piccoletto: HOTKEY, with STREAM access),
              // labelled by it; shown only when it gives a label
    menu,     // a second one of the frontend's (piccolo: the menu button, a burger),
              // the same way; sits between SELECT and START
};

// How see-through the parts are, each piece on its own, 0..1 (Andrés,
// 2026-11-26): the faces, their outlines, the labels (and a stick's nub), the
// pad_background layer over the space the picture leaves empty.
// One for every layout, upright or sideways; its colors are the theme's
// (RetroUiPalette pad_*, one set per kind of part). Set by the frontend
// (PadLayout::look); EDIT LAYOUT's sliders change it (PadEditor::look).
struct PadLook
{
    float fill       = 0.2f;
    float border     = 0.5f;
    float labels     = 0.7f;
    float background = 1.0f;   // the frontend draws that layer; the editor's slider sets it
    // The corners (pad_shape.h's PadCorners; Andrés, 2026-12-26), the user's in every theme.
    const float* rounding = nullptr;   // each PadGroup's own (PadLayouts::rounding); nullptr: square
    bool         smooth   = false;
};

// The look of what isn't the gamepad: the added buttons and menus and the
// frontend's squares share all of it (Andrés, 2026-12-26), as the gamepad's
// parts share PadLook's.
struct PadButtonsLook
{
    float fill     = 0.2f;
    float border   = 0.5f;
    float labels   = 0.7f;
    float size     = 1.0f;   // PAD_SCALE_MIN .. PAD_SCALE_MAX
    float rounding = 0.0f;   // pad_shape.h's
};

// What moves together in EDIT LAYOUT.
enum class PadGroup
{
    left_shoulders,
    right_shoulders,
    dpad,
    face,
    center,        // SELECT, START, the menu button, the action button
    left_stick,
    right_stick,
    second_dpad,   // Virtual Boy's and WonderSwan's (pad_arrangement.h)
    keypad,        // ColecoVision's
    count,
};
constexpr int32_t PAD_GROUP_COUNT = static_cast<int32_t>(PadGroup::count);

struct PadPart
{
    const char* id;      // unique on the screen ("##a")
    const char* label;   // "" = none
    float       x, y, width, height;   // dp in the reference layout
    PadPartKind kind;
    TouchText   size;
    PadGroup    group;
    float       label_pixel = 0.0f;   // to draw it: pad_layout_label_pixel (0: `size`'s own)
};

// A group's change from the default: moved by (dx, dy) dp, resized around
// its middle.
struct PadGroupEdit
{
    float dx    = 0.0f;
    float dy    = 0.0f;
    float scale = 1.0f;
    bool  hidden = false;   // EDIT LAYOUT's DELETE: not drawn, takes no finger (ELEMENTS brings it back)
};

// A pad's style (the controller it looks like: SNES, Genesis, DualShock...),
// set by the frontend; nullptr = the whole RetroPad with its own labels.
// labels[RetroPadButton]: nullptr = not on this pad (not drawn, takes no
// finger), "" = the part's own label (the d-pad's arrows), else the name
// on that controller (CROSS, C, LB...). six_face: A B C below, X Y Z above
// in the face buttons' place, on the RetroPad's Y B A / L X R (the Genesis
// cores' places).
struct PadStyle
{
    const char* labels[16] = {};
    bool        sticks     = true;
    bool        six_face   = false;
};

struct PadLayout
{
    const char*    name          = "";        // settings section, e.g. "gamepad_portrait"
    const PadPart* parts         = nullptr;   // the defaults
    int32_t        count         = 0;
    float          width         = 0.0f;      // reference size, dp
    float          height        = 0.0f;
    float          default_alpha = 1.0f;
    bool           overlay       = false;     // over the game's picture: parts in the button color, to stand out
    PadGroupEdit   groups[PAD_GROUP_COUNT] = {};
    float          alpha         = 1.0f;
    bool           alpha_set     = false;     // set in EDIT LAYOUT; else the default follows SETTINGS
    uint32_t       held          = 0;         // the parts a finger held last frame, a bit each (part index < 32)
    const char*    action_label   = nullptr;  // the action button's label, set by the frontend (nullptr: not shown)
    bool           action_held    = false;    // a finger is on the action button (this frame)
    bool           action_pressed = false;    // ...and went down on it this frame
    // A screen of another shape than the reference (a 16:9 tablet for a
    // 2.16:1 phone layout): the dp it has beyond width / height, set by
    // pad_layouts_place. Groups in the right / bottom third move by all of
    // it, the middle third by half: the pad keeps to the screen's edges.
    const PadStyle* style         = nullptr;   // the frontend's (PadStyle); nullptr = the RetroPad
    float          extra_width    = 0.0f;
    float          extra_height   = 0.0f;
    const char*    menu_label     = nullptr;  // the menu button's label, the same way
    bool           menu_held      = false;
    bool           menu_pressed   = false;
    // The frontend's look: the theme's pad colors at these opacities,
    // the same in every layout (alpha and `overlay` aren't used then).
    // nullptr: the layout's own alpha (piccoletto).
    const PadLook* look           = nullptr;
    // pad_layout_play's result for pad_layout_draw: a finger's stick position
    // (-1..1, [left / right][x / y]) while `held` has the stick, and whether
    // this frame was played already (pad_layout_draw then doesn't play it again).
    float          finger_stick[2][2] = {};
    bool           played         = false;
    // SLIDE GRACE (pad_grace.h): the buttons fingers slid off, still held
    // (in `held` too); grace.graced has them.
    PadGrace       grace;
};

constexpr int32_t PAD_MAX_PARTS = 32;   // `held`'s bits

constexpr float PAD_SCALE_MIN = 0.5f;
constexpr float PAD_SCALE_MAX = 2.0f;
constexpr float PAD_ALPHA_MIN = 0.1f;

// --- pad_layout.cpp: the layout's data, its edits and the frames ------------

// Back to the defaults (every group in place, the default alpha).
void pad_layout_reset(PadLayout* layout);

// The user's changes from / to the layouts file (its own section).
void pad_layout_load(PadLayout* layout, const SettingsFile* file);
void pad_layout_save(const PadLayout* layout, SettingsFile* file);
const char* pad_group_key(PadGroup group);   // its name in that file

// The opacity from the frontend's setting: the default, and the alpha too
// unless EDIT LAYOUT set one for this layout.
void pad_layout_set_default_alpha(PadLayout* layout, float alpha);

// Whether any shown part belongs to `group` (a layout without sticks has
// none; in a six-face style L / R count in the face buttons' group, where
// they sit). EDIT LAYOUT and the d-pad's touch area go by the shown parts.
bool pad_layout_has_group(const PadLayout* layout, PadGroup group);
// The same, hidden or not: whether its style has it (ELEMENTS lists those).
bool pad_layout_offers_group(const PadLayout* layout, PadGroup group);

// A part's rectangle with its group's change applied, in reference dp.
void pad_layout_part_rect(const PadLayout* layout, int32_t part, float* x, float* y, float* width, float* height);

// Part `part` as it's shown, in `shown` (the action / menu button with the
// frontend's label, a button with its style's); false = not shown (an
// action / menu button without a label, a button or stick its style lacks).
bool pad_layout_shown_part(const PadLayout* layout, int32_t part, PadPart* shown);

// A group's bounding box with its change applied, in reference dp: its shown
// parts' (as pad_layout_has_group counts them); all 0 when it has none.
void pad_layout_group_rect(const PadLayout* layout, PadGroup group, float* x, float* y, float* width, float* height);

// The group that picks a part's colors: its own, except in a six-face style,
// where the parts on L / R sit in the face buttons' grid and take the face
// colors. Draw with a copy of the part whose `group` is this one.
PadGroup pad_layout_color_group(const PadLayout* layout, const PadPart* part);

// The way a d-pad's arm is from its middle square: RetroPadButton up / down /
// left / right's bit, whatever button it plays (a second d-pad's play others);
// 0: the middle, or no part of a d-pad.
uint32_t pad_layout_arm_way(const PadLayout* layout, int32_t part);

// Reference dp -> the screen's retro pixels: x_retro = x + dp * dp_scale.
struct PadFrame
{
    float x;
    float y;
    float dp_scale;   // retro pixels per dp
};

// The frame that fits a `width` x `height` dp layout into (x, y, room_width,
// room_height) retro pixels, centered.
PadFrame pad_frame_fit_into(float width, float height, float x, float y, float room_width, float room_height);

// The same over the whole screen.
PadFrame pad_frame_fit(const TouchUi* ui, float width, float height);

// As big as it fits on the screen, centered across and at the bottom (the
// landscape pads: what's left over goes under the title bar's row).
PadFrame pad_frame_fit_bottom(const TouchUi* ui, float width, float height);

// Reference dp to the screen's retro pixels.
float pad_x(const PadFrame* frame, float dp);
float pad_y(const PadFrame* frame, float dp);
float pad_size(const PadFrame* frame, float dp);

// --- pad_layout_parts.cpp: how a part looks ---------------------------------

// The yellow of a lit part (and of what EDIT LAYOUT has picked): the same in
// every theme, as in piccolo's pad picture. (A part drawn with a look takes the
// theme's held color instead.)
constexpr uint32_t PAD_PART_LIT = 0xFFFFDC50u;

// A part's side left open (a d-pad arm's, toward the middle square, whose
// outline it shares): no face and no outline on that line.
enum class PadSide
{
    none,
    top,
    bottom,
    left,
    right,
};

// One part at screen position (retro pixels), at `alpha`; `held` lit;
// `overlay`: in the button color (over a picture) instead of the field color
// (on the pad's body). A stick's nub is drawn at (stick_x, stick_y), -1..1
// from the middle. With `look`: the theme's pad colors for the part's kind at
// its opacities instead (alpha and overlay unused), each part outlined. The
// kind comes from part->group (d-pad, face: by its RetroPad button, shoulders,
// center), part->kind (stick, action, menu); see pad_layout_color_group for a
// six-face style's L / R. `open`: a side left open (see PadSide).
void pad_part_draw_open(const TouchUi* ui, const PadPart* part, float x, float y, float width, float height, float alpha,
                        bool held, bool overlay, float stick_x, float stick_y, const PadLook* look, PadSide open);

// The look of an added button (or a square of the frontend's) as a part's; its
// corners are the button's own (PadExtra::rounding).
PadLook pad_buttons_look(const PadButtonsLook* buttons, bool smooth);

// The label's font pixel (window pixels) for a shown part: its `size`'s, or the
// biggest one that keeps every label of its group inside its button (Andrés,
// 2026-12-26: SELECT and START at 50% ran past theirs). Goes in PadPart::label_pixel.
float pad_layout_label_pixel(const TouchUi* ui, const PadFrame* frame, const PadLayout* layout, const PadPart* shown);

// Where part `index` (as shown: `shown`, its label) is drawn, in retro
// pixels on whole window pixels: the d-pad's five squares all one size laid
// out from the middle one (with a look, the arms over the middle's outline:
// `open`), any other part grown by a pixel so its label sits exactly in its
// middle. Fingers keep using pad_layout_part_rect's exact rectangle. A second
// d-pad's squares the same way.
void pad_layout_part_screen_rect(const TouchUi* ui, const PadFrame* frame, const PadLayout* layout, int32_t index,
                                 const PadPart* shown, float* x, float* y, float* width, float* height, PadSide* open);

// A flat block (the pad's body, a bezel) in reference dp.
void pad_block(const TouchUi* ui, const PadFrame* frame, float x, float y, float width, float height, uint32_t argb);

// A button in reference dp (touch_ui_button with the frame applied).
bool pad_button(const TouchUi* ui, const PadFrame* frame, const char* id, float x, float y, float width, float height,
                const char* label, TouchButton style, TouchText size);

// --- pad_layout_play.cpp: the layout being played ---------------------------

// The d-pad's directions under a finger at (dx, dy) from its middle, in
// halves of its size (-1..1 at its edges, y down): a bit each for
// RetroPadButton up / down / left / right. Eight 45-degree sectors, so the
// diagonals press two; nothing within PAD_DPAD_DEADZONE of the middle (a
// resting thumb).
constexpr float PAD_DPAD_DEADZONE = 0.15f;
uint32_t pad_dpad_directions(float dx, float dy);

// Only two face buttons (NES / Game Boy, PC Engine):
// a finger between them presses both, as on the web page's pad
// (piccolo-pad.js): within PAD_PAIR_REACH x the distance between their
// middles of both middles. Elsewhere each button is its own.
constexpr float PAD_PAIR_REACH = 0.62f;
bool pad_pair_zone(float x, float y, float a_x, float a_y, float b_x, float b_y);

// The face buttons take a finger in an invisible zone bigger than the block
// they draw (Andrés, 2026-11-25: "oversized zones so you can press B+A"):
// PAD_FACE_REACH x the block's shorter side more on every side. Neighbours'
// zones overlap, so a thumb between two presses both (any style: SNES' B+A
// too); the diamond's middle stays out of all four.
constexpr float PAD_FACE_REACH = 0.25f;
// A face button's touch zone from its block (retro pixels, top left and size).
void pad_face_zone(float x, float y, float width, float height, float* zone_x, float* zone_y, float* zone_width,
                   float* zone_height);

// Plays the layout this frame, without drawing it (no ImGui): the parts
// ui->fingers hold. ui->pad (when set) is rebuilt: cleared, then the RetroPad
// buttons the fingers hold pressed and a held stick's position put in its
// analog axes. A finger that goes down on a stick becomes its owner
// (ui->fingers), ui->fingers->presses counts the parts newly held, and
// layout->held, action_*, menu_* and finger_stick are set for this frame.
// Call it once a frame after the fingers' events and before reading ui->pad,
// so the pad never waits for (or depends on) the drawing.
// SLIDE GRACE (pad_grace.h, ui->pad_grace_ms at ui->now_ms): a button a finger
// slid off stays held (in ui->pad and `held`) while layout->grace.graced has
// it; ui->fingers->crossings counts the fingers that slid onto another part
// (their new parts count in `presses` too).
void pad_layout_play(const TouchUi* ui, const PadFrame* frame, PadLayout* layout);

// Whether a finger at (x, y) (the screen's retro pixels) would take a shown
// part: the d-pad's box, a face button's bigger zone, any other part's
// rectangle. What lies under the pad (piccoletto's HUD card) leaves such a
// finger to the pad.
bool pad_layout_part_at(const PadFrame* frame, const PadLayout* layout, float x, float y);

// Draws the layout's parts (at its alpha, the held ones lit: what
// pad_layout_play found, and ui->lit); the action button only with
// layout->action_label set, labelled with it. A frame not played yet is
// played first (pad_layout_play, the same results), so a caller that only
// draws still gets ui->pad; a caller that plays first gets it every frame,
// drawn or not.
void pad_layout_draw(const TouchUi* ui, const PadFrame* frame, PadLayout* layout);
