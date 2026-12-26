#pragma once

// EDIT LAYOUT's SNAP between the things on the pad (Andrés, 2026-12-26: "si lo
// muevo cerca de otro se alinean automáticamente dejando un pequeño espacio"):
// one let go near another goes beside it, over it or under it, with the space
// the squares over the game have between them, and in line with it. Retro
// pixels. No GUI.

#include <cstdint>

#include "pad_extras.h"

constexpr float PAD_ALIGN_GAP  = 4.0f;    // left between them
constexpr float PAD_ALIGN_NEAR = 10.0f;   // how far one may be from its place to go to it

// How far to move `moving` (one of `rects`, by its index) to line it up with the
// nearest of the others; false: none is near, or there it would be off the
// `width` x `height` screen or on another.
bool pad_align(const PadExtraRect* rects, uint32_t count, uint32_t moving, float width, float height, float* dx, float* dy);

bool pad_rects_overlap(const PadExtraRect* a, const PadExtraRect* b);
