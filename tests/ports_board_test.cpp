// PORT MANAGER's board, with ImGui and no window or GPU: a pad's UP / DOWN
// wrap around the chips (no DONE to stop at without touch) and stop at DONE
// with touch; the sheet ends above the room kept for the button guide's line.
// MULTIPORT: a device on several ports is picked copy by copy (UP / DOWN,
// CYCLE LINKED PORT), each copy its own pick. LINK CABLE: the console
// cards' row above the ports, reached with UP from a column's first chip;
// LEFT / RIGHT go card to card there; the board's sheet makes room for it.
// A tap over the sheet closes it; one on it, a drag or the press that opened it don't.

#include <cstdint>

#include "headless_imgui.h"
#include "imgui.h"
#include "imgui_internal.h"   // the window list
#include "ports_view.h"
#include "retro_ui.h"
#include "test_check.h"

static PortsViewChip chip(uint32_t key)
{
    PortsViewChip c;
    c.key = key;
    c.label = "PAD";
    return c;
}

// The board drawn for a while (it slides up); returns its lowest drawn pixel.
static float board_bottom(PortsView* view)
{
    float lowest = 0.0f;
    for (uint64_t frame = 1; frame <= 40; frame++)
    {
        ImGui::GetIO().DeltaTime = 0.016f;
        ImGui::NewFrame();
        PortsViewText text;
        text.help = "";
        PortsViewBoardInput input;
        ports_view_draw_board(view, ImGui::GetFont(), 1, &text, frame * 50, &input);
        ImGuiWindow* board = ImGui::FindWindowByName("##ports_board");
        lowest = 0.0f;
        for (int v = 0; board != nullptr && v < board->DrawList->VtxBuffer.Size; v++)
        {
            float y = board->DrawList->VtxBuffer[v].pos.y;
            lowest = y > lowest ? y : lowest;
        }
        ImGui::Render();
    }
    return lowest;
}

// The board drawn for a while; returns its highest drawn pixel (the sheet's top).
static float board_top(PortsView* view)
{
    float highest = 0.0f;
    for (uint64_t frame = 1; frame <= 40; frame++)
    {
        ImGui::GetIO().DeltaTime = 0.016f;
        ImGui::NewFrame();
        PortsViewText text;
        text.help = "";
        PortsViewBoardInput input;
        ports_view_draw_board(view, ImGui::GetFont(), 1, &text, frame * 50, &input);
        ImGuiWindow* board = ImGui::FindWindowByName("##ports_board");
        highest = 100000.0f;
        for (int v = 0; board != nullptr && v < board->DrawList->VtxBuffer.Size; v++)
        {
            float y = board->DrawList->VtxBuffer[v].pos.y;
            highest = y < highest ? y : highest;
        }
        ImGui::Render();
    }
    return highest;
}

// Some frames with the mouse at `y`, its button down or not; true: the board asked to close.
static bool board_mouse(PortsView* view, uint64_t* now_ms, float y, bool down)
{
    ImGuiIO& io = ImGui::GetIO();
    io.AddMousePosEvent(200.0f, y);
    io.AddMouseButtonEvent(0, down);
    bool done = false;
    for (int frame = 0; frame < 4; frame++)   // (ImGui may take the move and the button in two)
    {
        *now_ms += 16;
        io.DeltaTime = 0.016f;
        ImGui::NewFrame();
        PortsViewText text;
        text.help = "";
        PortsViewBoardInput input;
        ports_view_draw_board(view, ImGui::GetFont(), 1, &text, *now_ms, &input);
        ImGui::Render();
        done = done || input.done;
    }
    return done;
}

static void test_tap_over()
{
    PortsView view;
    view.port_count = 2;
    view.ports[0].chips.push_back(chip(1));
    ports_view_open_board(&view);
    uint64_t now_ms = 1000;
    bool early = board_mouse(&view, &now_ms, 20.0f, true);   // the press that opened it
    for (int i = 0; i < 20; i++)
    {
        early = board_mouse(&view, &now_ms, 20.0f, true) || early;   // (it slides up meanwhile)
    }
    early = board_mouse(&view, &now_ms, 20.0f, false) || early;
    check(!early, "tap over: the press that opened it closes nothing");
    float on_it = view.sheet.top + 3.0f;
    bool pressed = board_mouse(&view, &now_ms, on_it, true);
    check(!board_mouse(&view, &now_ms, on_it, false) && !pressed, "tap over: not on the sheet");
    pressed = board_mouse(&view, &now_ms, 20.0f, true);
    pressed = board_mouse(&view, &now_ms, 60.0f, true) || pressed;
    check(!board_mouse(&view, &now_ms, 60.0f, false) && !pressed, "tap over: a drag isn't one");
    pressed = board_mouse(&view, &now_ms, 20.0f, true);
    check(!pressed && board_mouse(&view, &now_ms, 20.0f, false), "tap over: closes on letting go");
}

