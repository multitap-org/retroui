// Drawing in a window: the canvas, the window's rectangle, LEDs and ping bars and
// the hold ring. The other parts of the controls are listed in
// retro_ui_controls.h.

#include "retro_ui_controls.h"

#include <cmath>

#include "imgui.h"

#include "pixel_font_imgui.h"
#include "port_indicators.h"
#include "retro_ui.h"

// The last canvas' top left corner, in screen pixels.
static float g_canvas_x = 0.0f;
static float g_canvas_y = 0.0f;

void retro_ui_canvas(float width, float height)
{
    ImVec2 origin = ImGui::GetCursorScreenPos();
    g_canvas_x = std::floor(origin.x);
    g_canvas_y = std::floor(origin.y);
    ImGui::Dummy(ImVec2(width, height));
}

void retro_ui_canvas_rect(float x, float y, float width, float height, uint32_t argb)
{
    float left = g_canvas_x + x;
    float top = g_canvas_y + y;
    ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(left, top), ImVec2(left + width, top + height),
                                              retro_ui_color_imgui(argb));
}

void retro_ui_canvas_outline(float x, float y, float width, float height, uint32_t argb, float thickness)
{
    float left = g_canvas_x + x;
    float top = g_canvas_y + y;
    ImGui::GetWindowDrawList()->AddRect(ImVec2(left, top), ImVec2(left + width, top + height),
                                        retro_ui_color_imgui(argb), 0.0f, 0, thickness);
}

void retro_ui_canvas_image(uint64_t texture, float x, float y, float width, float height, float u_max, float v_max,
                           uint32_t argb)
{
    float left = g_canvas_x + x;
    float top = g_canvas_y + y;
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
    draw_list->AddCallback(platform_io.DrawCallback_SetSamplerNearest, nullptr);
}

void retro_ui_canvas_text(float x, float y, const char* text, uint32_t argb)
{
    ImGui::GetWindowDrawList()->AddText(ImVec2(g_canvas_x + x, g_canvas_y + y), retro_ui_color_imgui(argb), text);
}

void retro_ui_window_rect(float x, float y, float width, float height, uint32_t argb)
{
    ImVec2 window = ImGui::GetWindowPos();
    ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(window.x + x, window.y + y),
                                              ImVec2(window.x + x + width, window.y + y + height),
                                              retro_ui_color_imgui(argb));
}

void retro_ui_port_leds(uint32_t count, int32_t lit, float block)
{
    ImVec2 at = ImGui::GetCursorScreenPos();
    float line = ImGui::GetTextLineHeight();
    float top = at.y + std::floor((line - PORT_LED_SIZE * block) * 0.5f);
    float width = port_indicators_draw_leds(at.x, top, block, count, lit, retro_ui_palette()->panel_dark);
    ImGui::Dummy(ImVec2(width, line));
}

void retro_ui_ping_bars(bool known, uint32_t ping_ms, float block)
{
    ImVec2 at = ImGui::GetCursorScreenPos();
    port_indicators_draw_ping(at.x, at.y + ImGui::GetFrameHeight() - block * 2.0f, block, known, ping_ms,
                              retro_ui_palette()->panel_dark);
    ImGui::Dummy(ImVec2(port_indicators_ping_width(block), ImGui::GetFrameHeight()));
}

void retro_ui_hold_ring(float progress, uint32_t argb)
{
    char ring[4] = {};
    pixel_font_imgui_spinner(progress, ring);   // a glyph of the pixel font
    if (ring[0] != '\0')
    {
        ImGui::SameLine();
        ImGui::TextColored(retro_ui_color_vec4(argb), "%s", ring);
    }
}
