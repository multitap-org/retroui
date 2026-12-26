// Drawing in a window: the canvas, the window's rectangle, ping bars and
// the hold ring. The other parts of the controls are listed in
// retro_ui_controls.h.

#include "retro_ui_controls.h"

#include <cmath>

#include "imgui.h"

#include "pixel_font_imgui.h"
#include "port_indicators.h"
#include "retro_ui.h"
#include "retro_ui_context.h"
#include "retro_ui_internal.h"
#include "ui_icons_imgui.h"

void retro_ui_canvas(float width, float height)
{
    ImVec2 origin = ImGui::GetCursorScreenPos();
    g_retro_ui.canvas_corner = ImVec2(std::floor(origin.x), std::floor(origin.y));
    ImGui::Dummy(ImVec2(width, height));
}

void retro_ui_canvas_on_item()
{
    ImVec2 min = ImGui::GetItemRectMin();
    g_retro_ui.canvas_corner = ImVec2(std::floor(min.x), std::floor(min.y));
}

void retro_ui_canvas_rect(float x, float y, float width, float height, uint32_t argb)
{
    float left = g_retro_ui.canvas_corner.x + x;
    float top = g_retro_ui.canvas_corner.y + y;
    ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(left, top), ImVec2(left + width, top + height),
                                              retro_ui_color_imgui(argb));
}

void retro_ui_canvas_picture(float x, float y, float side, const UiIconPicture* picture, uint32_t argb)
{
    ui_icon_picture_draw(picture, g_retro_ui.canvas_corner.x + x, g_retro_ui.canvas_corner.y + y, side, argb);
}

void retro_ui_canvas_outline(float x, float y, float width, float height, uint32_t argb, float thickness)
{
    float left = g_retro_ui.canvas_corner.x + x;
    float top = g_retro_ui.canvas_corner.y + y;
    ImGui::GetWindowDrawList()->AddRect(ImVec2(left, top), ImVec2(left + width, top + height),
                                        retro_ui_color_imgui(argb), 0.0f, 0, thickness);
}

void retro_ui_canvas_image(uint64_t texture, float x, float y, float width, float height, float u_max, float v_max,
                           uint32_t argb)
{
    float left = g_retro_ui.canvas_corner.x + x;
    float top = g_retro_ui.canvas_corner.y + y;
    ImGui::GetWindowDrawList()->AddImage(static_cast<ImTextureID>(texture), ImVec2(left, top),
                                         ImVec2(left + width, top + height), ImVec2(0.0f, 0.0f), ImVec2(u_max, v_max),
                                         retro_ui_color_imgui(argb));
}

void retro_ui_canvas_image_smooth(uint64_t texture, float x, float y, float width, float height, float u_max,
                                  float v_max, uint32_t argb)
{
    // Bilinear for this image only, then back to the window's nearest (the
    // pixel font's: retro_ui_begin_window).
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    const ImGuiPlatformIO& platform_io = ImGui::GetPlatformIO();
    draw_list->AddCallback(platform_io.DrawCallback_SetSamplerLinear, nullptr);
    retro_ui_canvas_image(texture, x, y, width, height, u_max, v_max, argb);
    retro_ui_internal_text_sampler(draw_list);
}

void retro_ui_canvas_text(float x, float y, const char* text, uint32_t argb)
{
    ImVec2 at(g_retro_ui.canvas_corner.x + x, g_retro_ui.canvas_corner.y + y);
    ImGui::GetWindowDrawList()->AddText(at, retro_ui_color_imgui(argb), text);
}

void retro_ui_window_rect(float x, float y, float width, float height, uint32_t argb)
{
    ImVec2 window = ImGui::GetWindowPos();
    ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(window.x + x, window.y + y),
                                              ImVec2(window.x + x + width, window.y + y + height),
                                              retro_ui_color_imgui(argb));
}

void retro_ui_ping_bars(bool known, uint32_t ping_ms, float block)
{
    ImVec2 at = ImGui::GetCursorScreenPos();
    port_indicators_draw_ping(at.x, at.y + ImGui::GetFrameHeight() - block * 2.0f, block, known, ping_ms,
                              retro_ui_palette()->panel_dark);
    ImGui::Dummy(ImVec2(port_indicators_ping_width(block), ImGui::GetFrameHeight()));
}

void retro_ui_hold_ring(float progress)
{
    char ring[4] = {};
    pixel_font_imgui_hold_ring(progress, ring);   // a glyph of the pixel font
    ImGui::SameLine();
    ImGui::TextColored(retro_ui_color_vec4(retro_ui_ring_on(retro_ui_palette()->panel_face)), "%s", ring);
}
