// Lists on a touch screen: drag to scroll, the focus kept in view, the rows
// (touch_list.h). From piccolo's phone HOME (windows/mobile_home).

#include "touch_list.h"

#include <cmath>

#include "imgui.h"
#include "imgui_internal.h"   // ClearActiveID: a drag drops the row's tap

#include "pixel_font_imgui.h"   // PIXEL_FONT_UTF8_ARROW_RIGHT

// The action button inside a selected row: its inset from the row's edges,
// and the padding around its label.
constexpr float ROW_CHECKBOX = 12.0f;
constexpr float ROW_INSET = 5.0f;
constexpr float ROW_ACTION_PADDING = 16.0f;
constexpr float ROW_LINE_GAP = 5.0f;   // between the name and the detail

float touch_scroll_max(float height, float content_height)
{
    return content_height > height ? content_height - height : 0.0f;
}

bool touch_drag_step(TouchDrag* drag, const TouchDragInput* input, float height, float content_height, float* scroll)
{
    bool started = false;
    if (input->pressed)
    {
        // Where the finger was before it touched counts for nothing: a
        // finger lands anywhere, it doesn't move there.
        drag->armed = input->inside;
        drag->dragging = false;
        drag->moved = 0.0f;
    }
    else if (drag->armed && input->down)
    {
        if (!drag->dragging)
        {
            drag->moved += std::fabs(input->delta_y);
            if (drag->moved >= TOUCH_DRAG_START)
            {
                drag->dragging = true;
                started = true;
            }
        }
        if (drag->dragging)
        {
            *scroll -= input->delta_y;
        }
    }
    else
    {
        drag->armed = false;
        drag->dragging = false;
    }
    if (input->inside)
    {
        *scroll -= input->wheel * TOUCH_WHEEL_STEP;
    }
    float most = touch_scroll_max(height, content_height);
    *scroll = *scroll < 0.0f ? 0.0f : (*scroll > most ? most : *scroll);
    return started;
}

void touch_ui_drag_scroll(const TouchUi* ui, TouchDrag* drag, float x, float y, float width, float height,
                          float content_height, float* scroll)
{
    float scale = static_cast<float>(ui->scale);
    const ImGuiIO& io = ImGui::GetIO();
    TouchDragInput input;
    input.pressed = ImGui::IsMouseClicked(ImGuiMouseButton_Left);
    input.down = ImGui::IsMouseDown(ImGuiMouseButton_Left);
    input.inside = ImGui::IsMouseHoveringRect(ImVec2(x * scale, y * scale),
                                              ImVec2((x + width) * scale, (y + height) * scale), false);
    input.delta_y = io.MouseDelta.y / scale;
    input.wheel = io.MouseWheel;
    if (touch_drag_step(drag, &input, height, content_height, scroll))
    {
        ImGui::ClearActiveID();   // the row under the finger lets go: no tap when it lifts
    }
}

void touch_ui_keep_focus_in_view(const TouchFocus* focus, float top, float height, float* scroll)
{
    // Only when the focus has just come to the row: a list the wheel or a
    // finger scrolled stays there, the focused row out of sight with it.
    if (!focus->has || !focus->arrived)
    {
        return;
    }
    float row_top = focus->y - TOUCH_UI_GAP;
    float row_bottom = focus->y + focus->height + TOUCH_UI_GAP;
    if (row_top < top)
    {
        *scroll -= top - row_top;
    }
    else if (row_bottom > top + height)
    {
        *scroll += row_bottom - (top + height);
    }
}

