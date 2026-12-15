#pragma once

// The HD font's letters drawn into a coverage bitmap at any size, with no
// ImGui: hd_font_imgui.cpp puts them in ImGui's atlas, pixel_font_preview
// (--hd) in a PNG, so both show the same pixels.

#include <cstdint>

// Draws `codepoint` into `pixels`: `width` x `height` bytes of coverage
// (0 = clear, 255 = solid), one row after the other, the pixel font's cell from
// its top left. `block` is the size of a retro pixel in output pixels (the
// UI's block times the display's pixel density, so it may be fractional); the
// bitmap covers PIXEL_FONT_GLYPH_WIDTH x PIXEL_FONT_CELL_HEIGHT blocks.
void hd_glyph_shape_draw(uint32_t codepoint, float block, int32_t width, int32_t height, unsigned char* pixels);
