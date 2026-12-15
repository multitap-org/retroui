#pragma once

// SLIDE GRACE on the touch pads (Andrés, 2026-12-06, refined 2026-12-15): a
// button a finger slides off stays pressed for a while, so a thumb can roll
// from B onto A and keep B (run + jump) without oversized zones, or slip out
// of the d-pad and come back without losing the direction. And the slides
// themselves: a finger that crosses onto another button is counted, so the
// frontend can buzz differently than for a fresh press.
//
// The rules, one frame at a time (pad_grace_update):
//   - A part a finger held last frame and doesn't now, while that finger is
//     still down, is held by grace until `grace_ms` from now. Only the
//     `graceable` parts (pad_layout_play: the buttons, not the sticks nor
//     the middle row). 0 ms: never.
//   - The d-pad is one control: moving inside its square changes the
//     direction at once (a grace there would turn every change into a
//     diagonal). Its directions are held by grace only when the finger
//     leaves the square, and that grace ends as soon as the finger is back
//     in it (the finger tells the direction again).
//   - A grace ends when its time is up, when a finger holds the part again,
//     or when the finger that left it lifts (letting go is letting go).
//   - A crossing: a finger takes a part it didn't hold the last time it held
//     anything (B to A, LEFT to UP-LEFT, back onto a button held by grace).
//     A finger's first press isn't one.
//
// No GUI and no clock of its own: the frontend hands the time (TouchUi::now_ms).

#include <cstdint>

#include "touch_fingers.h"

constexpr int32_t PAD_GRACE_PARTS = 32;   // a bit per part, as PadLayout::held

// One finger this frame, as pad_layout_play saw it.
struct PadGraceTouch
{
    uint64_t id      = 0;
    uint32_t parts   = 0;       // the parts it holds (a bit each)
    bool     on_dpad = false;   // inside the d-pad's square (its middle too)
    bool     lifted  = false;   // came up this frame
};

// A finger as last seen.
struct PadGraceFinger
{
    uint64_t id         = 0;
    uint32_t parts      = 0;   // what it held last frame
    uint32_t last_parts = 0;   // what it held the last time it held anything (crossings)
};

struct PadGrace
{
    uint32_t       grace_ms = 0;                        // set by the frontend each frame; 0 = off
    uint32_t       graced = 0;                          // the parts held by grace now (no finger on them)
    uint64_t       until_ms[PAD_GRACE_PARTS] = {};      // a graced part's end
    uint64_t       by_finger[PAD_GRACE_PARTS] = {};     // the finger that left it
    PadGraceFinger fingers[TOUCH_MAX_FINGERS] = {};
    int32_t        finger_count = 0;
};

// One frame: the fingers now (`count` of them), the parts that may be held by
// grace and, among them, the d-pad's. Sets grace->graced; returns how many
// fingers crossed onto another part.
int32_t pad_grace_update(PadGrace* grace, const PadGraceTouch* touches, int32_t count, uint32_t graceable, uint32_t dpad,
                         uint64_t now_ms);
