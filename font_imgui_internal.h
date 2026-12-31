#pragma once

// What the UI's two fonts share as ImGui fonts (pixel_font_imgui.cpp, which
// defines it, and hd_font_imgui.cpp): the same letters on the same cells, so a
// text takes the same room in both; only how a glyph is drawn differs.
// Private: never included by a frontend.

#include <cstdint>

#include "imgui.h"
#include "imgui_internal.h"   // ImFontLoader

#include "pixel_font.h"

// Whole-number pixel size of one font pixel for a requested font size.
int32_t font_imgui_block(float font_size);
// ImFontLoader's FontSrcGetGlyphIndexFromCodepoint: ImGui reserves glyph index
// 0 for "not found", so index = code point + 1.
int font_imgui_glyph_index(ImFontAtlas* atlas, ImFontConfig* src, ImWchar codepoint);
// ImFontLoader's FontBakedInit, the line metrics: the 8-pixel cell is the line
// (2 rows for accents above the letter, 1 below it).
bool font_imgui_baked_init(ImFontAtlas* atlas, ImFontConfig* src, ImFontBaked* baked, void* loader_data);
// The glyph's rows in `rows`. True when none has a pixel (the space).
bool font_imgui_glyph_blank(uint32_t codepoint, uint8_t rows[PIXEL_FONT_CELL_HEIGHT]);
// The font's config and its loader but for FontSrcInit and FontBakedLoadGlyph,
// each font's own. ImGui keeps the loader's address while the font lives.
void font_imgui_config(ImFontConfig* config, ImFontLoader* loader, const char* name);
