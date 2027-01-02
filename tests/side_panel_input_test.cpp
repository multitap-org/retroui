// The side panel driven by keys (as a gamepad's are), with ImGui and no
// window or GPU: the arrows between the tabs and the list, the strip that
// scrolls, and holding an item.

#include <cstdint>
#include <cstdio>

#include "headless_imgui.h"
#include "imgui.h"
#include "side_panel.h"
#include "test_check.h"

constexpr int TAB_COUNT = 9;
constexpr int LIST_COUNT = 4;   // 0, the pair 1 | 2, 3

struct Page
{
    SidePanel panel;
    uint64_t  now_ms = 1000;
    uint32_t  tabs[TAB_COUNT] = {};
    uint32_t  list[LIST_COUNT] = {};
    int       acted = -1;       // the list's item that acted this frame
    int       acted_tab = -1;
    int       held = -1;
    bool      touch = false;
    SidePanelInput input = SidePanelInput::mouse;
    bool      tall = false;   // the list longer than its room
    float     left = 0.0f;    // the panel's left edge, last frame
};

static void frame(Page* page)
{
    page->acted = -1;
    page->acted_tab = -1;
    page->held = -1;
    page->now_ms += 16;
    ImGuiIO& io = ImGui::GetIO();
    io.DeltaTime = 0.016f;
    ImGui::NewFrame();
    TouchUi ui;
    ui.font = ImGui::GetFont();
    ui.scale = 1;
    SidePanelFrame panel_frame;
    side_panel_begin(&ui, "##test", &page->panel, page->now_ms, page->touch, &panel_frame);
    page->input = panel_frame.input;
    page->left = panel_frame.x;
    float top = side_panel_top(&ui);
    float y = side_panel_strip_begin(&ui, &page->panel, &panel_frame, top, 24.0f);
    for (int i = 0; i < TAB_COUNT; i++)
    {
        char id[16];
        std::snprintf(id, sizeof(id), "##tab%d", i);
        SidePanelItem tab;
        tab.style = TouchButton::plain;
        tab.open_tab = i == 1;
        page->tabs[i] = static_cast<uint32_t>(ImGui::GetID(id));
        if (side_panel_item(&ui, &page->panel, &panel_frame, id, panel_frame.x, y, 24.0f, 20.0f, &tab))
        {
            page->acted_tab = i;
        }
        y += 22.0f;
    }
    side_panel_strip_end(&ui, &page->panel, &panel_frame, 24.0f, y);

    y = side_panel_list_begin(&ui, &page->panel, &panel_frame, top);
    const float left[LIST_COUNT] = {32.0f, 32.0f, 90.0f, 32.0f};
    const float row[LIST_COUNT] = {0.0f, 24.0f, 24.0f, 48.0f};
    for (int i = 0; i < LIST_COUNT; i++)
    {
        char id[16];
        std::snprintf(id, sizeof(id), "##item%d", i);
        SidePanelItem item;
        item.label = "ITEM";
        item.focus_now = i == 0;
        item.hold_ms = i == 1 ? 600 : 0;
        page->list[i] = static_cast<uint32_t>(ImGui::GetID(id));
        if (side_panel_item(&ui, &page->panel, &panel_frame, id, panel_frame.x + left[i], y + row[i], 50.0f, 20.0f, &item))
        {
            page->acted = i;
        }
        if (side_panel_last_held(&panel_frame))
        {
            page->held = i;
        }
    }
    side_panel_list_end(&ui, &page->panel, &panel_frame, y + (page->tall ? 400.0f : 72.0f));
    side_panel_help_bar(&ui, &page->panel, &panel_frame);
    side_panel_end();
    ImGui::Render();
}

// Some frames, so a focus asked for has come.
static void settle(Page* page)
{
    for (int i = 0; i < 4; i++)
    {
        frame(page);
    }
}

static void press(Page* page, ImGuiKey key)
{
    ImGui::GetIO().AddKeyEvent(key, true);
    frame(page);
    ImGui::GetIO().AddKeyEvent(key, false);
    settle(page);
}

struct StepperPage
{
    SidePanel panel;
    uint64_t  now_ms = 1000;
    bool      touch = false;
    int32_t   value = 5;
    float     right = 0.0f;   // its right edge, last frame
    float     middle = 0.0f;
};

