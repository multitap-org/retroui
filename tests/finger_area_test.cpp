// The finger area in a full screen window (IMAGE SETTINGS' list): the keys
// and a finger reach its last row, and a finger going up or down leaves the
// sliders alone; a tap picks a card, and a finger sideways then moves its
// slider. Then the one navigation rule, for a finger area and a plain
// scroll area (SETTINGS' page): up from the first row reaches the button
// above it, and down from there comes back in (ImGui, no window or GPU).

#include <cstdint>
#include <cstdio>

#include "imgui.h"
#include "imgui_internal.h"   // what has the focus, cleared
#include "retro_ui.h"
#include "retro_ui_controls.h"

static int g_failures = 0;

static void check(bool ok, const char* what)
{
    if (!ok)
    {
        std::printf("FAILED: %s\n", what);
        g_failures++;
    }
}

static void no_callback(const ImDrawList* list, const ImDrawCmd* command)
{
    (void)list;
    (void)command;
}

constexpr int ROWS = 20;
static float g_values[ROWS] = {};
static int   g_focused = -1;
static float g_focus_bottom = 0.0f;
static float g_area_bottom = 0.0f;
static float g_last_bottom = 0.0f;
static bool  g_outside_focused = false;
static bool  g_plain_area = false;   // retro_ui_begin_scroll_area instead of the finger area
static bool  g_tabs = false;         // ... under a tab bar instead of a button (INPUT's shape)

