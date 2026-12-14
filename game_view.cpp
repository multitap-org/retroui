// The game view widget drawn with ImGui (game_view.h).

#include "game_view.h"

#include <cmath>

#include "imgui.h"

// White at the image's alpha: a view fading in or out (the views' reflow).
static ImU32 tint(float alpha)
{
    float clamped = alpha < 0.0f ? 0.0f : (alpha > 1.0f ? 1.0f : alpha);
    return IM_COL32(255, 255, 255, static_cast<int>(clamped * 255.0f + 0.5f));
}

static void draw(ImDrawList* draw_list, const ShownImage* image)
{
    // The filter applies to this image only: back to ImGui's default after it.
    const ImGuiPlatformIO& platform_io = ImGui::GetPlatformIO();
    bool nearest = image->filter == ShownImageFilter::nearest;
    draw_list->AddCallback(nearest ? platform_io.DrawCallback_SetSamplerNearest : platform_io.DrawCallback_SetSamplerLinear,
                           nullptr);
    draw_list->AddImage(ImTextureRef(static_cast<ImTextureID>(image->texture)), ImVec2(image->x, image->y),
                        ImVec2(image->x + image->width, image->y + image->height), ImVec2(image->u_min, image->v_min),
                        ImVec2(image->u_max, image->v_max), tint(image->alpha));
    draw_list->AddCallback(platform_io.DrawCallback_SetSamplerLinear, nullptr);
}

void game_view_draw(const ShownImage* image)
{
    draw(ImGui::GetBackgroundDrawList(), image);
}

void game_view_draw_in_window(const ShownImage* image)
{
    draw(ImGui::GetWindowDrawList(), image);
}

void game_view_draw_divider(float x, float top, float height)
{
    float width = ImGui::GetFontSize() > 0.0f ? std::floor(ImGui::GetFontSize() / 16.0f) : 1.0f;
    width = width < 1.0f ? 1.0f : width;
    float left = std::floor(x - width * 0.5f);
    ImGui::GetBackgroundDrawList()->AddRectFilled(ImVec2(left, top), ImVec2(left + width, top + height), IM_COL32(255, 255, 255, 200));
}
