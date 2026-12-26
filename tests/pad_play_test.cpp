// pad_layout_play: the touch pad played without drawing it (retroui A2). The
// RetroPad is rebuilt from the fingers each time it is played, so a lifted
// finger lets go even on a frame nothing draws, and a finger that goes down on
// a stick owns it.

#include <cstring>

#include "pad_layouts.h"
#include "retropad.h"
#include "settings_file.h"
#include "touch_fingers.h"
#include "touch_ui.h"
#include "test_check.h"

static bool pressed(const RetroPad* pad, RetroPadButton button)
{
    return (pad->buttons & (1u << static_cast<uint32_t>(button))) != 0;
}

static int32_t find_part(const PadLayout* layout, const char* id)
{
    for (int32_t i = 0; i < layout->count; i++)
    {
        if (std::strcmp(layout->parts[i].id, id) == 0)
        {
            return i;
        }
    }
    return -1;
}

// A part's middle on the screen (window pixels at scale 1).
static void part_middle(const PadLayout* layout, const PadFrame* frame, int32_t part, float* x, float* y)
{
    float left = 0.0f;
    float top = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
    pad_layout_part_rect(layout, part, &left, &top, &width, &height);
    *x = pad_x(frame, left + width * 0.5f);
    *y = pad_y(frame, top + height * 0.5f);
}

static void put_finger(TouchFingers* fingers, uint64_t id, float x, float y)
{
    TouchFinger* finger = &fingers->fingers[fingers->count];
    *finger = TouchFinger{};
    finger->id = id;
    finger->x = x;
    finger->y = y;
    finger->began = true;
    fingers->count++;
}

// SLIDE GRACE (pad_grace.h) through the layout: a thumb sliding from B onto
// A keeps B pressed for the grace; out of the d-pad keeps its direction.
static void slide_grace(PadLayout* layout, const PadFrame* frame)
{
    int32_t a = find_part(layout, "##a");
    int32_t b = find_part(layout, "##b");
    int32_t left = find_part(layout, "##left");
    check(a >= 0 && b >= 0 && left >= 0, "the portrait gamepad has A, B and LEFT");
    if (a < 0 || b < 0 || left < 0)
    {
        return;
    }
    TouchFingers fingers;
    RetroPad pad;
    TouchUi ui;
    ui.scale = 1;
    ui.fingers = &fingers;
    ui.pad = &pad;
    ui.pad_grace_ms = 200;

    float b_x = 0.0f;
    float b_y = 0.0f;
    float a_x = 0.0f;
    float a_y = 0.0f;
    part_middle(layout, frame, b, &b_x, &b_y);
    part_middle(layout, frame, a, &a_x, &a_y);
    put_finger(&fingers, 10, b_x, b_y);
    ui.now_ms = 1000;
    pad_layout_play(&ui, frame, layout);
    check(pressed(&pad, RetroPadButton::b) && fingers.crossings == 0, "B pressed, no crossing");
    touch_fingers_end_frame(&fingers);

    // The thumb slides onto A.
    fingers.fingers[0].x = a_x;
    fingers.fingers[0].y = a_y;
    ui.now_ms = 1016;
    pad_layout_play(&ui, frame, layout);
    check(pressed(&pad, RetroPadButton::a) && pressed(&pad, RetroPadButton::b), "B onto A: both pressed (B by grace)");
    check(fingers.crossings == 1, "the slide is one crossing");
    check(layout->grace.graced == (1u << static_cast<uint32_t>(b)), "B is the part held by grace");
    check((layout->held & (1u << static_cast<uint32_t>(b))) != 0, "B drawn held");
    touch_fingers_end_frame(&fingers);

    ui.now_ms = 1300;
    pad_layout_play(&ui, frame, layout);
    check(pressed(&pad, RetroPadButton::a) && !pressed(&pad, RetroPadButton::b), "after the grace only A");
    check(layout->grace.graced == 0, "nothing held by grace");
    touch_fingers_end_frame(&fingers);

    // Grace off (0): B lets go at once, the crossing still counts.
    ui.pad_grace_ms = 0;
    fingers.fingers[0].x = b_x;
    fingers.fingers[0].y = b_y;
    ui.now_ms = 1316;
    pad_layout_play(&ui, frame, layout);
    touch_fingers_end_frame(&fingers);
    fingers.fingers[0].x = a_x;
    fingers.fingers[0].y = a_y;
    ui.now_ms = 1332;
    pad_layout_play(&ui, frame, layout);
    check(pressed(&pad, RetroPadButton::a) && !pressed(&pad, RetroPadButton::b), "grace off: only A");
    check(fingers.crossings == 1, "grace off: the crossing still counts");
    fingers.fingers[0].lifted = true;
    pad_layout_play(&ui, frame, layout);
    touch_fingers_end_frame(&fingers);

    // LEFT, then out of the d-pad's square to the screen's left edge: LEFT
    // held by grace; back on LEFT it's the finger's again.
    ui.pad_grace_ms = 200;
    float left_x = 0.0f;
    float left_y = 0.0f;
    part_middle(layout, frame, left, &left_x, &left_y);
    put_finger(&fingers, 11, left_x, left_y);
    ui.now_ms = 2000;
    pad_layout_play(&ui, frame, layout);
    check(pressed(&pad, RetroPadButton::left), "LEFT pressed");
    touch_fingers_end_frame(&fingers);
    fingers.fingers[0].x = 0.0f;
    ui.now_ms = 2016;
    pad_layout_play(&ui, frame, layout);
    check(pressed(&pad, RetroPadButton::left), "out of the d-pad: LEFT kept by grace");
    touch_fingers_end_frame(&fingers);
    fingers.fingers[0].lifted = true;
    ui.now_ms = 2032;
    pad_layout_play(&ui, frame, layout);
    touch_fingers_end_frame(&fingers);
    ui.now_ms = 2048;
    pad_layout_play(&ui, frame, layout);
    check(!pressed(&pad, RetroPadButton::left), "the finger lifted: LEFT let go");
}

