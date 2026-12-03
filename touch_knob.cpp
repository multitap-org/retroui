// The pixel knob (touch_knob.h).

#include "touch_knob.h"

#include <cmath>
#include <cstdio>

#include "imgui.h"
#include "imgui_internal.h"   // NavMoveRequestCancel, the wheel's owner

constexpr float PI = 3.14159265f;
constexpr int32_t MARKS = 40;         // around it; every fourth shows when it isn't lit
constexpr int32_t RING_POINTS = 180;
constexpr float FAST_AFTER = 1.0f;    // seconds left or right is held before it turns faster
constexpr float FAST_STEPS = 4.0f;

float touch_knob_angle(float value, float min, float max)
{
    float part = max > min ? (value - min) / (max - min) : 0.0f;
    part = part < 0.0f ? 0.0f : part > 1.0f ? 1.0f : part;
    return PI * 0.75f + PI * 1.5f * part;
}

static float clamped(float value, float min, float max)
{
    return value < min ? min : value > max ? max : value;
}

float touch_knob_dragged(float from, float pixels, float min, float max)
{
    return clamped(from + pixels * (max - min) / TOUCH_KNOB_DRAG, min, max);
}

float touch_knob_height(const TouchUi* ui, float radius, float name_lines)
{
    float text = std::ceil(touch_ui_text_height(ui, TouchText::smaller));
    return (name_lines + 1.0f) * text + 2.0f * (TOUCH_KNOB_TEXT_GAP + radius + TOUCH_KNOB_MARKS);
}

constexpr float NAMES_APART = 2.0f;   // at least, between two names on a line

TouchKnobRow touch_knob_row(const float* names, uint32_t count, float radius, float width)
{
    TouchKnobRow row;
    float round = 2.0f * (radius + TOUCH_KNOB_MARKS);
    float first = names[0] > round ? names[0] : round;
    float last = names[count - 1] > round ? names[count - 1] : round;
    float end = first > last ? first : last;
    // A share of the width each, less where the end ones would be cut.
    float even = width / static_cast<float>(count);
    float most = (width - end) / static_cast<float>(count - 1);
    row.pitch = std::floor(even < most ? even : most);
    for (uint32_t i = 0; i + 1 < count; i++)
    {
        if ((names[i] + names[i + 1]) * 0.5f + NAMES_APART > row.pitch)
        {
            row.name_lines = 2.0f;
        }
    }
    return row;
}

float touch_knob_label_width(const TouchUi* ui, const char* label)
{
    return touch_ui_text_width(ui, label, TouchText::smaller);
}

static void pixel(const TouchUi* ui, float x, float y, float side, uint32_t argb)
{
    touch_ui_rect(ui, std::floor(x), std::floor(y), side, side, argb);
}

// A filled circle, row by row.
static void disc(const TouchUi* ui, float x, float y, float radius, uint32_t argb)
{
    for (float row = -radius; row < radius; row += 1.0f)
    {
        float from_middle = row + 0.5f;
        float half = std::floor(std::sqrt(radius * radius - from_middle * from_middle) + 0.5f);
        if (half > 0.0f)
        {
            touch_ui_rect(ui, x - half, y + row, 2.0f * half, 1.0f, argb);
        }
    }
}

static void draw(const TouchUi* ui, float x, float y, const TouchKnob* knob, float value, bool focused, bool turning)
{
    const RetroUiPalette* palette = &ui->palette;
    float low = value < knob->start ? value : knob->start;
    float high = value < knob->start ? knob->start : value;
    float slack = (knob->max - knob->min) * 0.001f;
    for (int32_t i = 0; i <= MARKS; i++)
    {
        float at = knob->min + (knob->max - knob->min) * static_cast<float>(i) / static_cast<float>(MARKS);
        bool lit = knob->enabled && at >= low - slack && at <= high + slack;
        if (lit || i % 4 == 0)
        {
            float angle = touch_knob_angle(at, knob->min, knob->max);
            float far = knob->radius + 3.0f;
            pixel(ui, x + std::cos(angle) * far, y + std::sin(angle) * far, 1.0f, lit ? palette->text_highlight : palette->text_disabled);
        }
    }
    uint32_t face = !knob->enabled ? palette->panel_face : focused ? palette->highlight : palette->button_face;
    disc(ui, x, y, knob->radius, palette->panel_dark);
    disc(ui, x, y, knob->radius - 1.0f, knob->enabled ? palette->button_light : palette->panel_light);
    disc(ui, x, y + 1.0f, knob->radius - 2.0f, palette->button_dark);
    disc(ui, x, y, knob->radius - 2.0f, face);
    float angle = touch_knob_angle(value, knob->min, knob->max);
    uint32_t pointer = knob->enabled ? palette->text_highlight : palette->text_disabled;
    for (float far = std::floor(knob->radius * 0.35f); far < knob->radius - 3.0f; far += 0.5f)
    {
        pixel(ui, x + std::cos(angle) * far - 0.5f, y + std::sin(angle) * far - 0.5f, 2.0f, pointer);
    }
    if (focused)
    {
        // Taken: a thicker ring.
        for (int32_t i = 0; i < RING_POINTS; i++)
        {
            float around = static_cast<float>(i) * 2.0f * PI / static_cast<float>(RING_POINTS);
            float far = knob->radius + TOUCH_KNOB_MARKS;
            pixel(ui, x + std::cos(around) * far, y + std::sin(around) * far, 1.0f, palette->text_highlight);
            if (turning)
            {
                pixel(ui, x + std::cos(around) * (far - 1.0f), y + std::sin(around) * (far - 1.0f), 1.0f, palette->text_highlight);
            }
        }
    }
}

