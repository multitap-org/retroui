// The finger area in a full screen window (IMAGE SETTINGS' list): the keys
// and a finger reach its last row, and a finger going up or down leaves the
// sliders alone (ImGui, no window or GPU).

#include <cstdint>
#include <cstdio>

#include "imgui.h"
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
        retro_ui_button("OUTSIDE");
        if (retro_ui_begin_finger_area("list", 300.0f, 120.0f))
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
        retro_ui_end_finger_area();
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
    finger(150.0f, 100.0f, true);
    finger(190.0f, 100.0f, true);
    finger(190.0f, 100.0f, false);
    for (int i = 0; i < ROWS; i++)
    {
        changed = changed || g_values[i] != 0.0f;
    }
    check(changed, "a finger sideways moves one");
    // The keys, from outside the list to its end and back.
    io.AddMouseSourceEvent(ImGuiMouseSource_Mouse);
    io.AddMousePosEvent(-1.0f, -1.0f);
    ImGui::SetNavCursorVisible(true);
    frames(3);
    retro_ui_focus_finger_area();
    frames(4);
    check(g_focused >= 0, "it takes the focus");
    for (int i = 0; i < ROWS + 4; i++)
    {
        press(ImGuiKey_DownArrow);
    }
    check(g_focused == ROWS - 1, "down to the last row");
    check(g_focus_bottom <= g_area_bottom, "and it is seen");
    for (int i = 0; i < ROWS + 4; i++)
    {
        press(ImGuiKey_UpArrow);
    }
    check(g_focused == 0, "up to the first row, and the focus stays in it");
    ImGui::DestroyContext();
    if (g_failures == 0)
    {
        std::printf("finger area: all checks passed\n");
    }
    return g_failures;
}
