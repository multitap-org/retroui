#pragma once

// A knob of whole retro pixels (IMAGE SETTINGS' TV): its name over it, marks
// around it lit from its start value to its value, the value under it.
//
//   mouse     drag (right and up raise it), wheel, double click: its start value
//   touch     drag sideways only
//   keys      A / Enter takes it (*turning), left and right turn it while it is
//             taken, A / Enter lets it go (the caller, on B: *turning = false)
//
// Positions in retro pixels from the screen's top left, as touch_ui's.

#include <cstdint>

#include "touch_ui.h"

constexpr float TOUCH_KNOB_MARKS = 5.0f;      // the marks and the focus' ring, past the radius
constexpr float TOUCH_KNOB_TEXT_GAP = 2.0f;   // between them and the name or the value

struct TouchKnob
{
    const char* label  = "";
    const char* format = "%.2f";
    float min   = 0.0f;
    float max   = 1.0f;
    float start = 0.0f;     // its value when nothing changed it: the marks' zero
    float step  = 0.01f;    // a wheel's notch, a press of left or right
    float radius = 11.0f;   // whole retro pixels
    float name_lines = 1.0f;   // the names' lines over the knob (TouchKnobRow)
    float name_line  = 0.0f;   // its name's, from the top
    bool  enabled = true;   // false: grey, takes nothing
};

struct TouchKnobResult
{
    bool changed = false;
    bool reset   = false;   // double clicked: back to its start value
    bool focused = false;   // the keys' focus is on it
};

// Its whole height: the name, the knob, the value.
float touch_knob_height(const TouchUi* ui, float radius, float name_lines);
// The width its name takes.
float touch_knob_label_width(const TouchUi* ui, const char* label);

// Centered on `x`, from `y` down, its drag area `width` wide. `*value` changes
// with it.
void touch_knob(const TouchUi* ui, const char* id, float x, float y, float width, const TouchKnob* knob, float* value,
                bool* turning, TouchKnobResult* result);

// Knobs side by side, equally apart, centered as a group whatever their names'
// widths. Names that would touch go on two lines, one up and one down.
struct TouchKnobRow
{
    float pitch = 0.0f;        // from one's middle to the next's
    float name_lines = 1.0f;
};
// `names`: the names' widths (no ImGui; tests).
TouchKnobRow touch_knob_row(const float* names, uint32_t count, float radius, float width);

// The angle of a value, radians, clockwise from the right: 270 degrees from the
// bottom left to the bottom right (no ImGui; tests).
float touch_knob_angle(float value, float min, float max);
// A drag of that many retro pixels: the whole range in TOUCH_KNOB_DRAG.
constexpr float TOUCH_KNOB_DRAG = 100.0f;
float touch_knob_dragged(float from, float pixels, float min, float max);
