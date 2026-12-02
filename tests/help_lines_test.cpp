// The help bar's two lines: broken at spaces, cut with "…".

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "retro_ui_help_lines.h"

static int g_failures = 0;

static void lines(const char* text, uint32_t columns, const char* first, const char* second)
{
    static char got[RETRO_UI_HELP_LINES_MAX][RETRO_UI_HELP_LINE_BYTES];
    retro_ui_help_lines(text, columns, 2, got);
    if (std::strcmp(got[0], first) != 0 || std::strcmp(got[1], second) != 0)
    {
        std::printf("FAIL \"%s\" in %u: \"%s\" / \"%s\"\n", text, columns, got[0], got[1]);
        g_failures++;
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
    static char four[RETRO_UI_HELP_LINES_MAX][RETRO_UI_HELP_LINE_BYTES];
    if (retro_ui_help_lines("ONE TWO THREE FOUR FIVE", 8, 4, four) != 4 || std::strcmp(four[0], "ONE TWO") != 0 ||
        std::strcmp(four[2], "FOUR") != 0 || std::strcmp(four[3], "FIVE") != 0)
    {
        std::printf("FAIL four lines\n");
        g_failures++;
    }
    if (g_failures == 0)
    {
        std::printf("help lines: all checks passed\n");
    }
    return g_failures;
}