static void frame()
{
    ImGui::GetIO().DeltaTime = 0.016f;
    ImGui::NewFrame();
    retro_ui_set_help_bar(true);
    retro_ui_set_page_mode(true);
    retro_ui_push_theme(ImGui::GetFont(), 1);
    RetroUiWindow window = {};
    window.id = "full";
    window.title = "FULL";
    window.modal = true;
    window.scrolls = false;
    bool closed = false;
    g_focused = -1;
    if (retro_ui_window_begin(&window, 1, &closed))
    {
        bool tab_shown = true;
        if (g_tabs)
        {
            tab_shown = false;
            g_outside_focused = false;
            if (retro_ui_begin_tabs("tabs"))
            {
                if (retro_ui_begin_tab("one", "ONE", false))
                {
                    g_outside_focused = ImGui::IsItemFocused();
                    tab_shown = true;
                    retro_ui_end_tab();
                }
                if (retro_ui_begin_tab("two", "TWO", false))
                {
                    retro_ui_end_tab();
                }
                retro_ui_end_tabs();
            }
        }
        else
        {
            retro_ui_button("OUTSIDE");
            g_outside_focused = ImGui::IsItemFocused();
        }
        bool shown = !tab_shown ? false : g_plain_area ? retro_ui_begin_scroll_area("page", 300.0f, 120.0f)
                                  : retro_ui_begin_finger_area("list", 300.0f, 120.0f);
        if (shown)
        {
            for (int i = 0; i < ROWS; i++)
            {
                char id[16];
                std::snprintf(id, sizeof(id), "row%d", i);
                RetroUiRow row = {};
                row.id = id;
                row.label = id;
                row.label_width = 60.0f;
                row.help = "HELP";
                retro_ui_row_begin(&row);
                retro_ui_slider("value", &g_values[i], 0.0f, 1.0f, "%.2f");
                if (ImGui::IsItemFocused())
                {
                    g_focus_bottom = ImGui::GetItemRectMax().y;
                }
                g_last_bottom = ImGui::GetItemRectMax().y;
                retro_ui_row_end(&row);
                g_focused = retro_ui_row_focused() ? i : g_focused;
            }
            g_area_bottom = ImGui::GetWindowPos().y + ImGui::GetWindowSize().y;
        }
        if (tab_shown && g_plain_area)
        {
            retro_ui_end_scroll_area();
        }
        else if (tab_shown)
        {
            retro_ui_end_finger_area();
        }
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

static void finger(float x, float y, bool down)
{
    ImGuiIO& io = ImGui::GetIO();
    io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
    io.AddMousePosEvent(x, y);
    io.AddMouseButtonEvent(0, down);
    frames(2);
}

// Up to the button above the area, down into it, to its end, back up to its first
// row, then one more up reaches the button again and down comes back in.
static void keys_across(const char* kind)
{
    char what[96];
    frames(3);
    ImGui::GetCurrentContext()->NavId = 0;   // gone: the window gives it to its first entry, the button above
    frames(3);
    std::snprintf(what, sizeof(what), "%s: the focus lost goes to the button above", kind);
    check(g_outside_focused, what);
    press(ImGuiKey_DownArrow);
    std::snprintf(what, sizeof(what), "%s: down from the button enters the area (its nearest row seen)", kind);
    check(g_focused >= 0, what);
    for (int i = 0; i < ROWS + 4; i++)
    {
        press(ImGuiKey_DownArrow);
    }
    std::snprintf(what, sizeof(what), "%s: down to the last row", kind);
    check(g_focused == ROWS - 1, what);
    std::snprintf(what, sizeof(what), "%s: and it is seen", kind);
    check(g_focus_bottom <= g_area_bottom, what);
    for (int i = 0; i < ROWS - 1; i++)
    {
        press(ImGuiKey_UpArrow);
    }
    std::snprintf(what, sizeof(what), "%s: up to the first row", kind);
    check(g_focused == 0, what);
    press(ImGuiKey_UpArrow);
    std::snprintf(what, sizeof(what), "%s: up from the first row reaches the button above", kind);
    check(g_outside_focused && g_focused < 0, what);
    press(ImGuiKey_DownArrow);
    std::snprintf(what, sizeof(what), "%s: and down comes back in", kind);
    check(g_focused == 0, what);
}

int main()
{
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = ImVec2(400.0f, 300.0f);
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;   // nothing is drawn
    ImGui::GetPlatformIO().DrawCallback_SetSamplerNearest = no_callback;
    ImGui::GetPlatformIO().DrawCallback_SetSamplerLinear = no_callback;
    io.Fonts->AddFontDefault();
    frames(5);
    // A finger up the list: it scrolls to the end, nothing changes.
    for (int i = 0; i < 12; i++)
    {
        finger(200.0f, 110.0f, true);
        finger(200.0f, 80.0f, true);
        finger(200.0f, 50.0f, true);
        finger(200.0f, 50.0f, false);
    }
    check(g_last_bottom <= g_area_bottom, "a finger reaches the last row");
    bool changed = false;
    for (int i = 0; i < ROWS; i++)
    {
        changed = changed || g_values[i] != 0.0f;
    }
    check(!changed, "a finger up or down changes no slider");
    // On a phone a card is picked by a first tap: then a finger moves its
    // slider. (At the end of the list a slider's line is at 110 - 122.)
    finger(150.0f, 116.0f, true);
    finger(150.0f, 116.0f, false);
    for (int i = 0; i < ROWS; i++)
    {
        changed = changed || g_values[i] != 0.0f;
    }
    check(!changed, "a first tap picks a card, its slider stays");
    finger(150.0f, 116.0f, true);
    finger(190.0f, 116.0f, true);
    finger(190.0f, 116.0f, false);
    for (int i = 0; i < ROWS; i++)
    {
        changed = changed || g_values[i] != 0.0f;
    }
    check(changed, "a finger sideways moves one");
    // The keys, from outside the list to its end and back, then out over its top edge.
    io.AddMouseSourceEvent(ImGuiMouseSource_Mouse);
    io.AddMousePosEvent(-1.0f, -1.0f);
    ImGui::SetNavCursorVisible(true);
    keys_across("finger area");
    g_plain_area = true;
    keys_across("scroll area");
    g_tabs = true;
    keys_across("scroll area under tabs");
    ImGui::DestroyContext();
    if (g_failures == 0)
    {
        std::printf("finger area: all checks passed\n");
    }
    return g_failures;
}
