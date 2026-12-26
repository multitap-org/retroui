#pragma once

// Where the row of squares over a game goes (stats_hud.h draws them): piccolo's
// overlay and piccoletto's REMOTE PLAY. Its own place until EDIT LAYOUT moves
// it as one block (PadEditorBlock), one place upright and another sideways
// (Andrés, 2026-12-25). All in retro pixels.
//
// After the frontend's squares there is one more, an arrow at the end of the row
// nearer the screen's edge, that folds the others into it and opens them again;
// it doesn't move (Andrés, 2026-12-26).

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
    // Set by the frontend every frame, kept in its settings:
    float size = 1.0f;       // the squares', PadButtonsLook's
    bool  folded = false;    // only the arrow shows
};

// What is on the screen with it.
struct HudSquaresRoom
{
    float            width = 0.0f;
    float            height = 0.0f;
    uint32_t         count = 0;               // the frontend's squares, without the arrow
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
// The whole row, folded or not.
StatsHudRect hud_squares_rect(const HudSquaresPlace* place, const HudSquaresRoom* room);

// Whether the row is nearer the left edge of a `width` wide screen: the arrow is at its left end then.
bool hud_squares_left(const StatsHudRect* row, float width);
// Of the row: the arrow, the frontend's square `index`, and what shows of it (all, or the arrow alone).
StatsHudRect hud_squares_arrow(const StatsHudRect* row, float width);
StatsHudRect hud_squares_square(const StatsHudRect* row, float width, uint32_t index);
StatsHudRect hud_squares_shown(const HudSquaresPlace* place, const StatsHudRect* row, float width);

// Dragged by (dx, dy) from `row`, where it is now; RESET: back to its own place, both ways up.
void hud_squares_move(HudSquaresPlace* place, const StatsHudRect* row, float dx, float dy, float width, float height);
void hud_squares_reset(HudSquaresPlace* place);

// In the layouts' file (pad_layouts_save_file's), its section [squares].
void hud_squares_load(HudSquaresPlace* place, const SettingsFile* file);
void hud_squares_save(const HudSquaresPlace* place, SettingsFile* file);
