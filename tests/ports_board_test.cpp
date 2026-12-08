// PORT MANAGER's board, with ImGui and no window or GPU: a pad's UP / DOWN
// wrap around the chips (no DONE to stop at without touch) and stop at DONE
// with touch; the sheet ends above the room kept for the button guide's line.
// MULTIPORT: a device on several ports is picked copy by copy (UP / DOWN,
// CYCLE LINKED PORT), each copy its own pick.

#include <cstdint>
#include <cstdio>

#include "imgui.h"
#include "imgui_internal.h"   // the window list
#include "ports_view.h"
#include "retro_ui.h"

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

int main()
{
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = ImVec2(480.0f, 270.0f);
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
    ImGui::GetPlatformIO().DrawCallback_SetSamplerNearest = no_callback;
    ImGui::GetPlatformIO().DrawCallback_SetSamplerLinear = no_callback;
    io.Fonts->AddFontDefault();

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
    view.board_rise = 0.0f;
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

    ImGui::DestroyContext();
    if (g_failures == 0)
    {
        std::printf("ports board: ok\n");
    }
    return g_failures == 0 ? 0 : 1;
}
