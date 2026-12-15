#include "pad_grace.h"

static const PadGraceFinger* find_finger(const PadGrace* grace, uint64_t id)
{
    for (int32_t i = 0; i < grace->finger_count; i++)
    {
        if (grace->fingers[i].id == id)
        {
            return &grace->fingers[i];
        }
    }
    return nullptr;
}

static bool touch_present(const PadGraceTouch* touches, int32_t count, uint64_t id)
{
    for (int32_t i = 0; i < count; i++)
    {
        if (touches[i].id == id && !touches[i].lifted)
        {
            return true;
        }
    }
    return false;
}

// Ends the graces among `parts` that finger `id` started.
static void end_graces(PadGrace* grace, uint64_t id, uint32_t parts)
{
    for (int32_t b = 0; b < PAD_GRACE_PARTS; b++)
    {
        uint32_t bit = 1u << static_cast<uint32_t>(b);
        if ((grace->graced & bit) != 0 && (parts & bit) != 0 && grace->by_finger[b] == id)
        {
            grace->graced &= ~bit;
        }
    }
}

int32_t pad_grace_update(PadGrace* grace, const PadGraceTouch* touches, int32_t count, uint32_t graceable, uint32_t dpad,
                         uint64_t now_ms)
{
    uint32_t held = 0;
    for (int32_t i = 0; i < count; i++)
    {
        held |= touches[i].parts;
    }
    // Fingers gone since last frame (lifted then dropped, or the pad took
    // none): their graces end.
    for (int32_t i = 0; i < grace->finger_count; i++)
    {
        if (!touch_present(touches, count, grace->fingers[i].id))
        {
            end_graces(grace, grace->fingers[i].id, 0xFFFFFFFFu);
        }
    }
    int32_t crossings = 0;
    PadGraceFinger seen[TOUCH_MAX_FINGERS] = {};
    int32_t seen_count = 0;
    for (int32_t i = 0; i < count; i++)
    {
        const PadGraceTouch* touch = &touches[i];
        const PadGraceFinger* before = find_finger(grace, touch->id);
        uint32_t parts_before = before != nullptr ? before->parts : 0;
        uint32_t last_parts = before != nullptr ? before->last_parts : 0;
        uint32_t gained = touch->parts & ~last_parts & graceable;
        if ((last_parts & graceable) != 0 && gained != 0)
        {
            crossings++;
        }
        if (touch->on_dpad)
        {
            end_graces(grace, touch->id, dpad);   // back in the d-pad: it tells the direction again
        }
        if (touch->lifted)
        {
            end_graces(grace, touch->id, 0xFFFFFFFFu);
            continue;   // dropped after this frame: nothing to remember
        }
        uint32_t left = parts_before & ~touch->parts & graceable & ~held;
        if (touch->on_dpad)
        {
            left &= ~dpad;   // moving inside the d-pad changes the direction at once
        }
        for (int32_t b = 0; b < PAD_GRACE_PARTS && grace->grace_ms > 0; b++)
        {
            uint32_t bit = 1u << static_cast<uint32_t>(b);
            if ((left & bit) != 0)
            {
                grace->graced |= bit;
                grace->until_ms[b] = now_ms + grace->grace_ms;
                grace->by_finger[b] = touch->id;
            }
        }
        if (seen_count < TOUCH_MAX_FINGERS)
        {
            PadGraceFinger* finger = &seen[seen_count];
            seen_count++;
            finger->id = touch->id;
            finger->parts = touch->parts;
            finger->last_parts = touch->parts != 0 ? touch->parts : last_parts;
        }
    }
    for (int32_t i = 0; i < seen_count; i++)
    {
        grace->fingers[i] = seen[i];
    }
    grace->finger_count = seen_count;
    // A finger holds it again, or its time is up.
    grace->graced &= ~held;
    for (int32_t b = 0; b < PAD_GRACE_PARTS; b++)
    {
        uint32_t bit = 1u << static_cast<uint32_t>(b);
        if ((grace->graced & bit) != 0 && now_ms >= grace->until_ms[b])
        {
            grace->graced &= ~bit;
        }
    }
    return crossings;
}
