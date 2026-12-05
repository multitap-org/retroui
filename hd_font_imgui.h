#pragma once

// The HD font: M PLUS 1 Code (SIL Open Font License, fonts/OFL.txt), anti-
// aliased, as a Dear ImGui font that keeps the pixel font's grid, so
// switching a theme to it moves nothing:
//   - every character advances exactly as the pixel font does (6 retro pixels),
//     the glyph centered in that cell, and a line is 8 retro pixels;
//   - capitals stand about 6 retro pixels tall, baseline where the pixel font's is;
//   - lowercase draws as capitals, like the pixel font (the UI's text is
//     written in either case and looks the same);
//   - the pixel font's own glyphs (symbols, spinner, PS shapes) are merged in,
//     for every character the TTF is not asked to draw.
// Text in this font is drawn with linear sampling (retro_ui_hd_font_active).
//
// Call after pixel_font_imgui_add(); the file is fonts/MPLUS1Code.ttf next to
// the program (HD_FONT_FILE_NAME).

struct ImFont;

constexpr const char* HD_FONT_FOLDER = "fonts";
constexpr const char* HD_FONT_FILE_NAME = "MPLUS1Code.ttf";

// Loads the TTF at `ttf_path` into ImGui's atlas. Returns nullptr (and logs)
// when the file is missing or broken: the pixel font stays in use then.
ImFont* hd_font_imgui_add(const char* ttf_path);
