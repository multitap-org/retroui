// The menu bar and its dropdowns. The other parts of the UI are listed in
// retro_ui.h.

#include "retro_ui.h"

#include "imgui.h"
#include "imgui_internal.h"   // ImGuiWindow, the window list
#include "pixel_font_imgui.h"   // PIXEL_FONT_UTF8_ARROW_RIGHT
#include "retro_ui_internal.h"

// --- Pieces of the bar ------------------------------------------------------

// ImGui has no shadowed text, so menu labels are drawn by us: the widgets get
// a fully transparent text color (they still handle layout, hover, clicks and
// keyboard navigation, and draw their highlight), and we paint shadow + text
// on top at the exact position ImGui would have used.
static void draw_label(ImDrawList* draw_list, ImVec2 text_position, const char* label, bool lit)
{
    ImFont* font = ImGui::GetFont();
    float size = ImGui::GetFontSize();
    draw_list->AddText(font, size, text_position, retro_ui_color_imgui(lit ? retro_ui_palette()->text_highlight : retro_ui_palette()->text), label);
}

// Where ImGui will put the text of the next widget on this line.
static ImVec2 next_text_position(float extra_x)
{
    ImVec2 cursor = ImGui::GetCursorScreenPos();
    return ImVec2(cursor.x + extra_x, cursor.y + ImGui::GetCurrentWindow()->DC.CurrLineTextBaseOffset);
}

static void push_invisible_text()
{
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
}

// With menu boxes the box is the title's highlight: ImGui's own (wider than
// the box, it showed around it) is made invisible for the bar's titles. The
// dropdowns' items keep theirs (BeginMenu has returned before they're drawn).
static void push_bar_highlight()
{
    ImVec4 none(0.0f, 0.0f, 0.0f, 0.0f);
    ImVec4 header = retro_ui_palette()->menu_boxes ? none : retro_ui_color_vec4(retro_ui_palette()->highlight);
    ImGui::PushStyleColor(ImGuiCol_Header, header);
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, header);
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, header);
}

static void pop_bar_highlight()
{
    ImGui::PopStyleColor(3);
}

// With the palette's menu_boxes: a raised box behind a menu title on the bar
// (lit = the highlight color), from just before the label to just after it,
// one retro pixel short of the bar's top and bottom. The bar's top and bottom
// come from the caller: once a menu opens, the current window is its dropdown.
static void draw_title_box(ImDrawList* draw_list, ImVec2 label_position, const char* label, bool lit, float block,
                           float bar_top, float bar_bottom)
{
    if (!retro_ui_palette()->menu_boxes)
    {
        return;
    }
    float text_width = ImGui::CalcTextSize(label).x;
    ImVec2 min(label_position.x - 3.0f * block, bar_top + block);
    ImVec2 max(label_position.x + text_width + 3.0f * block, bar_bottom - block);
    draw_list->AddRectFilled(min, max, retro_ui_color_imgui(lit ? retro_ui_palette()->highlight : retro_ui_palette()->menu_box_face));
    retro_ui_internal_bevel_strips(draw_list, min, max, block, retro_ui_palette()->menu_box_light, retro_ui_palette()->menu_box_dark);
}

// The bar's background: face at the top and bottom, center in the middle
// (the same color twice = flat).
static void draw_bar_gradient(float block)
{
    ImGuiWindow* bar = ImGui::GetCurrentWindow();
    ImDrawList* draw_list = bar->DrawList;
    ImVec2 top = bar->Pos;
    float middle = top.y + static_cast<float>(static_cast<int32_t>(bar->Size.y * 0.5f / block)) * block;
    ImVec2 end(top.x + bar->Size.x, top.y + bar->Size.y);
    ImU32 face = retro_ui_color_imgui(retro_ui_palette()->bar_face);
    ImU32 center = retro_ui_color_imgui(retro_ui_palette()->bar_center);
    draw_list->AddRectFilledMultiColor(top, ImVec2(end.x, middle), face, face, center, center);
    draw_list->AddRectFilledMultiColor(ImVec2(top.x, middle), end, center, center, face, face);
}

