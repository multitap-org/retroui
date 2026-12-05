#pragma once

// The HD font's own letters: hand-drawn at double resolution. Each glyph is
// a 10 x 10 picture of "half pixels" that takes the place of the pixel font's
// 5 x 5 letter, so a half pixel is half a retro pixel and the cell is
// 12 x 16 of them: 4 rows above the letter for accents, the 10 of the
// letter, 2 below it. The advance (12 half pixels) and the line (16) are
// the pixel font's, so nothing moves when a theme changes font.
//
// Every character the pixel font draws has a hand-drawn picture here (accented
// letters reuse the rounded base letter, lowercase its capital). Anything
// else (a code point neither font knows, the missing-glyph box) comes out as
// the pixel font's 5 x 5 glyph with each pixel doubled, so nothing breaks.

#include <cstdint>

constexpr int32_t HD_GLYPH_COLUMNS = 10;   // the letter's width, in half pixels
constexpr int32_t HD_GLYPH_ROWS    = 10;   // the letter's height
constexpr int32_t HD_MARK_ROWS     = 4;    // above the letter, for accents
constexpr int32_t HD_BELOW_ROWS    = 2;    // below the letter (cedilla)
constexpr int32_t HD_CELL_ROWS     = 16;   // marks + letter + below

// Builds the glyphs from the readable table in hd_glyphs.cpp, checking it
// (rows of exactly 10 '#'/'.' characters, nothing defined twice, accented
// letters built on letters that exist). Returns false and logs the first
// problem. Call pixel_font_init() first. Safe to call again.
bool hd_glyphs_init();

// The cell for `codepoint` (lowercase draws as its capital), one row per
// entry: bit 9 is the leftmost half pixel, bit 0 the rightmost. Returns true
// when the letter is hand-drawn here (table or accented capital), false when
// it is the pixel font's glyph doubled (or the pixel font's missing box).
bool hd_glyph_rows(uint32_t codepoint, uint16_t rows[HD_CELL_ROWS]);

// True when `codepoint` is drawn from a hand-drawn picture (its own, its
// base letter's or its capital's), false when it falls back to the doubled
// pixel font.
bool hd_glyph_drawn(uint32_t codepoint);

// The hand-drawn glyphs (tests, previews).
uint32_t hd_glyph_count();
uint32_t hd_glyph_codepoint(uint32_t index);
