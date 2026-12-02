// The help bar's two lines: broken at spaces, cut with "…".

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "retro_ui_help_lines.h"

static int g_failures = 0;

static void lines(const char* text, uint32_t columns, const char* first, const char* second)
{
    char a[64] = {};
    char b[64] = {};
    retro_ui_help_lines(text, columns, a, b, sizeof(a));
    if (std::strcmp(a, first) != 0 || std::strcmp(b, second) != 0)
    {
        std::printf("FAIL \"%s\" in %u: \"%s\" / \"%s\"\n", text, columns, a, b);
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
    if (g_failures == 0)
    {
        std::printf("help lines: all checks passed\n");
    }
    return g_failures;
}
