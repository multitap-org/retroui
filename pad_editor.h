#pragma once

// EDIT LAYOUT: drag any group of the pad (d-pad, buttons, a stick...) to move
// it, SIZE - / + resizes the picked group, OPACITY - / + the whole layout
// (for overlays; with a frontend's PadLook, four sliders instead: FILL,
// BORDER, LABELS and BACKGROUND, for every layout), SNAP keeps moves on an 8 dp grid, RESET puts everything
// back, DONE leaves (the app saves). The toolbar sits at the top or the
// bottom, away from the picked group. Two fingers anywhere pinch the
// picked group's size (dragging stops while they're down).

#include <cstdint>

#include "pad_layout.h"
#include "touch_ui.h"

// The editor's words, from the frontend (its language); English until it
// sets them. groups[]: each PadGroup's name, shown while it is picked.
struct PadEditorText
{
    const char* title      = "EDIT LAYOUT";
    const char* size       = "SIZE";
    const char* opacity    = "OPACITY";
    const char* fill       = "FILL";
    const char* border     = "BORDER";
    const char* labels     = "LABELS";
    const char* background = "BACKGROUND";
    const char* snap       = "SNAP";
    const char* reset      = "RESET";
    const char* done       = "DONE";
    const char* groups[PAD_GROUP_COUNT] = {"L SHOULDERS", "R SHOULDERS", "D-PAD",      "BUTTONS",
                                           "SELECT / START", "LEFT STICK", "RIGHT STICK"};
};

struct PadEditor
{
    bool     active   = false;
    PadGroup selected = PadGroup::dpad;
    bool     snap     = true;
    bool     pinching       = false;
    float    pinch_distance = 0.0f;   // between the two fingers when the pinch began
    float    pinch_scale    = 1.0f;   // the group's size then
    // The frontend's look (PadLook): its sliders change it; `look_changed`
    // says so (the frontend keeps it and clears the flag). nullptr: OPACITY.
    PadLook* look         = nullptr;
    bool     look_changed = false;
    PadEditorText text;
};

// Draws the layout being edited instead of playing it. True when DONE was tapped.
bool pad_editor_draw(PadEditor* editor, const TouchUi* ui, const PadFrame* frame, PadLayout* layout);