// A controller's own arrangement: the second d-pad's arms play its own buttons,
// two at once in a corner; a key of the keypad pushes the stick; between the
// only two face buttons, both.
static void arranged()
{
    PadLayouts* layouts = new PadLayouts{};
    pad_layouts_init(layouts);
    PadArrangement arrangement;
    arrangement.edits = "test";
    pad_arrangement_set(&arrangement, "face", "two");
    pad_arrangement_set(&arrangement, "buttons", "y:1 r:2");
    pad_arrangement_set(&arrangement, "dpad2", "right l2 l3 r2 r3");
    pad_arrangement_set(&arrangement, "keypad", "x:2 ly:9");
    SettingsFile none;
    pad_layouts_arrange(layouts, &arrangement, &none);
    PadLayout* layout = pad_layouts_get(layouts, PadLayoutId::arranged_overlay_landscape);
    PadFrame frame = pad_frame_fit_into(layout->width, layout->height, 0.0f, 0.0f, 422.0f, 195.0f);
    TouchFingers fingers;
    RetroPad pad;
    TouchUi ui;
    ui.scale = 1;
    ui.fingers = &fingers;
    ui.pad = &pad;

    float up_x = 0.0f;
    float up_y = 0.0f;
    float left_x = 0.0f;
    float left_y = 0.0f;
    part_middle(layout, &frame, find_part(layout, "##l2"), &up_x, &up_y);
    part_middle(layout, &frame, find_part(layout, "##r2"), &left_x, &left_y);
    put_finger(&fingers, 1, up_x, up_y);
    pad_layout_play(&ui, &frame, layout);
    check(pad.buttons == 1u << static_cast<uint32_t>(RetroPadButton::l2), "the second d-pad's up is L2, and no direction");
    fingers.count = 0;
    put_finger(&fingers, 2, left_x, up_y);
    pad_layout_play(&ui, &frame, layout);
    check(pressed(&pad, RetroPadButton::l2) && pressed(&pad, RetroPadButton::r2), "its corner: up and left");
    check(pad_layout_part_at(&frame, layout, left_x, up_y), "its corner is the pad's");

    float key_x = 0.0f;
    float key_y = 0.0f;
    part_middle(layout, &frame, find_part(layout, "##ly"), &key_x, &key_y);
    fingers.count = 0;
    put_finger(&fingers, 3, key_x, key_y);
    pad_layout_play(&ui, &frame, layout);
    check(pad.buttons == 0 && pad.analog[0][1] > 30000 && pad.analog[0][0] == 0, "the key 9 pushes the left stick");

    float one_x = 0.0f;
    float one_y = 0.0f;
    float two_x = 0.0f;
    float two_y = 0.0f;
    part_middle(layout, &frame, find_part(layout, "##y"), &one_x, &one_y);
    part_middle(layout, &frame, find_part(layout, "##r"), &two_x, &two_y);
    fingers.count = 0;
    put_finger(&fingers, 4, (one_x + two_x) * 0.5f, (one_y + two_y) * 0.5f);
    pad_layout_play(&ui, &frame, layout);
    check(pressed(&pad, RetroPadButton::y) && pressed(&pad, RetroPadButton::r), "between the only two buttons: both");
    delete layouts;
}

