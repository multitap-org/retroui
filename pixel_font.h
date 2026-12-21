#pragma once

// The pixel font: 5x5 capitals for the retro-style UI (drawn for piccolo,
// shared by multitap's frontends through retroui).
//
// Drawn for piccolo from scratch: every glyph was designed as "a 5x5 letter",
// not traced from any other font. (The retro UI recreates the FEEL of a classic
// emulator GUI, but that software is GPL: its font, logo and graphics are never
// copied. See CLAUDE.md.)
//
// Layout: each letter is 5x5 pixels inside an 8-pixel-tall cell: 2 rows above
// it for accents, 1 below for cedillas and the like. Text advances 6 pixels
// per character (1 pixel gap) and 8 per line. Characters are Unicode code
// points (text is UTF-8): ASCII, Latin-1 (accented letters for Western
// European languages, ¡ ¿ « » € ...), a few from Latin Extended-A (Œ Š Ž Ÿ)
// and the UI symbols below. Lowercase letters draw as capitals. Characters
// without a glyph draw as a crossed-out box, so missing ones are obvious.

#include <cstdint>

constexpr int32_t PIXEL_FONT_GLYPH_WIDTH  = 5;
constexpr int32_t PIXEL_FONT_GLYPH_HEIGHT = 5;   // the letter itself
constexpr int32_t PIXEL_FONT_MARK_ROWS    = 2;   // above the letter, for accents
constexpr int32_t PIXEL_FONT_CELL_HEIGHT  = 8;   // marks + letter + 1 row below
constexpr int32_t PIXEL_FONT_ADVANCE      = 6;   // glyph width + 1 pixel gap
constexpr int32_t PIXEL_FONT_LINE_HEIGHT  = 8;   // = the cell

// UI symbols, by their Unicode code points.
constexpr uint32_t PIXEL_FONT_ARROW_UP    = 0x25B2;   // BLACK UP-POINTING TRIANGLE
constexpr uint32_t PIXEL_FONT_ARROW_DOWN  = 0x25BC;   // BLACK DOWN-POINTING TRIANGLE
constexpr uint32_t PIXEL_FONT_ARROW_LEFT  = 0x25C0;   // BLACK LEFT-POINTING TRIANGLE
constexpr uint32_t PIXEL_FONT_ARROW_RIGHT = 0x25B6;   // BLACK RIGHT-POINTING TRIANGLE
constexpr uint32_t PIXEL_FONT_CHECK       = 0x2714;   // HEAVY CHECK MARK
constexpr uint32_t PIXEL_FONT_MENU        = 0x2630;   // TRIGRAM FOR HEAVEN (the "hamburger" menu)
constexpr uint32_t PIXEL_FONT_ROTATE      = 0x21BB;   // CLOCKWISE OPEN CIRCLE ARROW (rotate the screen)
constexpr uint32_t PIXEL_FONT_RESET       = 0x21BA;   // ANTICLOCKWISE OPEN CIRCLE ARROW (back to what it was)
constexpr uint32_t PIXEL_FONT_LINK        = 0x1F517;  // LINK SYMBOL (a URL, e.g. a device's beacon)
// The same link in the Private Use Area: Dear ImGui is built with 16-bit
// characters, so it reads U+1F517 as U+FFFD (the box). ImGui text uses this
// one (PIXEL_FONT_UTF8_LINK); pixel_font_draw_text() draws either.
constexpr uint32_t PIXEL_FONT_LINK_BMP    = 0xE00B;
// PlayStation's face buttons. Cross and circle are drawn bold: thin, they
// would be the letters X and O.
constexpr uint32_t PIXEL_FONT_PS_CROSS    = 0x2715;   // MULTIPLICATION X
constexpr uint32_t PIXEL_FONT_PS_CIRCLE   = 0x25CB;   // WHITE CIRCLE
constexpr uint32_t PIXEL_FONT_PS_SQUARE   = 0x25A1;   // WHITE SQUARE
constexpr uint32_t PIXEL_FONT_PS_TRIANGLE = 0x25B3;   // WHITE UP-POINTING TRIANGLE
// The hold ring (Private Use Area). At rest (PIXEL_FONT_HOLD_RING) an outline
// (dots; a thin ring in the HD glyphs): the action acts when held, not
// pressed. The spinner's frames fill the ring clockwise from the top; the last
// one is the O but for a pixel.
constexpr uint32_t PIXEL_FONT_SPINNER_FIRST  = 0xE000;
constexpr uint32_t PIXEL_FONT_SPINNER_FRAMES = 11;
constexpr uint32_t PIXEL_FONT_HOLD_RING      = 0xE00C;
// A file browser's rows (Private Use Area): a folder, a file, an archive (a zip, a 7z).
constexpr uint32_t PIXEL_FONT_FOLDER  = 0xE00D;
constexpr uint32_t PIXEL_FONT_FILE    = 0xE00E;
constexpr uint32_t PIXEL_FONT_ARCHIVE = 0xE00F;

