// The touch pad's layouts and the d-pad: every layout's parts apart from each
// other and on its screen, and the d-pad's eight directions.

#include <cstdio>

#include "pad_layouts.h"
#include "retropad.h"
#include "settings_file.h"

static int g_failures = 0;

static void check(bool ok, const char* what)
{
    if (!ok)
    {
        std::printf("FAILED: %s\n", what);
        g_failures++;
    }
}

static uint32_t bit(RetroPadButton button)
{
    return 1u << static_cast<uint32_t>(button);
}

// Two parts overlap (touching edges is fine: the d-pad's arrows do).
static bool overlap(const PadPart* a, const PadPart* b)
{
    return a->x < b->x + b->width && b->x < a->x + a->width && a->y < b->y + b->height && b->y < a->y + a->height;
}

// Four face buttons touch at their corners, as the d-pad's arms: they are
// drawn around an empty middle of their size (pad_layout_part_screen_rect).
static void check_face_cross(const PadLayout* layout)
{
    const PadPart* face[4] = {};
    int32_t count = 0;
    for (int32_t i = 0; i < layout->count; i++)
    {
        if (layout->parts[i].group == PadGroup::face)
        {
            face[count % 4] = &layout->parts[i];
            count++;
        }
    }
    if (count != 4)
    {
        return;
    }
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
    pad_layout_group_rect(layout, PadGroup::face, &x, &y, &width, &height);
    char what[160];
    std::snprintf(what, sizeof(what), "%s: the face buttons in a 3 x 3 cross", layout->name);
    check(width > face[0]->width * 2.99f && width < face[0]->width * 3.01f && height > face[0]->height * 2.99f &&
              height < face[0]->height * 3.01f,
          what);
}

static void check_layout(const PadLayout* layout)
{
    char what[160];
    check_face_cross(layout);
    for (int32_t i = 0; i < layout->count; i++)
    {
        const PadPart* part = &layout->parts[i];
        std::snprintf(what, sizeof(what), "%s: %s inside the layout", layout->name, part->id);
        check(part->x >= 0.0f && part->y >= 0.0f && part->x + part->width <= layout->width &&
                  part->y + part->height <= layout->height,
              what);
        for (int32_t j = i + 1; j < layout->count; j++)
        {
            std::snprintf(what, sizeof(what), "%s: %s and %s apart", layout->name, part->id, layout->parts[j].id);
            check(!overlap(part, &layout->parts[j]), what);
        }
    }
}

