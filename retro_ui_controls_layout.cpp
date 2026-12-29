// Text, spacing and the cursor, greying out, the last item's state, ids,
// metrics and the clock. The other parts of the controls are listed in
// retro_ui_controls.h.

#include "retro_ui_controls.h"

#include <cfloat>
#include <cmath>
#include <cstdarg>
#include <string>

#include <cstdio>
#include <cstring>

#include "imgui.h"
#include "imgui_internal.h"   // what the keys took

#include "host_utf8.h"
#include "key_text.h"
#include "pixel_font_imgui.h"
#include "port_indicators.h"
#include "retro_ui.h"
#include "retro_ui_context.h"
#include "retro_ui_internal.h"

// --- Metrics and the clock --------------------------------------------------

float retro_ui_width_left()
{
    return ImGui::GetContentRegionAvail().x;
}

float retro_ui_height_left()
{
    return ImGui::GetContentRegionAvail().y;
}

float retro_ui_cursor_y()
{
    return ImGui::GetCursorPosY();
}

float retro_ui_cursor_x()
{
    return ImGui::GetCursorPosX();
}

float retro_ui_right_edge()
{
    return ImGui::GetWindowContentRegionMax().x;
}

float retro_ui_line_height()
{
    return ImGui::GetFrameHeight();
}

float retro_ui_line_step()
{
    return ImGui::GetFrameHeightWithSpacing();
}

float retro_ui_text_line_step()
{
    return ImGui::GetTextLineHeightWithSpacing();
}

float retro_ui_item_spacing()
{
    return ImGui::GetStyle().ItemSpacing.x;
}

float retro_ui_button_width(const char* label)
{
    return ImGui::CalcTextSize(label).x + ImGui::GetStyle().FramePadding.x * 2.0f;
}

float retro_ui_font_size()
{
    return ImGui::GetFontSize();
}

float retro_ui_bottom_line_y()
{
    return ImGui::GetWindowHeight() - retro_ui_internal_help_current_height() - ImGui::GetStyle().WindowPadding.y -
           ImGui::GetFrameHeight();   // (over the help bar)
}

void retro_ui_window_size(float* width, float* height)
{
    ImVec2 size = ImGui::GetWindowSize();
    *width = size.x;
    *height = size.y - retro_ui_internal_help_current_height();   // (its contents end over the help bar)
}

double retro_ui_seconds()
{
    return ImGui::GetTime();
}

// --- Text -------------------------------------------------------------------

void retro_ui_begin_group()
{
    ImGui::BeginGroup();
}

void retro_ui_end_group()
{
    ImGui::EndGroup();
}

void retro_ui_text(const char* text)
{
    ImGui::TextUnformatted(text);
}

void retro_ui_text_format(const char* format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    ImGui::TextV(format, arguments);
    va_end(arguments);
}

void retro_ui_text_wrapped(const char* text)
{
    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextUnformatted(text);
    ImGui::PopTextWrapPos();
}

void retro_ui_dim_text_wrapped_at(const char* text, float wrap_x)
{
    ImGui::PushTextWrapPos(wrap_x);
    ImGui::TextDisabled("%s", text);
    ImGui::PopTextWrapPos();
}

void retro_ui_text_wrapped_at(const char* text, float wrap_x)
{
    ImGui::PushTextWrapPos(wrap_x);
    ImGui::TextUnformatted(text);
    ImGui::PopTextWrapPos();
}

void retro_ui_text_colored(uint32_t argb, const char* text)
{
    ImGui::TextColored(retro_ui_color_vec4(argb), "%s", text);
}

