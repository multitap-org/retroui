// A choice (a combo on the desktop, a page of its own on a page), its arrows and
// the swatches before an item. The other parts of the controls are listed in
// retro_ui_controls.h.

#include "retro_ui_controls.h"

#include <cmath>
#include <cstdio>

#include "imgui.h"
#include "imgui_internal.h"   // FindRenderedTextEnd

#include "pixel_font_imgui.h"
#include "port_indicators.h"
#include "retro_ui.h"
#include "retro_ui_context.h"
#include "retro_ui_internal.h"
#include "side_panel.h"   // a page's row is the panel's item
#include "touch_ui.h"     // TOUCH_UI_BUTTON_LIP
#include "ui_icons_imgui.h"

// The arrows of the next page's choice (retro_ui_next_choice_arrows), and what one of them did.
void retro_ui_next_choice_arrows(bool less, bool more)
{
    RetroUiChoiceState* choice = &g_retro_ui.choice;
    choice->arrows_next = true;
    choice->arrow_less = less;
    choice->arrow_more = more;
}

int32_t retro_ui_choice_step()
{
    int32_t step = g_retro_ui.choice.step;
    g_retro_ui.choice.step = 0;
    return step;
}

// ◀ preview ▶, one control: true when its list is asked for; the choice's step is set when an arrow was used.
static bool arrows_field(const char* preview, float width)
{
    RetroUiChoiceState* choice = &g_retro_ui.choice;
    float height = ImGui::GetFrameHeight();
    ImVec2 min = ImGui::GetCursorScreenPos();
    ImVec2 max(min.x + width, min.y + height);
    int direction = retro_ui_internal_arrow_slide(ImGui::GetID("##field"));
    bool pressed = ImGui::InvisibleButton("##field", ImVec2(std::fmax(width, 1.0f), height), ImGuiButtonFlags_EnableNav);
    if (pressed && ImGui::IsMouseReleased(ImGuiMouseButton_Left))
    {
        // Where the press began (a finger is already gone when it lets go).
        float x = ImGui::GetIO().MouseClickedPos[0].x;
        direction = x < min.x + height ? -1 : x >= max.x - height ? 1 : 0;
        pressed = direction == 0;
    }
    choice->step = (direction < 0 && choice->arrow_less) || (direction > 0 && choice->arrow_more) ? direction : 0;

    const RetroUiPalette* palette = retro_ui_palette();
    bool disabled = (ImGui::GetItemFlags() & ImGuiItemFlags_Disabled) != 0;
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    float corner = retro_ui_internal_corner(retro_ui_internal_block());
    draw_list->AddRectFilled(min, max, ImGui::GetColorU32(ImGui::IsItemHovered() ? ImGuiCol_FrameBgHovered : ImGuiCol_FrameBg), corner);
    const char* glyphs[2] = {PIXEL_FONT_UTF8_ARROW_LEFT, PIXEL_FONT_UTF8_ARROW_RIGHT};
    bool usable[2] = {choice->arrow_less && !disabled, choice->arrow_more && !disabled};
    for (int i = 0; i < 2; i++)
    {
        ImVec2 square(i == 0 ? min.x : max.x - height, min.y);
        draw_list->AddRectFilled(square, ImVec2(square.x + height, max.y), retro_ui_color_imgui(palette->bar_face), corner,
                                 i == 0 ? ImDrawFlags_RoundCornersLeft : ImDrawFlags_RoundCornersRight);
        ImVec2 size = ImGui::CalcTextSize(glyphs[i]);
        draw_list->AddText(ImVec2(std::floor(square.x + (height - size.x) * 0.5f), std::floor(square.y + (height - size.y) * 0.5f)),
                           retro_ui_color_imgui(usable[i] ? palette->text : palette->text_disabled), glyphs[i]);
    }
    // The value in the middle; one too long for it starts at the left and is cut.
    float room = width - 2.0f * height;
    float text = ImGui::CalcTextSize(preview).x;
    float left = min.x + height + std::fmax(std::floor((room - text) * 0.5f), ImGui::GetStyle().FramePadding.x);
    ImVec4 clip(min.x + height, min.y, max.x - height, max.y);
    draw_list->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(left, min.y + ImGui::GetStyle().FramePadding.y),
                       retro_ui_color_imgui(disabled ? palette->text_disabled : palette->field_text), preview, nullptr, 0.0f, &clip);
    ImGui::RenderNavCursor(ImRect(min, max), ImGui::GetItemID());
    return pressed;
}

