// pad_layout_play: the touch pad played without drawing it (retroui A2). The
// RetroPad is rebuilt from the fingers each time it is played, so a lifted
// finger lets go even on a frame nothing draws, and a finger that goes down on
// a stick owns it.

#include <cstdio>
#include <cstring>

#include "pad_layouts.h"
#include "retropad.h"
#include "touch_fingers.h"
#include "touch_ui.h"

static int g_failures = 0;

static void check(bool ok, const char* what)
{
    if (!ok)
    {
        std::printf("FAILED: %s\n", what);
        g_failures++;
    }
}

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

    delete layouts;
    if (g_failures != 0)
    {
        return 1;
    }
    std::printf("pad play: all checks passed\n");
    return 0;
}