// Where a glyph at the right end of the item at `position` goes (ImGui keeps room for one in every item).
static ImVec2 mark_position(ImVec2 position, const char* glyph)
{
    float right = ImGui::GetWindowPos().x + ImGui::GetWindowSize().x - ImGui::GetStyle().WindowPadding.x;
    return ImVec2(right - ImGui::CalcTextSize(glyph).x, position.y);
}

// One dropdown item drawn our way (invisible ImGui text, our shadowed label).
static bool menu_item(const char* label, bool checked, bool dim)
{
    ImVec2 item_position = next_text_position(0.0f);
    push_invisible_text();
    bool clicked = ImGui::MenuItem(label);
    ImGui::PopStyleColor();
    bool lit = ImGui::IsItemHovered();
    if (dim && !lit)
    {
        ImGui::GetWindowDrawList()->AddText(ImGui::GetFont(), ImGui::GetFontSize(), item_position,
                                            retro_ui_color_imgui(retro_ui_menu_disabled_on_palette(retro_ui_palette())), label);
    }
    else
    {
        draw_label(ImGui::GetWindowDrawList(), item_position, label, lit);
    }
    if (checked)
    {
        draw_label(ImGui::GetWindowDrawList(), mark_position(item_position, PIXEL_FONT_UTF8_CHECK), PIXEL_FONT_UTF8_CHECK, lit);
    }
    return clicked;
}

// An item that can't be picked: greyed out, never lit. Its label is ours
// (draw_label's colors), so ImGui's disabled alpha alone wouldn't grey it.
static void menu_item_disabled(const char* label)
{
    ImVec2 item_position = next_text_position(0.0f);
    push_invisible_text();
    ImGui::MenuItem(label, nullptr, false, false);
    ImGui::PopStyleColor();
    ImGui::GetWindowDrawList()->AddText(ImGui::GetFont(), ImGui::GetFontSize(), item_position,
                                        retro_ui_color_imgui(retro_ui_menu_disabled_on_palette(retro_ui_palette())), label);
}

// A line between items: an etched groove (a dark retro pixel over a light
// one) across the dropdown, inside its bevel. ImGui's own separator is one
// screen pixel in a color close to the dropdown's: it read as a gap
// (Andrés, 2026-12-15).
static void separator_line(float block)
{
    const RetroUiPalette* palette = retro_ui_palette();
    float left = ImGui::GetWindowPos().x + 2.0f * block;
    float right = ImGui::GetWindowPos().x + ImGui::GetWindowSize().x - 2.0f * block;
    float top = ImGui::GetCursorScreenPos().y;
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    draw_list->AddRectFilled(ImVec2(left, top), ImVec2(right, top + block), retro_ui_color_imgui(palette->menu_box_dark));
    draw_list->AddRectFilled(ImVec2(left, top + block), ImVec2(right, top + 2.0f * block), retro_ui_color_imgui(palette->menu_box_light));
    ImGui::Dummy(ImVec2(0.0f, 2.0f * block));
}

// What every menu of the bar is drawn with.
struct BarPass
{
    const RetroUiMenu* menus;
    float              block;
    int32_t            spot_id;   // the item somebody points at: it has the focus
    RetroUiSpot*       spot;      // nullptr: nobody does
};

// A dropdown's look and its items. Returns the picked item's id or
// RETRO_UI_MENU_NONE.
static int32_t dropdown(const BarPass* pass, const RetroUiMenu* menu, bool focus_first);