void retro_ui_key_text(const char* id, const char* text, uint32_t argb, bool stop)
{
    KeyTextChip chip;
    float block = std::floor(ImGui::GetFontSize() / PIXEL_FONT_IMGUI_UNIT + 0.5f);
    float width = std::floor(ImGui::GetContentRegionAvail().x / block);
    ImVec2 at = ImGui::GetCursorScreenPos();
    key_text_draw_lines(text, &chip, std::floor(at.x), std::floor(at.y) + block, width, block, argb);
    ImVec2 size(width * block, key_text_height(text, &chip, width) * block);
    if (!stop)
    {
        ImGui::Dummy(size);
        return;
    }
    ImGui::InvisibleButton(id, size, ImGuiButtonFlags_EnableNav);
}

const char* retro_ui_internal_take_label()
{
    const char* label = g_retro_ui.last_label;
    g_retro_ui.last_label = nullptr;
    return label;
}

void retro_ui_internal_set_label(const char* label)
{
    g_retro_ui.last_label = label;
}

void retro_ui_text_wrapped_before_ring(uint32_t argb, const char* text)
{
    float room = ImGui::GetContentRegionAvail().x - ImGui::CalcTextSize("M").x - ImGui::GetStyle().ItemSpacing.x;
    ImGui::PushStyleColor(ImGuiCol_Text, retro_ui_color_vec4(argb));
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + (room > 1.0f ? room : 1.0f));
    ImGui::TextUnformatted(text);
    ImGui::PopTextWrapPos();
    ImGui::PopStyleColor();
}

void retro_ui_text_wrapped_colored(uint32_t argb, const char* text)
{
    ImGui::PushStyleColor(ImGuiCol_Text, retro_ui_color_vec4(argb));
    ImGui::TextWrapped("%s", text);
    ImGui::PopStyleColor();
}

void retro_ui_activity_led(bool lit)
{
    float block = retro_ui_internal_block();
    float size = PORT_LED_SIZE * block;
    ImVec2 corner = ImGui::GetCursorScreenPos();
    float height = ImGui::GetFrameHeight();
    float top = corner.y + std::floor((height - size) * 0.5f);
    uint32_t color = lit ? PORT_LED_ON : retro_ui_palette()->panel_dark;
    ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(corner.x, top), ImVec2(corner.x + size, top + size),
                                              retro_ui_color_imgui(color));
    ImGui::Dummy(ImVec2(size, height));
    ImGui::SameLine();
}

void retro_ui_label(const char* text)
{
    g_retro_ui.last_label = text;
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(text);
}

void retro_ui_label_colored(uint32_t argb, const char* text)
{
    ImGui::AlignTextToFramePadding();
    retro_ui_text_colored(argb, text);
}

bool retro_ui_internal_fit_font(ImFont* font, float size, const char* text, float width, char* out, size_t out_size)
{
    static const char ELLIPSIS[] = "\xE2\x80\xA6";
    if (out_size < sizeof(ELLIPSIS))
    {
        return false;
    }
    size_t length = std::strlen(text);
    if (font->CalcTextSizeA(size, FLT_MAX, 0.0f, text).x <= width)
    {
        length = host_utf8_cut(text, length, out_size - 1);
        std::memcpy(out, text, length);
        out[length] = '\0';
        return false;
    }
    length = host_utf8_cut(text, length, out_size - sizeof(ELLIPSIS));
    std::memcpy(out, text, length);
    do
    {
        length = length > 0 ? host_utf8_cut(text, length, length - 1) : 0;   // one character less
        while (length > 0 && text[length - 1] == ' ')
        {
            length--;
        }
        std::memcpy(out + length, ELLIPSIS, sizeof(ELLIPSIS));
    } while (length > 0 && font->CalcTextSizeA(size, FLT_MAX, 0.0f, out).x > width);
    return true;
}

bool retro_ui_internal_fit(const char* text, float width, char* out, size_t out_size)
{
    return retro_ui_internal_fit_font(ImGui::GetFont(), ImGui::GetFontSize(), text, width, out, out_size);
}

