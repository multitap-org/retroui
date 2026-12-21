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

// --- The theme around windows -----------------------------------------------

constexpr int THEME_VAR_COUNT = 12;   // the PushStyleVar calls in retro_ui_push_theme

void retro_ui_push_theme(ImFont* pixel_font, int32_t scale)
{
    float block = static_cast<float>(scale);
    retro_ui_internal_push_pixel_font(pixel_font, block);
    retro_ui_internal_push_theme_colors();
    // Rounded buttons, fields and grabs when the theme asks (corner_radius, in
    // retro pixels). Windows, popups and scroll areas stay square: their
    // bevels, title bars and shadows are drawn by hand as rectangles.
    float rounding = static_cast<float>(retro_ui_palette()->corner_radius) * block;
    // Same metrics as the menu bar, in retro pixels.
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(4.0f * block, 4.0f * block));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(3.0f * block, 2.0f * block));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(3.0f * block, 2.0f * block));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemInnerSpacing, ImVec2(3.0f * block, 2.0f * block));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, rounding);
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, 0.0f);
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

// Page mode's header, where the title bar is: the screen's background, a
// square at the left for the back arrow (retro_ui_close_button draws it),
// then the title, as piccoletto's pages.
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
    float block = std::floor(ImGui::GetFontSize() / PIXEL_FONT_IMGUI_UNIT);
    draw_list->AddRectFilled(ImVec2(title.Min.x, title.Max.y - block), title.Max, retro_ui_color_imgui(palette->panel_light));
    const char* end = ImGui::FindRenderedTextEnd(window->Name);
    ImVec2 text = ImGui::CalcTextSize(window->Name, end);
    ImVec2 position(title.Min.x + ImGui::GetStyle().WindowPadding.x * 2.0f,
                    title.Min.y + std::floor((title.GetHeight() - text.y) * 0.5f));
    draw_list->AddText(position, retro_ui_color_imgui(palette->text_highlight), window->Name, end);
    draw_list->PopClipRect();
}

static void draw_page_header(ImGuiWindow* window)
{
    if (g_modal_page)
    {
        draw_modal_header(window);
        return;
    }
    ImRect title = window->TitleBarRect();
    ImDrawList* draw_list = window->DrawList;
    draw_list->PushClipRect(title.Min, title.Max, false);
    if (!g_panel_page)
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
        draw_page_header(window);
        return;
    }
    ImRect title = window->TitleBarRect();
    ImDrawList* draw_list = window->DrawList;
    draw_list->PushClipRect(title.Min, title.Max, false);
    ImU32 top = retro_ui_color_imgui(retro_ui_palette()->title_top);
    ImU32 bottom = retro_ui_color_imgui(retro_ui_palette()->title_bottom);
    draw_list->AddRectFilledMultiColor(title.Min, title.Max, top, top, bottom, bottom);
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
    if (retro_ui_page_mode() || g_modal_page)
    {
        return;   // a page: the screen's edges are its edges, nothing drops a shadow
    }
    retro_ui_internal_draw_window_shadow(static_cast<float>(scale));
    retro_ui_internal_draw_bevel(ImGui::GetWindowPos(), ImGui::GetWindowSize(), static_cast<float>(scale), retro_ui_palette()->panel_light, retro_ui_palette()->panel_light, true);
}

static bool header_button(bool at_left, const char* id_name);

bool retro_ui_close_button()
{
    // A page's way out is the back arrow at its header's left.
    return header_button(retro_ui_page_mode() && !g_modal_page, "#retro_close");
}

bool retro_ui_internal_panel_close_button()
{
    return header_button(false, "#retro_close_all");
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
            window->DrawList->AddRectFilled(box.Min, box.Max, retro_ui_color_imgui(retro_ui_palette()->highlight));
        }
        ImVec2 text = ImGui::CalcTextSize(glyph);
        ImVec2 position(box.Min.x + static_cast<float>(static_cast<int32_t>((side - text.x) * 0.5f)),
                        box.Min.y + static_cast<float>(static_cast<int32_t>((side - text.y) * 0.5f)));
        window->DrawList->AddText(position, retro_ui_color_imgui(hovered ? retro_ui_palette()->text_highlight : retro_ui_palette()->text), glyph);
    }
    ImGui::PopClipRect();
    return pressed;
}

void retro_ui_internal_choice_header(bool panel, bool* back, bool* close_all)
{
    // The title after the ◀ square, as a page's header (its background is the title bar's).
    bool before = g_panel_page;
    g_panel_page = true;
    draw_page_header(ImGui::GetCurrentWindow());
    g_panel_page = before;
    *back = header_button(true, "#choice_back");
    *close_all = panel && header_button(false, "#choice_close");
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
