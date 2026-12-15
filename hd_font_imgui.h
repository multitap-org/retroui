#pragma once

// The HD font: our pixel font, drawn rounded and anti-aliased, as a Dear ImGui
// font that keeps the pixel font's grid exactly, so switching a theme to it
// moves nothing:
//   - every character advances as the pixel font does (6 retro pixels) and a
//     line is 8 retro pixels, baseline where the pixel font's is;
//   - the glyphs are the pixel font's (same tables, lowercase as capitals,
//     accents, symbols, spinner, PS shapes), hand-drawn at double resolution
//     (hd_glyphs.h), and their outline is smoothed (hd_glyph_shape.cpp):
//     steps become slopes and curves, corners are slightly rounded;
//   - each glyph is drawn at the size it has on screen (the block times the
//     display's pixel density), never magnified.
// Text in this font is drawn with linear sampling (retro_ui_hd_font_active);
// below two output pixels per retro pixel there is no room to round and it
// draws the plain pixels.
//
// Call after pixel_font_imgui_add(). There is no file: the font is compiled in.

struct ImFont;

// Adds the HD font to ImGui's atlas. Returns nullptr (and logs) on failure:
// the pixel font stays in use then.
ImFont* hd_font_imgui_add();
