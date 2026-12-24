// The theme around windows (push and pop) and a window's frame: title bar or
// page header, edge, shadow and close button. The other parts of the UI are
// listed in retro_ui.h.

#include "retro_ui.h"

#include <cmath>

#include "imgui.h"
#include "imgui_internal.h"   // ImGuiWindow, the window list

#include "pixel_font_imgui.h"
#include "retro_ui_controls.h"
#include "retro_ui_internal.h"
#include "touch_sidebar.h"   // a panel's level: the side panel's header

// --- The theme around windows -----------------------------------------------

constexpr int THEME_VAR_COUNT = 12;   // the PushStyleVar calls in retro_ui_push_theme

void retro_ui_push_theme(ImFont* pixel_font, int32_t scale)
{
    float block = static_cast<float>(scale);
    retro_ui_internal_push_pixel_font(pixel_font, block);
    retro_ui_internal_push_theme_colors();
    // Rounded buttons, fields, grabs, windows and popups when the theme asks
    // (corner_radius, in retro pixels). A page's edges are the screen's: square.
    float rounding = retro_ui_internal_corner(block);
    float window_rounding = retro_ui_page_mode() ? 0.0f : rounding;
    // Same metrics as the menu bar, in retro pixels.
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(4.0f * block, 4.0f * block));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(3.0f * block, 2.0f * block));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(3.0f * block, 2.0f * block));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemInnerSpacing, ImVec2(3.0f * block, 2.0f * block));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, window_rounding);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, rounding);
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, window_rounding);
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_GrabRounding, rounding);
    // A 5-pixel scroll bar and a 4-pixel gap before it (the menu bar's
    // spacing), so it doesn't touch the buttons at the end of the rows.
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, (RETRO_UI_SCROLLBAR_WIDTH + RETRO_UI_SCROLLBAR_GAP) * block);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);   // bevels drawn instead
}

void retro_ui_pop_theme()
{
    ImGui::PopStyleVar(THEME_VAR_COUNT);
    ImGui::PopStyleColor(RETRO_UI_INTERNAL_THEME_COLOR_COUNT);
    ImGui::PopFont();
}

// --- A window's frame -------------------------------------------------------

static bool g_modal_page = false;   // the page being drawn is a modal
static bool g_panel_page = false;   // ... a panel's level (no header background: the panel's shows)

void retro_ui_internal_modal_page(bool modal)
{
    g_modal_page = modal;
}

void retro_ui_internal_panel_page(bool panel)
{
    g_panel_page = panel;
}

uint32_t retro_ui_internal_modal_dark()
{
    return retro_ui_widget_backdrop();   // every widget's and popup's own backdrop (r2a073)
}

// A page modal's title row: a background of its own on a phone, the only one on
// the screen (none on a console), and a line under it; the title at the left (no back arrow: an X).
static void draw_modal_header(ImGuiWindow* window)
{
    const RetroUiPalette* palette = retro_ui_palette();
    ImRect title = window->TitleBarRect();
    ImDrawList* draw_list = window->DrawList;
    draw_list->PushClipRect(title.Min, title.Max, false);
    if (retro_ui_page_mode() && !retro_ui_console())
    {
        draw_list->AddRectFilled(title.Min, title.Max, retro_ui_color_imgui(palette->panel_dark));
    }
    float block = retro_ui_internal_block();
    draw_list->AddRectFilled(ImVec2(title.Min.x, title.Max.y - block), title.Max, retro_ui_color_imgui(palette->panel_light));
    const char* end = ImGui::FindRenderedTextEnd(window->Name);
    ImVec2 text = ImGui::CalcTextSize(window->Name, end);
    ImVec2 position(title.Min.x + ImGui::GetStyle().WindowPadding.x * 2.0f,
                    title.Min.y + std::floor((title.GetHeight() - text.y) * 0.5f));
    draw_list->AddText(position, retro_ui_color_imgui(palette->text_highlight), window->Name, end);
    draw_list->PopClipRect();
}

