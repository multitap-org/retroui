// The side panel (side_panel.h): piccolo's QUICK MENU on every screen.

#include "side_panel.h"

#include <cmath>
#include <cstdio>
#include <cstring>

#include "imgui.h"

#include "pixel_font_imgui.h"   // PIXEL_FONT_UTF8_ARROW_RIGHT
#include "retro_ui.h"           // retro_ui_tooltip, retro_ui_ease_out

constexpr float HELP_PAD  = 4.0f;   // inside the help bar
constexpr float HELP_LETTERS = 110.0f;   // the longest help with its name, and what wrapping loses
constexpr int32_t HELP_LINES_MIN = 2;
constexpr int32_t HELP_LINES_MAX = 6;
constexpr float ITEM_TEXT_INSET = 8.0f;   // a label from the item's left edge
constexpr float ITEM_LIP = 2.0f;          // the lip under a normal / primary item (touch_ui's)
constexpr uint32_t ITEM_LIP_SHADE = 0x48000000u;

// ---------------------------------------------------------------------------
// The width (no ImGui)

float side_panel_width(float screen_width, float screen_height)
{
    if (screen_width <= 0.0f || screen_height <= 0.0f)
    {
        return 0.0f;
    }
    float aspect = screen_width / screen_height;
    float share = SIDE_PANEL_SHARE_ULTRAWIDE;
    if (aspect < SIDE_PANEL_NARROW_BELOW)
    {
        share = SIDE_PANEL_SHARE_NARROW;
    }
    else if (aspect < SIDE_PANEL_SQUARE_BELOW)
    {
        share = SIDE_PANEL_SHARE_SQUARE;
    }
    else if (aspect < SIDE_PANEL_WIDE_BELOW)
    {
        share = SIDE_PANEL_SHARE_WIDE;
    }
    float width = std::floor(screen_width * share);
    if (width < SIDE_PANEL_MIN_WIDTH)
    {
        width = SIDE_PANEL_MIN_WIDTH;
    }
    if (width > screen_width)
    {
        width = std::floor(screen_width);
    }
    return width;
}

int32_t side_panel_help_lines(float text_width, float letter_width)
{
    if (text_width < letter_width || letter_width <= 0.0f)
    {
        return HELP_LINES_MIN;
    }
    float letters = std::floor(text_width / letter_width);
    int32_t lines = static_cast<int32_t>(std::ceil(HELP_LETTERS / letters));
    if (lines < HELP_LINES_MIN)
    {
        lines = HELP_LINES_MIN;
    }
    if (lines > HELP_LINES_MAX)
    {
        lines = HELP_LINES_MAX;
    }
    return lines;
}

// ---------------------------------------------------------------------------
// State

void side_panel_open(SidePanel* panel, uint64_t now_ms)
{
    panel->opened_ms = now_ms;
    panel->picked = 0;
    panel->scroll = 0.0f;
    panel->drag = TouchDrag{};
    panel->focus_first = true;
}

void side_panel_page(SidePanel* panel)
{
    panel->picked = 0;
    panel->scroll = 0.0f;
    panel->drag = TouchDrag{};
    panel->focus_first = true;
}

// ---------------------------------------------------------------------------
// Drawing

static float help_bar_height(const TouchUi* ui, float panel_width)
{
    float text_width = panel_width - 2.0f * (SIDE_PANEL_MARGIN + HELP_PAD);
    float letter = touch_ui_text_width(ui, "0", TouchText::smaller);
    float lines = static_cast<float>(side_panel_help_lines(text_width, letter));
    float text_height = lines * touch_ui_text_height(ui, TouchText::smaller);
    return std::ceil(text_height) + 2.0f * HELP_PAD + SIDE_PANEL_MARGIN;
}

bool side_panel_begin(const TouchUi* ui, const char* id, SidePanel* panel, uint64_t now_ms, bool touch,
                      SidePanelFrame* frame)
{
    *frame = SidePanelFrame{};
    touch_ui_begin_overlay(ui, id);
    ImGuiIO& io = ImGui::GetIO();
    if (!touch)
    {
        // Opened from a key or a button: the focus shows at once. The mouse
        // moving hides it again (and the help bar with it: tooltips then).
        bool moved = io.MouseDelta.x != 0.0f || io.MouseDelta.y != 0.0f;
        if (panel->focus_first && panel->opened_ms == now_ms)
        {
            ImGui::SetNavCursorVisible(true);
        }
        else if (moved && ImGui::IsMousePosValid())
        {
            ImGui::SetNavCursorVisible(false);
        }
    }
    frame->input = touch ? SidePanelInput::touch : io.NavVisible ? SidePanelInput::nav : SidePanelInput::mouse;

    float screen_width = touch_ui_width(ui);
    float screen_height = touch_ui_height(ui);
    float eased = retro_ui_ease_out(now_ms, panel->opened_ms, TOUCH_SIDEBAR_SLIDE_MS);
    frame->width = side_panel_width(screen_width, screen_height);
    frame->x = touch_sidebar_x(screen_width, frame->width, eased);
    frame->help_height = help_bar_height(ui, frame->width);
    frame->list_bottom = screen_height - frame->help_height;

    // The game stays in view beside it (no dimming); a tap there closes it.
    bool held = false;
    bool outside = touch_ui_area(ui, "##side_outside", 0.0f, 0.0f, frame->x, screen_height, &held, TouchNav::taps_only);
    touch_ui_rect(ui, frame->x, 0.0f, frame->width, screen_height, ui->palette.background);
    touch_ui_rect(ui, frame->x, 0.0f, 1.0f, screen_height, ui->palette.panel_light);
    return outside;
}

