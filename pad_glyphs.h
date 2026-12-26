#pragma once

// The glyphs of the overlay's actions (pad_extras.h), in one color, the
// theme's (Andrés, 2026-12-18): the shipped ones (icons/actions, ui_icons.h)
// and the user's own, PNGs (32 x 32 or 16 x 16, only their alpha counts) in a
// folder the frontend names.

#include <cstdint>
#include <string>
#include <vector>

#include "ui_icons.h"

struct PadGlyph
{
    std::string id;         // the file's name without .png
    UiPicture   picture;
    bool        own = false;   // the user's
};

struct PadGlyphs
{
    std::vector<PadGlyph> glyphs;   // the shipped ones, then the user's by name
};

// The shipped glyphs, and the PNGs in `folder` ("" or missing: none). One
// named as a shipped glyph replaces it; one of another size is skipped (logged).
void pad_glyphs_load(PadGlyphs* glyphs, const char* folder);

// By its id; nullptr: there's none ("" too).
const PadGlyph* pad_glyphs_find(const PadGlyphs* glyphs, const char* id);
