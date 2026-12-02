// A window's help bar by keys, with ImGui and no window or GPU: it shows the
// focused item's help, why a greyed one is greyed, and only while it's on and
// the window has help; the window is taller by the bar, its contents aren't.

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "imgui.h"
#include "retro_ui.h"
#include "retro_ui_controls.h"
#include "retro_ui_internal.h"

static int g_failures = 0;

static void check(bool ok, const char* what)
{
    if (!ok)
    {
        std::printf("FAIL %s\n", what);
        g_failures++;
    }
}

static void no_callback(const ImDrawList* list, const ImDrawCmd* command)
{
    (void)list;
    (void)command;
}

static bool  g_bar = false;
static bool  g_helps = true;
static float g_height = 0.0f;     // the window's
static float g_contents = 0.0f;   // its contents' room
static int   g_pressed = 0;       // the greyed one's presses

static void frame()
{
    ImGui::GetIO().DeltaTime = 0.016f;
    ImGui::NewFrame();
    retro_ui_set_help_bar(g_bar);
    retro_ui_push_theme(ImGui::GetFont(), 1);
    RetroUiWindow window = {};
    window.id = g_helps ? "helps" : "plain";
    window.title = "TEST";
    window.width = 300.0f;
    window.height = 150.0f;
    bool closed = false;
    if (retro_ui_window_begin(&window, 1, &closed))
    {
        g_height = ImGui::GetWindowSize().y;
        g_contents = ImGui::GetContentRegionAvail().y;
        static bool value = false;
        if (g_helps)
        {
            RetroUiRow first = {};
            first.id = "first";
            first.label = "FIRST";
            first.help = "FIRST HELP";
            retro_ui_row_begin(&first);
            retro_ui_check("check", "", &value);
            retro_ui_row_end(&first);
            RetroUiRow greyed = {};
            greyed.id = "greyed";
            greyed.label = "GREYED";
            greyed.enabled = false;
            greyed.help = "GREYED HELP";
            greyed.disabled_help = "GREYED WHY";
            retro_ui_row_begin(&greyed);
            g_pressed += retro_ui_check("check", "", &value) ? 1 : 0;
            retro_ui_row_end(&greyed);
        }
        retro_ui_button("OK");
        if (g_helps)
        {
            retro_ui_item_tooltip("OK HELP");
        }
        retro_ui_button("NO HELP");
    }
    retro_ui_window_end();
    retro_ui_pop_theme();
    ImGui::Render();
}

static void settle()
{
    for (int i = 0; i < 6; i++)
    {
        frame();
    }
}

static void press(ImGuiKey key)
{
    ImGui::GetIO().AddKeyEvent(key, true);
    frame();
    ImGui::GetIO().AddKeyEvent(key, false);
    settle();
}

static void shows(const char* text, const char* what)
{
    const char* drawn = retro_ui_internal_help_drawn();
    if (std::strcmp(drawn, text) != 0)
    {
        std::printf("  got \"%s\", expected \"%s\"\n", drawn, text);
    }
    check(std::strcmp(drawn, text) == 0, what);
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

    settle();
    check(g_height == 150.0f, "off: the window's own height");
    float contents = g_contents;
    g_bar = true;
    ImGui::SetNavCursorVisible(true);
    settle();
    check(g_height > 160.0f, "on: taller by the bar");
    check(g_contents == contents, "its contents keep their room");
    shows("FIRST HELP", "the focused row's help");
    press(ImGuiKey_DownArrow);
    shows("GREYED WHY", "a greyed row takes the focus and says why");
    press(ImGuiKey_Space);
    check(g_pressed == 0, "and does nothing when pressed");
    press(ImGuiKey_DownArrow);
    shows("OK HELP", "a button's tooltip text");
    press(ImGuiKey_RightArrow);
    press(ImGuiKey_DownArrow);
    shows("", "an item without help: the bar is empty");
    check(g_height > 160.0f, "and stays");
    g_bar = false;
    settle();
    check(g_height == 150.0f, "off again: its own height");
    g_bar = true;
    g_helps = false;
    settle();
    check(g_height == 150.0f, "a window without help has no bar");
    ImGui::DestroyContext();
    if (g_failures == 0)
    {
        std::printf("help bar: all checks passed\n");
    }
    return g_failures;
}
