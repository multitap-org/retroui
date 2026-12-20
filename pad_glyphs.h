#pragma once

// The glyphs of the overlay's actions (pad_extras.h): 32 x 32, one color, a
// bit per pixel, drawn in the theme's (Andrés, 2026-12-18). The shipped ones
// come from glyphs/actions/*.png; the user's own are PNGs like those (32 x 32
// or 16 x 16, only their alpha counts) in a folder the frontend names.

#include <cstdint>
#include <string>
#include <vector>

constexpr uint32_t PAD_GLYPH_SIDE = 32;

struct PadGlyphBits
{
    const char* id;
    uint32_t    rows[PAD_GLYPH_SIDE];   // the leftmost pixel is the highest bit
};

extern const PadGlyphBits PAD_GLYPHS_BUILTIN[];
extern const uint32_t     PAD_GLYPHS_BUILTIN_COUNT;

struct PadGlyph
{
    std::string id;         // the file's name without .png
    uint32_t    rows[PAD_GLYPH_SIDE] = {};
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
const PadGlyph* pad_glyphs_find(const PadGlyphs* glyphs, const std::string& id);
