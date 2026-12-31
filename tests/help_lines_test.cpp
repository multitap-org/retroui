// The help bar's lines: broken at spaces, cut with "…"; how many a width gets.

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "retro_ui_help_lines.h"
#include "test_check.h"

static void lines(const char* text, uint32_t columns, const char* first, const char* second)
{
    static char got[RETRO_UI_HELP_LINES_MAX][RETRO_UI_HELP_LINE_BYTES];
    retro_ui_help_lines(text, columns, 2, got);
    if (std::strcmp(got[0], first) != 0 || std::strcmp(got[1], second) != 0)
    {
        std::printf("FAIL \"%s\" in %u: \"%s\" / \"%s\"\n", text, columns, got[0], got[1]);
        g_test_failures++;
    }
}

static void line_count(uint32_t columns, uint32_t expected, const char* what)
{
    uint32_t got = retro_ui_help_line_count(columns);
    if (got != expected)
    {
        std::printf("FAIL %s: %u lines for %u letters, expected %u\n", what, got, columns, expected);
        g_test_failures++;
    }
}

int main()
{
    lines("", 10, "", "");
    lines("SHORT", 10, "SHORT", "");
    lines("EXACTLY 10", 10, "EXACTLY 10", "");
    lines("ONE TWO THREE", 8, "ONE TWO", "THREE");
    lines("ONE TWO THREE FOUR", 8, "ONE TWO", "THREE\xE2\x80\xA6");
    lines("ABCDEFGHIJKL", 8, "ABCDEFGH", "IJKL");
    lines("ABCDEFGHIJKLMNOPQRST", 8, "ABCDEFGH", "IJKLMNO\xE2\x80\xA6");
    lines("\xC3\x91\xC3\x91\xC3\x91 \xC3\x91", 4, "\xC3\x91\xC3\x91\xC3\x91", "\xC3\x91");   // letters, not bytes
    lines("ANY", 0, "", "");
    // How many lines a bar gets for its width, the panel's and the page's alike.
    line_count(38, 4, "a desktop panel at 1x");
    line_count(58, 3, "the same at 3x, letters at 2x");
    line_count(65, 2, "two whole lines");
    line_count(27, 5, "a phone upright");
    line_count(6, 6, "a sliver: the most");
    line_count(300, 2, "very wide: the least");
    line_count(0, 2, "no room");
    static char four[RETRO_UI_HELP_LINES_MAX][RETRO_UI_HELP_LINE_BYTES];
    if (retro_ui_help_lines("ONE TWO THREE FOUR FIVE", 8, 4, four) != 4 || std::strcmp(four[0], "ONE TWO") != 0 ||
        std::strcmp(four[2], "FOUR") != 0 || std::strcmp(four[3], "FIVE") != 0)
    {
        std::printf("FAIL four lines\n");
        g_test_failures++;
    }
    return test_result("help lines");
}
