// What the library's own files share: the pixel font pushed at a block, the
// sampler switch, the bevel, the window's drop shadow, a click in a rectangle
// and "label###id". The rest of the retro_ui_*.cpp files are listed in
// retro_ui.h.

#include "retro_ui.h"

#include <cmath>
#include <cstdio>

#include "imgui.h"
#include "imgui_internal.h"   // ImGuiWindow, the window list

#include "pixel_font_imgui.h"
#include "retro_ui_internal.h"

// --- The pixel font and the sampler -----------------------------------------

// A font at exactly 8 x block pixels per line. ImGui multiplies every
// font size by style.FontScaleMain x style.FontScaleDpi; the display's scale
// isn't wanted on top of the block (retro_ui_scale_for_window), so it's divided out.
static void push_font(ImFont* font, float block)
{
    const ImGuiStyle& style = ImGui::GetStyle();
    float imgui_scale = style.FontScaleMain * style.FontScaleDpi;
    if (imgui_scale <= 0.0f)
    {
        imgui_scale = 1.0f;
    }
    ImGui::PushFont(font, PIXEL_FONT_IMGUI_UNIT * block / imgui_scale);
}

void retro_ui_internal_push_pixel_font(ImFont* pixel_font, float block)
{
    push_font(retro_ui_internal_font(pixel_font), block);
}

void retro_ui_internal_push_true_pixel_font(ImFont* pixel_font, float block)
{
    push_font(pixel_font, block);
}

void retro_ui_internal_true_pixel_sampler()
{
    ImGui::GetWindowDrawList()->AddCallback(ImGui::GetPlatformIO().DrawCallback_SetSamplerNearest, nullptr);
}

// Text from the pixel font must be sampled with nearest filtering to stay sharp;
// the HD font's outlines need linear filtering to be anti-aliased.
// The callbacks switch the sampler for the rest of this window's draw list.
void retro_ui_internal_text_sampler(ImDrawList* draw_list)
{
    const ImGuiPlatformIO& platform_io = ImGui::GetPlatformIO();
    draw_list->AddCallback(retro_ui_hd_font_active() ? platform_io.DrawCallback_SetSamplerLinear : platform_io.DrawCallback_SetSamplerNearest,
                           nullptr);
}

void retro_ui_internal_use_linear_sampler()
{
    ImGui::GetWindowDrawList()->AddCallback(ImGui::GetPlatformIO().DrawCallback_SetSamplerLinear, nullptr);
}

// --- Bevel and shadow -------------------------------------------------------

float retro_ui_internal_corner(float block)
{
    return static_cast<float>(retro_ui_palette()->corner_radius) * block;
}

void retro_ui_internal_bevel_strips(ImDrawList* draw_list, ImVec2 min, ImVec2 max, float block, uint32_t light, uint32_t dark)
{
    ImU32 first = retro_ui_color_imgui(light);
    ImU32 second = retro_ui_color_imgui(dark);
    draw_list->AddRectFilled(min, ImVec2(max.x, min.y + block), first);
    draw_list->AddRectFilled(min, ImVec2(min.x + block, max.y), first);
    draw_list->AddRectFilled(ImVec2(min.x, max.y - block), max, second);
    draw_list->AddRectFilled(ImVec2(max.x - block, min.y), max, second);
}

// ImGui's borders are one flat color, so the raised edge is drawn by hand:
// light top/left, dark bottom/right, one retro pixel (`block` window pixels) thick.
void retro_ui_internal_draw_bevel(ImVec2 position, ImVec2 size, float block, uint32_t light, uint32_t dark, bool sides)
{
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 end = ImVec2(position.x + size.x, position.y + size.y);
    float corner = retro_ui_internal_corner(block);
    if (sides && corner > 0.0f)
    {
        // The line inside the edge: ImGui strokes it around its path (half a pixel in already).
        float in = block * 0.5f - 0.5f;
        draw_list->AddRect(ImVec2(position.x + in, position.y + in), ImVec2(end.x - in, end.y - in), retro_ui_color_imgui(dark),
                           corner - in, 0, block);
        return;
    }
    if (sides)
    {
        retro_ui_internal_bevel_strips(draw_list, position, end, block, light, dark);
        return;
    }
    draw_list->AddRectFilled(position, ImVec2(end.x, position.y + block), retro_ui_color_imgui(light));
    draw_list->AddRectFilled(ImVec2(position.x, end.y - block), end, retro_ui_color_imgui(dark));
}

