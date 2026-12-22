// Small helpers without ImGui windows: the countdown's seconds, the UTF-8
// decoder, the link glyph, the palette's colors by index.

#include <cstdint>
#include <cstdio>

#include "host_utf8.h"
#include "imgui.h"
#include "imgui_internal.h"   // ImTextCharFromUtf8
#include "pixel_font.h"
#include "pixel_font_imgui.h"
#include "retro_ui.h"
#include "retro_ui_theme.h"

static int g_failures = 0;

static void check(bool ok, const char* what)
{
    if (!ok)
    {
        std::printf("FAILED: %s\n", what);
        g_failures++;
    }
}

static uint32_t decode_first(const char* text, const char** after)
{
    const char* cursor = text;
    uint32_t codepoint = host_utf8_next(&cursor);
    *after = cursor;
    return codepoint;
}

int main()
{
    // The countdown: 15 s asked at 1000 ms.
    check(retro_ui_seconds_left(1000, 1000, 15000) == 15, "countdown: all at the start");
    check(retro_ui_seconds_left(15500, 1000, 15000) == 1, "countdown: the last part second rounds up to 1");
    check(retro_ui_seconds_left(20000, 1000, 15000) == 0, "countdown: 0 once over");
    check(retro_ui_seconds_left(500, 1000, 15000) == 15, "countdown: a clock that went back says all, not 0");

    // UTF-8: what isn't a character is U+FFFD, and only the real end is 0.
    const char* after = nullptr;
    check(decode_first("A", &after) == 'A', "utf-8: ASCII");
    check(decode_first("\xC3\xA9", &after) == 0xE9u, "utf-8: two bytes");
    check(decode_first("\xE2\x96\xB6", &after) == 0x25B6u, "utf-8: three bytes");
    const char overlong_zero[] = "\xC0\x80X";
    check(decode_first(overlong_zero, &after) == 0xFFFDu && after == overlong_zero + 2,
          "utf-8: an overlong 0 is not the end of the text");
    check(decode_first("\xE0\x80\xAF", &after) == 0xFFFDu, "utf-8: an overlong '/' is not one");
    check(decode_first("\xED\xA0\x80", &after) == 0xFFFDu, "utf-8: a surrogate is not a character");
    check(decode_first("\xF4\x90\x80\x80", &after) == 0xFFFDu, "utf-8: past U+10FFFF is not a character");
    check(decode_first("\xF0\x9F\x98\x80", &after) == 0x1F600u, "utf-8: four bytes");

    // The link glyph: in the font by its Unicode code point and by the copy ImGui
    // reaches (its characters are 16-bit: U+1F517 itself is the box there).
    check(pixel_font_init(), "font: the table builds");
    uint8_t rows[PIXEL_FONT_CELL_HEIGHT] = {};
    check(pixel_font_glyph_rows(PIXEL_FONT_LINK, rows), "link: U+1F517 has a glyph");
    uint8_t copy_rows[PIXEL_FONT_CELL_HEIGHT] = {};
    pixel_font_glyph_rows(PIXEL_FONT_LINK_BMP, copy_rows);
    bool same = true;
    for (int32_t y = 0; y < PIXEL_FONT_CELL_HEIGHT; y++)
    {
        same = same && rows[y] == copy_rows[y];
    }
    check(same, "link: the Private Use Area copy is the same glyph");
    unsigned int imgui_char = 0;
    ImTextCharFromUtf8(&imgui_char, PIXEL_FONT_UTF8_LINK, nullptr);
    check(imgui_char == PIXEL_FONT_LINK_BMP && imgui_char <= IM_UNICODE_CODEPOINT_MAX,
          "link: PIXEL_FONT_UTF8_LINK is a character ImGui keeps");
    check(decode_first(PIXEL_FONT_UTF8_LINK, &after) == PIXEL_FONT_LINK_BMP, "link: the font decodes the UTF-8 too");

    // Every color index is a different field of the palette (two keys on one
    // field would make a theme file set the wrong color).
    RetroUiPalette palette = {};
    uint32_t count = retro_ui_palette_color_count();
    for (uint32_t i = 0; i < count; i++)
    {
        *retro_ui_palette_color(&palette, i) = 0xFF000000u | (i + 1);
    }
    bool distinct = true;
    for (uint32_t i = 0; i < count; i++)
    {
        distinct = distinct && retro_ui_palette_color_value(&palette, i) == (0xFF000000u | (i + 1));
    }
    check(distinct, "palette: every color index its own field");

    // The help line's floor: above the button guide's line, or what's kept
    // free at the bottom, whichever is taller; nothing shown: the screen's bottom.
    check(retro_ui_help_floor_for(720.0f, 0.0f, 0.0f, 2.0f) == 720.0f, "help floor: no guide, the screen's bottom");
    check(retro_ui_help_floor_for(720.0f, 0.0f, 13.0f, 2.0f) == 694.0f, "help floor: above the guide's line");
    check(retro_ui_help_floor_for(720.0f, 0.0f, 26.0f, 3.0f) == 642.0f, "help floor: above the guide's two lines");
    check(retro_ui_help_floor_for(720.0f, 40.0f, 13.0f, 2.0f) == 680.0f, "help floor: the room kept, when taller");
    check(retro_ui_help_floor_for(20.0f, 0.0f, 13.0f, 2.0f) == 0.0f, "help floor: never under the screen's top");
    // A window above it: moved up only when it reaches it, never past the top.
    check(retro_ui_keep_above(100.0f, 200.0f, 694.0f) == 100.0f, "keep above: clear of it, it stays");
    check(retro_ui_keep_above(600.0f, 200.0f, 694.0f) == 494.0f, "keep above: it ends at the floor");
    check(retro_ui_keep_above(494.0f, 200.0f, 694.0f) == 494.0f, "keep above: just there, it stays");
    check(retro_ui_keep_above(300.0f, 800.0f, 694.0f) == 0.0f, "keep above: taller than the room, at the top");

    if (g_failures != 0)
    {
        return 1;
    }
    std::printf("retro ui: all checks passed\n");
    return 0;
}
