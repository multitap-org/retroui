#pragma once

// Every touch pad layout, with its defaults (from piccoletto's mockups) and
// the user's changes (EDIT LAYOUT), one per mode and orientation. piccoletto
// uses them all; piccolo the ones over (or under) the game: the remote_ ones.

#include <cstdint>

#include <string>

#include "pad_arrangement.h"
#include "pad_layout.h"

struct SettingsFile;

enum class PadLayoutId
{
    gamepad_portrait,
    gamepad_landscape,
    remote_below,               // portrait, under the picture
    remote_overlay_portrait,    // portrait over a tall picture (the DS's bottom screen)
    remote_overlay_landscape,   // landscape, over the picture
    // One controller's own buttons, bigger (pad_arrangement.h); piccolo's.
    arranged_below,               // portrait, under the picture
    arranged_overlay_landscape,   // landscape, over it
    count,
};
constexpr int32_t PAD_LAYOUT_COUNT = static_cast<int32_t>(PadLayoutId::count);

struct PadLayouts
{
    PadLayout layouts[PAD_LAYOUT_COUNT];
    // Each group's corners, 0..1, the same in every layout (EDIT LAYOUT's ROUNDING; Andrés, 2026-12-26).
    float     rounding[PAD_GROUP_COUNT] = {};
    // The controller's (pad_layouts_arrange): what it is, and the arranged_ layouts' parts and names from it.
    PadArrangement arrangement;
    PadPart        arranged_parts[2][PAD_MAX_PARTS] = {};
    std::string    arranged_names[2];
};

// The defaults; then pad_layout_load() each one.
void pad_layouts_init(PadLayouts* layouts);

PadLayout* pad_layouts_get(PadLayouts* layouts, PadLayoutId id);

// The arranged_ layouts are this controller's from now on, with the user's
// changes to it from `file`; without a face, there is none and pad_layouts_place
// gives the whole RetroPad.
void pad_layouts_arrange(PadLayouts* layouts, const PadArrangement* arrangement, const SettingsFile* file);

// Every layout's user changes from / to the frontend's layouts file (each in
// its own section, the corners in [rounding]; the file's name and saving it stay the frontend's).
void pad_layouts_load_file(PadLayouts* layouts, const SettingsFile* file);
void pad_layouts_save_file(const PadLayouts* layouts, SettingsFile* file);
// EDIT LAYOUT's RESET: every layout's first places, square corners.
void pad_layouts_reset(PadLayouts* layouts);

// Where the pad goes around a picture (REMOTE PLAY's stream, piccolo's game):
//   landscape: remote_overlay_landscape over the picture, at the bottom;
//   portrait:  remote_below at the bottom, the picture all the room above it
//              (picture_height), if the pad stays big enough for fingers there,
//              else remote_overlay_portrait over the picture.
// With a controller arranged (pad_layouts_arrange), its layouts in the first
// two; the overlay over the picture keeps the whole RetroPad.
struct PadPlacement
{
    PadLayoutId id             = PadLayoutId::remote_overlay_landscape;
    PadFrame    frame          = {};
    bool        below          = false;   // under the picture
    float       picture_height = 0.0f;    // retro pixels the picture keeps at the top (below; else the screen's)
};

// Under this the pad below the picture would be too small for fingers
// (retro pixels per dp; the mockups' size is 0.5).
constexpr float PAD_MIN_BELOW_SCALE = 0.3f;

// Upright, the least of the screen's height a picture taller than the screen
// is wide keeps above the pad (a wider one keeps its own height across the top).
constexpr float PAD_BELOW_LEAST_PICTURE = 0.4f;

// `width` x `height`: the screen in retro pixels; `aspect` the picture's
// (width / height; 0 = unknown, square); `gap` retro pixels between the
// picture and a pad below it (piccoletto puts its status line there).
PadPlacement pad_layouts_place(PadLayouts* layouts, float width, float height, float aspect, float gap);