// Page mode's header, where the title bar is: the screen's background, a
// square at the left for the back arrow (retro_ui_close_button draws it),
// then the title, as piccoletto's pages.
// `background`: the screen's under it (a choice's page has its title bar's).
static void draw_page_header(ImGuiWindow* window, bool background)
{
    if (g_modal_page)
    {
        draw_modal_header(window);
        return;
    }
    if (g_panel_page)
    {
        return;   // a panel's level: the side panel's header (retro_ui_internal_panel_header)
    }
    ImRect title = window->TitleBarRect();
    ImDrawList* draw_list = window->DrawList;
    draw_list->PushClipRect(title.Min, title.Max, false);
    if (background)
    {
        draw_list->AddRectFilled(title.Min, title.Max, retro_ui_color_imgui(retro_ui_palette()->background));
    }
    float side = title.GetHeight();
    const char* end = ImGui::FindRenderedTextEnd(window->Name);
    ImVec2 text = ImGui::CalcTextSize(window->Name, end);
    ImVec2 position(title.Min.x + side, title.Min.y + std::floor((side - text.y) * 0.5f));
    draw_list->AddText(position, retro_ui_color_imgui(retro_ui_palette()->text_highlight), window->Name, end);
    draw_list->PopClipRect();
}

// The title bar as a gradient (title_top -> title_bottom), with the title
// text drawn again on it (shadowed with the palette's shadows): ImGui's own
// title bar is one flat color.
static void draw_title_bar()
{
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (window->Flags & ImGuiWindowFlags_NoTitleBar)
    {
        return;
    }
    if (retro_ui_page_mode() || g_modal_page)
    {
        draw_page_header(window, true);
        return;
    }
    ImRect title = window->TitleBarRect();
    ImDrawList* draw_list = window->DrawList;
    draw_list->PushClipRect(title.Min, title.Max, false);
    ImU32 top = retro_ui_color_imgui(retro_ui_palette()->title_top);
    ImU32 bottom = retro_ui_color_imgui(retro_ui_palette()->title_bottom);
    // (The gradient can't be rounded: with round corners it starts under them.)
    float radius = ImGui::GetCurrentWindow()->WindowRounding;
    if (radius > 0.0f)
    {
        draw_list->AddRectFilled(title.Min, ImVec2(title.Max.x, title.Min.y + 2.0f * radius), top, radius, ImDrawFlags_RoundCornersTop);
    }
    draw_list->AddRectFilledMultiColor(ImVec2(title.Min.x, title.Min.y + radius), title.Max, top, top, bottom, bottom);
    const ImGuiStyle& style = ImGui::GetStyle();
    ImVec2 position(title.Min.x + style.FramePadding.x, title.Min.y + style.FramePadding.y);
    const char* end = ImGui::FindRenderedTextEnd(window->Name);
    draw_list->AddText(position, retro_ui_color_imgui(retro_ui_palette()->text), window->Name, end);
    draw_list->PopClipRect();
}

void retro_ui_begin_window(int32_t scale)
{
    retro_ui_internal_use_nearest_sampler();
    draw_title_bar();
    if (g_panel_page)
    {
        // A panel's level: the side panel's border at its left edge (side_panel_begin's).
        ImGuiWindow* window = ImGui::GetCurrentWindow();
        float block = static_cast<float>(scale);
        window->DrawList->PushClipRect(window->Pos, ImVec2(window->Pos.x + window->Size.x, window->Pos.y + window->Size.y), false);
        window->DrawList->AddRectFilled(window->Pos, ImVec2(window->Pos.x + block, window->Pos.y + window->Size.y),
                                        retro_ui_color_imgui(retro_ui_palette()->panel_light));
        window->DrawList->PopClipRect();
    }
    if (retro_ui_page_mode() || g_modal_page)
    {
        return;   // a page: the screen's edges are its edges, nothing drops a shadow
    }
    retro_ui_internal_draw_window_shadow(static_cast<float>(scale));
    retro_ui_internal_draw_bevel(ImGui::GetWindowPos(), ImGui::GetWindowSize(), static_cast<float>(scale), retro_ui_palette()->panel_light, retro_ui_palette()->panel_light, true);
}