void retro_ui_text_fit(const char* text, float width)
{
    char shown[512] = {};
    if (!retro_ui_internal_fit(text, width, shown, sizeof(shown)))
    {
        ImGui::TextUnformatted(text);
        return;
    }
    ImGui::TextUnformatted(shown);
    retro_ui_item_tooltip(text);
}

void retro_ui_label_fit(const char* text, float width)
{
    ImGui::AlignTextToFramePadding();
    retro_ui_text_fit(text, width);
}

void retro_ui_label_fit_colored(uint32_t argb, const char* text, float width)
{
    ImGui::PushStyleColor(ImGuiCol_Text, retro_ui_color_vec4(argb));
    retro_ui_label_fit(text, width);
    ImGui::PopStyleColor();
}

float retro_ui_text_width(const char* text)
{
    return ImGui::CalcTextSize(text).x;
}

float retro_ui_text_height(const char* text, float width)
{
    return ImGui::CalcTextSize(text, nullptr, false, width).y;
}

float retro_ui_label_column_width(float widest)
{
    return widest + retro_ui_item_spacing() * 2.0f;
}

void retro_ui_begin_dim(bool dim)
{
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(dim ? ImGuiCol_TextDisabled : ImGuiCol_Text));
}

void retro_ui_end_dim()
{
    ImGui::PopStyleColor();
}

void retro_ui_progress_bar(float progress)
{
    float filled = progress < 0.0f ? 0.0f : (progress > 1.0f ? 1.0f : progress);
    ImVec2 at = ImGui::GetCursorScreenPos();
    float width = std::floor(ImGui::GetContentRegionAvail().x);
    float height = std::floor(ImGui::GetFrameHeight() * 0.5f);
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    const RetroUiPalette* palette = retro_ui_palette();
    draw_list->AddRectFilled(at, ImVec2(at.x + width, at.y + height), retro_ui_color_imgui(palette->panel_dark));
    draw_list->AddRectFilled(at, ImVec2(at.x + std::floor(width * filled), at.y + height), retro_ui_color_imgui(palette->highlight));
    ImGui::Dummy(ImVec2(width, height));
}

void retro_ui_dim_text(const char* text, const char* help)
{
    ImGui::TextDisabled("%s", text);
    if (help != nullptr)
    {
        retro_ui_item_tooltip(help);
    }
}

void retro_ui_dim_label(const char* text, const char* help)
{
    ImGui::AlignTextToFramePadding();
    retro_ui_dim_text(text, help);
}

// --- Spacing and the cursor -------------------------------------------------

void retro_ui_same_line()
{
    ImGui::SameLine();
}

void retro_ui_same_line_at(float x)
{
    ImGui::SameLine(x);
}

void retro_ui_set_cursor_x(float x)
{
    ImGui::SetCursorPosX(x);
}

void retro_ui_down_to(float y)
{
    if (ImGui::GetCursorPosY() < y)
    {
        // An empty item there, the cursor back on it: ImGui only lets a cursor
        // move grow the window or a group with an item at its end.
        ImGui::SetCursorPosY(y);
        ImGui::Dummy(ImVec2(0.0f, 0.0f));
        ImGui::SetCursorPosY(y);
    }
}

void retro_ui_space(float width, float height)
{
    ImGui::Dummy(ImVec2(width, height));
}

void retro_ui_spacing()
{
    ImGui::Spacing();
}

void retro_ui_separator()
{
    ImGui::Separator();
}

void retro_ui_indent()
{
    ImGui::Indent();
}

void retro_ui_unindent()
{
    ImGui::Unindent();
}

void retro_ui_indent_by(float width)
{
    ImGui::Indent(width);
}

void retro_ui_unindent_by(float width)
{
    ImGui::Unindent(width);
}

void retro_ui_scroll_here()
{
    ImGui::SetScrollHereY(0.5f);
}

// --- Greying out ------------------------------------------------------------

