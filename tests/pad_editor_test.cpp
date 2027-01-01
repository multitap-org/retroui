// EDIT LAYOUT's gestures (pad_editor.h), with ImGui but no window or GPU: a
// tap that wobbles only picks, a pinch or a swipe where there is nothing
// leaves the picked one picked, and the menu keeps its end of the screen
// while what it edits grows.

#include "imgui.h"

#include "headless_imgui.h"
#include "pad_editor.h"
#include "pad_layouts.h"
#include "pixel_font.h"
#include "pixel_font_imgui.h"
#include "test_check.h"
#include "touch_fingers.h"

constexpr int32_t SCALE = 2;
constexpr float SCREEN_WIDTH = 200.0f;   // retro pixels, upright
constexpr float SCREEN_HEIGHT = 400.0f;

struct Edit
{
    TouchUi        ui;
    TouchFingers   fingers;
    PadLayouts     layouts;
    PadLayout*     layout = nullptr;
    PadFrame       frame = {};
    PadLook        look;
    PadButtonsLook buttons;
    PadEditor      editor;
};

// A frame with the first finger (ImGui's mouse) at (x, y) window pixels, and a second one if `other` isn't null.
static void frame(Edit* edit, float x, float y, bool down, const ImVec2* other)
{
    edit->fingers = TouchFingers{};
    if (down)
    {
        edit->fingers.fingers[0].id = 1;
        edit->fingers.fingers[0].x = x;
        edit->fingers.fingers[0].y = y;
        edit->fingers.count = 1;
    }
    if (other != nullptr)
    {
        TouchFinger* second = &edit->fingers.fingers[edit->fingers.count];
        second->id = 2;
        second->x = other->x;
        second->y = other->y;
        edit->fingers.count++;
    }
    ImGuiIO& io = ImGui::GetIO();
    io.DeltaTime = 1.0f / 60.0f;
    io.AddMousePosEvent(x, y);
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, down);
    ImGui::NewFrame();
    touch_ui_begin_screen(&edit->ui, "##test_editor");
    pad_editor_draw(&edit->editor, &edit->ui, &edit->frame, edit->layout);
    touch_ui_end_screen();
    ImGui::Render();
}

// Down at (x, y), then moved by (dx, dy) and let go.
static void swipe(Edit* edit, float x, float y, float dx, float dy)
{
    frame(edit, x, y, false, nullptr);
    frame(edit, x, y, true, nullptr);
    frame(edit, x + dx * 0.5f, y + dy * 0.5f, true, nullptr);
    frame(edit, x + dx, y + dy, true, nullptr);
    frame(edit, x + dx, y + dy, false, nullptr);
    frame(edit, x + dx, y + dy, false, nullptr);
}

int main()
{
    headless_imgui_context(SCREEN_WIDTH * static_cast<float>(SCALE), SCREEN_HEIGHT * static_cast<float>(SCALE));
    ImGui::GetIO().ConfigInputTrickleEventQueue = false;   // a frame's position and button together
    pixel_font_init();
    Edit* edit = new Edit{};
    edit->ui.font = pixel_font_imgui_add();
    edit->ui.scale = SCALE;
    edit->ui.fingers = &edit->fingers;
    pad_layouts_init(&edit->layouts);
    PadPlacement place = pad_layouts_place(&edit->layouts, SCREEN_WIDTH, SCREEN_HEIGHT, 4.0f / 3.0f, 0.0f);
    edit->layout = pad_layouts_get(&edit->layouts, place.id);
    edit->frame = place.frame;
    PadEditor* editor = &edit->editor;
    editor->look = &edit->look;
    edit->layout->look = &edit->look;   // (the layout's own, as in both frontends)
    editor->buttons = &edit->buttons;
    editor->rounding = edit->layouts.rounding;
    editor->snap = false;
    pad_editor_open(editor);

    // The d-pad's middle, and a place under the menu with nothing on it.
    PadGroupEdit* dpad = &edit->layout->groups[static_cast<int32_t>(PadGroup::dpad)];
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
    pad_layout_group_rect(edit->layout, PadGroup::dpad, &x, &y, &width, &height);
    float on_x = pad_x(&edit->frame, x + width * 0.5f) * static_cast<float>(SCALE);
    float on_y = pad_y(&edit->frame, y + height * 0.5f) * static_cast<float>(SCALE);
    float off_x = SCREEN_WIDTH * 0.5f * static_cast<float>(SCALE);
    float off_y = 190.0f * static_cast<float>(SCALE);

    swipe(edit, on_x, on_y, 3.0f, 0.0f);
    check(editor->group_picked && editor->selected == PadGroup::dpad, "a tap picks");
    check(dpad->dx == 0.0f && dpad->dy == 0.0f, "a tap that wobbles moves nothing");

    swipe(edit, off_x, off_y, 0.0f, 0.0f);
    check(!editor->group_picked, "a tap where there is nothing unpicks");
    swipe(edit, on_x, on_y, 0.0f, 0.0f);
    swipe(edit, off_x, off_y, 40.0f, 0.0f);
    check(editor->group_picked, "a swipe where there is nothing doesn't");

    // A pinch there: the picked one grows, and stays picked when its fingers lift, one after the other.
    ImVec2 near = ImVec2(off_x + 40.0f, off_y);
    ImVec2 far = ImVec2(off_x + 60.0f, off_y);
    frame(edit, off_x, off_y, true, nullptr);
    frame(edit, off_x, off_y, true, &near);
    frame(edit, off_x, off_y, true, &far);
    check(dpad->scale > 1.0f, "a pinch where there is nothing resizes the picked one");
    frame(edit, off_x, off_y, true, nullptr);
    frame(edit, off_x, off_y, false, nullptr);
    check(editor->group_picked, "a pinch leaves it picked");
    swipe(edit, off_x, off_y, 0.0f, 0.0f);
    check(!editor->group_picked, "the next tap is a tap again");

    // The menu's end: kept while the picked one changes under it, chosen again after a drag.
    swipe(edit, on_x, on_y, 0.0f, 0.0f);
    check(!editor->menu_low, "the menu starts at the top, over the pad below");
    dpad->dy = -y;   // at the top, as if SIZE had grown it there
    dpad->dy -= edit->frame.y / edit->frame.dp_scale;
    frame(edit, off_x, off_y, false, nullptr);
    check(!editor->menu_low, "the menu stays while the picked one reaches it");
    dpad->dy = 0.0f;
    swipe(edit, on_x, on_y, 0.0f, 30.0f - on_y);
    check(dpad->dy < 0.0f, "a drag moves");
    check(editor->menu_low, "after a drag the menu comes back off what was moved");

    delete edit;
    ImGui::DestroyContext();
    return test_result("pad editor");
}
