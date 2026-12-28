#pragma once

// A line of text that names a key or a button: the name is drawn as a chip,
// so it reads as something to press (Andrés, 2026-12-28), never as one more
// word. The name goes in the text between two marks (key_text_mark), in place
// of a translated text's %s. The hold ring (pixel_font_imgui_hold_ring) is in
// the accent color, as everywhere. No GUI state: whoever draws the line calls it.

#include <cstddef>
#include <cstdint>

// `key` between its marks, for a text's %s ("PRESS %s TO PLAY").
void key_text_mark(char* out, size_t out_size, const char* key);

// How the chip looks where the line is drawn, retro pixels: as here in cards
// and screens, the button guide's own there.
struct KeyTextChip
{
    float height = 10.0f;
    float lip = 2.0f;     // its bottom rows, darker
    float left = 4.0f;    // from its left edge to the name
    float sides = 8.0f;   // its width more than the name's
    float label_up = 1.0f;   // the name this much above the line's words
};

// `text` names a key.
bool key_text_marked(const char* text);

// The byte at `index` is inside a key's name: no place to cut the line.
bool key_text_inside(const char* text, size_t index);

// Retro pixels. A text without marks is as wide as pixel_font_measure says.
float key_text_width(const char* text, const KeyTextChip* chip);

// A line's height, its chips included, and the text's next line no wider than
// `width` in `line`: cut at a space (or '\n'), never inside a key's name. False: no more.
constexpr float KEY_TEXT_LINE = 12.0f;
bool key_text_next_line(const char** text, const KeyTextChip* chip, float width, char* line, size_t line_size);
// How tall `text` is in lines `width` wide.
float key_text_height(const char* text, const KeyTextChip* chip, float width);
// Those lines, as key_text_draw.
void key_text_draw_lines(const char* text, const KeyTextChip* chip, float x, float y, float width, float block, uint32_t color);

// Inside a layer (or a window in the pixel font), from (x, y) in window pixels, y the words' top; the chip
// starts one retro pixel above it. `color`: the words'; `fade`: 0..1, all of it.
void key_text_draw(const char* text, const KeyTextChip* chip, float x, float y, float block, uint32_t color, float fade);
