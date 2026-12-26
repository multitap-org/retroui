#pragma once

#include <cstddef>

// The pixel font (pixel_font.h) as a Dear ImGui font.
//
// Plugged in as a custom ImFontLoader: whenever ImGui needs a glyph at some
// size, we draw it from the 5x5 table with square blocks of `size / 7` pixels.
// So the font is crisp at every whole-number scale; use it at sizes that are
// multiples of PIXEL_FONT_IMGUI_UNIT (8 pixels per line at 1x).
//
// Call after ImGui is initialized and after pixel_font_init().

struct ImFont;

constexpr float PIXEL_FONT_IMGUI_UNIT = 8.0f;   // font size at 1x (= PIXEL_FONT_LINE_HEIGHT)

// UTF-8 for the Unicode arrows the font draws with its own arrow glyphs.
constexpr const char* PIXEL_FONT_UTF8_ARROW_UP = "\xE2\x96\xB2";   // U+25B2
constexpr const char* PIXEL_FONT_UTF8_ARROW_DOWN = "\xE2\x96\xBC";   // U+25BC
constexpr const char* PIXEL_FONT_UTF8_ARROW_LEFT = "\xE2\x97\x80";   // U+25C0
constexpr const char* PIXEL_FONT_UTF8_ARROW_RIGHT = "\xE2\x96\xB6";   // U+25B6
// The X that closes something, at the size of the text: a window's close button,
// a sidebar's (one look for both).
constexpr const char* PIXEL_FONT_CLOSE = "X";
constexpr const char* PIXEL_FONT_UTF8_CHECK = "\xE2\x9C\x94";   // U+2714
constexpr const char* PIXEL_FONT_UTF8_MENU = "\xE2\x98\xB0";    // U+2630
constexpr const char* PIXEL_FONT_UTF8_ROTATE = "\xE2\x86\xBB";  // U+21BB
constexpr const char* PIXEL_FONT_UTF8_RESET = "\xE2\x86\xBA";   // U+21BA
// The link (U+1F517) by its Private Use Area copy, U+E00B: ImGui's characters
// are 16-bit, a literal U+1F517 would draw as the box (see PIXEL_FONT_LINK_BMP).
constexpr const char* PIXEL_FONT_UTF8_LINK = "\xEE\x80\x8B";    // U+E00B
// A file browser's rows (pixel_font.h): a folder, a file, an archive.
constexpr const char* PIXEL_FONT_UTF8_FOLDER = "\xEE\x80\x8D";    // U+E00D
constexpr const char* PIXEL_FONT_UTF8_FILE = "\xEE\x80\x8E";      // U+E00E
constexpr const char* PIXEL_FONT_UTF8_ARCHIVE = "\xEE\x80\x8F";   // U+E00F

// Adds the font to ImGui's atlas, and the icons (ui_icons_imgui.h). Returns nullptr (and logs) on failure.
ImFont* pixel_font_imgui_add();

// The hold spinner's frame for `progress` (0 .. 1) as UTF-8 text, to draw
// like any letter: "" at 0, the ring almost closed at 1.
void pixel_font_imgui_spinner(float progress, char out[4]);

// The hold ring at rest (U+E00C), where a held action's "(HOLD)" was.
constexpr const char* PIXEL_FONT_UTF8_HOLD_RING = "\xEE\x80\x8C";
// The ring of an action that acts when held: at rest at 0, else the spinner's
// frame for `progress` (0 .. 1). Every frame is as wide as the rest one.
void pixel_font_imgui_hold_ring(float progress, char out[4]);
// The bytes of the ring `text` starts with (at rest or filling), 0: none.
size_t pixel_font_imgui_ring_bytes(const char* text);
