#pragma once

// The button guide's line (piccolo's B6), drawn: what the buttons do now, at
// the screen's bottom right ("A OK  B BACK"), after the ports' tabs or as a
// side panel's last row. Shared by piccolo and piccoletto: the frontend says
// what the items are, with its own words and its controller's own key names
// (already translated), and this draws them. Takes no input.
//
// Where it shows is the frontend's, by one rule (Andrés): always on the
// desktop; on a phone only with a gamepad or a real keyboard connected, never
// for touch.

#include <cstdint>

#include "retro_ui_font.h"

// Which RetroPad face button a key is (its color on the line, r2a074): A
// east, B south, X north, Y west; none: a key, a shoulder, START...
enum class GuideBarFace
{
    none,
    a,
    b,
    x,
    y,
};

// A picture in place of key names.
enum class GuideBarGlyph
{
    none,
    mouse_left,    // a mouse with its left button lit
    mouse_wheel,   // ...its wheel
    mouse_right,   // ...its right button
};

struct GuideBarItem
{
    GuideBarGlyph glyph = GuideBarGlyph::none;   // else the keys
    const char*   keys[2] = {nullptr, nullptr};  // the keys' names, as the controller labels them
    GuideBarFace  faces[2] = {GuideBarFace::none, GuideBarFace::none};
    uint32_t      key_count = 0;
    const char*   word = "";        // what they do ("OK", "BACK"...)
    bool          hold = false;     // the hold ring before its keys: it acts when held
    float         held = 0.0f;      // ...how much of the hold is done (0..1; 0: not held, the keys lit while above)
    bool          extra = false;    // goes first when the line doesn't fit
};

constexpr uint32_t GUIDE_BAR_ITEMS_MAX = 8;
constexpr uint32_t GUIDE_BAR_NOTE_MAX = 96;

struct GuideBar
{
    bool         shown = false;
    bool         strip = false;   // a phone's screens end above the line, which has a background of its own
    GuideBarItem items[GUIDE_BAR_ITEMS_MAX];
    uint32_t     count = 0;
    const char*  tail = "";       // dimmed after the items, on the last line ("(RETROPAD LAYOUT)"); "": none
    // In the items' place when there are none: a note (with a countdown ring
    // before it, 0..1; below 0: none), cut in two at a space upright when too wide.
    const char*  note = "";
    float        note_ring = -1.0f;
    // Or a line of text instead of the items (PRESS START TO PLAY): `text`,
    // or `text_short` where `text` doesn't fit (or is ""). Its keys are chips (key_text_mark).
    const char*  text = "";
    const char*  text_short = "";
};

// From `left` to `right` (retro pixels), right aligned, over everything at
// the screen's bottom (`screen_height`, retro pixels). `row`: the side
// panel's row is already drawn under it. Sets retro_ui_set_guide_height to the
// lines it takes (0 when not shown). Upright (taller than wide), a line that
// doesn't fit takes two, with no short forms (Andrés, r2a046); elsewhere
// what doesn't fit goes, the extra items first, then from the end.
void guide_bar_draw(const GuideBar* bar, RetroUiFont* pixel_font, int32_t scale, float left, float right,
                    float screen_height, bool row);