static void stepper_frame(StepperPage* page)
{
    page->now_ms += 16;
    ImGui::GetIO().DeltaTime = 0.016f;
    ImGui::NewFrame();
    TouchUi ui;
    ui.font = ImGui::GetFont();
    ui.scale = 1;
    SidePanelFrame panel_frame;
    side_panel_begin(&ui, "##stepper", &page->panel, page->now_ms, page->touch, &panel_frame);
    float y = side_panel_list_begin(&ui, &page->panel, &panel_frame, side_panel_top(&ui));
    char value[16];
    std::snprintf(value, sizeof(value), "%d", static_cast<int>(page->value));
    SidePanelItem item;
    item.label = "PLAYERS";
    item.value = value;
    item.focus_now = true;
    page->right = panel_frame.x + 130.0f;
    page->middle = y + 8.0f;
    page->value += side_panel_stepper(&ui, &page->panel, &panel_frame, "##players", panel_frame.x + 10.0f, y, 120.0f, &item);
    side_panel_list_end(&ui, &page->panel, &panel_frame, y + 20.0f);
    side_panel_help_bar(&ui, &page->panel, &panel_frame);
    side_panel_end();
    ImGui::Render();
}

static void stepper_key(StepperPage* page, ImGuiKey key)
{
    ImGui::GetIO().AddKeyEvent(key, true);
    stepper_frame(page);
    ImGui::GetIO().AddKeyEvent(key, false);
    stepper_frame(page);
    stepper_frame(page);
}

static void stepper_tap(StepperPage* page, float x)
{
    ImGuiIO& io = ImGui::GetIO();
    io.AddMousePosEvent(x, page->middle);
    stepper_frame(page);
    io.AddMouseButtonEvent(0, true);
    stepper_frame(page);
    io.AddMouseButtonEvent(0, false);
    stepper_frame(page);
    stepper_frame(page);
}

// A number between two arrows: the keys with the focus, a tap on an arrow at once.
static void test_stepper()
{
    static StepperPage page;
    side_panel_open_in_place(&page.panel, page.now_ms);
    for (int i = 0; i < 4; i++)
    {
        stepper_frame(&page);
    }
    stepper_key(&page, ImGuiKey_RightArrow);
    check(page.value == 6, "stepper: RIGHT, one more");
    stepper_key(&page, ImGuiKey_LeftArrow);
    stepper_key(&page, ImGuiKey_LeftArrow);
    check(page.value == 4, "stepper: LEFT, one less each");
    stepper_key(&page, ImGuiKey_Enter);
    check(page.value == 4, "stepper: A changes nothing");
    page.touch = true;
    stepper_frame(&page);   // (the panel is as wide as touch needs: its edges moved)
    stepper_tap(&page, page.right - 6.0f);
    check(page.value == 5, "stepper: the first tap on the right arrow acts");
    stepper_tap(&page, page.right - 45.0f);
    check(page.value == 4, "stepper: and on the left one");
    stepper_tap(&page, page.right - 110.0f);
    check(page.value == 4, "stepper: a tap on its name only picks it");
}

