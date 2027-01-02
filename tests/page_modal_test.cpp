// A page's modals by keys, with ImGui and no window or GPU: a choice's list
// opens as a page in its window's place, one press picks and closes, Escape closes; the
// answers' buttons are low on the screen and a greyed one does nothing; long
// answers go in fewer columns. On the desktop the answers are in a line.

#include <cstdint>
#include <cstdio>

#include "headless_imgui.h"
#include "imgui.h"
#include "imgui_internal.h"   // the choice page's own window
#include "retro_ui.h"
#include "retro_ui_controls.h"
#include "test_check.h"

static uint32_t g_current = 0;
static bool     g_list = false;       // the list showed
static ImVec2   g_list_size;
static float    g_list_top = -1.0f;
static int32_t  g_pressed = -1;
static ImVec2   g_button_min;         // the last button's
static ImVec2   g_button_max;
static bool     g_long = false;       // ... a SETTINGS page: its rows in a scroll area, a long list
static uint32_t g_long_current = 25;
static bool     g_row_focused = false;
static float    g_list_scroll = 0.0f;
static bool     g_buttons = false;    // the buttons' modal, else the choice's window
static const char* g_four[4] = {};    // ... with four answers, these, when the first is set
static float    g_four_width = 0.0f;  // the room they had
static float    g_four_height = 0.0f; // what retro_ui_modal_buttons_height said

