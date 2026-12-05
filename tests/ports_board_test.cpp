// PORT MANAGER's board, with ImGui and no window or GPU: a pad's UP / DOWN
// wrap around the chips (no DONE to stop at without touch) and stop at DONE
// with touch; the sheet ends above the room kept for the button guide's line.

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

    ImGui::DestroyContext();
    if (g_failures == 0)
    {
        std::printf("ports board: ok\n");
    }
    return g_failures == 0 ? 0 : 1;
}