// A square button at an end of the title bar: ◀ at the left, × at the right.
static bool header_button(bool at_left, const char* id_name)
{
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    ImRect title = window->TitleBarRect();
    float side = title.GetHeight();
    ImRect box(ImVec2(title.Max.x - side, title.Min.y), title.Max);
    const char* glyph = PIXEL_FONT_CLOSE;
    if (at_left)
    {
        box = ImRect(title.Min, ImVec2(title.Min.x + side, title.Max.y));
        glyph = PIXEL_FONT_UTF8_ARROW_LEFT;
    }
    ImGuiID id = window->GetID(id_name);

    // The title bar is outside the content's clip rect: open it up while we
    // add and draw the button there.
    ImGui::PushClipRect(title.Min, title.Max, false);
    bool pressed = false;
    if (ImGui::ItemAdd(box, id))
    {
        bool hovered = false;
        bool held = false;
        pressed = ImGui::ButtonBehavior(box, id, &hovered, &held);
        if (hovered || held)
        {
            // (In the window's round corner, round there.)
            window->DrawList->AddRectFilled(box.Min, box.Max, retro_ui_color_imgui(retro_ui_palette()->highlight), window->WindowRounding,
                                            at_left ? ImDrawFlags_RoundCornersTopLeft : ImDrawFlags_RoundCornersTopRight);
        }
        ImVec2 text = ImGui::CalcTextSize(glyph);
        ImVec2 position(box.Min.x + static_cast<float>(static_cast<int32_t>((side - text.x) * 0.5f)),
                        box.Min.y + static_cast<float>(static_cast<int32_t>((side - text.y) * 0.5f)));
        window->DrawList->AddText(position, retro_ui_color_imgui(hovered ? retro_ui_palette()->text_highlight : retro_ui_palette()->text), glyph);
    }
    ImGui::PopClipRect();
    return pressed;
}

bool retro_ui_close_button()
{
    // A page's way out is the back arrow at its header's left.
    return header_button(retro_ui_page_mode() && !g_modal_page, "#retro_close");
}

// A panel's level (a phone's one panel, Andrés 2026-12-21: one frame for
// every level): its header is the side panel's own, touch_sidebar_header, in
// the window's title bar (as tall as the side panel's header: the title bar's
// height is set for it). The window's visible title; ◀ is *back, × *close_all.
void retro_ui_internal_panel_header(bool* back, bool* close_all)
{
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    float block = retro_ui_internal_block();
    TouchUi ui;
    ui.font = ImGui::GetFont();
    ui.scale = static_cast<int32_t>(block);
    ui.palette = *retro_ui_palette();
    char title[256] = {};
    const char* end = ImGui::FindRenderedTextEnd(window->Name);
    size_t length = static_cast<size_t>(end - window->Name);
    length = length < sizeof(title) - 1 ? length : sizeof(title) - 1;
    for (size_t i = 0; i < length; i++)
    {
        title[i] = window->Name[i];
    }
    ImRect bar = window->TitleBarRect();
    ImVec2 cursor = ImGui::GetCursorScreenPos();
    ImGui::PushClipRect(bar.Min, bar.Max, false);
    TouchSidebarTap tap = touch_sidebar_header(&ui, window->Pos.x / block, window->Size.x / block, title, true,
                                               TouchSidebarClose::cross);
    ImGui::PopClipRect();
    ImGui::SetCursorScreenPos(cursor);   // the contents start where they did
    *back = tap == TouchSidebarTap::back;
    *close_all = tap == TouchSidebarTap::close;
}

void retro_ui_internal_choice_header(bool panel, bool* back, bool* close_all)
{
    if (panel)
    {
        retro_ui_internal_panel_header(back, close_all);
        return;
    }
    // The title after the ◀ square, as a page's header (its background is the title bar's).
    bool before = g_panel_page;
    g_panel_page = false;
    draw_page_header(ImGui::GetCurrentWindow(), false);
    g_panel_page = before;
    *back = header_button(true, "#choice_back");
    *close_all = false;
}

void retro_ui_internal_modal_header_plain()
{
    draw_modal_header(ImGui::GetCurrentWindow());
}

bool retro_ui_internal_modal_header()
{
    draw_modal_header(ImGui::GetCurrentWindow());
    bool before = g_modal_page;
    g_modal_page = true;
    bool closed = retro_ui_close_button();
    g_modal_page = before;
    return closed;
}

void retro_ui_end_window()
{
    retro_ui_internal_use_linear_sampler();
}
