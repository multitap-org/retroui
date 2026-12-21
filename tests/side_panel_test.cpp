// side_panel_width: 90% upright, else 230 retro pixels within 60% (70% on a phone) - 90%. side_panel_help_lines: the help bar's lines.

#include <cmath>
#include <cstdio>

#include "side_panel.h"

static int g_failures = 0;

static void check(float screen_width, float screen_height, float expected, const char* what, bool phone = false)
{
    float got = side_panel_width(screen_width, screen_height, phone);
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

static void check_move(uint32_t got, uint32_t expected, const char* what)
{
    if (got != expected)
    {
        std::printf("FAILED: arrows, %s: %u, expected %u\n", what, got, expected);
        g_failures++;
    }
}

// Three tabs (1, 2 open, 3) beside: 10 alone, 11 | 12 a pair, 13 alone.
static void test_moves()
{
    const SidePanelSpot spots[] = {
        {1, true, false, 0.0f, 0.0f, 24.0f, 20.0f},    {2, true, true, 0.0f, 22.0f, 24.0f, 20.0f},
        {3, true, false, 0.0f, 44.0f, 24.0f, 20.0f},   {10, false, false, 32.0f, 4.0f, 100.0f, 20.0f},
        {11, false, false, 32.0f, 28.0f, 48.0f, 20.0f}, {12, false, false, 84.0f, 28.0f, 48.0f, 20.0f},
        {13, false, false, 32.0f, 52.0f, 100.0f, 20.0f},
    };
    const uint32_t count = 7;
    using Move = SidePanelMove;
    check_move(side_panel_move(spots, count, 12, 0, Move::left), 11, "left: the neighbour first");
    check_move(side_panel_move(spots, count, 11, 0, Move::left), 2, "then the open tab");
    check_move(side_panel_move(spots, count, 13, 0, Move::left), 2, "left from a row alone: the open tab");
    check_move(side_panel_move(spots, count, 11, 0, Move::right), 12, "right: the neighbour");
    check_move(side_panel_move(spots, count, 12, 0, Move::right), 0, "right at the end: stays");
    check_move(side_panel_move(spots, count, 2, 0, Move::right), 10, "right from the tabs: the list's first");
    check_move(side_panel_move(spots, count, 2, 13, Move::right), 13, "or the one before");
    check_move(side_panel_move(spots, count, 2, 99, Move::right), 10, "the one before is gone: the first");
    check_move(side_panel_move(spots, count, 2, 3, Move::right), 10, "never a tab");
    check_move(side_panel_move(spots, count, 2, 0, Move::left), 0, "left in the tabs: stays");
    check_move(side_panel_move(spots, count, 2, 0, Move::down), 3, "down in the tabs");
    check_move(side_panel_move(spots, count, 3, 0, Move::down), 0, "down at the last tab: stays, not the list");
    check_move(side_panel_move(spots, count, 1, 0, Move::up), 0, "up at the first tab: stays");
    check_move(side_panel_move(spots, count, 10, 0, Move::down), 11, "down: the nearest row");
    check_move(side_panel_move(spots, count, 11, 0, Move::down), 13, "down from a pair");
    check_move(side_panel_move(spots, count, 13, 0, Move::down), 0, "down at the list's end: stays");
    check_move(side_panel_move(spots, count, 0, 0, Move::down), 10, "no focus yet: the list's first");
    check_move(side_panel_move(spots, count, 0, 0, Move::none), 0, "no arrow");
    check_move(side_panel_move(spots, 0, 5, 0, Move::down), 0, "nothing drawn");
    // Two tabs side by side (the phone HOME's RESUME | RESTART): neighbours first, then the list.
    const SidePanelSpot pair[] = {
        {1, true, true, 0.0f, 0.0f, 40.0f, 20.0f}, {2, true, false, 44.0f, 0.0f, 40.0f, 20.0f},
        {10, false, false, 100.0f, 0.0f, 100.0f, 20.0f},
    };
    check_move(side_panel_move(pair, 3, 1, 0, Move::right), 2, "tabs on a row: right to the neighbour");
    check_move(side_panel_move(pair, 3, 2, 0, Move::right), 10, "then the list");
    check_move(side_panel_move(pair, 3, 2, 0, Move::left), 1, "left to the neighbour");
    check_move(side_panel_move(pair, 3, 1, 0, Move::left), 0, "left at the first: stays");
    // A page drawn in the list's place (side_panel_host): one spot over the whole place.
    const SidePanelSpot hosted[] = {
        {1, true, false, 0.0f, 0.0f, 24.0f, 20.0f}, {2, true, true, 0.0f, 150.0f, 24.0f, 20.0f},
        {50, false, false, 28.0f, 0.0f, 200.0f, 180.0f},
    };
    check_move(side_panel_move(hosted, 3, 1, 0, Move::right), 50, "a page in the list's place: right from a tab onto it");
    check_move(side_panel_move(hosted, 3, 2, 77, Move::right), 50, "from the foot too, the list's last row gone");
    check_move(side_panel_move(hosted, 3, 0, 0, Move::down), 50, "nothing focused: the page");
    check_move(side_panel_move(hosted, 3, 2, 0, Move::up), 1, "up the strip still");
}

int main()
{
    test_moves();
    check(384.0f, 216.0f, 230.0f, "the SHIELD: 60%");
    check(320.0f, 240.0f, 230.0f, "640 x 480 at 2x: 72%");
    check(216.0f, 384.0f, 194.0f, "upright: 90%");
    check(195.0f, 422.0f, 175.0f, "a phone upright: 90%");
    check(422.0f, 195.0f, 253.0f, "a phone's size sideways, not the phone UI: 60%");
    check(422.0f, 195.0f, 295.0f, "a phone sideways: 70%", true);
    check(195.0f, 422.0f, 175.0f, "a phone upright: 90% still", true);
    check(320.0f, 240.0f, 230.0f, "the phone UI where 230 is more than 70%: 230", true);
    check(640.0f, 360.0f, 384.0f, "a desktop: 60%");
    check(853.0f, 360.0f, 511.0f, "ultrawide: 60%");
    check(240.0f, 200.0f, 216.0f, "a small window: 90%");
    check(300.0f, 300.0f, 230.0f, "a square isn't upright");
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
