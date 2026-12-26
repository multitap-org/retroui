#pragma once

// Where the row of squares over a game goes (stats_hud.h draws them): piccolo's
// overlay and piccoletto's REMOTE PLAY. Its own place until EDIT LAYOUT moves
// it as one block (PadEditorBlock), one place upright and another sideways
// (Andrés, 2026-12-25). All in retro pixels.

#include "pad_extras.h"
#include "pad_layout.h"
#include "settings_file.h"
#include "stats_hud.h"

struct HudSquaresPlace
{
    // Where EDIT LAYOUT left it, 0..1 of the room it can move in: [0] upright, [1] sideways.
    bool  moved[2] = {};
    float x[2] = {};
    float y[2] = {};
    float rounding = 0.0f;   // the squares' corners (pad_shape.h), either way up
};

// What is on the screen with it.
struct HudSquaresRoom
{
    float            width = 0.0f;
    float            height = 0.0f;
    float            row_width = 0.0f;
    bool             pad_below = false;       // the pad is under the picture...
    float            picture_height = 0.0f;   // ...which ends here
    const PadFrame*  frame = nullptr;
    const PadLayout* layout = nullptr;
    const PadExtras* extras = nullptr;        // the loose buttons; nullptr: none
};

// The room between the picture and a pad under it (pad_layouts_place's gap).
float hud_squares_gap(const HudSquaresPlace* place);

// Until it is moved: a row of its own between the picture and the pad under
// it; sideways the bottom right, under the face buttons (Andrés, 2026-12-26: R2
// and R1 have the top); over a tall picture (the DS) the top right. Moved left
// until no button of the pad is under it, shown or not: hiding the pad moves nothing.
StatsHudRect hud_squares_rect(const HudSquaresPlace* place, const HudSquaresRoom* room);

// Dragged by (dx, dy) from `row`, where it is now; RESET: back to its own place.
void hud_squares_move(HudSquaresPlace* place, const StatsHudRect* row, float dx, float dy, float width, float height);
void hud_squares_reset(HudSquaresPlace* place, float width, float height);

// In the layouts' file (pad_layouts_save_file's), its section [squares].
void hud_squares_load(HudSquaresPlace* place, const SettingsFile* file);
void hud_squares_save(const HudSquaresPlace* place, SettingsFile* file);
