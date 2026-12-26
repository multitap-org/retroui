// Buttons outside a row's control: id and move buttons, rows of equal-width
// buttons, end buttons and tiles. The other parts of the controls are listed in
// retro_ui_controls.h.

#include "retro_ui_controls.h"

#include <cmath>
#include <cstdio>

#include "imgui.h"
#include "imgui_internal.h"   // BringWindowToDisplayFront

#include "retro_ui.h"
#include "retro_ui_internal.h"

// --- Id and move buttons ----------------------------------------------------

bool retro_ui_id_button(const char* id, const char* label)
{
    char imgui_label[300] = {};
    retro_ui_internal_label_with_id(imgui_label, sizeof(imgui_label), label, id);
    return retro_ui_button(imgui_label);
}

bool retro_ui_move_button(const char* id, bool up)
{
    return ImGui::ArrowButton(id, up ? ImGuiDir_Up : ImGuiDir_Down);
}

// --- Equal-width buttons ----------------------------------------------------

int32_t retro_ui_equal_buttons(const RetroUiRowButton* buttons, uint32_t count, float width)
{
    if (count == 0)
    {
        return -1;
    }
    float row = width > 0.0f ? width : ImGui::GetContentRegionAvail().x;
    // Whole pixels; the last column takes what rounding left, so the row
    // ends exactly at `width` (rows of other counts end there too).
    float gap = retro_ui_item_spacing();
    int32_t pressed = -1;
    for (uint32_t i = 0; i < count; i++)
    {
        if (i > 0)
        {
            ImGui::SameLine();
        }
        float this_width = retro_ui_internal_equal_column(row, gap, count, i);
        retro_ui_begin_disabled(!buttons[i].enabled);
        char imgui_label[300] = {};
        if (buttons[i].id != nullptr)
        {
            retro_ui_internal_label_with_id(imgui_label, sizeof(imgui_label), buttons[i].label, buttons[i].id);
        }
        else
        {
            // No id: the column number keeps it apart from its neighbours.
            std::snprintf(imgui_label, sizeof(imgui_label), "%s###equal_%u", buttons[i].label, i);
        }
        if (retro_ui_button_sized(imgui_label, this_width, 0.0f))
        {
            pressed = static_cast<int32_t>(i);
        }
        if (buttons[i].help != nullptr)
        {
            if (!retro_ui_internal_help_item(buttons[i].label, buttons[i].help))
            {
                retro_ui_disabled_item_tooltip(buttons[i].help);
            }
        }
        retro_ui_end_disabled();
    }
    return pressed;
}

float retro_ui_equal_buttons_width(const RetroUiRowButton* buttons, uint32_t count, uint32_t columns)
{
    float widest = 0.0f;
    for (uint32_t i = 0; i < count; i++)
    {
        float width = retro_ui_button_width(buttons[i].label);
        widest = width > widest ? width : widest;
    }
    return columns > 0 ? widest * static_cast<float>(columns) + retro_ui_item_spacing() * static_cast<float>(columns - 1) : 0.0f;
}

int32_t retro_ui_fitting_buttons(const RetroUiRowButton* buttons, uint32_t count)
{
    uint32_t columns = count;
    float padding = ImGui::GetStyle().FramePadding.x;   // (half of it at each side is enough)
    while (columns > 1 &&
           retro_ui_equal_buttons_width(buttons, count, columns) - padding * static_cast<float>(columns) > retro_ui_width_left())
    {
        columns /= 2;
    }
    int32_t pressed = -1;
    for (uint32_t i = 0; i < count; i += columns)
    {
        uint32_t left = count - i;
        int32_t  at = retro_ui_equal_buttons(&buttons[i], left < columns ? left : columns, 0.0f);
        pressed = at >= 0 ? static_cast<int32_t>(i) + at : pressed;
    }
    return pressed;
}

int32_t retro_ui_end_buttons(const RetroUiEndButton* buttons, uint32_t count, bool same_line)
{
    float width = 0.0f;
    bool first = true;
    for (uint32_t i = 0; i < count; i++)
    {
        if (buttons[i].shown)
        {
            width += retro_ui_button_width(buttons[i].label) + (first ? 0.0f : retro_ui_item_spacing());
            first = false;
        }
    }
    float x = ImGui::GetContentRegionMax().x - width;
    if (same_line)
    {
        ImGui::SameLine(x);
    }
    else
    {
        ImGui::SetCursorPosX(x);
    }
    int32_t pressed = -1;
    first = true;
    for (uint32_t i = 0; i < count; i++)
    {
        if (!buttons[i].shown)
        {
            continue;
        }
        if (!first)
        {
            ImGui::SameLine();
        }
        first = false;
        retro_ui_begin_disabled(!buttons[i].enabled);
        // No id: the button's number keeps it apart (ImGui's PushID would
        // crash on a null string).
        if (buttons[i].id != nullptr)
        {
            ImGui::PushID(buttons[i].id);
        }
        else
        {
            ImGui::PushID(static_cast<int>(i));
        }
        if (retro_ui_button(buttons[i].label))
        {
            pressed = static_cast<int32_t>(i);
        }
        ImGui::PopID();
        retro_ui_end_disabled();
    }
    return pressed;
}