// An item that opens a menu: its name, ▶ at the right, its dropdown beside it.
static int32_t menu_item_opens(const BarPass* pass, const RetroUiMenuItem* item)
{
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 position = next_text_position(0.0f);
    push_invisible_text();   // (ImGui's own arrow too)
    bool open = ImGui::BeginMenu(item->label, item->enabled);
    ImGui::PopStyleColor();
    if (!item->enabled)
    {
        draw_list->AddText(ImGui::GetFont(), ImGui::GetFontSize(), position,
                           retro_ui_color_imgui(retro_ui_menu_disabled_on_palette(retro_ui_palette())), item->label);
        return RETRO_UI_MENU_NONE;
    }
    bool lit = open || ImGui::IsItemHovered();
    draw_label(draw_list, position, item->label, lit);
    draw_label(draw_list, mark_position(position, PIXEL_FONT_UTF8_ARROW_RIGHT), PIXEL_FONT_UTF8_ARROW_RIGHT, lit);
    return open ? dropdown(pass, &pass->menus[item->submenu], false) : RETRO_UI_MENU_NONE;
}

// The last item, from edge to edge of its dropdown.
static void keep_spot(RetroUiSpot* spot)
{
    ImVec2 window = ImGui::GetWindowPos();
    ImVec2 top = ImGui::GetItemRectMin();
    ImVec2 bottom = ImGui::GetItemRectMax();
    *spot = RetroUiSpot{true, window.x, top.y, ImGui::GetWindowSize().x, bottom.y - top.y};
}

static int32_t dropdown(const BarPass* pass, const RetroUiMenu* menu, bool focus_first)
{
    float block = pass->block;
    retro_ui_internal_text_sampler(ImGui::GetWindowDrawList());
    retro_ui_internal_draw_window_shadow(block);
    retro_ui_internal_draw_bevel(ImGui::GetWindowPos(), ImGui::GetWindowSize(), block, retro_ui_palette()->menu_box_light, retro_ui_palette()->menu_box_dark, true);
    if (focus_first && pass->spot == nullptr)
    {
        ImGui::SetKeyboardFocusHere();
    }
    int32_t picked = RETRO_UI_MENU_NONE;
    if (menu->item_count == 0 && menu->empty_label != nullptr)
    {
        menu_item_disabled(menu->empty_label);
    }
    for (int32_t i = 0; i < menu->item_count; i++)
    {
        const RetroUiMenuItem* item = &menu->items[i];
        if (item->id == RETRO_UI_MENU_SEPARATOR)
        {
            separator_line(block);
            continue;
        }
        ImGui::PushID(i);
        bool spot = pass->spot != nullptr && item->id == pass->spot_id;
        if (spot)
        {
            ImGui::SetKeyboardFocusHere();
        }
        int32_t below = RETRO_UI_MENU_NONE;
        if (item->submenu > 0)
        {
            below = menu_item_opens(pass, item);
        }
        else if (!item->enabled)
        {
            menu_item_disabled(item->label);
        }
        else if (menu_item(item->label, item->checked, item->dim))
        {
            below = item->id;
        }
        if (spot)
        {
            keep_spot(pass->spot);
        }
        picked = below != RETRO_UI_MENU_NONE ? below : picked;
        ImGui::PopID();
    }
    retro_ui_internal_use_linear_sampler();
    ImGui::EndMenu();
    return picked;
}