TouchRowTap touch_ui_row(const TouchUi* ui, const char* id, float x, float y, float width, float height,
                         const TouchRow* row)
{
    const RetroUiPalette* palette = &ui->palette;
    TouchRowTap tap = TouchRowTap::none;
    ImGui::PushID(id);

    // The text's room: the row, less its action button or its ▶.
    float text_right = x + width - TOUCH_ROW_PADDING * 0.5f;
    if (!row->enabled)
    {
        touch_ui_face(ui, x, y, width, height, palette->panel_face);
    }
    else
    {
        float row_width = width;
        bool has_action = row->selected && row->action != nullptr;
        if (has_action)
        {
            float button_width = touch_ui_text_width(ui, row->action, TouchText::normal) + ROW_ACTION_PADDING;
            float button_x = x + width - ROW_INSET - button_width;
            float second_width = row->second != nullptr ? touch_ui_text_width(ui, row->second, TouchText::normal) + ROW_ACTION_PADDING : 0.0f;
            float second_x = row->second != nullptr ? button_x - ROW_INSET - second_width : button_x;
            row_width = second_x - ROW_INSET - x;
            text_right = x + row_width - TOUCH_ROW_PADDING * 0.5f;
            touch_ui_face(ui, x, y, width, height, palette->panel_face);   // under the buttons
            if (row->second != nullptr && touch_ui_button(ui, "##second", second_x, y + ROW_INSET, second_width, height - 2.0f * ROW_INSET,
                                                          row->second, TouchButton::normal, TouchText::normal))
            {
                tap = TouchRowTap::second;
            }
            if (row->focus_action)
            {
                touch_ui_focus_next();
            }
            if (touch_ui_button(ui, "##action", button_x, y + ROW_INSET, button_width, height - 2.0f * ROW_INSET,
                                row->action, TouchButton::primary, TouchText::normal))
            {
                tap = TouchRowTap::action;
            }
        }
        if (touch_ui_button(ui, "##row", x, y, row_width, height, nullptr, TouchButton::card, TouchText::normal))
        {
            tap = TouchRowTap::row;
        }
        if (row->selected)
        {
            touch_ui_outline(ui, x, y, width, height, 1.0f, palette->highlight);
        }
    }
    if (row->opens)
    {
        float arrow_width = touch_ui_text_width(ui, PIXEL_FONT_UTF8_ARROW_RIGHT, TouchText::normal);
        float arrow_x = x + width - TOUCH_ROW_PADDING - arrow_width;
        touch_ui_text(ui, arrow_x, touch_ui_centered_text_y(ui, y, height, TouchText::normal),
                      PIXEL_FONT_UTF8_ARROW_RIGHT, palette->text_disabled, TouchText::normal);
        text_right = arrow_x - TOUCH_ROW_PADDING * 0.5f;
    }

    if (row->checkbox)
    {
        float box = ROW_CHECKBOX;
        float box_x = x + width - TOUCH_ROW_PADDING - box;
        float box_y = y + std::floor((height - box) * 0.5f);
        touch_ui_face(ui, box_x, box_y, box, box, palette->field_face);
        if (row->checked)
        {
            float check = touch_ui_text_width(ui, PIXEL_FONT_UTF8_CHECK, TouchText::normal);
            touch_ui_text(ui, box_x + std::floor((box - check) * 0.5f), touch_ui_centered_text_y(ui, box_y, box, TouchText::normal),
                          PIXEL_FONT_UTF8_CHECK, retro_ui_check_on(palette->field_face), TouchText::normal);
        }
        text_right = box_x - TOUCH_ROW_PADDING * 0.5f;
    }

    uint32_t name_color = row->enabled && !row->dim ? retro_ui_text_on(palette->panel_face) : palette->text_disabled;
    float text_x = x + TOUCH_ROW_PADDING;
    float room = text_right - text_x;
    touch_ui_push_clip(ui, x, y, text_right - x, height);
    if (row->detail == nullptr)
    {
        touch_ui_text_fit(ui, text_x, touch_ui_centered_text_y(ui, y, height, TouchText::normal), room, row->name, name_color,
                          TouchText::normal);
    }
    else
    {
        // The two lines centered as a block (7 from the top in a 34-tall row).
        float line_height = touch_ui_text_height(ui, TouchText::normal);
        float line = y + std::ceil((height - 2.0f * line_height - ROW_LINE_GAP) * 0.5f);
        touch_ui_text_fit(ui, text_x, line, room, row->name, name_color, TouchText::normal);
        line += line_height + ROW_LINE_GAP;
        touch_ui_text_fit(ui, text_x, line, room, row->detail, palette->text_disabled, TouchText::normal);
    }
    touch_ui_pop_clip();
    ImGui::PopID();
    return tap;
}
