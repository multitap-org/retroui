#include "pad_align.h"

#include <cmath>

bool pad_rects_overlap(const PadExtraRect* a, const PadExtraRect* b)
{
    return a->x < b->x + b->width && a->x + a->width > b->x && a->y < b->y + b->height && a->y + a->height > b->y;
}

// The way along the other one's side: to its start, its middle or its end, the
// nearest. Far from the three it stays, if it is still at its side; else false.
static bool line_up(float at, float size, float other_at, float other_size, float* shift)
{
    const float ways[3] = {other_at - at, other_at + (other_size - size) * 0.5f - at, other_at + other_size - size - at};
    *shift = ways[0];
    for (int32_t w = 1; w < 3; w++)
    {
        *shift = std::fabs(ways[w]) < std::fabs(*shift) ? ways[w] : *shift;
    }
    if (std::fabs(*shift) <= PAD_ALIGN_NEAR)
    {
        return true;
    }
    *shift = 0.0f;
    return at < other_at + other_size && at + size > other_at;
}

struct Best
{
    bool  found = false;
    float distance = 0.0f;
    float dx = 0.0f;
    float dy = 0.0f;
};

static void consider(const PadExtraRect* rects, uint32_t count, uint32_t moving, float width, float height, float dx, float dy,
                     Best* best)
{
    float distance = std::fabs(dx) + std::fabs(dy);
    if (std::fabs(dx) > PAD_ALIGN_NEAR || std::fabs(dy) > PAD_ALIGN_NEAR || (best->found && distance >= best->distance))
    {
        return;
    }
    PadExtraRect there = rects[moving];
    there.x += dx;
    there.y += dy;
    if (there.x < 0.0f || there.y < 0.0f || there.x + there.width > width || there.y + there.height > height)
    {
        return;
    }
    for (uint32_t i = 0; i < count; i++)
    {
        if (i != moving && pad_rects_overlap(&there, &rects[i]))
        {
            return;
        }
    }
    best->found = true;
    best->distance = distance;
    best->dx = dx;
    best->dy = dy;
}

bool pad_align(const PadExtraRect* rects, uint32_t count, uint32_t moving, float width, float height, float* dx, float* dy)
{
    const PadExtraRect* one = &rects[moving];
    Best best;
    for (uint32_t i = 0; i < count; i++)
    {
        const PadExtraRect* other = &rects[i];
        if (i == moving)
        {
            continue;
        }
        float along = 0.0f;
        if (line_up(one->y, one->height, other->y, other->height, &along))
        {
            consider(rects, count, moving, width, height, other->x + other->width + PAD_ALIGN_GAP - one->x, along, &best);
            consider(rects, count, moving, width, height, other->x - PAD_ALIGN_GAP - one->width - one->x, along, &best);
        }
        if (line_up(one->x, one->width, other->x, other->width, &along))
        {
            consider(rects, count, moving, width, height, along, other->y + other->height + PAD_ALIGN_GAP - one->y, &best);
            consider(rects, count, moving, width, height, along, other->y - PAD_ALIGN_GAP - one->height - one->y, &best);
        }
    }
    *dx = best.dx;
    *dy = best.dy;
    return best.found;
}