// A choice on a page: its field (as the combo's), and its list as a page of
// its own in the page's place (Andrés, 2026-12-20, one panel version 2: as
// QUICK MENU > CORE SETTINGS > SAVE TO, never a popup a tap falls through):
// the header names it with ◀ back to the card, a dim name tops the list, the
// values are full-width rows, the current one outlined. A row picks and goes
// back; ◀, Escape and B go back. retro_ui_internal_begin_choice_page has the
// page; the list scrolls with a finger (retro_ui_end_choice ends it).
static bool begin_page_choice(const char* preview)
{
    float width = retro_ui_internal_take_control_width();
    width = width > 0.0f ? width : ImGui::GetContentRegionAvail().x + width;
    const char* name = retro_ui_internal_take_label();
    char title[300] = {};
    retro_ui_internal_label_with_id(title, sizeof(title), name != nullptr ? name : "", "page_choice");
    bool arrows = g_retro_ui.choice.arrows_next;
    g_retro_ui.choice.arrows_next = false;
    if (arrows ? arrows_field(preview, width) : retro_ui_combo_field("##field", preview, width))
    {
        ImGui::OpenPopup(title);
    }
    bool back = false;
    if (!retro_ui_internal_begin_choice_page(title, name != nullptr ? name : "", &back))
    {
        return false;
    }
    if (back || ImGui::IsKeyPressed(ImGuiKey_Escape))
    {
        ImGui::CloseCurrentPopup();
    }
    return true;
}

// --- Swatches before a choice item (retro_ui_next_choice_swatches) ---

constexpr float SWATCH_WIDTH = RETRO_UI_SWATCH_WIDTH;   // retro pixels each, as tall as the text
constexpr float SWATCH_GAP = 5.0f;     // ... between them and the name
constexpr float ICON_SIDE = 16.0f;     // an icon's (retro_ui_next_choice_picture)

void retro_ui_next_choice_swatches(const uint32_t* colors, uint32_t count)
{
    RetroUiChoiceState* choice = &g_retro_ui.choice;
    choice->swatch_count = count < RETRO_UI_SWATCHES ? count : RETRO_UI_SWATCHES;
    for (uint32_t i = 0; i < choice->swatch_count; i++)
    {
        choice->swatches[i] = colors[i];
    }
}

void retro_ui_next_choice_led(bool lit)
{
    RetroUiChoiceState* choice = &g_retro_ui.choice;
    choice->swatch_count = 1;
    choice->swatches[0] = lit ? PORT_LED_ON : retro_ui_palette()->panel_dark;
    choice->swatch_led = true;
}

void retro_ui_next_choice_picture(const UiIconPicture* picture)
{
    g_retro_ui.choice.icon_next = true;
    g_retro_ui.choice.icon = picture;
}

// The room they, or the icon, take before the name (0: none for this item).
static float swatches_room()
{
    const RetroUiChoiceState* choice = &g_retro_ui.choice;
    float block = retro_ui_internal_block();
    if (choice->icon_next)
    {
        return (ICON_SIDE + SWATCH_GAP) * block;
    }
    if (choice->swatch_count > 0 && choice->swatch_led)
    {
        return (PORT_LED_SIZE + SWATCH_GAP) * block;
    }
    return choice->swatch_count == 0 ? 0.0f : (static_cast<float>(choice->swatch_count) * SWATCH_WIDTH + SWATCH_GAP) * block;
}

