// EDIT LAYOUT's SNAP between the pad's things (pad_align.h): beside another, over
// or under it, in line with it; never on a third one, off the screen or from far.

#include "pad_align.h"

#include <cmath>

#include "test_check.h"

static PadExtraRect rect(float x, float y, float side)
{
    PadExtraRect r;
    r.x = x;
    r.y = y;
    r.width = side;
    r.height = side;
    return r;
}

static bool goes(const PadExtraRect* rects, uint32_t count, float x, float y)
{
    float dx = 0.0f;
    float dy = 0.0f;
    return pad_align(rects, count, 0, 420.0f, 195.0f, &dx, &dy) && std::fabs(rects[0].x + dx - x) < 0.01f &&
           std::fabs(rects[0].y + dy - y) < 0.01f;
}

int main()
{
    PadExtraRect rects[3] = {rect(128.0f, 97.0f, 22.0f), rect(100.0f, 100.0f, 22.0f), rect(300.0f, 20.0f, 22.0f)};
    check(goes(rects, 3, 126.0f, 100.0f), "at its right, in line, the space between them");
    rects[0] = rect(118.0f, 102.0f, 22.0f);
    check(goes(rects, 3, 126.0f, 100.0f), "a little over its side: pushed out");
    rects[0] = rect(103.0f, 129.0f, 22.0f);
    check(goes(rects, 3, 100.0f, 126.0f), "under it");
    rects[0] = rect(71.0f, 95.0f, 22.0f);
    check(goes(rects, 3, 74.0f, 100.0f), "at its left");
    rects[0] = rect(180.0f, 100.0f, 22.0f);
    float dx = 1.0f;
    float dy = 1.0f;
    check(!pad_align(rects, 3, 0, 420.0f, 195.0f, &dx, &dy) && dx == 0.0f && dy == 0.0f, "far from all: it stays");
    // Beside a tall one, by its middle third: only sideways.
    rects[1] = rect(100.0f, 40.0f, 100.0f);
    rects[0] = rect(207.0f, 58.0f, 22.0f);
    check(goes(rects, 3, 204.0f, 58.0f), "beside a big one, where it is along it");
    // The place it would take is a third one's.
    rects[1] = rect(100.0f, 100.0f, 22.0f);
    rects[2] = rect(140.0f, 100.0f, 22.0f);
    rects[0] = rect(128.0f, 101.0f, 22.0f);
    check(!goes(rects, 3, 126.0f, 100.0f), "not onto another");
    rects[1] = rect(396.0f, 100.0f, 22.0f);
    rects[0] = rect(398.0f, 70.0f, 22.0f);
    rects[2] = rect(20.0f, 20.0f, 22.0f);
    check(goes(rects, 3, 396.0f, 74.0f), "over it, at the screen's edge");
    return test_result("pad align");
}
