// pad_picture with a set, with ImGui and no window or GPU: every lit part is
// the palette's lit, the done ones its lit_done, a control in both is lit, and the
// single-lit call still lights one.

#include <cstdint>

#include "headless_imgui.h"
#include "imgui.h"
#include "pad_picture.h"
#include "retro_ui.h"
#include "test_check.h"


// The parts (rectangles: 4 vertices each) drawn in `color` by `set` (nullptr: the single-lit call).
static int parts_in(const PadPictureLit* set, InputMapControl single, ImU32 color, const InputLayout* layout = nullptr)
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
        pad_picture_draw_on_dark_set(layout, PadView::front, set, 2.0f, 200.0f);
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

// Rectangles drawn in `color` by the mouse.
static int mouse_parts_in(const PadPictureMouseLit* mouse, ImU32 color)
{
    ImGui::GetIO().DeltaTime = 0.016f;
    ImGui::NewFrame();
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
    ImGui::SetNextWindowSize(ImVec2(400.0f, 300.0f));
    ImGui::Begin("mouse", nullptr, ImGuiWindowFlags_NoDecoration);
    ImDrawList* list = ImGui::GetWindowDrawList();
    int before = list->VtxBuffer.Size;
    pad_picture_draw_mouse_on_dark(mouse, 2.0f, 200.0f);
    int count = 0;
    for (int v = before; v < list->VtxBuffer.Size; v++)
    {
        count += list->VtxBuffer[v].col == color ? 1 : 0;
    }
    ImGui::End();
    ImGui::Render();
    return count / 4;
}

// ...and by the DS.
static int ds_parts_in(const PadPictureLit* set, ImU32 color)
{
    ImGui::GetIO().DeltaTime = 0.016f;
    ImGui::NewFrame();
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
    ImGui::SetNextWindowSize(ImVec2(400.0f, 300.0f));
    ImGui::Begin("ds", nullptr, ImGuiWindowFlags_NoDecoration);
    ImDrawList* list = ImGui::GetWindowDrawList();
    int before = list->VtxBuffer.Size;
    pad_picture_draw_ds_on_dark(set, 2.0f, 200.0f);
    int count = 0;
    for (int v = before; v < list->VtxBuffer.Size; v++)
    {
        count += list->VtxBuffer[v].col == color ? 1 : 0;
    }
    ImGui::End();
    ImGui::Render();
    return count / 4;
}

// ...and by a pad on a list's card.
static int card_parts_in(const InputLayout* layout, ImU32 color)
{
    ImGui::GetIO().DeltaTime = 0.016f;
    ImGui::NewFrame();
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
    ImGui::SetNextWindowSize(ImVec2(400.0f, 300.0f));
    ImGui::Begin("card", nullptr, ImGuiWindowFlags_NoDecoration);
    ImDrawList* list = ImGui::GetWindowDrawList();
    int before = list->VtxBuffer.Size;
    pad_picture_draw_on_card(layout, 2.0f);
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
    headless_imgui_begin(400.0f, 300.0f);
    ImU32 lit = retro_ui_color_imgui(retro_ui_palette()->lit);
    ImU32 done = retro_ui_color_imgui(retro_ui_palette()->lit_done);

    PadPictureLit set;
    pad_picture_lit_add(&set, InputMapControl::south, false);
    pad_picture_lit_add(&set, InputMapControl::right_shoulder, false);
    check(parts_in(&set, InputMapControl::count, lit) == 2, "two lit parts: two lit");
    check(parts_in(&set, InputMapControl::count, done) == 0, "nothing done");

    pad_picture_done_add(&set, InputMapControl::north);
    pad_picture_done_add(&set, InputMapControl::west);
    pad_picture_done_add(&set, InputMapControl::south);   // also lit: stays yellow
    check(parts_in(&set, InputMapControl::count, lit) == 2, "the lit ones stay lit");
    check(parts_in(&set, InputMapControl::count, done) == 2, "two done: lit_done");

    check(parts_in(nullptr, InputMapControl::east, lit) == 1, "the single-lit call: one");
    check(parts_in(nullptr, InputMapControl::count, lit) == 0, "none lit: none");

    // The mouse: a lit left button is one lit rectangle and nothing else; done: lit_done.
    PadPictureMouseLit mouse;
    mouse.left_lit = true;
    check(mouse_parts_in(&mouse, lit) == 1, "mouse: left lit: one lit");
    check(mouse_parts_in(&mouse, done) == 0, "mouse: left lit: nothing done");
    mouse.right_done = true;
    mouse.move_done = true;
    check(mouse_parts_in(&mouse, lit) == 1, "mouse: still one lit");
    check(mouse_parts_in(&mouse, done) == 3, "mouse: right button and the cross (two rectangles) done");
    PadPictureMouseLit idle;
    check(mouse_parts_in(&idle, lit) == 0 && mouse_parts_in(&idle, done) == 0, "mouse: idle: nothing lit or done");

    // The DS: its buttons like a pad's; the right stick lights the touch screen.
    PadPictureLit ds;
    check(ds_parts_in(&ds, lit) == 0 && ds_parts_in(&ds, done) == 0, "DS: idle: nothing lit or done");
    pad_picture_lit_add(&ds, InputMapControl::left_shoulder, false);
    pad_picture_lit_add(&ds, InputMapControl::right_x, true);
    pad_picture_done_add(&ds, InputMapControl::south);
    check(ds_parts_in(&ds, lit) == 2 && ds_parts_in(&ds, done) == 1, "DS: L and the touch screen lit, B done");
    PadPictureLit extra;
    pad_picture_lit_add(&extra, InputMapControl::left_trigger, false);
    pad_picture_lit_add(&extra, InputMapControl::left_stick, false);
    check(ds_parts_in(&extra, lit) == 2, "DS: L2 the lid, L3 the microphone");
    PadPictureLit layout;
    pad_picture_lit_add(&layout, InputMapControl::right_stick, false);
    check(ds_parts_in(&layout, lit) == 2, "DS: R3 both screens");

    // On a list's card: the RetroPad's 17 parts and the d-pad's middle, the four at the top in the body's color.
    ImU32 body = retro_ui_color_imgui(retro_ui_palette()->text_disabled);
    ImU32 part = retro_ui_color_imgui(retro_ui_palette()->field_face);
    check(card_parts_in(nullptr, body) == 5, "on a card: the body, L, R, L2 and R2");
    check(card_parts_in(nullptr, part) == 14, "on a card: the other parts");

    // A console: a layout that names it. Its screen isn't a button: nothing lights it.
    InputLayout gba;
    gba.picture = "gba";
    check(pad_picture_height(&gba) == 43.0f && pad_picture_height(nullptr) == PAD_PICTURE_HEIGHT, "a console has its own height");
    check(card_parts_in(&gba, body) == 3, "a GBA on a card: the body, L and R");
    PadPictureLit held;
    pad_picture_lit_add(&held, InputMapControl::south, false);
    pad_picture_lit_add(&held, InputMapControl::left_shoulder, false);
    pad_picture_done_add(&held, InputMapControl::start);
    check(parts_in(&held, InputMapControl::count, lit, &gba) == 2 && parts_in(&held, InputMapControl::count, done, &gba) == 1,
          "a GBA: B and L lit, START done");
    InputLayout unknown;
    unknown.picture = "newer";
    check(pad_picture_height(&unknown) == PAD_PICTURE_HEIGHT, "a console this version doesn't know: a pad");

    ImGui::DestroyContext();
    return test_result("pad picture set");
}
