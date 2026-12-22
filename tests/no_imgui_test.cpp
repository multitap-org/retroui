// retroui_core shows nothing of ImGui to what links it: a frontend's logic
// (its settings, its network) links it to stay blind to its screens. This
// file is built linking only retroui_core, so it fails to compile if
// retroui_core brings ImGui's include path (imgui linked PUBLIC) or a header
// it shows includes ImGui; and it fails to link if a file moved into it needs
// retroui's ImGui code. Exit code 0 = all checks passed.

#if __has_include("imgui.h") || __has_include("imgui_impl_sdl3.h")
#error "ImGui's headers reach a target linking only retroui_core: keep imgui out of it (retroui/CMakeLists.txt)"
#endif

#include "retro_ui.h"
#include "retro_ui_theme.h"
#include "retropad.h"
#include "touch_fingers.h"
#include "test_check.h"

int main()
{
    // A theme's key and back (piccoletto's settings file stores it so).
    RetroUiTheme theme = RetroUiTheme::blue;
    check(retro_ui_theme_from_key(retro_ui_theme_key(RetroUiTheme::blue), &theme), "the BLUE theme's key is read back");
    check(theme == RetroUiTheme::blue, "the BLUE theme's key gives BLUE");

    // A RetroPad button pressed (what a client sends to its host).
    RetroPad pad = {};
    RetroPadButton button = RetroPadButton::b;
    check(retropad_button_for_part("##a", &button), "the part \"##a\" is a RetroPad button");
    check(button == RetroPadButton::a, "the part \"##a\" is A");
    retropad_press(&pad, button);
    check(pad.buttons == 0x0100, "pressing A sets bit 8");

    return test_result("no imgui");
}
