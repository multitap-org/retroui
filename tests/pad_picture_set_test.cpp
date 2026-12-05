// pad_picture with a set, with ImGui and no window or GPU: every lit part is
// yellow, the done ones are the highlight, a control in both is lit, and the
// single-lit call still lights one.

#include <cstdint>
#include <cstdio>

#include "imgui.h"
#include "pad_picture.h"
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

static const ImU32 YELLOW = IM_COL32(255, 220, 80, 255);

// The parts (rectangles: 4 vertices each) drawn in `color` by `set` (nullptr: the single-lit call).
static int parts_in(const PadPictureLit* set, InputMapControl single, ImU32 color)
{
    ImGui::GetIO().DeltaTime = 0.016f;
    ImGui::NewFrame();
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
    ImGui::SetNextWindowSize(ImVec2(400.0f, 300.0f));
    ImGui::Begin("pad", nullptr, ImGuiWindowFlags_NoDecoration);
    ImDrawList* list = ImGui::GetWindowDrawList();
    int before = list->VtxBuffer.Size;
    if (set != nullptr)
    {
        pad_picture_draw_on_dark_set(nullptr, PadView::front, set, 2.0f, 200.0f);
    }
    else
    {
        pad_picture_draw_on_dark(nullptr, PadView::front, single, false, 2.0f, 200.0f);
    }
    int count = 0;
    for (int v = before; v < list->VtxBuffer.Size; v++)
    {
        count += list->VtxBuffer[v].col == color ? 1 : 0;
    }
    ImGui::End();
    ImGui::Render();
    return count / 4;
}

int main()
{
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = ImVec2(400.0f, 300.0f);
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
    io.Fonts->AddFontDefault();
    ImU32 highlight = retro_ui_color_imgui(retro_ui_palette()->highlight);

    PadPictureLit set;
    pad_picture_lit_add(&set, InputMapControl::south, false);
    pad_picture_lit_add(&set, InputMapControl::right_shoulder, false);
    check(parts_in(&set, InputMapControl::count, YELLOW) == 2, "two lit parts: two yellow");
    check(parts_in(&set, InputMapControl::count, highlight) == 0, "nothing done");

    pad_picture_done_add(&set, InputMapControl::north);
    pad_picture_done_add(&set, InputMapControl::west);
    pad_picture_done_add(&set, InputMapControl::south);   // also lit: stays yellow
    check(parts_in(&set, InputMapControl::count, YELLOW) == 2, "the lit ones stay yellow");
    check(parts_in(&set, InputMapControl::count, highlight) == 2, "two done: the highlight");

    check(parts_in(nullptr, InputMapControl::east, YELLOW) == 1, "the single-lit call: one");
    check(parts_in(nullptr, InputMapControl::count, YELLOW) == 0, "none lit: none");

    ImGui::DestroyContext();
    if (g_failures == 0)
    {
        std::printf("pad picture set: ok\n");
    }
    return g_failures == 0 ? 0 : 1;
}
