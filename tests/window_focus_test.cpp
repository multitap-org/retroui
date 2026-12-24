// Windows by keys (as a gamepad's are), with ImGui and no window or GPU: the
// focus is on the first entry when a window opens, when its tab changes, and
// when what had it is gone. The mouse's windows are left alone.

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "headless_imgui.h"
#include "imgui.h"
#include "retro_ui.h"
#include "retro_ui_controls.h"
#include "test_check.h"

struct Page
{
    bool        open = false;
    bool        text = false;       // another view: a text field first
    bool        other = false;      // another view of the same window, without tabs
    bool        returns = false;    // it was covered by another window
    float       x = 0.0f;           // its left edge
    int         select = -1;        // PAGE LEFT / RIGHT: the tab to show
    const char* focused = "";       // the entry with the focus this frame
    const char* used = "";          // the entry used since the last press
};

static void entry(Page* page, const char* label)
{
    if (retro_ui_button(label))
    {
        page->used = label;
    }
    if (ImGui::IsItemFocused())
    {
        page->focused = label;
    }
}

static void frame(Page* page)
{
    ImGui::GetIO().DeltaTime = 0.016f;
    page->focused = "";
    ImGui::NewFrame();
    retro_ui_push_theme(ImGui::GetFont(), 1);
    if (page->open)
    {
        RetroUiWindow window = {};
        window.id = "test";
        window.title = "TEST";
        window.width = 300.0f;
        window.height = 200.0f;
        window.centered_on_open = true;
        bool closed = false;
        retro_ui_window_returns(page->returns);
        page->returns = false;
        if (retro_ui_window_begin(&window, 1, &closed))
        {
            page->x = ImGui::GetWindowPos().x;
            if (page->text)
            {
                static char typed[16] = {};
                ImGui::InputText("NAME", typed, sizeof(typed));
                if (ImGui::IsItemFocused())
                {
                    page->focused = "NAME";
                }
                entry(page, "OK");
            }
            else if (page->other)
            {
                entry(page, "BACK");
                entry(page, "REMAP");
            }
            else if (retro_ui_begin_tabs("tabs"))
            {
                if (retro_ui_begin_tab("a", "A", page->select == 0))
                {
                    if (retro_ui_begin_scroll_area("content_a", 0.0f, 0.0f))
                    {
                        retro_ui_begin_disabled(true);
                        retro_ui_button("GREYED");
                        retro_ui_end_disabled();
                        entry(page, "A1");
                        entry(page, "A2");
                        entry(page, "A3");
                    }
                    retro_ui_end_scroll_area();
                    retro_ui_end_tab();
                }
                if (retro_ui_begin_tab("b", "B", page->select == 1))
                {
                    entry(page, "B1");
                    if (retro_ui_begin_scroll_area("content_b", 0.0f, 0.0f))
                    {
                        entry(page, "B2");
                    }
                    retro_ui_end_scroll_area();
                    retro_ui_end_tab();
                }
                retro_ui_end_tabs();
            }
        }
        retro_ui_window_end();
        page->select = -1;
    }
    retro_ui_pop_theme();
    ImGui::Render();
}

static void settle(Page* page)
{
    for (int i = 0; i < 6; i++)
    {
        frame(page);
    }
}

static void press(Page* page, ImGuiKey key)
{
    page->used = "";
    ImGui::GetIO().AddKeyEvent(key, true);
    frame(page);
    ImGui::GetIO().AddKeyEvent(key, false);
    settle(page);
}

static bool is(const char* got, const char* expected)
{
    bool same = std::strcmp(got, expected) == 0;
    if (!same)
    {
        std::printf("  got \"%s\", expected \"%s\"\n", got, expected);
    }
    return same;
}

int main()
{
    headless_imgui_begin(400.0f, 300.0f);
    ImGuiIO& io = ImGui::GetIO();

    static Page page;
    settle(&page);
    ImGui::SetNavCursorVisible(true);   // the menu it's opened from was driven by a gamepad
    page.open = true;
    settle(&page);
    check(is(page.focused, "A1"), "opens on the first entry (inside its scroll area, past a greyed one)");
    check(ImGui::GetIO().NavVisible, "and it shows");
    press(&page, ImGuiKey_DownArrow);
    check(is(page.focused, "A2"), "one down: the second");
    press(&page, ImGuiKey_DownArrow);

    page.select = 1;
    settle(&page);
    check(is(page.focused, "B1"), "another tab: its first entry");
    page.select = 0;
    settle(&page);
    check(is(page.focused, "A1"), "back: the first entry again, not the one left");
    press(&page, ImGuiKey_Space);
    check(is(page.used, "A1"), "A uses it");

    page.other = true;
    settle(&page);
    check(is(page.focused, "BACK"), "another view of the window: its first entry");
    page.other = false;
    settle(&page);
    check(is(page.focused, "A1"), "and back");

    page.open = false;
    settle(&page);
    press(&page, ImGuiKey_DownArrow);
    page.open = true;
    settle(&page);
    check(is(page.focused, "A1"), "opened again: the first entry");

    // Opened and used with the mouse: nothing is taken from it.
    page.open = false;
    settle(&page);
    io.AddMousePosEvent(200.0f, 150.0f);
    ImGui::SetNavCursorVisible(false);
    page.open = true;
    settle(&page);
    check(!ImGui::GetIO().NavVisible, "the mouse: no cursor shows");
    press(&page, ImGuiKey_DownArrow);
    check(is(page.focused, "A2"), "the first arrow starts from the first entry");

    // A text field first: it has the focus, nobody types in it yet.
    page.open = false;
    settle(&page);
    ImGui::SetNavCursorVisible(true);
    page.text = true;
    page.open = true;
    settle(&page);
    check(is(page.focused, "NAME") && !ImGui::GetIO().WantTextInput, "a text field gets the focus, not the typing");
    press(&page, ImGuiKey_DownArrow);
    check(is(page.focused, "OK"), "and down leaves it");


    // Covered by another window, then back: the same entry (in a tab's scroll
    // area), where it was moved to. Closed and opened: the first entry again.
    page = Page{};
    settle(&page);
    page.open = true;
    settle(&page);
    press(&page, ImGuiKey_DownArrow);
    press(&page, ImGuiKey_DownArrow);
    check(is(page.focused, "A3"), "two down: the third");
    ImGui::SetWindowPos("TEST###test", ImVec2(7.0f, 9.0f));
    settle(&page);
    page.open = false;
    settle(&page);
    page.open = true;
    page.returns = true;
    settle(&page);
    check(is(page.focused, "A3"), "back from under another: where it was");
    check(page.x == 7.0f, "... and in its place");
    press(&page, ImGuiKey_UpArrow);
    check(is(page.focused, "A2"), "... and the arrows go on from there");
    page.open = false;
    settle(&page);
    page.open = true;
    settle(&page);
    check(is(page.focused, "A1") && page.x != 7.0f, "closed and opened: the first entry, in the middle");
    ImGui::DestroyContext();
    return test_result("window focus");
}
