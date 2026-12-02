// side_panel_width: the share by the screen's shape (narrow 80%, square 60%,
// wide 40%, ultrawide 20%) and the minimum width. side_panel_help_lines: the help bar's lines.

#include <cmath>
#include <cstdio>

#include "side_panel.h"

static int g_failures = 0;

static void check(float screen_width, float screen_height, float expected, const char* what)
{
    float got = side_panel_width(screen_width, screen_height);
    if (std::fabs(got - expected) > 0.001f)
    {
        std::printf("FAILED: %s (%.0f x %.0f): %.1f, expected %.1f\n", what, static_cast<double>(screen_width),
                    static_cast<double>(screen_height), static_cast<double>(got), static_cast<double>(expected));
        g_failures++;
    }
}

static void check_lines(float text_width, float letter_width, int32_t expected, const char* what)
{
    int32_t got = side_panel_help_lines(text_width, letter_width);
    if (got != expected)
    {
        std::printf("FAILED: help lines, %s: %d, expected %d\n", what, static_cast<int>(got), static_cast<int>(expected));
        g_failures++;
    }
}

int main()
{
    check(640.0f, 360.0f, 256.0f, "16:9 is wide: 40%");
    check(480.0f, 360.0f, 288.0f, "4:3 is square: 60%");
    check(360.0f, 640.0f, 288.0f, "a tate screen is narrow: 80%");
    check(195.0f, 422.0f, 156.0f, "a phone upright: 80%");
    check(853.0f, 360.0f, 170.0f, "21:9 is ultrawide: 20%");
    check(700.0f, 280.0f, 150.0f, "2.5 in a small window: 20% (140) is under the minimum");
    check(1600.0f, 450.0f, 320.0f, "32:9: 20% over the minimum");
    check(422.0f, 195.0f, 168.0f, "a phone sideways (2.16) is wide: 40%");
    check(120.0f, 300.0f, 120.0f, "a screen narrower than the minimum: the whole width");
    check(0.0f, 360.0f, 0.0f, "no screen");
    check_lines(232.0f, 6.0f, 3, "a desktop panel at 1x");
    check_lines(232.0f, 4.0f, 2, "the same at 3x, letters at 2x");
    check_lines(132.0f, 4.8f, 5, "a phone upright");
    check_lines(40.0f, 6.0f, 6, "a sliver: the most");
    check_lines(900.0f, 3.0f, 2, "very wide: the least");
    check_lines(0.0f, 6.0f, 2, "no room");
    if (g_failures == 0)
    {
        std::printf("side panel: all checks passed\n");
        return 0;
    }
    return 1;
}
