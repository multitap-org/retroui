// Full-screen layers over the game (rectangles, text, images, clip). The other
// parts of the UI are listed in retro_ui.h.

#include "retro_ui.h"

#include "imgui.h"
#include "imgui_internal.h"   // ImGuiWindow, the window list
#include "retro_ui_context.h"
#include "retro_ui_internal.h"

void retro_ui_begin_layer(const char* id, ImFont* pixel_font, int32_t scale, bool front)
{
    const ImGuiIO& io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
    ImGui::SetNextWindowSize(io.DisplaySize);
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoBackground |
                             ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus |
                             ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav;
    // (Without a border: ImGui would clip a pixel off at the screen's edges.)
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::Begin(id, nullptr, flags);
    ImGui::PopStyleVar();
    // Its place among the windows, every frame (it never takes focus, so
    // nothing else would move it).
    if (front)
    {
        ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());
    }
    else
    {
        ImGui::BringWindowToDisplayBack(ImGui::GetCurrentWindow());
    }
    retro_ui_internal_push_pixel_font(pixel_font, static_cast<float>(scale));
    retro_ui_internal_text_sampler(ImGui::GetWindowDrawList());
}

void retro_ui_end_layer()
{
    retro_ui_internal_use_linear_sampler();
    ImGui::PopFont();
    ImGui::End();
}

void retro_ui_layer_rect(float x, float y, float width, float height, uint32_t argb)
{
    ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(x, y), ImVec2(x + width, y + height), retro_ui_color_imgui(argb));
}

bool retro_ui_rounded()
{
    return retro_ui_palette()->corner_radius > 0u;
}

// The corner radius in window pixels, the block read back from the layer's font
// (callers don't pass the scale).
static float corner_pixels()
{
    return retro_ui_internal_corner(retro_ui_internal_block());
}

void retro_ui_layer_face(float x, float y, float width, float height, uint32_t argb)
{
    ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(x, y), ImVec2(x + width, y + height), retro_ui_color_imgui(argb), corner_pixels());
}

void retro_ui_layer_lipped_face(float x, float y, float width, float height, float lip, uint32_t face, uint32_t lip_color)
{
    if (corner_pixels() <= 0.0f)
    {
        retro_ui_layer_rect(x, y, width, height - lip, face);
        retro_ui_layer_rect(x, y + height - lip, width, lip, lip_color);
        return;
    }
    if (face >> 24 == 0xFFu)
    {
        // One rounded shape in the lip's color, with the face over all but its bottom band.
        retro_ui_layer_face(x, y, width, height, lip_color);
        retro_ui_layer_face(x, y, width, height - lip, face);
        return;
    }
    // See-through: one over the other would add up to nearly opaque and the
    // lip's color would show through the face. The same rounded shape twice
    // instead, each color cut to its own part.
    retro_ui_layer_clip(x, y, width, height - lip);
    retro_ui_layer_face(x, y, width, height, face);
    retro_ui_layer_unclip();
    retro_ui_layer_clip(x, y + height - lip, width, lip);
    retro_ui_layer_face(x, y, width, height, lip_color);
    retro_ui_layer_unclip();
}

void retro_ui_layer_pattern(const char* const* rows, size_t row_count, float x, float y, float block, uint32_t argb)
{
    for (size_t row = 0; row < row_count; row++)
    {
        for (size_t column = 0; rows[row][column] != '\0'; column++)
        {
            if (rows[row][column] == '#')
            {
                retro_ui_layer_rect(x + static_cast<float>(column) * block, y + static_cast<float>(row) * block, block, block, argb);
            }
        }
    }
}

void retro_ui_layer_outline(float x, float y, float width, float height, float thickness, uint32_t argb)
{
    float radius = corner_pixels();
    if (radius > 0.0f)
    {
        // The stroke is centered on the path: inset by half of it so it stays inside the rectangle.
        float half = thickness * 0.5f;
        float inner = radius - half;
        ImGui::GetWindowDrawList()->AddRect(ImVec2(x + half, y + half), ImVec2(x + width - half, y + height - half),
                                            retro_ui_color_imgui(argb), inner > 0.0f ? inner : 0.0f, 0, thickness);
        return;
    }
    retro_ui_layer_rect(x, y, width, thickness, argb);
    retro_ui_layer_rect(x, y + height - thickness, width, thickness, argb);
    retro_ui_layer_rect(x, y, thickness, height, argb);
    retro_ui_layer_rect(x + width - thickness, y, thickness, height, argb);
}

void retro_ui_layer_text(float x, float y, const char* text, uint32_t argb)
{
    ImGui::GetWindowDrawList()->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(x, y), retro_ui_color_imgui(argb), text);
}

float retro_ui_layer_text_width(const char* text)
{
    return ImGui::CalcTextSize(text).x;
}

void retro_ui_layer_text_fit(const char* text, float width, char* out, size_t out_size)
{
    retro_ui_internal_fit(text, width, out, out_size);
}

void retro_ui_layer_image(uint64_t texture, float x, float y, float width, float height, float u_max, float v_max,
                          uint32_t argb)
{
    ImGui::GetWindowDrawList()->AddImage(static_cast<ImTextureID>(texture), ImVec2(x, y), ImVec2(x + width, y + height),
                                         ImVec2(0.0f, 0.0f), ImVec2(u_max, v_max), retro_ui_color_imgui(argb));
}

void retro_ui_layer_clip(float x, float y, float width, float height)
{
    ImGui::GetWindowDrawList()->PushClipRect(ImVec2(x, y), ImVec2(x + width, y + height), true);
}

void retro_ui_layer_clip_screen()
{
    ImGui::GetWindowDrawList()->PushClipRect(ImVec2(0.0f, 0.0f), ImGui::GetIO().DisplaySize, false);
}

void retro_ui_layer_unclip()
{
    ImGui::GetWindowDrawList()->PopClipRect();
}

void retro_ui_layer_is_popup()
{
    RetroUiPopupLayerState* popups = &g_retro_ui.popup_layer;
    if (popups->frame != ImGui::GetFrameCount())
    {
        popups->frame = ImGui::GetFrameCount();
        popups->count = 0;
    }
    if (popups->count < RETRO_UI_POPUP_LAYERS_MAX)
    {
        popups->layers[popups->count] = ImGui::GetCurrentWindow();
        popups->count++;
    }
}

void retro_ui_raise_popups()
{
    RetroUiPopupLayerState* popups = &g_retro_ui.popup_layer;
    int32_t count = popups->frame == ImGui::GetFrameCount() ? popups->count : 0;
    for (int32_t i = 0; i < count; i++)
    {
        ImGui::BringWindowToDisplayFront(popups->layers[i]);
    }
    popups->count = 0;
    // Then the popups, in the order they opened (the newest on top).
    const ImGuiContext* context = ImGui::GetCurrentContext();
    for (int32_t i = 0; i < context->OpenPopupStack.Size; i++)
    {
        ImGuiWindow* popup = context->OpenPopupStack[i].Window;
        if (popup != nullptr && popup->Active)
        {
            ImGui::BringWindowToDisplayFront(popup);
        }
    }
}
