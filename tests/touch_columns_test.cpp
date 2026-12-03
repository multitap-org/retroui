// Two columns driven by keys (LOAD GAME sideways), with ImGui and no window or
// GPU: left and right change column and come back where they were.

#include <cstdint>
#include <cstdio>

#include "imgui.h"
#include "touch_columns.h"
#include "touch_list.h"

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

constexpr int ROWS = 8;

// What has the focus.
constexpr int X = 100;
constexpr int FOLDER = 101;
constexpr int FILTER = 102;
constexpr int ALL = 103;
constexpr int LOAD = 104;   // row 3's, the picked one

static TouchColumns g_columns;
static bool g_folder_first = true;
static int  g_focus = -1;
static bool g_typing = false;
static char g_filter[16] = {};

static void note(uint32_t before, int what)
{
    if (g_columns.focused != before)
    {
        g_focus = what;
    }
}

static void frame()
{
    ImGui::GetIO().DeltaTime = 0.016f;
    ImGui::NewFrame();
    TouchUi ui;
    ui.font = ImGui::GetFont();
    ui.scale = 1;
    ui.columns = &g_columns;
    touch_ui_begin_overlay(&ui, "##page");
    g_focus = -1;
    touch_columns_begin(&g_columns);
    g_columns.part = TouchColumnsPart::header;
    touch_ui_button(&ui, "##x", 370.0f, 0.0f, 20.0f, 20.0f, "X", TouchButton::plain, TouchText::normal);
    note(0, X);
    g_columns.part = TouchColumnsPart::side;
    TouchRow folder;
    folder.name = "FOLDER";
    if (g_folder_first)
    {
        g_folder_first = false;
        touch_ui_focus_next();
    }
    uint32_t before = g_columns.focused;
    touch_ui_row(&ui, "##folder", 8.0f, 30.0f, 150.0f, 34.0f, &folder);
    note(before, FOLDER);
    before = g_columns.focused;
    touch_ui_field(&ui, "##filter", 8.0f, 68.0f, 150.0f, 34.0f, "FILTER", "", g_filter, sizeof(g_filter));
    note(before, FILTER);
    g_typing = ImGui::IsItemActive();
    before = g_columns.focused;
    TouchRow all;
    all.name = "ALL";
    touch_ui_row(&ui, "##all", 8.0f, 106.0f, 150.0f, 24.0f, &all);
    note(before, ALL);
    g_columns.part = TouchColumnsPart::list;
    for (int i = 0; i < ROWS; i++)
    {
        char id[16];
        std::snprintf(id, sizeof(id), "##row%d", i);
        TouchRow row;
        row.name = "GAME";
        row.selected = i == 3;
        row.action = "LOAD";
        before = g_columns.focused;
        touch_ui_row(&ui, id, 170.0f, 30.0f + 28.0f * static_cast<float>(i), 220.0f, 24.0f, &row);
        if (g_columns.focused != before)
        {
            // The picked row's two: LOAD is the one at the right.
            bool at_right = false;
            for (uint32_t s = 0; s < g_columns.count; s++)
            {
                at_right = at_right || (g_columns.spots[s].id == g_columns.focused && g_columns.spots[s].x > 200.0f);
            }
            g_focus = at_right ? LOAD : i;
        }
    }
    touch_ui_end_screen();
    ImGui::Render();
}

static void press(ImGuiKey key, int expected, const char* what)
{
    ImGui::GetIO().AddKeyEvent(key, true);
    frame();
    ImGui::GetIO().AddKeyEvent(key, false);
    for (int i = 0; i < 4; i++)
    {
        frame();
    }
    if (g_focus != expected)
    {
        std::printf("  focus %d, expected %d\n", g_focus, expected);
    }
    check(g_focus == expected, what);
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
    for (int i = 0; i < 4; i++)
    {
        frame();
    }
    check(g_focus == FOLDER, "it opens on FOLDER");
    press(ImGuiKey_RightArrow, 0, "right: the list's first row, not X");
    press(ImGuiKey_LeftArrow, FOLDER, "left: where it was");
    press(ImGuiKey_DownArrow, FILTER, "down: the next choice");
    check(!g_typing, "FILTER has the focus, nothing is typed in it");
    press(ImGuiKey_DownArrow, ALL, "down: the last choice");
    press(ImGuiKey_DownArrow, ALL, "down: its column's end");
    press(ImGuiKey_RightArrow, 0, "right: the row it was on");
    press(ImGuiKey_DownArrow, 1, "down");
    press(ImGuiKey_DownArrow, 2, "down");
    press(ImGuiKey_DownArrow, 3, "down: the picked row");
    press(ImGuiKey_RightArrow, LOAD, "right: its LOAD");
    press(ImGuiKey_LeftArrow, 3, "left: its name");
    press(ImGuiKey_DownArrow, 4, "down");
    press(ImGuiKey_LeftArrow, ALL, "left: where it was");
    press(ImGuiKey_RightArrow, 4, "right: where it was");
    press(ImGuiKey_RightArrow, 4, "right: nothing further");
    for (int i = 3; i >= 0; i--)
    {
        press(ImGuiKey_UpArrow, i, "up");
    }
    press(ImGuiKey_UpArrow, X, "up from the first row: X");
    press(ImGuiKey_DownArrow, 0, "down from it: the first row");
    // Another list: its first row; no choice visited yet there, so left is the one at its height.
    g_columns = TouchColumns{};
    g_columns.focus_list = true;
    for (int i = 0; i < 4; i++)
    {
        frame();
    }
    check(g_focus == 0, "another folder: its first row");
    press(ImGuiKey_DownArrow, 1, "down");
    press(ImGuiKey_LeftArrow, FILTER, "left: the choice at its height");
    ImGui::DestroyContext();
    if (g_failures == 0)
    {
        std::printf("touch columns: all checks passed\n");
    }
    return g_failures;
}