// The tabs drawn for a while from `*now_ms` on.
static void draw_tabs(PortsView* view, uint64_t* now_ms)
{
    for (uint32_t frame = 0; frame < 100; frame++)
    {
        ImGui::GetIO().DeltaTime = 0.05f;
        ImGui::NewFrame();
        PortsViewText text;
        ports_view_draw_tabs(view, ImGui::GetFont(), 1, &text, false, false, false, *now_ms);
        ImGui::Render();
        *now_ms += 50;
    }
}

// Nobody on a port: the tabs stay up; somebody joined, they go down.
static void test_tabs_waiting()
{
    PortsView view;
    view.port_count = 2;
    uint64_t now_ms = 1000;
    draw_tabs(&view, &now_ms);
    check(!ports_view_tabs_visible(&view), "tabs: down with nothing to show");
    view.waiting = true;
    draw_tabs(&view, &now_ms);
    check(ports_view_tabs_visible(&view) && view.height[0] > 0.0f && view.height[1] >= view.height[0],
          "tabs: up for as long as nobody is on a port");
    view.waiting = false;
    view.ports[0].chips.push_back(chip(1));
    bool changed[PORTS_VIEW_MAX_PORTS] = {true};
    ports_view_pop(&view, changed, now_ms);
    draw_tabs(&view, &now_ms);
    check(!ports_view_tabs_visible(&view), "tabs: somebody joined, they go down after a while");
}

