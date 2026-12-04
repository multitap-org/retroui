// loading_view_bar_fill: the bar's lit part, known and unknown progress.

#include <cstdint>
#include <cstdio>

#include "loading_view.h"

static int g_failures = 0;

static void check(float progress, uint64_t now_ms, float width, float want_x, float want_lit, const char* what)
{
    float x = -1.0f;
    float lit = -1.0f;
    loading_view_bar_fill(progress, now_ms, width, &x, &lit);
    if (x != want_x || lit != want_lit)
    {
        std::printf("FAILED: %s: x %.1f lit %.1f, expected x %.1f lit %.1f\n", what, static_cast<double>(x),
                    static_cast<double>(lit), static_cast<double>(want_x), static_cast<double>(want_lit));
        g_failures++;
    }
}

int main()
{
    check(0.0f, 0, 116.0f, 0.0f, 0.0f, "nothing done");
    check(0.5f, 0, 116.0f, 0.0f, 58.0f, "half done");
    check(0.333f, 0, 116.0f, 0.0f, 38.0f, "whole retro pixels (38.6 down)");
    check(1.5f, 0, 116.0f, 0.0f, 116.0f, "never past full");
    // Unknown: a 24-pixel block, 92 of room, across in 600 ms and back.
    check(-1.0f, 0, 116.0f, 0.0f, 24.0f, "unknown starts at the left");
    check(-1.0f, 600, 116.0f, 92.0f, 24.0f, "at the right half way");
    check(-1.0f, 300, 116.0f, 46.0f, 24.0f, "in the middle going");
    check(-1.0f, 900, 116.0f, 46.0f, 24.0f, "in the middle coming back");
    check(-1.0f, 1200, 116.0f, 0.0f, 24.0f, "back at the left");
    check(-1.0f, 0, 10.0f, 0.0f, 10.0f, "a bar narrower than the block");
    if (g_failures != 0)
    {
        return 1;
    }
    std::printf("loading view: all checks passed\n");
    return 0;
}