// Side by side from `corner` (the text's top left), with a one-pixel edge
// around them in the disabled text's color so a color like the window's own
// still shows.
static void draw_swatches(ImDrawList* draw_list, ImVec2 corner, uint32_t text)
{
    const RetroUiChoiceState* choice = &g_retro_ui.choice;
    float block = retro_ui_internal_block();
    if (choice->icon_next)
    {
        float side = ICON_SIDE * block;
        if (choice->icon != nullptr)
        {
            ui_icon_picture_draw(choice->icon, corner.x, corner.y + std::floor((ImGui::GetFontSize() - side) * 0.5f), side, text);
        }
        return;
    }
    if (choice->swatch_led)
    {
        // A port LED: a square as tall as a letter, no edge (port_indicators_draw_leds).
        float size = PORT_LED_SIZE * block;
        float top = corner.y + std::floor((ImGui::GetFontSize() - size) * 0.5f);
        draw_list->AddRectFilled(ImVec2(corner.x, top), ImVec2(corner.x + size, top + size), retro_ui_color_imgui(choice->swatches[0]));
        return;
    }
    retro_ui_internal_swatches(draw_list, corner.x, corner.y, block, std::floor(ImGui::GetFontSize()), choice->swatches,
                               choice->swatch_count);
}

float retro_ui_internal_swatches(ImDrawList* draw_list, float x, float y, float block, float height, const uint32_t* colors,
                                 uint32_t count)
{
    float width = RETRO_UI_SWATCH_WIDTH * block;
    ImVec2 end(x + static_cast<float>(count) * width, y + height);
    draw_list->AddRectFilled(ImVec2(x - block, y - block), ImVec2(end.x + block, end.y + block),
                             retro_ui_color_imgui(retro_ui_palette()->text_disabled));
    for (uint32_t i = 0; i < count; i++)
    {
        float left = x + static_cast<float>(i) * width;
        draw_list->AddRectFilled(ImVec2(left, y), ImVec2(left + width, end.y), retro_ui_color_imgui(colors[i]));
    }
    return end.x - x;
}

// A combo's row with its swatches: the name after them, the whole row picks.
static bool swatch_selectable(const char* label, bool selected)
{
    float room = swatches_room();
    ImVec2 corner = ImGui::GetCursorScreenPos();
    ImU32 text = ImGui::GetColorU32(ImGuiCol_Text);
    ImVec2 size = ImGui::CalcTextSize(label, nullptr, true);
    float tall = g_retro_ui.choice.icon_next ? ICON_SIDE * retro_ui_internal_block() : 0.0f;   // (0: the text's)
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    bool picked = ImGui::Selectable(label, selected, 0, ImVec2(size.x + room, tall));
    ImGui::PopStyleColor();
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    corner.y += tall > 0.0f ? std::floor((tall - ImGui::GetFontSize()) * 0.5f) : 0.0f;
    draw_swatches(draw_list, corner, retro_ui_palette()->text);
    draw_list->AddText(ImVec2(corner.x + room, corner.y), text, label, ImGui::FindRenderedTextEnd(label));
    return picked;
}

