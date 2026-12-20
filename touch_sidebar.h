#pragma once

// A sidebar from the right edge of a touch screen (piccolo's ☰ on its phone
// HOME, piccoletto's quick menu): it slides in over the screen, which dims as
// it comes and takes no taps; a tap on the dimmed part or the › in its
// header closes it. Its header sits where the screen's is (touch_header).
// Retro pixels, like touch_ui.
//
//   TouchSidebar side;                    // kept by the caller
//   touch_sidebar_open(&side, now_ms);    // when it opens
//   ...each frame while it's open:
//   float x, width;
//   if (touch_sidebar_begin(&ui, "##menu", &side, now_ms, &x, &width)) close it;
//   if (touch_sidebar_header(&ui, x, width, "MENU", false) == TouchSidebarTap::close) close it;
//   ... its list from touch_sidebar_top(&ui), between x and x + width ...
//   touch_sidebar_end();

#include <cstdint>

#include "touch_ui.h"

constexpr uint64_t TOUCH_SIDEBAR_SLIDE_MS = 120;          // how long it takes to slide in
constexpr uint32_t TOUCH_SIDEBAR_DIM      = 0x99000000u;  // over the screen behind, once in (60%)

struct TouchSidebar
{
    // Its width, a share of the screen's (piccolo's MAIN MENU: 90% upright,
    // as the QUICK MENU and SETTINGS (Andrés, 2026-12-20), 62% sideways;
    // piccoletto's quick menu 90% / 50%).
    float    share_portrait  = 0.9f;
    float    share_landscape = 0.62f;
    uint64_t opened_ms       = 0;   // when it opened: it slides in from then
};

// It opens now: it slides in from `now_ms`.
void touch_sidebar_open(TouchSidebar* sidebar, uint64_t now_ms);

// Its width on a screen of that size, whole retro pixels.
float touch_sidebar_width(const TouchSidebar* sidebar, float screen_width, float screen_height);

// Its left edge `eased` of the way in (0: just off the right edge, 1: in,
// against it), whole retro pixels.
float touch_sidebar_x(float screen_width, float sidebar_width, float eased);

// Opens its window (an overlay over the whole screen, so the screen behind
// takes no taps), dims the screen and draws its panel at where it has slid
// to by `now_ms`; *x and *width are the panel's. True when the dimmed part
// was tapped (close it). End with touch_sidebar_end().
bool touch_sidebar_begin(const TouchUi* ui, const char* id, const TouchSidebar* sidebar, uint64_t now_ms, float* x,
                         float* width);
void touch_sidebar_end();

enum class TouchSidebarTap
{
    none,
    back,    // ◀: back to the list it came from
    close,   // › or X
};

// What closes it, at the header's right.
enum class TouchSidebarClose
{
    arrow,   // ›: it slides away
    cross,   // X, as a window's close button
};

// Its header, at the screen header's height: `title` at the left, the size of
// the text (after ◀ when `back`), what closes it at the right. Returns what
// was tapped.
TouchSidebarTap touch_sidebar_header(const TouchUi* ui, float x, float width, const char* title, bool back,
                                     TouchSidebarClose close = TouchSidebarClose::arrow);

// Where its content starts, under its header.
float touch_sidebar_top(const TouchUi* ui);