void side_panel_end()
{
    touch_ui_end_screen();
}

TouchSidebarTap side_panel_header(const TouchUi* ui, const SidePanelFrame* frame, const char* title, bool back)
{
    return touch_sidebar_header(ui, frame->x, frame->width, title, back);
}

float side_panel_top(const TouchUi* ui)
{
    return touch_sidebar_top(ui);
}

float side_panel_list_begin(const TouchUi* ui, SidePanel* panel, SidePanelFrame* frame, float top)
{
    frame->list_top = top;
    touch_ui_push_clip(ui, frame->x, top, frame->width, frame->list_bottom - top);
    return top - panel->scroll;
}

void side_panel_list_end(const TouchUi* ui, SidePanel* panel, SidePanelFrame* frame, float bottom)
{
    float height = frame->list_bottom - frame->list_top;
    float content = bottom + panel->scroll - frame->list_top + SIDE_PANEL_GAP;
    touch_ui_keep_focus_in_view(&frame->focus, frame->list_top, height, &panel->scroll);
    touch_ui_drag_scroll(ui, &panel->drag, frame->x, frame->list_top, frame->width, height, content, &panel->scroll);
    touch_ui_pop_clip();
}

// The item's face, lip, label, detail and marks (touch_ui_button's look).
static void draw_item(const TouchUi* ui, float x, float y, float width, float height, const SidePanelItem* item,
                      bool pressed, bool picked)
{
    const RetroUiPalette* palette = &ui->palette;
    uint32_t face = item->face != 0 ? item->face : palette->button_face;
    uint32_t text = item->enabled ? palette->button_text : palette->text_disabled;
    bool lip = true;
    if (item->style == TouchButton::primary)
    {
        face = palette->highlight;
        text = item->enabled ? palette->text_highlight : palette->text_disabled;
    }
    else if (item->style == TouchButton::ghost || item->style == TouchButton::plain)
    {
        lip = false;
        text = item->enabled ? palette->text : palette->text_disabled;
    }
    if (!item->enabled && item->face == 0 && item->style != TouchButton::ghost && item->style != TouchButton::plain)
    {
        face = palette->field_face;   // greyed: flat, the field's color
        lip = false;
    }
    float face_top = y;
    float face_height = height;
    if (lip)
    {
        face_height = height - ITEM_LIP;
        face_top = pressed ? y + ITEM_LIP : y;
    }
    if (item->style == TouchButton::ghost)
    {
        touch_ui_outline(ui, x, y, width, height, 1.0f, pressed ? palette->highlight : palette->panel_light);
    }
    else if (item->style == TouchButton::plain)
    {
        // Nothing behind it (a glyph on a strip the caller drew).
    }
    else if (lip && !pressed)
    {
        touch_ui_rect(ui, x, y, width, height, face);
        touch_ui_rect(ui, x, y + face_height, width, ITEM_LIP, ITEM_LIP_SHADE);
    }
    else
    {
        touch_ui_rect(ui, x, face_top, width, face_height, face);
    }

    float text_y = touch_ui_centered_text_y(ui, face_top, face_height, TouchText::normal);
    float right = x + width - ITEM_TEXT_INSET;
    if (item->opens)
    {
        float arrow = touch_ui_text_width(ui, PIXEL_FONT_UTF8_ARROW_RIGHT, TouchText::normal);
        right -= arrow;
        touch_ui_text(ui, right, text_y, PIXEL_FONT_UTF8_ARROW_RIGHT, text, TouchText::normal);
        right -= ITEM_TEXT_INSET * 0.5f;
    }
    if (item->detail != nullptr && item->detail[0] != '\0')
    {
        float detail = touch_ui_text_width(ui, item->detail, TouchText::normal);
        right -= detail;
        touch_ui_text(ui, right, text_y, item->detail, palette->text_disabled, TouchText::normal);
        right -= ITEM_TEXT_INSET * 0.5f;
    }
    // The label: centered when asked (half of a pair, a slot number), at the left otherwise.
    float label_width = touch_ui_text_width(ui, item->label, TouchText::normal);
    float label_x = item->centered ? std::floor(x + (width - label_width) * 0.5f) : x + ITEM_TEXT_INSET;
    touch_ui_push_clip(ui, x, y, right + ITEM_TEXT_INSET * 0.5f - x, height);
    touch_ui_text(ui, label_x, text_y, item->label, text, TouchText::normal);
    touch_ui_pop_clip();

    if (item->chosen)
    {
        touch_ui_outline(ui, x, y, width, height, 1.0f, palette->text_highlight);
    }
    if (picked)
    {
        touch_ui_outline(ui, x, y, width, height, 2.0f, palette->highlight);
    }
}

