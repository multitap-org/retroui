#pragma once

// The icons (ui_icons.h) in Dear ImGui. They are a font of their own whose
// letters are the icons, so ImGui keeps each in its atlas at the sizes it is
// shown at, drawn there once per size.

#include <cstdint>

#include "ui_icons.h"

// Adds the icons to ImGui's atlas; pixel_font_imgui_add calls it.
void ui_icons_imgui_add();

// `icon` in the square of `side` window pixels at (x, y), in the window
// being drawn, as the theme's font asks: whole pixels or smooth edges.
// Nothing for UiIcon::none.
void ui_icon_draw(UiIcon icon, float x, float y, float side, uint32_t argb);

// The same for an icon or the user's own picture, which is always in whole pixels.
void ui_icon_picture_draw(const UiIconPicture* picture, float x, float y, float side, uint32_t argb);
