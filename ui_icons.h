#pragma once

// piccolo's icons: the overlay's actions, the squares over the game and the
// menus' tabs (Andrés, 2026-12-26; the drawings' source is piccolo-agents
// docs/mockups/icon-list). One color, drawn once, as a soft-edged 128 x 128
// PNG in icons/. What is shown comes from it at the size it has on screen:
//   - with the pixel font, in whole pixels all alike: 32 x 32 of them, or as
//     many as fit between that and 64;
//   - with the HD font, its edges smooth.
// No ImGui here: ui_icons_imgui.h draws them.

#include <cstdint>

#include "ui_icons_list.h"   // UiIcon, UI_ICON_COUNT, UI_ICON_ACTION_COUNT

struct UiIconFile
{
    const char*    name;   // the PNG's, without .png
    const uint8_t* bytes;
    uint32_t       size;
};

extern const UiIconFile UI_ICON_FILES[UI_ICON_COUNT];   // by UiIcon; `none` has no bytes

// An icon, or a picture of the user's own (icon `none`): 32 rows of 32 bits, the
// leftmost the highest.
constexpr uint32_t UI_ICON_PICTURE_SIDE = 32;
struct UiIconPicture
{
    UiIcon   icon = UiIcon::none;
    uint32_t rows[UI_ICON_PICTURE_SIDE] = {};
};

// The size of an icon's pixels, in screen pixels, with the pixel font: the
// biggest that leaves it at least 32 x 32 of them and divides `side` (1 under
// 32: some of the detail is lost).
int32_t ui_icon_pixel(int32_t side);

// `icon` in `pixels`: `side` x `side` bytes of coverage (0 clear, 255 solid),
// one row after the other. False (logged) when its PNG can't be read.
bool ui_icon_shape_draw(UiIcon icon, int32_t side, bool smooth, unsigned char* pixels);