// A row of a choice's page: the QUICK MENU's item (side_panel.h), the idle
// button's face on its lip, the value at the left, the current one outlined.
static bool page_choice_item(const char* label, bool selected)
{
    const RetroUiPalette* palette = retro_ui_palette();
    float block = retro_ui_internal_block();
    float height = SIDE_PANEL_ROW * block;
    ImVec2 corner = ImGui::GetCursorScreenPos();
    ImVec2 end(corner.x + ImGui::GetContentRegionAvail().x, corner.y + height);
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    // The face goes under the item: drawn first, the item's own (none) over it.
    bool held = ImGui::IsMouseDown(ImGuiMouseButton_Left) &&
                ImGui::GetActiveID() == ImGui::GetID(label) && ImGui::IsMouseHoveringRect(corner, end);
    float lip = TOUCH_UI_BUTTON_LIP * block;
    float rounding = retro_ui_internal_corner(block);
    if (held)
    {
        draw_list->AddRectFilled(ImVec2(corner.x, corner.y + lip), end, retro_ui_color_imgui(palette->button_face), rounding);
    }
    else if (rounding > 0.0f)
    {
        // The lip's whole rounded shape, the face over all but its bottom band (touch_ui_lipped_face).
        draw_list->AddRectFilled(corner, end, retro_ui_color_imgui(TOUCH_UI_LIP_SHADE), rounding);
        draw_list->AddRectFilled(corner, ImVec2(end.x, end.y - lip), retro_ui_color_imgui(palette->button_idle), rounding);
    }
    else
    {
        draw_list->AddRectFilled(corner, end, retro_ui_color_imgui(palette->button_idle));
        draw_list->AddRectFilled(ImVec2(corner.x, end.y - lip), end, retro_ui_color_imgui(TOUCH_UI_LIP_SHADE));
    }
    bool picked = ImGui::Selectable(label, false, 0, ImVec2(end.x - corner.x, height));
    ImGui::PopStyleColor(4);
    if (picked)
    {
        // Its list scrolls in an area of its own: the Selectable, in that child, doesn't close the page.
        ImGui::CloseCurrentPopup();
    }
    if (selected)
    {
        ImGui::SetItemDefaultFocus();
        draw_list->AddRect(corner, end, retro_ui_color_imgui(palette->text_highlight), rounding, 0, block);
    }
    const char* text_end = ImGui::FindRenderedTextEnd(label);
    float y = std::floor(corner.y + (height - lip - ImGui::GetFontSize()) * 0.5f) + (held ? lip : 0.0f);
    float inset = SIDE_PANEL_TEXT_INSET * block;
    uint32_t text = retro_ui_rest_text(palette, held);
    if (g_retro_ui.choice.swatch_count > 0 || g_retro_ui.choice.icon_next)
    {
        draw_swatches(draw_list, ImVec2(corner.x + inset, y), text);
    }
    draw_list->AddText(ImVec2(corner.x + inset + swatches_room(), y), retro_ui_color_imgui(text), label, text_end);
    return picked;
}

bool retro_ui_begin_choice(const char* id, const char* preview)
{
    ImGui::PushID(id);
    if (retro_ui_page_mode())
    {
        bool shown = begin_page_choice(preview);
        if (!shown)
        {
            ImGui::PopID();
        }
        return shown;
    }
    g_retro_ui.choice.arrows_next = false;
    ImGui::SetNextItemWidth(retro_ui_internal_take_control_width());
    bool open = retro_ui_begin_combo("##choice", preview);
    if (!open)
    {
        ImGui::PopID();
    }
    return open;
}

// One item of a choice, in a page's list or a combo; its swatches, if any, are used up.
static bool choice_row(const char* shown, bool selected)
{
    bool before_name = g_retro_ui.choice.swatch_count > 0 || g_retro_ui.choice.icon_next;
    bool picked = retro_ui_page_mode() ? page_choice_item(shown, selected)
                  : before_name        ? swatch_selectable(shown, selected)
                                       : ImGui::Selectable(shown, selected);
    if (selected && !retro_ui_page_mode())
    {
        // A combo opened with a pad starts on the current value, as a page's list does.
        ImGui::SetItemDefaultFocus();
    }
    g_retro_ui.choice.swatch_count = 0;
    g_retro_ui.choice.swatch_led = false;
    g_retro_ui.choice.icon_next = false;
    return picked;
}

bool retro_ui_choice_item_repick(uint32_t index, const char* label, bool selected)
{
    ImGui::PushID(static_cast<int>(index));
    char shown[512] = {};
    retro_ui_shown_text(label, shown, sizeof(shown));
    bool picked = choice_row(shown, selected);
    ImGui::PopID();
    return picked;
}

bool retro_ui_choice_item(uint32_t index, const char* label, bool selected)
{
    return retro_ui_choice_item_repick(index, label, selected) && !selected;
}

void retro_ui_end_choice()
{
    if (retro_ui_page_mode())
    {
        retro_ui_internal_end_choice_page();
        ImGui::PopID();
        return;
    }
    ImGui::EndCombo();
    ImGui::PopID();
}

bool retro_ui_choice_opened()
{
    return ImGui::IsWindowAppearing();   // the current window is the choice's list
}