int main()
{
    headless_imgui_begin(400.0f, 200.0f);
    ImGuiIO& io = ImGui::GetIO();

    static Page page;
    side_panel_open(&page.panel, page.now_ms);
    settle(&page);
    check(page.panel.focused == page.list[0], "opens with the focus on the first item");

    press(&page, ImGuiKey_DownArrow);
    check(page.panel.focused == page.list[1], "down: the pair's first");
    press(&page, ImGuiKey_RightArrow);
    check(page.panel.focused == page.list[2], "right: its neighbour");
    press(&page, ImGuiKey_LeftArrow);
    check(page.panel.focused == page.list[1], "left: the neighbour first");
    press(&page, ImGuiKey_LeftArrow);
    check(page.panel.focused == page.tabs[1], "left again: the open tab");
    check(page.acted_tab == -1 && page.acted == -1, "moving uses nothing");
    press(&page, ImGuiKey_RightArrow);
    check(page.panel.focused == page.list[1], "right: the item from before");
    press(&page, ImGuiKey_LeftArrow);

    for (int i = 0; i < 12; i++)
    {
        press(&page, ImGuiKey_DownArrow);
    }
    check(page.panel.focused == page.tabs[TAB_COUNT - 1], "down in the tabs: the last, never the list");
    check(page.panel.strip_scroll > 0.0f && page.panel.scroll == 0.0f, "the strip scrolled, the list didn't");
    for (int i = 0; i < 12; i++)
    {
        press(&page, ImGuiKey_UpArrow);
    }
    check(page.panel.focused == page.tabs[0], "up in the tabs: the first");
    check(page.panel.strip_scroll < 5.0f, "the strip came back");

    // A short press on the item that can be held: it acts once, not held.
    press(&page, ImGuiKey_RightArrow);
    io.AddKeyEvent(ImGuiKey_Space, true);
    frame(&page);
    check(page.acted == 1 && page.held == -1, "a press acts at once");
    io.AddKeyEvent(ImGuiKey_Space, false);
    bool held = false;
    for (int i = 0; i < 60; i++)
    {
        frame(&page);
        held = held || page.held != -1;
    }
    check(!held, "a short press isn't a hold");

    // Held: once, after its time.
    io.AddKeyEvent(ImGuiKey_Space, true);
    int holds = 0;
    int first = -1;
    for (int i = 0; i < 120; i++)
    {
        frame(&page);
        if (page.held == 1)
        {
            holds++;
            first = first < 0 ? i : first;
        }
    }
    check(holds == 1 && first >= 36 && first <= 40, "held 600 ms: once");
    io.AddKeyEvent(ImGuiKey_Space, false);
    settle(&page);

    // Held, but the focus moves on: not a hold.
    io.AddKeyEvent(ImGuiKey_Space, true);
    settle(&page);
    press(&page, ImGuiKey_DownArrow);
    held = false;
    for (int i = 0; i < 60; i++)
    {
        frame(&page);
        held = held || page.held != -1;
    }
    io.AddKeyEvent(ImGuiKey_Space, false);
    settle(&page);
    check(!held, "the focus moved: nothing held");

    // A handheld: touch, until an arrow; A then acts at once, and a tap brings
    // the finger's two taps back.
    page.touch = true;
    io.AddMousePosEvent(5.0f, 100.0f);
    io.AddMouseButtonEvent(0, true);
    frame(&page);
    io.AddMouseButtonEvent(0, false);
    settle(&page);
    check(page.input == SidePanelInput::touch, "touch: after a tap");
    press(&page, ImGuiKey_DownArrow);
    check(page.input == SidePanelInput::nav, "touch: an arrow takes over");
    press(&page, ImGuiKey_UpArrow);
    press(&page, ImGuiKey_UpArrow);
    press(&page, ImGuiKey_UpArrow);
    io.AddKeyEvent(ImGuiKey_Space, true);
    frame(&page);
    check(page.acted == 0, "touch: A acts on the first press");
    io.AddKeyEvent(ImGuiKey_Space, false);
    settle(&page);
    io.AddMouseButtonEvent(0, true);
    frame(&page);
    io.AddMouseButtonEvent(0, false);
    settle(&page);
    check(page.input == SidePanelInput::touch, "touch: a tap gives it back to the finger");

    // The wheel (or a finger) over the strip scrolls the strip alone; over the
    // list, the list alone (both scrolled: the quick menu, 2026-12-21).
    page.tall = true;
    page.panel.scroll = 0.0f;
    page.panel.strip_scroll = 0.0f;
    io.AddMousePosEvent(page.left + 10.0f, 100.0f);   // on the strip (24 wide, at the panel's left edge)
    settle(&page);
    float strip_before = page.panel.strip_scroll;
    io.AddMouseWheelEvent(0.0f, -1.0f);
    settle(&page);
    check(page.panel.strip_scroll > strip_before && page.panel.scroll == 0.0f, "the wheel on the strip: the strip alone");
    strip_before = page.panel.strip_scroll;
    io.AddMousePosEvent(page.left + 100.0f, 100.0f);   // on the list
    settle(&page);
    io.AddMouseWheelEvent(0.0f, -1.0f);
    settle(&page);
    check(page.panel.scroll > 0.0f && page.panel.strip_scroll == strip_before, "the wheel on the list: the list alone");

    test_stepper();
    ImGui::DestroyContext();
    return test_result("side panel input");
}
