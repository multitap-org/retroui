// retro_ui_scale_for_window: the block for a window, either way up.
// retro_ui_scale_with_offset: UI SIZE's steps, never below 1.
// touch_ui_scale_with_offset: the same steps on the touch scale, bounded by the short side.
// touch_ui_phone_window_size: the phone window holds 2 retro pixels per window pixel.

#include <cstdint>
#include <cstdio>

#include "retro_ui.h"
#include "touch_ui.h"

static int g_failures = 0;

static void check_scale(float width, float height, int32_t expected, const char* what)
{
    int32_t scale = retro_ui_scale_for_window(width, height);
    if (scale != expected)
    {
        std::printf("FAILED: %s: %.0f x %.0f gave %d, expected %d\n", what, static_cast<double>(width),
                    static_cast<double>(height), scale, expected);
        g_failures++;
    }
}

static void check_offset(int32_t automatic, int32_t offset, int32_t expected, const char* what)
{
    int32_t scale = retro_ui_scale_with_offset(automatic, offset);
    if (scale != expected)
    {
        std::printf("FAILED: %s: %d %+d gave %d, expected %d\n", what, static_cast<int>(automatic),
                    static_cast<int>(offset), static_cast<int>(scale), static_cast<int>(expected));
        g_failures++;
    }
}

static void check_touch_offset(float width, float height, int32_t offset, int32_t expected, const char* what)
{
    int32_t scale = touch_ui_scale_with_offset(width, height, offset);
    if (scale != expected)
    {
        std::printf("FAILED: touch %s: %.0f x %.0f %+d gave %d, expected %d\n", what, static_cast<double>(width),
                    static_cast<double>(height), static_cast<int>(offset), static_cast<int>(scale),
                    static_cast<int>(expected));
        g_failures++;
    }
}

static void check_phone_window(bool landscape)
{
    int32_t width = 0;
    int32_t height = 0;
    touch_ui_phone_window_size(landscape, &width, &height);
    bool shape_ok = landscape ? width > height : height > width;
    int32_t scale = touch_ui_scale_for(static_cast<float>(width), static_cast<float>(height));
    if (!shape_ok || scale != 2)
    {
        std::printf("FAILED: phone window %s: %d x %d, touch scale %d (expected 2)\n",
                    landscape ? "landscape" : "upright", width, height, scale);
        g_failures++;
    }
}

int main()
{
    check_phone_window(false);
    check_phone_window(true);
    check_scale(1920.0f, 1080.0f, 3, "1080p window");
    check_scale(1280.0f, 720.0f, 2, "720p window");
    check_scale(3840.0f, 2160.0f, 6, "4K window");
    check_scale(640.0f, 480.0f, 1, "small window");
    check_scale(300.0f, 200.0f, 1, "never below 1");
    // A 1080 x 2340 phone (Galaxy S22, pixels on Android): 3 either way up.
    check_scale(2340.0f, 1080.0f, 3, "phone sideways");
    check_scale(1080.0f, 2340.0f, 3, "phone upright");
    // A wide window that's short: the height decides.
    check_scale(2560.0f, 720.0f, 2, "wide and short");
    // UI SIZE: AUTO, then -1, +1, +2 from it.
    check_offset(3, 0, 3, "AUTO");
    check_offset(3, -1, 2, "-1");
    check_offset(3, 1, 4, "+1");
    check_offset(3, 2, 5, "+2");
    check_offset(1, -1, 1, "-1 at 1 stays 1");
    check_offset(2, -5, 1, "far below 1 is 1");
    // UI SIZE on the touch scale (short side / 195, then the steps).
    check_touch_offset(1280.0f, 720.0f, 0, 3, "720p AUTO");
    check_touch_offset(1280.0f, 720.0f, -1, 2, "720p -1");
    check_touch_offset(1280.0f, 720.0f, 1, 4, "720p +1");
    check_touch_offset(1280.0f, 720.0f, 2, 4, "720p +2 stops at +1 (5 would leave 144)");
    check_touch_offset(1080.0f, 2340.0f, 2, 7, "phone upright +2 (154 left)");
    check_touch_offset(2340.0f, 1080.0f, 2, 7, "phone sideways +2");
    check_touch_offset(420.0f, 900.0f, -1, 1, "small phone window -1 at 2 is 1");
    check_touch_offset(300.0f, 200.0f, -1, 1, "never below 1");
    check_touch_offset(300.0f, 200.0f, 2, 1, "never below AUTO either");
    if (g_failures != 0)
    {
        return 1;
    }
    std::printf("scale OK\n");
    return 0;
}
