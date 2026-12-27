// Cards of a list (retro_ui_begin_card, CORE MANAGER's): the face is the list's
// width and holds what is drawn in it; the keys go from a card's button to the
// next one's, and the card they arrive at shows whole, its text too (ImGui, no
// window or GPU).

#include <cstdint>

#include "headless_imgui.h"
#include "imgui.h"
#include "imgui_internal.h"
#include "retro_ui.h"
#include "retro_ui_controls.h"
#include "test_check.h"

constexpr uint32_t CARDS = 12;
static int   g_focused = -1;
static float g_focus_top = 0.0f;      // the focused card's text and button, screen pixels
static float g_focus_bottom = 0.0f;
static float g_list_top = 0.0f;
static float g_list_bottom = 0.0f;
static int   g_faces = 0;             // rectangles in the panel's color, the list's width across

static void frame()
{
    ImGui::GetIO().DeltaTime = 0.016f;
    ImGui::NewFrame();
    retro_ui_push_theme(ImGui::GetFont(), 1);
    RetroUiWindow window = {};
    window.id = "cards";
    window.title = "CARDS";
    window.width = 300.0f;
    window.height = 200.0f;
    window.scrolls = false;
    g_focused = -1;
    g_faces = 0;
    if (retro_ui_window_begin(&window, 1, nullptr))
    {
        retro_ui_begin_list("list", 0.0f, 120.0f);
        ImDrawList* draw = ImGui::GetWindowDrawList();
        int before = draw->VtxBuffer.Size;
        float width = retro_ui_width_left();
        g_list_top = ImGui::GetWindowPos().y;
        g_list_bottom = g_list_top + ImGui::GetWindowSize().y;
        for (uint32_t i = 0; i < CARDS; i++)
        {
            retro_ui_push_index(i);
            retro_ui_begin_card();
            float top = ImGui::GetCursorScreenPos().y;
            retro_ui_text("ONE");
            retro_ui_text("TWO");
            retro_ui_button("INSTALL");
            bool focused = retro_ui_item_focused();
            if (focused)
            {
                g_focused = static_cast<int>(i);
                g_focus_top = top;
                g_focus_bottom = ImGui::GetItemRectMax().y;
            }
            retro_ui_end_card(focused);
            retro_ui_pop_id();
        }
        ImU32 face = retro_ui_color_imgui(retro_ui_palette()->panel_face);
        for (int v = before; v + 2 < draw->VtxBuffer.Size; v++)
        {
            // A filled rectangle's first and third vertices are its corners.
            const ImDrawVert* corner = &draw->VtxBuffer[v];
            const ImDrawVert* other = &draw->VtxBuffer[v + 2];
            float across = other->pos.x - corner->pos.x;
            g_faces += corner->col == face && other->col == face && across > width - 1.0f && across < width + 1.0f ? 1 : 0;
        }
        retro_ui_end_list();
    }
    retro_ui_window_end();
    retro_ui_pop_theme();
    ImGui::Render();
}

static void frames(int count)
{
    for (int i = 0; i < count; i++)
    {
        frame();
    }
}

static void press(ImGuiKey key)
{
    ImGui::GetIO().AddKeyEvent(key, true);
    frame();
    ImGui::GetIO().AddKeyEvent(key, false);
    frames(4);
}

static bool focused_card_seen()
{
    return g_focus_top >= g_list_top && g_focus_bottom <= g_list_bottom;
}

int main()
{
    headless_imgui_begin(400.0f, 300.0f);
    frames(5);
    check(g_faces >= 1, "a card's face is as wide as the list");
    ImGui::SetNavCursorVisible(true);
    for (uint32_t i = 0; i < CARDS + 2; i++)
    {
        press(ImGuiKey_DownArrow);
    }
    check(g_focused == static_cast<int>(CARDS) - 1, "down goes from card to card, to the last");
    check(focused_card_seen(), "the last card shows whole");
    bool whole = true;
    for (uint32_t i = 0; i + 1 < CARDS; i++)
    {
        press(ImGuiKey_UpArrow);
        whole = whole && focused_card_seen();
    }
    check(g_focused == 0, "up to the first one");
    check(whole, "each card arrived at shows whole, not only its button");
    ImGui::DestroyContext();
    return test_result("list card");
}
