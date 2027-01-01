#pragma once

// What the user adds to the touch pad in EDIT LAYOUT (Andrés, 2026-12-18):
// loose buttons that play an action, menus of actions (radial or linear) and
// areas that move the mouse. One set per core (or per game); each one keeps a
// place for the screen upright and one for it sideways.
//
// Nothing here knows what an action does: it's a kind and an id, and the
// frontend plays them (piccolo: overlay_run.h). pad_extras_play says which
// buttons the fingers hold and what was picked in a menu: a menu opens while
// its button is held, sliding to an entry lights it, letting go picks it.
//
// Sizes are retro pixels. No GUI (pad_extras_view.h draws them).

#include <cstdint>
#include <string>
#include <vector>

#include "touch_fingers.h"

struct SettingsFile;

enum class PadExtraKind
{
    combo,    // `id`: the frontend's combo
    macro,    // ... its macro
    turbo,    // a RetroPad button's number, repeated
    hotkey,   // the frontend's action (FAST FORWARD, SAVE STATE...)
    key,      // a key of the keyboard, by its name
    mouse,    // a mouse button: "left", "right", "middle"
    count,
};
constexpr int32_t PAD_EXTRA_KIND_COUNT = static_cast<int32_t>(PadExtraKind::count);

struct PadExtraAction
{
    PadExtraKind kind = PadExtraKind::hotkey;
    std::string  id;
    std::string  label;   // the user's; "" = the frontend's name for the action
    std::string  glyph;   // pad_glyphs.h; "" = the action's own, "none" = only text
};

enum class PadExtraShape
{
    button,
    ring,         // RADIAL: a hexagon (with SMOOTH, a circle), a sector for each entry
    list,         // LINEAR: a column
    mouse_area,
    count,
};

struct PadExtra
{
    PadExtraShape               shape = PadExtraShape::button;
    PadExtraAction              action;    // a button's; a menu's has only its label and glyph
    std::vector<PadExtraAction> entries;   // a menu's
    float x[2] = {0.5f, 0.5f};             // its middle, 0..1 of the screen: [0] upright, [1] sideways
    float y[2] = {0.5f, 0.5f};
    // A mouse area has its own size, kept in the file; a button's or a menu's, and its corners
    // (pad_shape.h, 0..1), are pad_extras_share's.
    float size = 1.0f;
    float rounding = 0.0f;
};

constexpr size_t PAD_EXTRAS_MAX = 16;
constexpr size_t PAD_EXTRA_RING_MAX = 6;   // a hexagon's sectors (Andrés, 2026-12-26: a circle of pixels looked bad)
constexpr size_t PAD_EXTRA_LIST_MAX = 12;
constexpr float  PAD_EXTRA_SIZE_MIN = 0.5f;
constexpr float  PAD_EXTRA_SIZE_MAX = 3.0f;

constexpr float  PAD_EXTRA_SIDE = 22.0f;   // a button's at 100%: the squares' over the game (Andrés, 2026-12-26)

struct PadExtras
{
    std::vector<PadExtra> extras;
};

// The buttons' and menus' size and corners, one for all of them (Andrés,
// 2026-12-26); a mouse area has its own size.
void pad_extras_share(PadExtras* extras, float size, float rounding);

size_t pad_extra_entries_max(PadExtraShape shape);
bool   pad_extra_is_menu(const PadExtra* extra);

// The set kept in `section` (none: empty), and back into it (what the section held goes).
void pad_extras_load(PadExtras* extras, const SettingsFile* file, const char* section);
void pad_extras_save(const PadExtras* extras, SettingsFile* file, const char* section);

// A set to pick from later (piccolo's global elements): where `extra` goes in
// `kept`: over the same one, wherever it is on the screen, or the one of its kind
// with the label the user gave it; else after the last. PAD_EXTRAS_MAX: no room.
size_t pad_extras_keep_index(const PadExtras* kept, const PadExtra* extra);
// The same but for their places: what they are, play and look like.
bool   pad_extra_same(const PadExtra* a, const PadExtra* b);

struct PadExtraRect
{
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
};

// Which of two saved places a screen uses: 0 upright, 1 sideways (wider than
// tall; a square one is upright). One rule for the pad, what is added to it and
// the squares, so they never take different sides.
int32_t pad_screen_side(float width, float height);

// Where one is on a `width` x `height` screen, kept inside it.
PadExtraRect pad_extra_rect(const PadExtra* extra, float width, float height);
// A place for `index` on a `width` x `height` screen where it is on none of the
// others: from the middle to the sides (sideways a little lower: EDIT LAYOUT's
// toolbar has the middle). The screen's other way up keeps its own.
void pad_extras_find_place(PadExtras* extras, size_t index, float width, float height);
// Those exactly on an earlier one there get a place of their own (Andrés,
// 2026-12-26: buttons added upright were one on another sideways).
void pad_extras_unstack(PadExtras* extras, float width, float height);
// A radial menu open: a hexagon flat at the top and bottom, its middle (x, y),
// from `inner` to `outer` (to its sides, not its corners). The first entry has
// the top sector, then clockwise; a sector with no entry is there too.
struct PadExtraHexagon
{
    float x = 0.0f;
    float y = 0.0f;
    float inner = 0.0f;
    float outer = 0.0f;
};
PadExtraHexagon pad_extra_hexagon(const PadExtra* extra, float width, float height);
// The part of `sector` on the line `y` (from the hexagon's middle), from its middle too; false: none.
bool pad_extra_sector_line(const PadExtraHexagon* hexagon, size_t sector, float y, float* left, float* right);
// Where an entry of its open menu is: a square in the middle of its sector, or a row in a column beside the button.
PadExtraRect pad_extra_entry_rect(const PadExtra* extra, size_t entry, float width, float height);
// The entry under a finger at (x, y), or the one that way; -1: none (a
// hexagon's middle or an empty sector, a column's button).
int32_t pad_extra_entry_at(const PadExtra* extra, float x, float y, float width, float height);

// One of them this frame.
struct PadExtraPlay
{
    uint64_t finger = 0;
    bool     held = false;     // a finger is on it (the one that went down there)
    bool     left = false;     // a menu's: that finger has left the button (near an edge the menu opens under it)
    int32_t  entry = -1;       // a menu's entry under that finger
    int32_t  picked = -1;      // a menu let go on this entry, this frame only
    float    last_x = 0.0f;    // the finger's, window pixels
    float    last_y = 0.0f;
    float    travel = 0.0f;    // a mouse area's: how far since it went down, retro pixels
    uint64_t down_ms = 0;
    bool     tapped = false;   // a mouse area tapped, this frame only (a left click)
};

struct PadExtrasPlay
{
    PadExtraPlay plays[PAD_EXTRAS_MAX];
    float        mouse_dx = 0.0f;   // the areas' movement this frame, window pixels
    float        mouse_dy = 0.0f;
};

// Before pad_layout_play: a finger that goes down on one is that one's until it
// lifts (the pad doesn't see it). `scale`: window pixels a retro pixel.
void pad_extras_play(const PadExtras* extras, PadExtrasPlay* play, TouchFingers* fingers, float width, float height,
                     float scale, uint64_t now_ms);

// The one at (x, y), retro pixels, the last added first; -1: none.
int32_t pad_extras_at(const PadExtras* extras, float x, float y, float width, float height);