static void frame()
{
    ImGui::GetIO().DeltaTime = 0.016f;
    ImGui::NewFrame();
    retro_ui_push_theme(ImGui::GetFont(), 1);
    RetroUiWindow window = {};
    window.id = g_buttons ? "buttons" : "choice";
    window.title = "TEST";
    window.modal = true;
    bool closed = false;
    g_list = false;
    if (retro_ui_window_begin(&window, 1, &closed))
    {
        if (g_buttons && g_four[0] != nullptr)
        {
            static const char* const IDS[4] = {"a", "b", "c", "d"};
            RetroUiModalButton buttons[4] = {};
            for (uint32_t i = 0; i < 4; i++)
            {
                buttons[i].id = IDS[i];
                buttons[i].label = g_four[i];
            }
            g_four_height = retro_ui_modal_buttons_height(buttons, 4);
            g_four_width = ImGui::GetContentRegionAvail().x;
            retro_ui_answer_buttons(buttons, 4);
            g_button_min = ImGui::GetItemRectMin();
            g_button_max = ImGui::GetItemRectMax();
        }
        else if (g_buttons)
        {
            RetroUiModalButton buttons[2] = {};
            buttons[0].id = "a";
            buttons[0].label = "A";
            buttons[0].enabled = false;
            buttons[1].id = "b";
            buttons[1].label = "B";
            int32_t pressed = retro_ui_answer_buttons(buttons, 2);
            g_button_min = ImGui::GetItemRectMin();
            g_button_max = ImGui::GetItemRectMax();
            g_pressed = pressed >= 0 ? pressed : g_pressed;
        }
        else if (g_long)
        {
            if (retro_ui_begin_scroll_area("page", 0.0f, 0.0f))
            {
                retro_ui_button("FIRST");
                RetroUiRow row = {};
                row.id = "number";
                row.label = "NUMBER";
                retro_ui_row_begin(&row);
                if (retro_ui_begin_choice("value", "NOW"))
                {
                    g_list = true;
                    g_list_scroll = ImGui::GetScrollY();
                    for (uint32_t i = 0; i < 30; i++)
                    {
                        char name[16];
                        std::snprintf(name, sizeof(name), "ROW %u", static_cast<unsigned>(i));
                        if (retro_ui_choice_item(i, name, i == g_long_current))
                        {
                            g_long_current = i;
                        }
                    }
                    retro_ui_end_choice();
                }
                retro_ui_row_end(&row);
                g_row_focused = retro_ui_row_focused() && !g_list;
                retro_ui_button("BEHIND");
            }
            retro_ui_end_scroll_area();
        }
        else
        {
            static const char* const NAMES[3] = {"ONE", "TWO", "THREE"};
            retro_ui_label("NUMBER");
            if (retro_ui_begin_choice("number", NAMES[g_current]))
            {
                g_list = true;
                g_list_size = ImGui::GetCurrentWindow()->RootWindow->Size;   // the choice's page (its list scrolls inside)
                g_list_top = ImGui::GetCurrentWindow()->RootWindow->Pos.y;
                for (uint32_t i = 0; i < 3; i++)
                {
                    if (retro_ui_choice_item(i, NAMES[i], i == g_current))
                    {
                        g_current = i;
                    }
                }
                retro_ui_end_choice();
            }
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

static void click(float x, float y)
{
    ImGuiIO& io = ImGui::GetIO();
    io.AddMousePosEvent(x, y);
    frame();
    io.AddMouseButtonEvent(0, true);
    frame();
    io.AddMouseButtonEvent(0, false);
    settle();
}

// Four answers: how many go in a row, from the last one's width; their
// height must count the same rows.
static uint32_t four_columns(const char* a, const char* b, const char* c, const char* d)
{
    g_four[0] = a;
    g_four[1] = b;
    g_four[2] = c;
    g_four[3] = d;
    settle();
    g_four[0] = nullptr;
    uint32_t columns = static_cast<uint32_t>(g_four_width / (g_button_max.x - g_button_min.x));
    uint32_t rows = static_cast<uint32_t>(g_four_height / (g_button_max.y - g_button_min.y));
    check(columns * rows == 4, "four answers: their height counts the same rows");
    check(g_button_max.y <= ImGui::GetIO().DisplaySize.y, "four answers: on the screen");
    return columns;
}

int main()
{
    headless_imgui_begin(195.0f, 400.0f);
    ImGuiIO& io = ImGui::GetIO();
    retro_ui_set_page_mode(true);

    ImGui::SetNavCursorVisible(true);
    settle();
    check(!g_list, "a choice starts closed");
    press(ImGuiKey_Space);
    check(g_list, "pressed: its list");
    // In its window's place, down to its help bar.
    check(g_list_size.x == 195.0f && g_list_top == 0.0f && g_list_size.y > 300.0f, "over the whole screen");
    press(ImGuiKey_DownArrow);
    press(ImGuiKey_Space);
    check(g_current == 1, "a row picks");
    check(!g_list, "and the list closes");
    press(ImGuiKey_Space);
    check(g_list, "again");
    press(ImGuiKey_Escape);
    check(!g_list && g_current == 1, "Escape closes it, nothing changes");

    // A SETTINGS page: the same list, long, from a row of its scroll area.
    g_long = true;
    settle();
    for (int i = 0; i < 4 && !g_row_focused; i++)
    {
        press(ImGuiKey_DownArrow);
    }
    press(ImGuiKey_Space);
    check(g_list && g_list_scroll > 0.0f, "a settings page's list opens on the checked row, far down");
    press(ImGuiKey_DownArrow);
    press(ImGuiKey_DownArrow);
    press(ImGuiKey_Space);
    check(!g_list && g_long_current == 27, "the arrows move in it");
    check(g_row_focused, "and it goes back to its row");
    press(ImGuiKey_Space);
    press(ImGuiKey_UpArrow);
    press(ImGuiKey_Escape);
    check(!g_list && g_long_current == 27 && g_row_focused, "Escape too");
    g_long = false;

    g_buttons = true;
    settle();
    check(g_button_max.y > 380.0f, "the answers are low on the screen");
    check(g_button_max.x - g_button_min.x > 150.0f, "upright they take the width");
    press(ImGuiKey_Space);
    check(g_pressed == 1, "keys press the first that isn't grey");
    g_pressed = -1;
    click(90.0f, g_button_min.y - 12.0f);
    check(g_pressed == -1, "a greyed one does nothing");

    // Four answers: as many in a row as hold the longest.
    const char* longest = "CORE DEFAULTS, THIS TIME";
    check(four_columns("YES", "NO", "ALL", "NONE") == 2, "upright, short: two in a row");
    check(four_columns("YES", longest, "ALL", "NONE") == 1, "upright, long: one under the other");
    io.DisplaySize = ImVec2(384.0f, 216.0f);
    check(four_columns("YES", "NO", "ALL", "NONE") == 4, "sideways, short: all in a row");
    check(four_columns("YES", longest, "ALL", "NONE") == 2, "sideways, long: two in a row");

    // On the desktop the same answers are plain buttons in a line.
    retro_ui_set_page_mode(false);
    io.DisplaySize = ImVec2(640.0f, 360.0f);
    settle();
    check(g_button_max.x - g_button_min.x < 60.0f, "desktop: as wide as its label");
    g_pressed = -1;
    click((g_button_min.x + g_button_max.x) * 0.5f, (g_button_min.y + g_button_max.y) * 0.5f);
    check(g_pressed == 1, "desktop: the second answers");
    g_pressed = -1;
    click(g_button_min.x - 10.0f, (g_button_min.y + g_button_max.y) * 0.5f);
    check(g_pressed == -1, "desktop: the greyed one, at its left, does nothing");

    ImGui::DestroyContext();
    return test_result("page modal");
}
