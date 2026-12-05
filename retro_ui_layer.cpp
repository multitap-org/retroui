// Full-screen layers over the game (rectangles, text, images, clip). The other
// parts of the UI are listed in retro_ui.h.

#include "retro_ui.h"

#include "imgui.h"
#include "imgui_internal.h"   // ImGuiWindow, the window list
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
    retro_ui_internal_use_nearest_sampler();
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

void retro_ui_layer_text(float x, float y, const char* text, uint32_t argb)
{
    ImGui::GetWindowDrawList()->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(x, y), retro_ui_color_imgui(argb), text);
}

float retro_ui_layer_text_width(const char* text)
{
    return ImGui::CalcTextSize(text).x;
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

void retro_ui_layer_unclip()
{
    ImGui::GetWindowDrawList()->PopClipRect();
}

// The layers marked as popups this frame (a few: the ports' board).
constexpr int32_t POPUP_LAYERS_MAX = 8;
static ImGuiWindow* g_popup_layers[POPUP_LAYERS_MAX] = {};
static int32_t      g_popup_layer_count = 0;
static int32_t      g_popup_layer_frame = -1;   // (a frame that never raised them forgets them)

void retro_ui_layer_is_popup()
{
    if (g_popup_layer_frame != ImGui::GetFrameCount())
    {
        g_popup_layer_frame = ImGui::GetFrameCount();
        g_popup_layer_count = 0;
    }
    if (g_popup_layer_count < POPUP_LAYERS_MAX)
    {
        g_popup_layers[g_popup_layer_count] = ImGui::GetCurrentWindow();
        g_popup_layer_count++;
    }
}

void retro_ui_raise_popups()
{
    int32_t count = g_popup_layer_frame == ImGui::GetFrameCount() ? g_popup_layer_count : 0;
    for (int32_t i = 0; i < count; i++)
    {
        ImGui::BringWindowToDisplayFront(g_popup_layers[i]);
    }
    g_popup_layer_count = 0;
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