// One menu on the bar: its title (a box behind it with menu_boxes) and, when
// open, its dropdown. `open_now`: open it this frame with the keyboard /
// gamepad focus on its first item. Returns the picked item's id or
// RETRO_UI_MENU_NONE.
static int32_t bar_menu(const BarPass* pass, const RetroUiMenu* menu, bool open_now)
{
    if (open_now)
    {
        // As a click on it would (BeginMenu finds its popup open).
        ImGui::OpenPopupEx(ImGui::GetID(menu->label), ImGuiPopupFlags_None);
    }
    // When open, the current window becomes the dropdown: the title still
    // goes into the bar's draw list, saved here with the bar's top and bottom.
    ImDrawList* bar_draw_list = ImGui::GetWindowDrawList();
    ImGuiWindow* bar = ImGui::GetCurrentWindow();
    float bar_top = bar->Pos.y;
    float bar_bottom = bar->Pos.y + bar->Size.y;
    // On the bar, BeginMenu indents its text by half the item spacing (imgui_widgets.cpp).
    ImVec2 label_position = next_text_position(IM_TRUNC(ImGui::GetStyle().ItemSpacing.x * 0.5f));
    push_invisible_text();
    push_bar_highlight();
    bool open = ImGui::BeginMenu(menu->label);
    pop_bar_highlight();
    ImGui::PopStyleColor();
    // Hover is only known when closed; an open menu is lit anyway.
    bool lit = open || ImGui::IsItemHovered();
    draw_title_box(bar_draw_list, label_position, menu->label, lit, pass->block, bar_top, bar_bottom);
    draw_label(bar_draw_list, label_position, menu->label, lit);
    if (!open)
    {
        return RETRO_UI_MENU_NONE;
    }
    return dropdown(pass, menu, open_now);
}

// --- The bar ----------------------------------------------------------------

// 2 + 8 (the font's line) + 2 retro pixels: retro_ui_menu_bar's frame padding.
float retro_ui_menu_bar_height(int32_t scale)
{
    return 12.0f * static_cast<float>(scale);
}

int32_t retro_ui_menu_bar(ImFont* pixel_font, int32_t scale, const RetroUiMenu* menus, int32_t menu_count,
                          int32_t open_menu, int32_t spot_id, RetroUiSpot* spot)
{
    if (spot != nullptr)
    {
        *spot = RetroUiSpot{};
    }
    int32_t picked = RETRO_UI_MENU_NONE;
    float block = static_cast<float>(scale);
    BarPass pass = {menus, block, spot_id, spot};

    // Metrics in retro pixels x scale:
    //   bar  = 2 + 8 (font line) + 2 = 12, label padding 3,
    //   item = 8 (font line) + 2 spacing = 10, panel padding 2 (+4 text indent).
    retro_ui_internal_push_pixel_font(pixel_font, block);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(3.0f * block, 2.0f * block));
    // 4 retro pixels between menu titles (Andrés: 2 was too tight, 8 too loose).
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4.0f * block, 2.0f * block));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(4.0f * block, 2.0f * block));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, retro_ui_internal_corner(block));   // the dropdowns
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleColor(ImGuiCol_MenuBarBg, retro_ui_color_vec4(retro_ui_palette()->bar_face));
    ImGui::PushStyleColor(ImGuiCol_PopupBg, retro_ui_color_vec4(retro_ui_palette()->menu_face));
    ImGui::PushStyleColor(ImGuiCol_Text, retro_ui_color_vec4(retro_ui_palette()->text));
    ImGui::PushStyleColor(ImGuiCol_Header, retro_ui_color_vec4(retro_ui_palette()->highlight));
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, retro_ui_color_vec4(retro_ui_palette()->highlight));
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, retro_ui_color_vec4(retro_ui_palette()->highlight));
    ImGui::PushStyleColor(ImGuiCol_Border, retro_ui_color_vec4(retro_ui_palette()->panel_dark));

    if (ImGui::BeginMainMenuBar())
    {
        draw_bar_gradient(block);
        retro_ui_internal_text_sampler(ImGui::GetWindowDrawList());
        retro_ui_internal_draw_bevel(ImGui::GetWindowPos(), ImGui::GetWindowSize(), block, retro_ui_palette()->bar_light, retro_ui_palette()->bar_dark, false);
        for (int32_t m = 0; m < menu_count; m++)
        {
            int32_t id = bar_menu(&pass, &menus[m], m == open_menu);
            if (id != RETRO_UI_MENU_NONE)
            {
                picked = id;
            }
        }
        retro_ui_internal_use_linear_sampler();
        ImGui::EndMainMenuBar();
    }

    ImGui::PopStyleColor(7);
    ImGui::PopStyleVar(8);
    ImGui::PopFont();
    return picked;
}