// With the palette's shadows: a drop shadow to the right of and below the
// current window (2 retro pixels, the text shadow color at 25% opacity),
// drawn in its own draw list with the clip opened up past its edges.
void retro_ui_internal_draw_window_shadow(float block)
{
    if (!retro_ui_palette()->shadows)
    {
        return;
    }
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    ImVec2 min = window->Pos;
    ImVec2 max(min.x + window->Size.x, min.y + window->Size.y);
    float offset = 2.0f * block;
    ImU32 color = (retro_ui_color_imgui(retro_ui_palette()->text_shadow) & ~IM_COL32_A_MASK) | (64u << IM_COL32_A_SHIFT);
    ImDrawList* draw_list = window->DrawList;
    draw_list->PushClipRect(min, ImVec2(max.x + offset, max.y + offset), false);
    float corner = retro_ui_internal_corner(block);
    draw_list->AddRectFilled(ImVec2(max.x, min.y + offset), ImVec2(max.x + offset, max.y + offset), color, corner,
                             ImDrawFlags_RoundCornersRight);
    draw_list->AddRectFilled(ImVec2(min.x + offset, max.y), ImVec2(max.x, max.y + offset), color, corner,
                             ImDrawFlags_RoundCornersBottomLeft);
    if (corner > 0.0f)
    {
        // What the window's round corner leaves between it and the two.
        draw_list->PathLineTo(max);
        draw_list->PathArcTo(ImVec2(max.x - corner, max.y - corner), corner, 0.0f, IM_PI * 0.5f);
        draw_list->PathFillConcave(color);
    }
    draw_list->PopClipRect();
}

// --- The thin scroll bar ----------------------------------------------------

RetroUiInternalThumb retro_ui_internal_thumb(float track_top, float track_height, float view, float content, float scroll,
                                             float least)
{
    RetroUiInternalThumb thumb;
    float height = content > 0.0f ? track_height * view / content : track_height;
    thumb.height = std::floor(height > least ? std::fmin(height, track_height) : least);
    float most = content - view;
    float ratio = most > 0.0f ? ImSaturate(scroll / most) : 0.0f;
    thumb.top = std::floor(track_top + ratio * (track_height - thumb.height));
    return thumb;
}

float retro_ui_internal_thumb_scroll(float pointer, float track_top, float track_height, float thumb_height, float most)
{
    float room = track_height - thumb_height;
    float ratio = room > 0.0f ? ImSaturate((pointer - track_top - thumb_height * 0.5f) / room) : 0.0f;
    return std::floor(ratio * most);
}

// --- Clicks -----------------------------------------------------------------

// The mouse was clicked this frame inside the rectangle (window pixels).
bool retro_ui_internal_clicked_in(float x, float y, float width, float height)
{
    const ImGuiIO& io = ImGui::GetIO();
    return io.MouseClicked[0] && io.MousePos.x >= x && io.MousePos.x < x + width && io.MousePos.y >= y &&
           io.MousePos.y < y + height;
}

bool retro_ui_internal_held_in(float x, float y, float width, float height)
{
    const ImGuiIO& io = ImGui::GetIO();
    ImVec2 down = io.MouseClickedPos[0];
    return io.MouseDown[0] && io.MousePos.x >= x && io.MousePos.x < x + width && io.MousePos.y >= y &&
           io.MousePos.y < y + height && down.x >= x && down.x < x + width && down.y >= y && down.y < y + height;
}

void retro_ui_internal_focus_next()
{
    ImGui::SetKeyboardFocusHere();
    ImGui::GetCurrentContext()->NavMoveFlags &= ~ImGuiNavMoveFlags_Activate;
}

void retro_ui_internal_ring_over(ImDrawList* draw_list, ImFont* font, float size, ImVec2 at, const char* label, uint32_t face)
{
    size_t bytes = pixel_font_imgui_ring_bytes(label);
    if (bytes > 0)
    {
        draw_list->AddText(font, size, at, retro_ui_color_imgui(retro_ui_ring_on(face)), label, label + bytes);
    }
}

float retro_ui_internal_block()
{
    float block = std::floor(ImGui::GetFontSize() / PIXEL_FONT_IMGUI_UNIT);
    return block > 1.0f ? block : 1.0f;
}

// --- ImGui labels -----------------------------------------------------------

// "label###id": the text shown, and the id that keeps the item the same when
// the text changes. `out` is cut short when they don't fit.
void retro_ui_internal_label_with_id(char* out, size_t out_size, const char* label, const char* id)
{
    std::snprintf(out, out_size, "%s###%s", label, id);
}

// --- Equal columns ----------------------------------------------------------

// Column `index` of `count` that split `total` with `gap` between them: whole
// pixels, and the last one takes what rounding left, so the row ends exactly
// at `total`.
float retro_ui_internal_equal_column(float total, float gap, uint32_t count, uint32_t index)
{
    float gaps = gap * static_cast<float>(count - 1);
    float column = std::floor((total - gaps) / static_cast<float>(count));
    return index + 1 < count ? column : total - gaps - column * static_cast<float>(count - 1);
}
