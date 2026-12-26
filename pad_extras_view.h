#pragma once

// Draws the pad's loose buttons, menus and mouse areas (pad_extras.h) in the
// pad's colors and opacities (PadLook).

#include "pad_extras.h"
#include "pad_glyphs.h"
#include "touch_ui.h"

struct PadLook;

// The frontend's name and glyph for an action ("" when it has none).
struct PadExtraFace
{
    std::string label;
    std::string glyph;
    bool        on = false;   // a menu's entry that goes on until it's picked again (FAST FORWARD): lit
};

struct PadExtraFaces
{
    PadExtraFace              button;
    std::vector<PadExtraFace> entries;
};

// A glyph in a `side` square at (x, y), retro pixels.
void pad_glyph_draw(const TouchUi* ui, const PadGlyph* glyph, float x, float y, float side, uint32_t argb);

// All of them, `faces` one per extra. `play` lights the held ones and opens
// the held menus (nullptr: none, EDIT LAYOUT).
void pad_extras_draw(const TouchUi* ui, const PadExtras* extras, const std::vector<PadExtraFaces>* faces,
                     const PadGlyphs* glyphs, const PadExtrasPlay* play, const PadLook* look);
