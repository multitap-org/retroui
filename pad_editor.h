#pragma once

// EDIT LAYOUT: drag any group of the pad (d-pad, buttons, a stick...) to move
// it, - / + resizes the picked group, OPACITY - / + the whole layout (for
// overlays; with a frontend's PadLook, LOOK instead, which has the toolbar for
// itself while it is on: FILL, BORDER, LABELS, BACKGROUND and SMOOTH, for
// every layout), ROUNDING the picked thing's corners (the same in every layout), DELETE takes the picked group away
// (Andrés, 2026-12-26), SNAP keeps the groups' moves on an 8 dp grid and lines up a loose button, or
// the frontend's block, with what it is let go near (pad_align.h), RESET puts everything
// back, DONE leaves (the app saves). Two fingers anywhere pinch the picked
// group's size (dragging stops while they're down).
//
// The toolbar covers as little of the pad as it can (Andrés, 2026-12-26: "el
// editor tapa el overlay"): it has the menus' rows, the look's only while
// LOOK is on; it goes at the top, between the shoulders or over the
// picture, or at the bottom when that covers less, never on the picked group
// if it can; it is away while something is dragged or pinched; and its arrow
// leaves only its title, to reach what is under it (Andrés, 2026-12-26).
//
// With a frontend's PadExtras it also moves, sizes and deletes the loose
// buttons, menus and mouse areas, and asks the frontend for a new one or for
// the window that changes the picked one (PadEditorRequest).

#include <cstdint>

#include "pad_extras_view.h"
#include "pad_layout.h"
#include "touch_ui.h"

// The editor's words, from the frontend (its language); English until it
// sets them. groups[]: each PadGroup's name, shown while it is picked.
struct PadEditorText
{
    const char* title      = "EDIT LAYOUT";
    const char* opacity    = "OPACITY";
    const char* look       = "LOOK";       // OPACITY's button with a PadLook
    const char* fill       = "FILL";
    const char* border     = "BORDER";
    const char* labels     = "LABELS";
    const char* background = "BACKGROUND";
    const char* rounding   = "ROUNDING";
    const char* smooth     = "SMOOTH";
    const char* snap       = "SNAP";
    const char* reset      = "RESET";
    const char* done       = "DONE";
    const char* add_button = "+ BUTTON";
    const char* add_menu   = "+ MENU";
    const char* add_area   = "+ MOUSE";
    const char* change     = "EDIT";
    const char* remove     = "DELETE";
    const char* block      = "MENU ROW";   // the frontend's block (PadEditorBlock)
    const char* groups[PAD_GROUP_COUNT] = {"L SHOULDERS", "R SHOULDERS", "D-PAD",      "BUTTONS",
                                           "SELECT / START", "LEFT STICK", "RIGHT STICK", "SECOND D-PAD", "KEYPAD"};
};

// Something of the frontend's that moves too (piccolo's squares): drawn by it,
// outlined and dragged here.
struct PadEditorBlock
{
    PadExtraRect rect;            // retro pixels
    float        dx = 0.0f;       // dragged this much this frame, window pixels
    float        dy = 0.0f;
    bool         reset = false;   // RESET: back to its own place
    float*       rounding = nullptr;   // its corners, 0..1; nullptr: it has none
};

enum class PadEditorRequest
{
    none,
    add_button,
    add_menu,
    add_area,
    change,   // the picked one (PadEditor::picked)
};

struct PadEditor
{
    bool     active   = false;
    PadGroup selected = PadGroup::dpad;
    bool     snap     = true;
    bool     pinching       = false;
    float    pinch_distance = 0.0f;   // between the two fingers when the pinch began
    float    pinch_scale    = 1.0f;   // the group's size then
    bool     dragging       = false;  // something was moving last frame: no toolbar
    bool     opacities      = false;  // OPACITY (LOOK) is on: its rows show
    bool     collapsed      = false;  // only the toolbar's title shows
    // The frontend's look (PadLook): its sliders change it; `look_changed`
    // says so (the frontend keeps it and clears the flag). nullptr: OPACITY.
    PadLook* look         = nullptr;
    bool     look_changed = false;
    float*   rounding     = nullptr;   // the groups' corners (PadLayouts::rounding), changed here; nullptr: none
    PadEditorText text;
    // The frontend's loose buttons; nullptr: it has none to edit.
    PadExtras*                        extras = nullptr;
    const std::vector<PadExtraFaces>* faces = nullptr;
    const PadGlyphs*                  glyphs = nullptr;
    int32_t                           picked = -1;   // the extra picked; -1: a group of the pad is
    PadEditorRequest                  request = PadEditorRequest::none;   // this frame's
    PadEditorBlock*                   block = nullptr;   // nullptr: none
    bool                              block_picked = false;   // it is picked (and no extra)
};

// Draws the layout being edited instead of playing it. True when DONE was tapped.
bool pad_editor_draw(PadEditor* editor, const TouchUi* ui, const PadFrame* frame, PadLayout* layout);