bool side_panel_item(const TouchUi* ui, SidePanel* panel, SidePanelFrame* frame, const char* id, float x, float y,
                     float width, float height, const SidePanelItem* item)
{
    if (panel->focus_first && item->focus_now)
    {
        ImGui::SetKeyboardFocusHere();
        panel->focus_first = false;
    }
    bool held = false;
    bool tapped = touch_ui_area(ui, id, x, y, width, height, &held, TouchNav::reachable);
    uint32_t item_id = static_cast<uint32_t>(ImGui::GetItemID());
    bool focused = ImGui::IsItemFocused();
    bool hovered = ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled);
    if (focused)
    {
        frame->focus.has = true;
        frame->focus.y = y;
        frame->focus.height = height;
    }

    bool acts = false;
    bool picked = false;
    if (frame->input == SidePanelInput::touch)
    {
        if (tapped)
        {
            if (item->first_tap_acts || panel->picked == item_id)
            {
                acts = true;
                panel->picked = 0;
            }
            else
            {
                panel->picked = item_id;   // a first tap: picked, the help bar explains it
            }
        }
        picked = panel->picked == item_id;
        if (picked)
        {
            frame->picked_drawn = true;
            frame->help_name = item->name != nullptr ? item->name : item->label;
            frame->help_text = item->help;
            frame->help_why = !item->enabled;
        }
    }
    else
    {
        acts = tapped;
        if (frame->input == SidePanelInput::nav && focused)
        {
            frame->help_name = item->name != nullptr ? item->name : item->label;
            frame->help_text = item->help;
            frame->help_why = !item->enabled;
        }
        else if (frame->input == SidePanelInput::mouse && hovered && item->help != nullptr)
        {
            if (item->name != nullptr)
            {
                char tip[512];   // a glyph's tooltip names it first
                std::snprintf(tip, sizeof(tip), "%s: %s", item->name, item->help);
                retro_ui_tooltip(tip);
            }
            else
            {
                retro_ui_tooltip(item->help);
            }
        }
    }
    draw_item(ui, x, y, width, height, item, held && item->enabled, picked);
    return acts && item->enabled;
}

bool side_panel_last_focused()
{
    return ImGui::IsItemFocused();
}

void side_panel_help_bar(const TouchUi* ui, SidePanel* panel, SidePanelFrame* frame)
{
    if (frame->input == SidePanelInput::touch && !frame->picked_drawn)
    {
        panel->picked = 0;   // the picked item isn't on this page any more
    }
    if (frame->help_name == nullptr)
    {
        return;   // its space stays empty
    }
    const RetroUiPalette* palette = &ui->palette;
    float x = frame->x + SIDE_PANEL_MARGIN;
    float width = frame->width - 2.0f * SIDE_PANEL_MARGIN;
    float y = frame->list_bottom;
    float height = frame->help_height - SIDE_PANEL_MARGIN;
    touch_ui_rect(ui, x, y, width, height, palette->field_face);
    float text_x = x + HELP_PAD;
    float text_y = y + HELP_PAD;
    float text_width = width - 2.0f * HELP_PAD;
    touch_ui_push_clip(ui, x, y, width, height);
    // "NAME: help" broken into lines; then the name drawn again over its
    // own letters in the accent color (the same glyphs, one font: they
    // cover exactly). A greyed item's help is all amber: why it's greyed.
    char line[512];
    const char* text = frame->help_text != nullptr ? frame->help_text : "";
    std::snprintf(line, sizeof(line), "%s: %s", frame->help_name, text);
    uint32_t body = frame->help_why ? SIDE_PANEL_WHY : palette->text;
    uint32_t name = frame->help_why ? SIDE_PANEL_WHY : palette->highlight;
    touch_ui_text_wrapped(ui, text_x, text_y, text_width, line, body, TouchText::smaller);
    char head[128];
    std::snprintf(head, sizeof(head), "%s:", frame->help_name);
    touch_ui_text(ui, text_x, text_y, head, name, TouchText::smaller);
    touch_ui_pop_clip();
}