// --- Tiles ------------------------------------------------------------------

// A tile's picture and label, over the button just drawn (its label hidden).
static void draw_tile_picture(const RetroUiTile* tile, const char* label)
{
    ImVec2 min = ImGui::GetItemRectMin();
    ImVec2 max = ImGui::GetItemRectMax();
    const ImGuiStyle& style = ImGui::GetStyle();
    float pad = std::floor(style.FramePadding.y);
    float left = std::floor(min.x) + pad;
    float top = std::floor(min.y) + pad;
    float area_width = std::floor(max.x) - pad - left;
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    draw_list->AddRectFilled(ImVec2(left, top), ImVec2(left + area_width, top + tile->picture_height),
                             retro_ui_color_imgui(0xFF000000u));
    bool disabled = (ImGui::GetItemFlags() & ImGuiItemFlags_Disabled) != 0;
    const RetroUiPalette* palette = retro_ui_palette();
    if (tile->texture != 0)
    {
        float x = std::floor(left + (area_width - tile->image_width) * 0.5f);
        float y = std::floor(top + (tile->picture_height - tile->image_height) * 0.5f);
        // Bilinear for this picture only, then back to the window's nearest
        // (the pixel font's).
        const ImGuiPlatformIO& platform_io = ImGui::GetPlatformIO();
        draw_list->AddCallback(platform_io.DrawCallback_SetSamplerLinear, nullptr);
        draw_list->AddImage(static_cast<ImTextureID>(tile->texture), ImVec2(x, y),
                            ImVec2(x + tile->image_width, y + tile->image_height), ImVec2(0.0f, 0.0f),
                            ImVec2(tile->u_max, tile->v_max));
        retro_ui_internal_text_sampler(draw_list);
    }
    else if (tile->empty != nullptr)
    {
        ImVec2 text = ImGui::CalcTextSize(tile->empty);
        draw_list->AddText(ImVec2(std::floor(left + (area_width - text.x) * 0.5f),
                                  std::floor(top + (tile->picture_height - text.y) * 0.5f)),
                           retro_ui_color_imgui(palette->text_disabled), tile->empty);
    }
    // The label in the room left under the picture, centered; one too wide
    // for the tile cut with "..." (a game's name is long, a tile is narrow).
    const char* end = ImGui::FindRenderedTextEnd(label);
    ImVec2 text = ImGui::CalcTextSize(label, end);
    float below = top + tile->picture_height;
    float y = std::floor(below + (max.y - pad - below - text.y) * 0.5f);
    ImU32 color = retro_ui_color_imgui(disabled ? retro_ui_internal_window_text_disabled() : retro_ui_rest_text(palette, false));
    if (text.x <= area_width)
    {
        float x = std::floor(min.x + (max.x - min.x - text.x) * 0.5f);
        draw_list->AddText(ImVec2(x, y), color, label, end);
        return;
    }
    ImGui::PushStyleColor(ImGuiCol_Text, color);
    ImGui::RenderTextEllipsis(draw_list, ImVec2(left, y), ImVec2(left + area_width, y + text.y), left + area_width,
                              label, end, &text);
    ImGui::PopStyleColor();
}

bool retro_ui_tile(const char* id, const char* label, const RetroUiTile* tile)
{
    ImGui::PushID(id);
    if (tile->face != 0)
    {
        ImGui::PushStyleColor(ImGuiCol_Button, retro_ui_color_vec4(tile->face));
    }
    if (tile->focus)
    {
        ImGui::SetKeyboardFocusHere();
    }
    bool chosen = false;
    if (tile->picture_height > 0.0f)
    {
        // The button without its label: the picture and the label go over it.
        chosen = retro_ui_button_sized("##tile", tile->width, tile->height) || (tile->pick_on_focus && ImGui::IsItemFocused());
        draw_tile_picture(tile, label);
    }
    else
    {
        chosen = retro_ui_button_sized(label, tile->width, tile->height) || (tile->pick_on_focus && ImGui::IsItemFocused());
    }
    if (tile->chosen && tile->edge > 0.0f)
    {
        // The edge last, over the face and the picture (a frame border
        // would be painted over by them), in the theme's light color.
        ImVec2 min = ImGui::GetItemRectMin();
        ImVec2 max = ImGui::GetItemRectMax();
        float edge = std::floor(tile->edge) > 1.0f ? std::floor(tile->edge) : 1.0f;
        ImU32 color = ImGui::GetColorU32(retro_ui_color_vec4(retro_ui_palette()->button_light));
        ImDrawList* draw_list = ImGui::GetWindowDrawList();
        draw_list->AddRectFilled(min, ImVec2(max.x, min.y + edge), color);
        draw_list->AddRectFilled(ImVec2(min.x, max.y - edge), max, color);
        draw_list->AddRectFilled(min, ImVec2(min.x + edge, max.y), color);
        draw_list->AddRectFilled(ImVec2(max.x - edge, min.y), max, color);
    }
    if (tile->face != 0)
    {
        ImGui::PopStyleColor();
    }
    ImGui::PopID();
    return chosen;
}