// The hold ring (U+E00C at rest, the spinner's frames while held) is a
// capital's size (Andrés, 2026-12-17: "del tamaño de una mayúscula"): a 5 x 5
// circle like the O, one pixel thick, on the capitals' rows (2..6), with a
// letter's advance. It stands out by its color where it is drawn on its own
// (the palette's check color), not by its size. At rest it is solid all
// round; while held the part filled (clockwise from the top) is solid and the
// rest faint.
constexpr int32_t PIXEL_FONT_RING_WIDTH = 5;
constexpr uint8_t PIXEL_FONT_RING_FAINT = 90;   // coverage of a frame's part not filled yet
bool pixel_font_is_ring(uint32_t codepoint);
// A glyph's width and advance in pixels (the ring's are a letter's).
int32_t pixel_font_glyph_width(uint32_t codepoint);
int32_t pixel_font_advance(uint32_t codepoint);
// The ring's pixel (x, y) of its 5 x PIXEL_FONT_CELL_HEIGHT cell: 255 solid,
// PIXEL_FONT_RING_FAINT faint, 0 none.
uint8_t pixel_font_ring_pixel(uint32_t codepoint, int32_t x, int32_t y);
// The ring's fill for a code point: 1 at rest (solid all round), the frame's
// share while held, -1 for anything else.
float pixel_font_ring_progress(uint32_t codepoint);

// One cell row as 5 bits: bit 4 = leftmost pixel, bit 0 = rightmost. Row 0 is
// the top of the cell (accents), rows 2..6 the letter, row 7 below it.
// Returns false if `codepoint` has no glyph (the crossed-out box is returned then).
// Call pixel_font_init() once first.
bool pixel_font_glyph_rows(uint32_t codepoint, uint8_t rows[PIXEL_FONT_CELL_HEIGHT]);

// Builds the bit rows from the readable tables in pixel_font.cpp, checking
// them (rows of exactly 5 '#'/'.' characters, nothing defined twice, accented
// letters built on letters that exist). Returns false and logs the first
// problem if a table is malformed.
bool pixel_font_init();

// Decodes the next UTF-8 character of *text and moves past it. Invalid bytes
// (overlong forms, surrogates, past U+10FFFF included) come back as U+FFFD
// (no glyph: drawn as the box). 0 at the end, and only there.
uint32_t pixel_font_next_codepoint(const char** text);

// Draws UTF-8 `text` into a 32-bit pixel buffer (pitch in pixels), clipped to
// it. (x, y) is the top of the first line's cell; each font pixel becomes a
// scale x scale block. '\n' starts a new line.
void pixel_font_draw_text(uint32_t* pixels, int32_t width, int32_t height, int32_t pitch_pixels,
                          int32_t x, int32_t y, const char* text, uint32_t color, int32_t scale);

// Width and height in pixels `text` takes at `scale` (longest line, all lines).
void pixel_font_measure(const char* text, int32_t scale, int32_t* width, int32_t* height);

// The capital a letter is drawn as (a..z, à..þ, ÿ, œ, š, ž); any other code
// point comes back unchanged. The HD font (hd_font_imgui.h) uses it too, so
// both fonts show the same case.
uint32_t pixel_font_to_capital(uint32_t codepoint);

// Every code point that has its own glyph, in table order (previews, tests).
uint32_t pixel_font_glyph_count();
uint32_t pixel_font_glyph_codepoint(uint32_t index);
