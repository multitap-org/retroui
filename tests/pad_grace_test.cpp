// pad_grace: SLIDE GRACE's rules without a layout (pad_grace.h): a button a
// finger slid off stays held for grace_ms, the d-pad only when the finger
// leaves its square, and a grace ends on time, when a finger holds the part
// again, or when its finger lifts. Crossings: a finger taking another part.

#include <cstdio>

#include "pad_grace.h"

static int g_failures = 0;

static void check(bool ok, const char* what)
{
    if (!ok)
    {
        std::printf("FAILED: %s\n", what);
        g_failures++;
    }
}

// Parts by bit: 0 = B, 1 = A, 2 = LEFT, 3 = UP (d-pad), 4 = a stick (not graceable).
constexpr uint32_t PART_B = 1u << 0;
constexpr uint32_t PART_A = 1u << 1;
constexpr uint32_t PART_LEFT = 1u << 2;
constexpr uint32_t PART_UP = 1u << 3;
constexpr uint32_t PART_STICK = 1u << 4;
constexpr uint32_t GRACEABLE = PART_B | PART_A | PART_LEFT | PART_UP;
constexpr uint32_t DPAD = PART_LEFT | PART_UP;

// One finger this frame.
static int32_t step(PadGrace* grace, uint64_t id, uint32_t parts, bool on_dpad, bool lifted, uint64_t now_ms)
{
    PadGraceTouch touch;
    touch.id = id;
    touch.parts = parts;
    touch.on_dpad = on_dpad;
    touch.lifted = lifted;
    return pad_grace_update(grace, &touch, 1, GRACEABLE, DPAD, now_ms);
}

static int32_t no_fingers(PadGrace* grace, uint64_t now_ms)
{
    return pad_grace_update(grace, nullptr, 0, GRACEABLE, DPAD, now_ms);
}

static void slide_b_to_a()
{
    PadGrace grace;
    grace.grace_ms = 200;
    check(step(&grace, 7, PART_B, false, false, 1000) == 0, "a first press is no crossing");
    check(grace.graced == 0, "nothing graced on a press");
    check(step(&grace, 7, PART_A, false, false, 1016) == 1, "B to A is a crossing");
    check(grace.graced == PART_B, "B held by grace while the finger is on A");
    check(step(&grace, 7, PART_A, false, false, 1100) == 0, "staying on A crosses nothing");
    check(grace.graced == PART_B, "B still held within the grace");
    step(&grace, 7, PART_A, false, false, 1215);
    check(grace.graced == PART_B, "B held until the last millisecond");
    step(&grace, 7, PART_A, false, false, 1216);
    check(grace.graced == 0, "B let go when the grace is up");
}

static void slide_back()
{
    PadGrace grace;
    grace.grace_ms = 200;
    step(&grace, 1, PART_B, false, false, 0);
    step(&grace, 1, PART_A, false, false, 16);
    check(step(&grace, 1, PART_B, false, false, 32) == 1, "back onto B is a crossing");
    check(grace.graced == PART_A, "back on B: B held by the finger, A now by grace");
}

static void gap_between()
{
    // A finger that leaves B over empty space and reaches A later still crosses.
    PadGrace grace;
    grace.grace_ms = 200;
    step(&grace, 1, PART_B, false, false, 0);
    check(step(&grace, 1, 0, false, false, 16) == 0, "off B onto nothing: no crossing yet");
    check(grace.graced == PART_B, "B held by grace over the gap");
    check(step(&grace, 1, PART_A, false, false, 32) == 1, "then onto A: a crossing");
    check(grace.graced == PART_B, "B still held");
}

static void lift_ends()
{
    PadGrace grace;
    grace.grace_ms = 200;
    step(&grace, 1, PART_B, false, false, 0);
    step(&grace, 1, PART_A, false, false, 16);
    step(&grace, 1, PART_A, false, true, 32);
    check(grace.graced == 0, "lifting the finger ends its grace");
    step(&grace, 2, PART_B, false, false, 48);
    step(&grace, 2, PART_A, false, false, 64);
    check(grace.graced == PART_B, "a new slide graces again");
    no_fingers(&grace, 80);
    check(grace.graced == 0, "a finger gone (no fingers handed) ends its grace");
}

static void off_means_off()
{
    PadGrace grace;
    grace.grace_ms = 0;
    step(&grace, 1, PART_B, false, false, 0);
    check(step(&grace, 1, PART_A, false, false, 16) == 1, "grace off: the crossing is still counted");
    check(grace.graced == 0, "grace off: B let go at once");
}

static void dpad()
{
    PadGrace grace;
    grace.grace_ms = 200;
    step(&grace, 1, PART_LEFT, true, false, 0);
    check(step(&grace, 1, PART_UP, true, false, 16) == 1, "LEFT to UP in the d-pad is a crossing");
    check(grace.graced == 0, "moving inside the d-pad: LEFT let go at once (no diagonal)");
    step(&grace, 1, 0, false, false, 32);
    check(grace.graced == PART_UP, "out of the d-pad: UP held by grace");
    step(&grace, 1, 0, false, false, 100);
    check(grace.graced == PART_UP, "still held while out");
    step(&grace, 1, PART_LEFT, true, false, 116);
    check(grace.graced == 0, "back in the d-pad: its direction is the finger's again");
    step(&grace, 1, 0, true, false, 132);
    check(grace.graced == 0, "into the d-pad's middle: nothing held by grace");
}

static void two_fingers()
{
    // A thumb slides B to A while another finger holds UP: each its own.
    PadGrace grace;
    grace.grace_ms = 200;
    PadGraceTouch touches[2];
    touches[0].id = 1;
    touches[0].parts = PART_B;
    touches[1].id = 2;
    touches[1].parts = PART_UP;
    touches[1].on_dpad = true;
    pad_grace_update(&grace, touches, 2, GRACEABLE, DPAD, 0);
    touches[0].parts = PART_A;
    pad_grace_update(&grace, touches, 2, GRACEABLE, DPAD, 16);
    check(grace.graced == PART_B, "B graced; UP is the other finger's, still held");
    touches[1].lifted = true;
    pad_grace_update(&grace, touches, 2, GRACEABLE, DPAD, 32);
    check(grace.graced == PART_B, "the other finger lifting leaves B's grace alone");
    // A part another finger still holds is no grace.
    PadGrace both;
    both.grace_ms = 200;
    touches[0].parts = PART_A;
    touches[1].id = 3;
    touches[1].parts = PART_A;
    touches[1].on_dpad = false;
    touches[1].lifted = false;
    pad_grace_update(&both, touches, 2, GRACEABLE, DPAD, 0);
    touches[0].parts = PART_B;
    pad_grace_update(&both, touches, 2, GRACEABLE, DPAD, 16);
    check(both.graced == 0, "A left by one finger but held by another: no grace");
}

static void not_graceable()
{
    PadGrace grace;
    grace.grace_ms = 200;
    step(&grace, 1, PART_STICK, false, false, 0);
    check(step(&grace, 1, PART_A, false, false, 16) == 0, "from a part that isn't graceable: no crossing");
    check(grace.graced == 0, "a part that isn't graceable never is");
}

int main()
{
    slide_b_to_a();
    slide_back();
    gap_between();
    lift_ends();
    off_means_off();
    dpad();
    two_fingers();
    not_graceable();
    if (g_failures != 0)
    {
        return 1;
    }
    std::printf("pad grace: all checks passed\n");
    return 0;
}
