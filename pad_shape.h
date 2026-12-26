#pragma once

// The touch overlay's shapes: a box whose corners go from square to round
// (EDIT LAYOUT's ROUNDING; Andrés, 2026-12-26), in steps of a retro pixel or,
// with SMOOTH, with soft edges. Window pixels; drawn in ImGui's current window.

#include <cstdint>

#include "pad_layout.h"   // PadLook, PadSide

struct PadShape
{
    float   x = 0.0f;
    float   y = 0.0f;
    float   width = 0.0f;
    float   height = 0.0f;
    float   radius = 0.0f;
    float   pixel = 1.0f;    // a step's side, and the outline's thickness: a retro pixel
    bool    smooth = false;
    PadSide open = PadSide::none;   // this side has no outline, and its two corners are square
};

// The box with the look's corners: its radius goes up to half its shorter side
// (a circle, or a pill). nullptr: square.
PadShape pad_shape(float x, float y, float width, float height, float pixel, const PadLook* look, PadSide open);

void pad_shape_fill(const PadShape* shape, uint32_t argb);
// Inside its edges, a pixel thick; no pixel is drawn twice (it may be see-through).
void pad_shape_outline(const PadShape* shape, uint32_t argb);

// How far a circle's edge is from the box's side, `row` steps (from 0) into a corner of `radius`; whole steps.
float pad_shape_inset(float radius, float pixel, int32_t row);