static void centered_text(const TouchUi* ui, float x, float y, const char* text, uint32_t argb)
{
    float width = touch_ui_text_width(ui, text, TouchText::smaller);
    touch_ui_text(ui, std::floor(x - width * 0.5f), y, text, argb, TouchText::smaller);
}

static float g_drag_from = 0.0f;   // the value when the drag started (one knob is dragged at a time)

// What the mouse, a finger and the keys did to it, the item just drawn.
static void follow_input(const TouchUi* ui, const TouchKnob* knob, float* value, bool pressed, bool* turning,
                         TouchKnobResult* result)
{
    const ImGuiIO& io = ImGui::GetIO();
    bool touch = io.MouseSource == ImGuiMouseSource_TouchScreen;
    float before = *value;
    bool by_mouse = ImGui::IsItemActive() && ImGui::GetActiveID() == ImGui::GetItemID() && io.MouseDown[0] &&
                    ImGui::GetCurrentContext()->ActiveIdSource == ImGuiInputSource_Mouse;
    if (by_mouse && ImGui::IsItemActivated())
    {
        g_drag_from = *value;
        *turning = false;
    }
    else if (by_mouse)
    {
        ImVec2 moved = ImGui::GetMouseDragDelta(0, 0.0f);
        float pixels = touch ? moved.x : moved.x - moved.y;
        *value = touch_knob_dragged(g_drag_from, pixels / static_cast<float>(ui->scale), knob->min, knob->max);
    }
    if (ImGui::IsItemHovered() && !touch)
    {
        ImGui::SetItemKeyOwner(ImGuiKey_MouseWheelY);   // the list beside it stays
        if (io.MouseWheel != 0.0f)
        {
            *value = clamped(*value + io.MouseWheel * knob->step, knob->min, knob->max);
        }
        if (ImGui::IsMouseDoubleClicked(0))
        {
            *value = knob->start;
            g_drag_from = knob->start;
            result->reset = true;
        }
    }
    result->focused = ImGui::IsItemFocused();
    if (pressed && ImGui::GetCurrentContext()->NavActivateId == ImGui::GetItemID())
    {
        *turning = !*turning;
    }
    if (!result->focused)
    {
        *turning = false;
    }
    if (*turning)
    {
        ImGui::NavMoveRequestCancel();
        float steps = (ImGui::IsKeyPressed(ImGuiKey_RightArrow) ? 1.0f : 0.0f) - (ImGui::IsKeyPressed(ImGuiKey_LeftArrow) ? 1.0f : 0.0f);
        ImGuiKey held = steps > 0.0f ? ImGuiKey_RightArrow : ImGuiKey_LeftArrow;
        steps *= steps != 0.0f && ImGui::GetKeyData(held)->DownDuration > FAST_AFTER ? FAST_STEPS : 1.0f;
        *value = clamped(*value + steps * knob->step, knob->min, knob->max);
    }
    result->changed = !result->reset && *value != before;
}

void touch_knob(const TouchUi* ui, const char* id, float x, float y, float width, const TouchKnob* knob, float* value,
                bool* turning, TouchKnobResult* result)
{
    *result = TouchKnobResult{};
    const RetroUiPalette* palette = &ui->palette;
    float text = std::ceil(touch_ui_text_height(ui, TouchText::smaller));
    float around = knob->radius + TOUCH_KNOB_MARKS;
    float middle = y + knob->name_lines * text + TOUCH_KNOB_TEXT_GAP + around;
    bool pressed = false;
    ImGui::SetCursorScreenPos(ImVec2(std::floor((x - width * 0.5f) * static_cast<float>(ui->scale)), y * static_cast<float>(ui->scale)));
    ImGui::BeginDisabled(!knob->enabled);
    // (Its focus is the ring, not ImGui's box.)
    ImGui::PushStyleColor(ImGuiCol_NavCursor, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    pressed = ImGui::InvisibleButton(id, ImVec2(std::floor(width * static_cast<float>(ui->scale)),
                                                touch_knob_height(ui, knob->radius, knob->name_lines) * static_cast<float>(ui->scale)),
                                     ImGuiButtonFlags_EnableNav);
    ImGui::PopStyleColor();
    if (knob->enabled)
    {
        follow_input(ui, knob, value, pressed, turning, result);
    }
    else
    {
        *turning = false;
    }
    bool lit = knob->enabled && (ImGui::IsItemHovered() || ImGui::IsItemActive() || (result->focused && ImGui::GetIO().NavVisible));
    ImGui::EndDisabled();
    uint32_t words = !knob->enabled ? palette->text_disabled : lit ? palette->text_highlight : palette->text;
    centered_text(ui, x, y + knob->name_line * text, knob->label, words);
    draw(ui, std::floor(x), middle, knob, *value, lit && result->focused && ImGui::GetIO().NavVisible, *turning);
    char number[32] = {};
    std::snprintf(number, sizeof(number), knob->format, static_cast<double>(*value));
    centered_text(ui, x, middle + around + TOUCH_KNOB_TEXT_GAP, number, words);
}