void retro_ui_begin_disabled(bool disabled)
{
    RetroUiDisabledState* stack = &g_retro_ui.disabled;
    if (stack->depth < RETRO_UI_DISABLED_DEPTH_MAX)
    {
        stack->disabled[stack->depth] = disabled;
    }
    stack->depth++;
    if (disabled)
    {
        ImGui::BeginDisabled();
    }
}

void retro_ui_end_disabled()
{
    RetroUiDisabledState* stack = &g_retro_ui.disabled;
    stack->depth--;
    if (stack->depth >= 0 && stack->depth < RETRO_UI_DISABLED_DEPTH_MAX && stack->disabled[stack->depth])
    {
        ImGui::EndDisabled();
    }
}

void retro_ui_disabled_item_tooltip(const char* text)
{
    if (retro_ui_internal_help_item(nullptr, text))
    {
        return;   // the window's help bar has it
    }
    // A disabled item needs AllowWhenDisabled for its tooltip.
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
    {
        retro_ui_tooltip(text);
    }
}

// --- The last item and ids --------------------------------------------------

bool retro_ui_item_pointed()
{
    return ImGui::IsItemHovered() || (ImGui::IsItemFocused() && ImGui::GetIO().NavVisible);
}

void retro_ui_push_id(const char* id)
{
    ImGui::PushID(id);
}

void retro_ui_push_index(uint32_t index)
{
    ImGui::PushID(static_cast<int>(index));
}

void retro_ui_pop_id()
{
    ImGui::PopID();
}

bool retro_ui_item_held()
{
    return ImGui::IsItemActive();
}

bool retro_ui_value_taken()
{
    const ImGuiContext* context = ImGui::GetCurrentContext();
    return context->ActiveId != 0 && context->ActiveIdSource != ImGuiInputSource_Mouse && context->ActiveIdUsingNavDirMask != 0;
}

void retro_ui_item_help(const char* name, const char* help)
{
    if (!retro_ui_internal_help_item(name, help))
    {
        retro_ui_item_tooltip(help);
    }
}

bool retro_ui_item_focused()
{
    return ImGui::IsItemFocused();
}

float retro_ui_item_hold(float seconds, bool* done)
{
    RetroUiHoldState* hold = &g_retro_ui.hold;
    *done = false;
    const ImGuiIO& io = ImGui::GetIO();
    ImGuiID item = ImGui::GetItemID();
    bool pointer = ImGui::IsItemActive() && io.MouseDown[0] && ImGui::IsItemHovered();
    bool key_down = ImGui::IsKeyDown(ImGuiKey_Space) || ImGui::IsKeyDown(ImGuiKey_Enter) || ImGui::IsKeyDown(ImGuiKey_KeypadEnter);
    bool key_pressed = ImGui::IsKeyPressed(ImGuiKey_Space, false) || ImGui::IsKeyPressed(ImGuiKey_Enter, false) ||
                       ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false);
    bool focused = ImGui::IsItemFocused();
    bool held = pointer || (focused && key_down);
    if (hold->item != item)
    {
        // It starts with a press on it, not with a key held since before.
        if (!(pointer && ImGui::IsItemActivated()) && !(focused && key_pressed))
        {
            return 0.0f;
        }
        hold->item = item;
        hold->since = ImGui::GetTime();
        hold->done = false;
    }
    if (!held)
    {
        hold->item = 0;
        return 0.0f;
    }
    if (hold->done)
    {
        return 0.0f;
    }
    float progress = static_cast<float>(ImGui::GetTime() - hold->since) / seconds;
    if (progress >= 1.0f)
    {
        hold->done = true;
        *done = true;
        return 0.0f;
    }
    return progress > 0.01f ? progress : 0.01f;
}

void retro_ui_hold_label(const char* label, float progress, char* out, size_t out_size)
{
    char ring[4] = {};
    pixel_font_imgui_hold_ring(progress, ring);
    std::snprintf(out, out_size, "%s %s", ring, label);   // the ring before, as every held action's
}