int main()
{
    headless_imgui_begin(480.0f, 270.0f);
    ImGuiIO& io = ImGui::GetIO();

    PortsView view;
    view.port_count = 2;
    view.ports[0].chips.push_back(chip(1));
    view.ports[1].chips.push_back(chip(2));

    // A pad, no touch: no DONE on the board, so UP / DOWN go round the chips.
    view.touch = false;
    ports_view_pick_next(&view, 1);
    check(view.has_pick && view.picked == 1 && !view.done_focus, "pad: DOWN picks the first chip");
    ports_view_pick_next(&view, 1);
    check(view.picked == 2 && !view.done_focus, "pad: DOWN, the next");
    ports_view_pick_next(&view, 1);
    check(view.picked == 1 && !view.done_focus, "pad: past the last: round to the first, never DONE");
    ports_view_pick_next(&view, -1);
    check(view.picked == 2 && !view.done_focus, "pad: UP from the first: the last");

    // Touch: DONE shows, and UP / DOWN stop at it.
    view.touch = true;
    ports_view_pick_next(&view, 1);
    check(view.done_focus, "touch: past the last: DONE");

    // The sheet leaves the button guide's line free.
    view.touch = false;
    view.bottom_room = 0.0f;
    float full = board_bottom(&view);
    check(full >= 269.0f, "no room kept: down to the screen's bottom");
    view.bottom_room = 16.0f;
    view.sheet.rise = 0.0f;
    float kept = board_bottom(&view);
    check(kept <= 270.0f - 16.0f + 0.5f, "16 kept: the sheet ends above the guide's line");

    // MULTIPORT: key 1 on ports 1 and 3, key 2 on port 2.
    PortsView linked;
    linked.port_count = 3;
    linked.show_out = true;
    linked.ports[0].chips.push_back(chip(1));
    linked.ports[1].chips.push_back(chip(2));
    linked.ports[2].chips.push_back(chip(1));
    ports_view_pick_next(&linked, 1);
    int32_t column = -9;
    check(linked.picked == 1 && ports_view_picked_column(&linked, &column) && column == 0, "copies: DOWN picks port 1's copy");
    ports_view_pick_next(&linked, 1);
    ports_view_pick_next(&linked, 1);
    check(linked.picked == 1 && ports_view_picked_column(&linked, &column) && column == 2,
          "copies: each copy is a stop of its own (port 3's)");
    check(ports_view_cycle_copy(&linked) && ports_view_picked_column(&linked, &column) && column == 0,
          "copies: CYCLE LINKED PORT goes round to the first copy");
    check(ports_view_cycle_copy(&linked) && ports_view_picked_column(&linked, &column) && column == 2,
          "copies: and on to the next");
    ports_view_pick(&linked, 2, 1);
    check(!ports_view_cycle_copy(&linked) && ports_view_picked_column(&linked, &column) && column == 1,
          "copies: one with no other copy stays");
    // A pick whose column lost the chip falls back to its first copy.
    ports_view_pick(&linked, 1, 1);
    check(ports_view_picked_column(&linked, &column) && column == 0, "copies: a column without it: the first copy");
    linked.ports[0].chips.clear();
    linked.ports[2].chips.clear();
    check(!ports_view_picked_column(&linked, &column), "copies: gone everywhere: no pick");

    // LINK CABLE: GBA 1 over port 1 (no chip), START over 2, dimmed START
    // over 3, nothing over port 4 (DISABLED).
    PortsView cable;
    cable.port_count = 4;
    cable.show_out = true;
    cable.ports[0].chips.push_back(chip(1));
    cable.ports[0].chips.push_back(chip(4));
    cable.ports[1].chips.push_back(chip(2));
    cable.ports[2].chips.push_back(chip(3));
    cable.ports[0].console = PortsViewConsole::main;
    cable.ports[1].console = PortsViewConsole::start;
    cable.ports[2].console = PortsViewConsole::waiting;
    check(!ports_view_console_focusable(&cable, 0) && ports_view_console_focusable(&cable, 1) &&
              ports_view_console_focusable(&cable, 2) && !ports_view_console_focusable(&cable, 3) &&
              !ports_view_console_focusable(&cable, -1),
          "cards: a chip only on START (dimmed too) and STOP");
    ports_view_pick(&cable, 1, 0);
    ports_view_cursor_updown(&cable, -1);
    check(cable.has_pick && cable.picked == 1 && !cable.console_focus, "cards: UP over GBA 1 (no chip): stays");
    ports_view_cursor_updown(&cable, 1);
    ports_view_cursor_updown(&cable, 1);
    check(cable.has_pick && cable.picked == 4, "cards: DOWN past the last chip: stays (no console under it any more)");
    ports_view_pick(&cable, 2, 1);
    ports_view_cursor_updown(&cable, -1);
    check(cable.cursor_free && cable.console_focus && cable.cursor_port == 1 && !cable.has_pick,
          "cards: UP from the first chip: its console card");
    ports_view_cursor_updown(&cable, -1);
    check(cable.console_focus && cable.cursor_port == 1 && !cable.done_focus, "cards: UP on a card, no touch: stays");
    ports_view_cursor_across(&cable, 1);
    check(cable.console_focus && cable.cursor_port == 2, "cards: RIGHT: the next card (dimmed START)");
    ports_view_cursor_across(&cable, 1);
    check(cable.console_focus && cable.cursor_port == 2, "cards: RIGHT at the last card: stays (none over port 4)");
    ports_view_cursor_across(&cable, -1);
    ports_view_cursor_across(&cable, -1);
    check(cable.console_focus && cable.cursor_port == 1, "cards: LEFT stops at GBA 2 (GBA 1 has no chip)");
    ports_view_cursor_updown(&cable, 1);
    check(cable.has_pick && cable.picked == 2 && !cable.console_focus, "cards: DOWN: back to the first chip");
    // An empty column with a card: UP reaches it, DOWN back to the column.
    cable.ports[1].chips.clear();
    ports_view_pick(&cable, 3, 2);
    ports_view_cursor_across(&cable, -1);
    check(cable.cursor_free && !cable.console_focus && cable.cursor_port == 1, "cards: the empty column holds the cursor");
    ports_view_cursor_updown(&cable, -1);
    check(cable.console_focus && cable.cursor_port == 1, "cards: UP from an empty column: its card");
    ports_view_cursor_updown(&cable, 1);
    check(cable.cursor_free && !cable.console_focus && cable.cursor_port == 1, "cards: DOWN: the empty column again");
    // Touch: UP from a card reaches DONE, DOWN comes back to the card.
    cable.touch = true;
    ports_view_cursor_updown(&cable, -1);
    ports_view_cursor_updown(&cable, -1);
    check(cable.done_focus, "cards, touch: UP from a card: DONE");
    ports_view_cursor_updown(&cable, 1);
    check(!cable.done_focus && cable.console_focus && cable.cursor_port == 1, "cards, touch: DOWN from DONE: the card");
    cable.touch = false;
    // The sheet: taller by the row of cards (the same columns without it).
    PortsView plain = cable;
    for (uint32_t p = 0; p < PORTS_VIEW_MAX_PORTS; p++)
    {
        plain.ports[p].console = PortsViewConsole::none;
    }
    cable.port_count = 4;
    cable.sheet.rise = 0.0f;
    plain.sheet.rise = 0.0f;
    io.DisplaySize = ImVec2(480.0f, 200.0f);   // (short: 40% fits neither, each sheet is as tall as it needs)
    float with_row = board_top(&cable);
    float without_row = board_top(&plain);
    check(with_row < without_row - 10.0f, "cards: the sheet makes room for their row");
    io.DisplaySize = ImVec2(480.0f, 270.0f);

    test_tap_over();
    test_tabs_waiting();

    ImGui::DestroyContext();
    return test_result("ports board");
}
