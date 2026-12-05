// The button guide's precedence, with ImGui and no window or GPU: the guide (a
// front layer drawn last) stays over a full window; an open popup (a
// confirmation, a page's choice list) and a layer marked as a popup (the
// ports' board) go over it once retro_ui_raise_popups runs.

#include <cstdint>
#include <cstdio>

#include "imgui.h"
#include "imgui_internal.h"   // the window list
#include "retro_ui.h"
#include "retro_ui_controls.h"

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

static bool         g_confirm = false;   // a confirmation is open
static bool         g_board = false;     // the board's layer is drawn
static ImGuiWindow* g_widget = nullptr;
static ImGuiWindow* g_modal = nullptr;
static ImGuiWindow* g_board_window = nullptr;
static ImGuiWindow* g_guide = nullptr;

static void frame()
{
    ImGui::GetIO().DeltaTime = 0.016f;
    ImGui::NewFrame();
    retro_ui_push_theme(ImGui::GetFont(), 1);
    g_modal = nullptr;
    g_board_window = nullptr;
    RetroUiWindow window = {};
    window.id = "widget";
    window.title = "WIDGET";
    window.focus_on_open = true;
    bool closed = false;
    if (retro_ui_window_begin(&window, 1, &closed))
    {
        g_widget = ImGui::GetCurrentWindow();
        retro_ui_button("SOMETHING");
        RetroUiModal modal = {};
        modal.id = "sure";
        modal.title = "SURE?";
        modal.width = 120.0f;
        modal.height = 60.0f;
        if (retro_ui_begin_modal(&modal, g_confirm))
        {
            g_modal = ImGui::GetCurrentWindow();
            retro_ui_button("YES");
            retro_ui_end_modal();
        }
    }
    retro_ui_window_end();
    if (g_board)
    {
        retro_ui_begin_layer("##board", ImGui::GetFont(), 1, true);
        retro_ui_layer_is_popup();
        g_board_window = ImGui::GetCurrentWindow();
        retro_ui_end_layer();
    }
    retro_ui_begin_layer("##guide", ImGui::GetFont(), 1, true);   // the guide: drawn last
    g_guide = ImGui::GetCurrentWindow();
    retro_ui_end_layer();
    retro_ui_raise_popups();
    retro_ui_pop_theme();
    ImGui::Render();
}

static void settle()
{
    for (int i = 0; i < 4; i++)
    {
        frame();
    }
}

// Its place in the drawing order (higher: drawn later, on top); -1: not there.
static int order(const ImGuiWindow* window)
{
    const ImGuiContext* context = ImGui::GetCurrentContext();
    for (int i = 0; i < context->Windows.Size; i++)
    {
        if (context->Windows[i] == window)
        {
            return i;
        }
    }
    return -1;
}

static void run(bool page)
{
    retro_ui_set_page_mode(page);
    g_confirm = false;
    g_board = false;
    settle();
    check(g_widget != nullptr && order(g_guide) > order(g_widget), "a full window stays under the guide");
    g_confirm = true;
    settle();
    check(g_modal != nullptr, "the confirmation is open");
    check(order(g_modal) > order(g_guide), "a confirmation goes over the guide");
    check(order(g_guide) > order(g_widget), "and the window stays under it");
    g_confirm = false;
    ImGui::ClosePopupToLevel(0, true);
    settle();
    g_board = true;
    settle();
    check(g_board_window != nullptr && order(g_board_window) > order(g_guide), "the board goes over the guide");
    g_board = false;
    settle();
    check(order(g_guide) > order(g_widget), "without them the guide is on top again");
}

int main()
{
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = ImVec2(480.0f, 270.0f);
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;   // nothing is drawn
    ImGui::GetPlatformIO().DrawCallback_SetSamplerNearest = no_callback;
    ImGui::GetPlatformIO().DrawCallback_SetSamplerLinear = no_callback;
    io.Fonts->AddFontDefault();
    run(false);
    run(true);   // a page: its modals over the whole screen
    ImGui::DestroyContext();
    if (g_failures == 0)
    {
        std::printf("guide precedence: ok\n");
    }
    return g_failures == 0 ? 0 : 1;
}
