// A theme's swatches (retro_ui_palette_swatches, retro_ui_next_choice_swatches):
// the key colors in their order, drawn before the names in a page's list and
// in a desktop combo, and only on the items that were given them (ImGui, no
// window or GPU).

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
        std::printf("FAIL %s\n", what);
        g_failures++;
    }
}

static void no_callback(const ImDrawList* list, const ImDrawCmd* command)
{
    (void)list;
    (void)command;
}

static bool g_list = false;   // the choice's list showed this frame

static void frame()
{
    ImGui::GetIO().DeltaTime = 0.016f;
    ImGui::NewFrame();
    retro_ui_push_theme(ImGui::GetFont(), 2);
    RetroUiWindow window = {};
    window.id = "themes";
    window.title = "THEMES";
    window.modal = true;
    bool closed = false;
    g_list = false;
    if (retro_ui_window_begin(&window, 2, &closed))
    {
        retro_ui_label("THEME");
        if (retro_ui_begin_choice("theme", "BLUE"))
        {
            g_list = true;
            uint32_t colors[RETRO_UI_SWATCHES] = {};
            retro_ui_palette_swatches(retro_ui_theme_palette(RetroUiTheme::blue), colors);
            retro_ui_next_choice_swatches(colors, RETRO_UI_SWATCHES);
            retro_ui_choice_item(0, "BLUE", true);
            retro_ui_palette_swatches(retro_ui_theme_palette(RetroUiTheme::zsnes), colors);
            retro_ui_next_choice_swatches(colors, RETRO_UI_SWATCHES);
            retro_ui_choice_item(1, "ZSNES", false);
            retro_ui_choice_item(2, "CUSTOM", false);   // none: the last ones were used up
            retro_ui_end_choice();
        }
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

// Vertices of this color in the last frame (a filled rectangle has 4).
static int vertices_of(uint32_t argb)
{
    ImU32 color = retro_ui_color_imgui(argb);
    const ImDrawData* data = ImGui::GetDrawData();
    int count = 0;
    for (int l = 0; data != nullptr && l < data->CmdListsCount; l++)
    {
        const ImDrawList* list = data->CmdLists[l];
        for (int v = 0; v < list->VtxBuffer.Size; v++)
        {
            count += list->VtxBuffer[v].col == color ? 1 : 0;
        }
    }
    return count;
}

// The ZSNES swatches show in the open list, BLUE's highlight among them.
static void check_open(const char* where)
{
    char what[96];
    std::snprintf(what, sizeof(what), "%s: the list opens", where);
    check(g_list, what);
    std::snprintf(what, sizeof(what), "%s: ZSNES's highlight is drawn", where);
    check(vertices_of(retro_ui_theme_palette(RetroUiTheme::zsnes)->highlight) >= 4, what);
    std::snprintf(what, sizeof(what), "%s: ... and its buttons' color", where);
    check(vertices_of(retro_ui_theme_palette(RetroUiTheme::zsnes)->button_face) >= 4, what);
}

int main()
{
    uint32_t colors[RETRO_UI_SWATCHES] = {};
    retro_ui_palette_swatches(retro_ui_theme_palette(RetroUiTheme::blue), colors);
    check(colors[0] == 0xFF34507Cu && colors[1] == 0xFF4A6898u && colors[2] == 0xFF7090C8u,
          "BLUE's swatches: background, buttons, highlight");

    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = ImVec2(480.0f, 540.0f);
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;   // nothing is drawn
    ImGui::GetPlatformIO().DrawCallback_SetSamplerNearest = no_callback;
    ImGui::GetPlatformIO().DrawCallback_SetSamplerLinear = no_callback;
    io.Fonts->AddFontDefault();

    // A phone or a console: the list is a page of big rows.
    retro_ui_set_page_mode(true);
    ImGui::SetNavCursorVisible(true);
    settle();
    press(ImGuiKey_Space);
    check_open("page");
    press(ImGuiKey_Escape);

    // The desktop: a combo.
    retro_ui_set_page_mode(false);
    ImGui::SetNavCursorVisible(true);
    settle();
    check(!g_list && vertices_of(retro_ui_theme_palette(RetroUiTheme::zsnes)->highlight) == 0, "combo closed: no swatches");
    press(ImGuiKey_Space);
    check_open("combo");

    ImGui::DestroyContext();
    if (g_failures == 0)
    {
        std::printf("swatches: all checks passed\n");
    }
    return g_failures;
}
