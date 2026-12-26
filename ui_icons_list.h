#pragma once

// Made from icons/*/*.png by tools/make_ui_icons.py: change a PNG and run it again.

#include <cstdint>

enum class UiIcon : uint16_t
{
    none,
    // The overlay's actions.
    combo,
    fast_forward,
    keyboard,
    load_state,
    macro,
    menu_list,
    menu_radial,
    motion_charge,
    motion_charge_up,
    motion_dp,
    motion_qcf,
    mouse_left,
    mouse_right,
    pause,
    quick_menu,
    record,
    reset,
    rewind,
    save_state,
    screenshot,
    slow_motion,
    swap_disc,
    turbo,
    // The squares over the game and the menus' tabs.
    achievements,
    cheats,
    core,
    game,
    gamepad,
    input,
    main_menu,
    menu,
    netplay,
    picture,
    remote,
    rotate,
    settings,
    states,
    toggle,
    tools,
};

constexpr uint32_t UI_ICON_COUNT = 40;         // with `none`
constexpr uint32_t UI_ICON_ACTION_COUNT = 23;  // the actions', from 1 on