int main()
{
    PadLayouts* layouts = new PadLayouts{};
    pad_layouts_init(layouts);
    for (int32_t i = 0; i < PAD_LAYOUT_COUNT; i++)
    {
        check_layout(&layouts->layouts[i]);
    }

    // DELETE and RESET: a group taken away isn't there, only in its layout, and comes back.
    PadLayout* edited = pad_layouts_get(layouts, PadLayoutId::remote_overlay_landscape);
    edited->groups[static_cast<int32_t>(PadGroup::left_stick)].hidden = true;
    SettingsFile file;
    pad_layout_save(edited, &file);
    pad_layout_reset(edited);
    check(pad_layout_has_group(edited, PadGroup::left_stick), "RESET: a deleted group is back");
    pad_layout_load(edited, &file);
    check(!pad_layout_has_group(edited, PadGroup::left_stick) && pad_layout_has_group(edited, PadGroup::right_stick),
          "DELETE: the group is gone after a restart, the others stay");
    check(pad_layout_offers_group(edited, PadGroup::left_stick), "ELEMENTS: a hidden group is still there to show");
    PadStyle nes;
    nes.sticks = false;
    edited->style = &nes;
    check(!pad_layout_offers_group(edited, PadGroup::right_stick), "ELEMENTS: not a stick on a pad without them");
    edited->style = nullptr;
    check(pad_layout_has_group(pad_layouts_get(layouts, PadLayoutId::remote_below), PadGroup::left_stick),
          "DELETE: upright it is still there");
    pad_layout_reset(edited);
    delete layouts;

    // The d-pad: (dx, dy) in halves of its size, y down.
    uint32_t up = bit(RetroPadButton::up);
    uint32_t down = bit(RetroPadButton::down);
    uint32_t left = bit(RetroPadButton::left);
    uint32_t right = bit(RetroPadButton::right);
    // Face zones: a SNES diamond of 10-pixel blocks whose corners touch
    // (B below the middle, A right of it).
    {
        float b_x = 0.0f;
        float b_y = 0.0f;
        float b_w = 0.0f;
        float b_h = 0.0f;
        float a_x = 0.0f;
        float a_y = 0.0f;
        float a_w = 0.0f;
        float a_h = 0.0f;
        pad_face_zone(-5.0f, 5.0f, 10.0f, 10.0f, &b_x, &b_y, &b_w, &b_h);   // B: middle (0, 10)
        pad_face_zone(5.0f, -5.0f, 10.0f, 10.0f, &a_x, &a_y, &a_w, &a_h);   // A: middle (10, 0)
        bool in_b = 6.0f >= b_x && 6.0f < b_x + b_w && 6.0f >= b_y && 6.0f < b_y + b_h;
        bool in_a = 6.0f >= a_x && 6.0f < a_x + a_w && 6.0f >= a_y && 6.0f < a_y + a_h;
        check(in_b && in_a, "face zones: a thumb between B and A presses both");
        bool middle_in_a = 0.0f >= a_x && 0.0f < a_x + a_w && 0.0f >= a_y && 0.0f < a_y + a_h;
        check(!middle_in_a, "face zones: the diamond's middle presses nothing");
    }
    check(pad_dpad_directions(0.0f, 0.0f) == 0, "d-pad: the middle presses nothing");
    check(pad_dpad_directions(0.1f, 0.05f) == 0, "d-pad: a resting thumb near the middle neither");
    check(pad_dpad_directions(0.0f, -0.8f) == up, "d-pad: up");
    check(pad_dpad_directions(0.0f, 0.8f) == down, "d-pad: down");
    check(pad_dpad_directions(-0.8f, 0.0f) == left, "d-pad: left");
    check(pad_dpad_directions(0.8f, 0.0f) == right, "d-pad: right");
    check(pad_dpad_directions(0.7f, -0.7f) == (up | right), "d-pad: the top right corner, up and right");
    check(pad_dpad_directions(-0.7f, 0.7f) == (down | left), "d-pad: the bottom left corner, down and left");
    check(pad_dpad_directions(0.8f, -0.25f) == right, "d-pad: a little above right (under 22.5 degrees), right only");
    check(pad_dpad_directions(0.8f, -0.45f) == (up | right), "d-pad: past 22.5 degrees, the diagonal");
    check(pad_dpad_directions(0.3f, 0.9f) == down, "d-pad: a little right of down, down only");

    // A and B (the landscape pad's middles, 1.46 widths apart on a slant):
    // between them both, on either one only that one.
    float a_x = 780.0f;
    float a_y = 220.0f;
    float b_x = 712.0f;
    float b_y = 284.0f;
    check(pad_pair_zone(746.0f, 252.0f, a_x, a_y, b_x, b_y), "A+B: the midpoint presses both");
    check(!pad_pair_zone(a_x, a_y, a_x, a_y, b_x, b_y), "A+B: A's middle presses A only");
    check(!pad_pair_zone(b_x, b_y, a_x, a_y, b_x, b_y), "A+B: B's middle presses B only");
    check(pad_pair_zone(766.0f, 273.0f, a_x, a_y, b_x, b_y), "A+B: a little off the line between them, still both");
    check(!pad_pair_zone(800.0f, 300.0f, a_x, a_y, b_x, b_y), "A+B: well off to the side, neither");

    if (g_failures == 0)
    {
        std::printf("pad layouts OK\n");
        return 0;
    }
    return 1;
}
