// The icons (ui_icons.h): every drawing is read, with the pixel font an icon is
// whole pixels, the same ones at twice the size, and with the HD font its edges
// are soft.

#include "ui_icons.h"

#include <vector>

#include "test_check.h"

static void test_pixel()
{
    check(ui_icon_pixel(16) == 1 && ui_icon_pixel(32) == 1 && ui_icon_pixel(48) == 1, "one screen pixel under 64");
    check(ui_icon_pixel(64) == 2 && ui_icon_pixel(80) == 2 && ui_icon_pixel(96) == 3, "as big as leaves it 32 across");
    check(ui_icon_pixel(112) == 2, "3 doesn't divide 112: 2, so they are all alike");
}

static void test_icon(UiIcon icon)
{
    const char* name = UI_ICON_FILES[static_cast<uint32_t>(icon)].name;
    std::vector<unsigned char> once(32 * 32);
    std::vector<unsigned char> twice(64 * 64);
    std::vector<unsigned char> smooth(48 * 48);
    if (!ui_icon_shape_draw(icon, 32, false, once.data()) || !ui_icon_shape_draw(icon, 64, false, twice.data()) ||
        !ui_icon_shape_draw(icon, 48, true, smooth.data()))
    {
        check(false, name);
        return;
    }
    bool whole = true;
    bool same = true;
    bool shown = false;
    for (size_t i = 0; i < twice.size(); i++)
    {
        whole = whole && (twice[i] == 0 || twice[i] == 255);
        same = same && twice[i] == once[i / 64 / 2 * 32 + i % 64 / 2];
        shown = shown || twice[i] != 0;
    }
    bool solid = false;
    for (size_t i = 0; i < smooth.size(); i++)
    {
        solid = solid || smooth[i] == 255;
    }
    check(whole && same && shown && solid, name);
}

int main()
{
    test_pixel();
    for (uint32_t i = 1; i < UI_ICON_COUNT; i++)
    {
        test_icon(static_cast<UiIcon>(i));
    }
    return test_result("ui icons");
}
