// touch_card's layout: as wide as its text between the minimum and the
// screen, as tall as its lines plus the button's room.

#include <cmath>
#include <cstdint>
#include <cstdio>

#include "touch_ui.h"

static int g_failures = 0;

static void check(float got, float expected, const char* what)
{
    if (std::fabs(got - expected) > 0.001f)
    {
        std::printf("FAILED: %s: %.1f, expected %.1f\n", what, static_cast<double>(got), static_cast<double>(expected));
        g_failures++;
    }
}

int main()
{
    // A phone upright: 195 retro pixels across.
    check(touch_card_width(195.0f, 40.0f), 163.0f, "short text on a narrow screen: the screen less its margins");
    check(touch_card_width(400.0f, 40.0f), TOUCH_CARD_MIN_WIDTH, "short text: the minimum width");
    check(touch_card_width(400.0f, 250.0f), 266.0f, "longer text: the text plus its padding");
    check(touch_card_width(400.0f, 900.0f), 368.0f, "text wider than the screen: the screen less its margins");
    check(touch_card_text_width_max(400.0f), 352.0f, "the widest line fits inside the widest card");
    check(touch_card_width(400.0f, touch_card_text_width_max(400.0f)), 368.0f, "the widest line in the widest card");
    check(touch_card_height(1, 11.0f, false), 45.0f, "one line, no button");
    check(touch_card_height(2, 11.0f, true), 82.0f, "two lines and a button");
    if (g_failures != 0)
    {
        return 1;
    }
    std::printf("touch card: all checks passed\n");
    return 0;
}