int main()
{
    PadLayouts* layouts = new PadLayouts{};
    pad_layouts_init(layouts);
    PadLayout* layout = pad_layouts_get(layouts, PadLayoutId::gamepad_portrait);
    PadFrame frame = pad_frame_fit_into(layout->width, layout->height, 0.0f, 0.0f, 195.0f, 420.0f);

    TouchFingers fingers;
    RetroPad pad;
    TouchUi ui;
    ui.scale = 1;
    ui.fingers = &fingers;
    ui.pad = &pad;

    int32_t a = find_part(layout, "##a");
    int32_t stick = find_part(layout, "##lstick");
    check(a >= 0 && stick >= 0, "the portrait gamepad has A and the left stick");
    if (a < 0 || stick < 0)
    {
        delete layouts;
        return 1;
    }

    // Frame 1: a finger on A.
    float a_x = 0.0f;
    float a_y = 0.0f;
    part_middle(layout, &frame, a, &a_x, &a_y);
    put_finger(&fingers, 1, a_x, a_y);
    pad_layout_play(&ui, &frame, layout);
    check(pressed(&pad, RetroPadButton::a), "a finger on A presses A, without drawing");
    check(fingers.presses == 1, "A newly held counts one press");
    check((layout->held & (1u << static_cast<uint32_t>(a))) != 0, "A is in the layout's held parts");
    touch_fingers_end_frame(&fingers);

    // Frame 2: the finger still there: A stays, no new press.
    pad_layout_play(&ui, &frame, layout);
    check(pressed(&pad, RetroPadButton::a), "A held on the next frame");
    check(fingers.presses == 0, "A held again is no new press");

    // Frame 3: the finger lifted and gone; nothing draws this frame. The pad
    // must let go of A (it used to keep it until a draw cleared it).
    fingers.count = 0;
    pad_layout_play(&ui, &frame, layout);
    check(!pressed(&pad, RetroPadButton::a), "A lets go when the finger is gone, without drawing");
    check(layout->held == 0, "nothing held");

    // Fingers covered (a sheet over the pads): nothing pressed either.
    ui.fingers = nullptr;
    pad.buttons = 0xFFFFu;
    pad_layout_play(&ui, &frame, layout);
    check(pad.buttons == 0, "no fingers: an empty pad");
    ui.fingers = &fingers;

    // A finger that goes down on the stick, right of its middle, owns it and
    // pushes the axis right.
    float stick_x = 0.0f;
    float stick_y = 0.0f;
    part_middle(layout, &frame, stick, &stick_x, &stick_y);
    put_finger(&fingers, 2, stick_x + 10.0f, stick_y);
    pad_layout_play(&ui, &frame, layout);
    check(fingers.fingers[0].owner == layout->parts[stick].id, "the stick owns the finger that went down on it");
    check(pad.analog[0][0] > 0 && pad.analog[0][1] == 0, "the stick pushed right");
    check(layout->finger_stick[0][0] > 0.0f, "the drawing gets the stick's position");
    check(layout->played, "the frame is marked played (the draw doesn't play it again)");

    slide_grace(layout, &frame);
    arranged();

    delete layouts;
    return test_result("pad play");
}
