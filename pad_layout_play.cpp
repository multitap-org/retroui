// The layout being played: which parts the fingers and a real gamepad hold (d-pad
// sectors, face zones, the A+B pair, stick ownership, the slide grace) and
// pad_layout_draw. The layout's data is in pad_layout.cpp; how a part looks is
// in pad_layout_parts.cpp.

#include "pad_layout.h"

#include <cmath>

#include "retropad.h"
#include "touch_fingers.h"

// --- What the fingers hold --------------------------------------------------

// A held stick's position, -1..1 on each axis: where its finger is from the
// block's middle, full tilt at the edge the nub can reach (40% of the block,
// see pad_part_draw_open) and kept there when the finger goes past it.
static float stick_axis(float finger, float start, float size)
{
    float travel = size * 0.3f;   // (size - the nub's 40%) / 2
    float value = (finger - (start + size * 0.5f)) / travel;
    return value < -1.0f ? -1.0f : (value > 1.0f ? 1.0f : value);
}

static bool inside(float x, float y, float left, float top, float width, float height)
{
    return x >= left && x < left + width && y >= top && y < top + height;
}

// Whether a part is held, from the fingers (retro pixels: finger / scale). A
// stick: the finger it owns, or a free finger that just went down on it
// (which it takes). A button: any free finger on it.
static const TouchFinger* holding_finger(const TouchUi* ui, const PadPart* part, float x, float y, float width, float height)
{
    TouchFingers* fingers = ui->fingers;
    if (fingers == nullptr)
    {
        return nullptr;
    }
    float scale = static_cast<float>(ui->scale);
    for (int32_t i = 0; i < fingers->count; i++)
    {
        TouchFinger* finger = &fingers->fingers[i];
        if (part->kind == PadPartKind::stick && finger->owner == part->id)
        {
            return finger;
        }
    }
    for (int32_t i = 0; i < fingers->count; i++)
    {
        TouchFinger* finger = &fingers->fingers[i];
        if (finger->owner != nullptr || !inside(finger->x / scale, finger->y / scale, x, y, width, height))
        {
            continue;
        }
        if (part->kind == PadPartKind::stick)
        {
            if (finger->began)
            {
                finger->owner = part->id;
                return finger;
            }
            continue;
        }
        return finger;
    }
    return nullptr;
}

// tan(22.5 degrees): within it of an axis, a finger presses that one
// direction; between, the diagonal (two).
constexpr float DPAD_SECTOR_SLOPE = 0.41421356f;

// A RetroPad button's bit (directions, A / B...).
static uint32_t direction_bit(RetroPadButton button)
{
    return 1u << static_cast<uint32_t>(button);
}

uint32_t pad_dpad_directions(float dx, float dy)
{
    if (dx * dx + dy * dy < PAD_DPAD_DEADZONE * PAD_DPAD_DEADZONE)
    {
        return 0;
    }
    float across = std::fabs(dx);
    float down = std::fabs(dy);
    uint32_t horizontal = dx < 0.0f ? direction_bit(RetroPadButton::left) : direction_bit(RetroPadButton::right);
    uint32_t vertical = dy < 0.0f ? direction_bit(RetroPadButton::up) : direction_bit(RetroPadButton::down);
    if (down <= across * DPAD_SECTOR_SLOPE)
    {
        return horizontal;
    }
    if (across <= down * DPAD_SECTOR_SLOPE)
    {
        return vertical;
    }
    return horizontal | vertical;
}

// The directions the fingers press on a d-pad (`group`): every free finger inside its
// square (the group's box: the arrows and the corners between them). Per
// finger (fingers->fingers' order) too, for the slide grace: its directions
// in `finger_directions`, whether it's in the square in `on_dpad`.
static uint32_t dpad_held(const TouchUi* ui, const PadFrame* frame, const PadLayout* layout, PadGroup group,
                          uint32_t finger_directions[TOUCH_MAX_FINGERS], bool on_dpad[TOUCH_MAX_FINGERS])
{
    TouchFingers* fingers = ui->fingers;
    if (fingers == nullptr || !pad_layout_has_group(layout, group))
    {
        return 0;
    }
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
    pad_layout_group_rect(layout, group, &x, &y, &width, &height);
    float screen_x = pad_x(frame, x);
    float screen_y = pad_y(frame, y);
    float half_width = pad_size(frame, width) * 0.5f;
    float half_height = pad_size(frame, height) * 0.5f;
    if (half_width <= 0.0f || half_height <= 0.0f)
    {
        return 0;
    }
    float scale = static_cast<float>(ui->scale);
    uint32_t directions = 0;
    for (int32_t i = 0; i < fingers->count; i++)
    {
        const TouchFinger* finger = &fingers->fingers[i];
        float finger_x = finger->x / scale;
        float finger_y = finger->y / scale;
        if (finger->owner != nullptr || !inside(finger_x, finger_y, screen_x, screen_y, half_width * 2.0f, half_height * 2.0f))
        {
            continue;
        }
        float dx = (finger_x - (screen_x + half_width)) / half_width;
        float dy = (finger_y - (screen_y + half_height)) / half_height;
        finger_directions[i] = pad_dpad_directions(dx, dy);
        on_dpad[i] = true;
        directions |= finger_directions[i];
    }
    return directions;
}

void pad_face_zone(float x, float y, float width, float height, float* zone_x, float* zone_y, float* zone_width,
                   float* zone_height)
{
    float shorter = width < height ? width : height;
    float grow = shorter * PAD_FACE_REACH;
    *zone_x = x - grow;
    *zone_y = y - grow;
    *zone_width = width + 2.0f * grow;
    *zone_height = height + 2.0f * grow;
}

bool pad_pair_zone(float x, float y, float a_x, float a_y, float b_x, float b_y)
{
    float apart_x = b_x - a_x;
    float apart_y = b_y - a_y;
    float reach = PAD_PAIR_REACH * PAD_PAIR_REACH * (apart_x * apart_x + apart_y * apart_y);
    float to_a = (x - a_x) * (x - a_x) + (y - a_y) * (y - a_y);
    float to_b = (x - b_x) * (x - b_x) + (y - b_y) * (y - b_y);
    return to_a <= reach && to_b <= reach;
}

// Whether the layout shows two face buttons and no more (NES / Game Boy, PC
// Engine): only then does the space between them press both. Which parts.
static bool two_face_buttons(const PadLayout* layout, int32_t pair[2])
{
    int32_t count = 0;
    for (int32_t i = 0; i < layout->count; i++)
    {
        PadPart shown;
        if (pad_layout_shown_part(layout, i, &shown) && pad_layout_color_group(layout, &shown) == PadGroup::face)
        {
            if (count < 2)
            {
                pair[count] = i;
            }
            count++;
        }
    }
    return count == 2;
}

// A part's middle on the screen (retro pixels).
static void part_middle(const PadFrame* frame, const PadLayout* layout, int32_t part, float* x, float* y)
{
    float left = 0.0f;
    float top = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
    pad_layout_part_rect(layout, part, &left, &top, &width, &height);
    *x = pad_x(frame, left + width * 0.5f);
    *y = pad_y(frame, top + height * 0.5f);
}

// The two face buttons (their bits) when a free finger is between them where
// there are only two (pad_pair_zone), else 0. Per finger too, in `finger_pair`.
static uint32_t pair_held(const TouchUi* ui, const PadFrame* frame, const PadLayout* layout,
                          uint32_t finger_pair[TOUCH_MAX_FINGERS])
{
    TouchFingers* fingers = ui->fingers;
    int32_t parts[2] = {};
    RetroPadButton a = RetroPadButton::a;
    RetroPadButton b = RetroPadButton::b;
    if (fingers == nullptr || !two_face_buttons(layout, parts) || !retropad_button_for_part(layout->parts[parts[0]].id, &a) ||
        !retropad_button_for_part(layout->parts[parts[1]].id, &b))
    {
        return 0;
    }
    float a_x = 0.0f;
    float a_y = 0.0f;
    float b_x = 0.0f;
    float b_y = 0.0f;
    part_middle(frame, layout, parts[0], &a_x, &a_y);
    part_middle(frame, layout, parts[1], &b_x, &b_y);
    float scale = static_cast<float>(ui->scale);
    uint32_t pair = 0;
    for (int32_t i = 0; i < fingers->count; i++)
    {
        const TouchFinger* finger = &fingers->fingers[i];
        if (finger->owner == nullptr && pad_pair_zone(finger->x / scale, finger->y / scale, a_x, a_y, b_x, b_y))
        {
            finger_pair[i] = direction_bit(a) | direction_bit(b);
            pair = finger_pair[i];
        }
    }
    return pair;
}

// --- Slide grace --------------------------------------------------------------

// The fingers' parts this frame to pad_grace (pad_grace.h): the parts held by
// grace go into the pad and `held_now`, the crossings into the fingers' count.
// Only buttons are graceable: not a stick (its finger owns it), the frontend's
// own buttons, nor the middle row (SELECT / START: nobody slides across them).
static void play_grace(const TouchUi* ui, PadLayout* layout, const uint32_t finger_parts[TOUCH_MAX_FINGERS],
                       const bool on_dpad[TOUCH_MAX_FINGERS], uint32_t* held_now)
{
    uint32_t graceable = 0;
    uint32_t dpad = 0;
    for (int32_t i = 0; i < layout->count && i < PAD_MAX_PARTS; i++)
    {
        const PadPart* part = &layout->parts[i];
        RetroPadButton button = RetroPadButton::b;
        if (part->kind != PadPartKind::button || part->group == PadGroup::center ||
            !retropad_button_for_part(part->id, &button))
        {
            continue;
        }
        uint32_t bit = 1u << static_cast<uint32_t>(i);
        graceable |= bit;
        dpad |= part->group == PadGroup::dpad || part->group == PadGroup::second_dpad ? bit : 0;
    }
    PadGraceTouch touches[TOUCH_MAX_FINGERS] = {};
    int32_t count = 0;
    TouchFingers* fingers = ui->fingers;
    for (int32_t f = 0; fingers != nullptr && f < fingers->count && f < TOUCH_MAX_FINGERS; f++)
    {
        touches[count].id = fingers->fingers[f].id;
        touches[count].parts = finger_parts[f];
        touches[count].on_dpad = on_dpad[f];
        touches[count].lifted = fingers->fingers[f].lifted;
        count++;
    }
    layout->grace.grace_ms = ui->pad_grace_ms;
    int32_t crossings = pad_grace_update(&layout->grace, touches, count, graceable, dpad, ui->now_ms);
    if (fingers != nullptr)
    {
        fingers->crossings += crossings;
    }
    for (int32_t i = 0; i < layout->count && i < PAD_MAX_PARTS; i++)
    {
        uint32_t bit = 1u << static_cast<uint32_t>(i);
        RetroPadButton button = RetroPadButton::b;
        if ((layout->grace.graced & bit) == 0 || !retropad_button_for_part(layout->parts[i].id, &button))
        {
            continue;
        }
        *held_now |= bit;
        if (ui->pad != nullptr)
        {
            retropad_press(ui->pad, button);
        }
    }
}

// --- Playing the layout -----------------------------------------------------

// A stick held on a RetroPad: pushed past a small dead zone, or clicked.
constexpr float LIT_STICK_DEADZONE = 0.25f;

// Whether a part is held on `lit` (a real gamepad as a RetroPad), and a
// stick's position there (-1..1).
static bool lit_part(const TouchUi* ui, const PadPart* part, float* stick_x, float* stick_y)
{
    *stick_x = 0.0f;
    *stick_y = 0.0f;
    if (part->kind == PadPartKind::action)
    {
        return ui->action_lit;
    }
    if (part->kind == PadPartKind::menu)
    {
        return false;   // no gamepad button lights it
    }
    const RetroPad* lit = ui->lit;
    if (lit == nullptr)
    {
        return false;
    }
    if (part->kind == PadPartKind::stick)
    {
        int32_t which = part->group == PadGroup::right_stick ? 1 : 0;
        RetroPadButton click = which == 1 ? RetroPadButton::r3 : RetroPadButton::l3;
        *stick_x = static_cast<float>(lit->analog[which][0]) / 32767.0f;
        *stick_y = static_cast<float>(lit->analog[which][1]) / 32767.0f;
        bool clicked = (lit->buttons & (1u << static_cast<uint32_t>(click))) != 0;
        return clicked || std::fabs(*stick_x) > LIT_STICK_DEADZONE || std::fabs(*stick_y) > LIT_STICK_DEADZONE;
    }
    int32_t axis = 0;
    if (retropad_axis_for_part(part->id, &axis))
    {
        return static_cast<float>(lit->analog[0][axis]) / 32767.0f > LIT_STICK_DEADZONE;
    }
    RetroPadButton button = RetroPadButton::b;
    return retropad_button_for_part(part->id, &button) && (lit->buttons & (1u << static_cast<uint32_t>(button))) != 0;
}

bool pad_layout_part_at(const PadFrame* frame, const PadLayout* layout, float x, float y)
{
    // A d-pad takes a finger anywhere in its group's box (dpad_held).
    const PadGroup dpads[2] = {PadGroup::dpad, PadGroup::second_dpad};
    for (int32_t d = 0; d < 2; d++)
    {
        if (!pad_layout_has_group(layout, dpads[d]))
        {
            continue;
        }
        float dpad_x = 0.0f;
        float dpad_y = 0.0f;
        float dpad_width = 0.0f;
        float dpad_height = 0.0f;
        pad_layout_group_rect(layout, dpads[d], &dpad_x, &dpad_y, &dpad_width, &dpad_height);
        if (inside(x, y, pad_x(frame, dpad_x), pad_y(frame, dpad_y), pad_size(frame, dpad_width), pad_size(frame, dpad_height)))
        {
            return true;
        }
    }
    for (int32_t i = 0; i < layout->count && i < PAD_MAX_PARTS; i++)
    {
        PadPart shown;
        if (!pad_layout_shown_part(layout, i, &shown))
        {
            continue;
        }
        float part_x = 0.0f;
        float part_y = 0.0f;
        float part_width = 0.0f;
        float part_height = 0.0f;
        pad_layout_part_rect(layout, i, &part_x, &part_y, &part_width, &part_height);
        float zone_x = pad_x(frame, part_x);
        float zone_y = pad_y(frame, part_y);
        float zone_width = pad_size(frame, part_width);
        float zone_height = pad_size(frame, part_height);
        // The face buttons take a finger in their bigger zone (pad_layout_play).
        if (shown.group == PadGroup::face && shown.kind == PadPartKind::button)
        {
            pad_face_zone(zone_x, zone_y, zone_width, zone_height, &zone_x, &zone_y, &zone_width, &zone_height);
        }
        if (inside(x, y, zone_x, zone_y, zone_width, zone_height))
        {
            return true;
        }
    }
    return false;
}

// Which parts the fingers hold: d-pad parts from its area (dpad_held; its
// middle presses nothing), the face buttons by a finger in their bigger zone
// (pad_face_zone), every other part by a finger on it; A and B also from the
// space between them where there are only two (pair_held).
void pad_layout_play(const TouchUi* ui, const PadFrame* frame, PadLayout* layout)
{
    uint32_t held_now = 0;
    bool action_was_held = layout->action_held;
    bool menu_was_held = layout->menu_held;
    layout->action_held = false;
    layout->action_pressed = false;
    layout->menu_held = false;
    layout->menu_pressed = false;
    for (int32_t side = 0; side < 2; side++)
    {
        layout->finger_stick[side][0] = 0.0f;
        layout->finger_stick[side][1] = 0.0f;
    }
    if (ui->pad != nullptr)
    {
        *ui->pad = RetroPad{};
    }
    // Each finger's parts (fingers->fingers' order), for the slide grace.
    uint32_t finger_directions[2][TOUCH_MAX_FINGERS] = {};   // on the d-pad, on the second one
    bool on_dpad[TOUCH_MAX_FINGERS] = {};
    uint32_t finger_pair[TOUCH_MAX_FINGERS] = {};
    uint32_t finger_parts[TOUCH_MAX_FINGERS] = {};
    const uint32_t dpad[2] = {dpad_held(ui, frame, layout, PadGroup::dpad, finger_directions[0], on_dpad),
                              dpad_held(ui, frame, layout, PadGroup::second_dpad, finger_directions[1], on_dpad)};
    uint32_t pair = pair_held(ui, frame, layout, finger_pair);
    for (int32_t i = 0; i < layout->count && i < PAD_MAX_PARTS; i++)
    {
        PadPart shown;   // the action / menu button with the frontend's label
        if (!pad_layout_shown_part(layout, i, &shown))
        {
            continue;
        }
        const PadPart* part = &shown;
        float x = 0.0f;
        float y = 0.0f;
        float width = 0.0f;
        float height = 0.0f;
        pad_layout_part_rect(layout, i, &x, &y, &width, &height);
        float screen_x = pad_x(frame, x);
        float screen_y = pad_y(frame, y);
        float screen_width = pad_size(frame, width);
        float screen_height = pad_size(frame, height);
        const TouchFinger* finger = nullptr;
        bool touched = false;
        RetroPadButton button = RetroPadButton::b;
        bool is_button = retropad_button_for_part(part->id, &button);
        // Where a finger takes it: the face buttons' bigger zone, else the part.
        float zone_x = screen_x;
        float zone_y = screen_y;
        float zone_width = screen_width;
        float zone_height = screen_height;
        if (part->group == PadGroup::face && part->kind == PadPartKind::button)
        {
            pad_face_zone(screen_x, screen_y, screen_width, screen_height, &zone_x, &zone_y, &zone_width, &zone_height);
        }
        bool second = part->group == PadGroup::second_dpad;
        bool arm = second || part->group == PadGroup::dpad;
        uint32_t way = pad_layout_arm_way(layout, i);
        if (arm)
        {
            touched = (dpad[second ? 1 : 0] & way) != 0;
        }
        else
        {
            finger = holding_finger(ui, part, zone_x, zone_y, zone_width, zone_height);
            touched = finger != nullptr || (is_button && (pair & direction_bit(button)) != 0);
        }
        // Which fingers hold it, for the slide grace (a stick's finger is its own).
        if (touched && is_button && part->kind == PadPartKind::button)
        {
            uint32_t bit = 1u << static_cast<uint32_t>(i);
            float scale = static_cast<float>(ui->scale);
            uint32_t button_bit = direction_bit(button);
            for (int32_t f = 0; f < ui->fingers->count && f < TOUCH_MAX_FINGERS; f++)
            {
                const TouchFinger* other = &ui->fingers->fingers[f];
                bool holds = (finger_pair[f] & button_bit) != 0;
                if (arm)
                {
                    holds = (finger_directions[second ? 1 : 0][f] & way) != 0;
                }
                else if (other->owner == nullptr &&
                         inside(other->x / scale, other->y / scale, zone_x, zone_y, zone_width, zone_height))
                {
                    holds = true;
                }
                finger_parts[f] |= holds ? bit : 0;
            }
        }
        if (!touched)
        {
            continue;
        }
        if (part->kind == PadPartKind::action)
        {
            layout->action_held = true;
            layout->action_pressed = !action_was_held;
        }
        if (part->kind == PadPartKind::menu)
        {
            layout->menu_held = true;
            layout->menu_pressed = !menu_was_held;
        }
        if (is_button && ui->pad != nullptr)
        {
            // What the pad gives: the parts fingers hold (a real gamepad's
            // presses are added from the gamepad itself).
            retropad_press(ui->pad, button);
        }
        int32_t axis = 0;
        if (ui->pad != nullptr && retropad_axis_for_part(part->id, &axis))
        {
            ui->pad->analog[0][axis] = retropad_axis(1.0f);
        }
        uint32_t bit = 1u << static_cast<uint32_t>(i);
        held_now |= bit;
        if ((layout->held & bit) == 0 && ui->fingers != nullptr)
        {
            ui->fingers->presses++;
        }
        if (part->kind == PadPartKind::stick && finger != nullptr)
        {
            float scale = static_cast<float>(ui->scale);
            int32_t side = part->group == PadGroup::right_stick ? 1 : 0;
            float stick_x = stick_axis(finger->x / scale, screen_x, screen_width);
            float stick_y = stick_axis(finger->y / scale, screen_y, screen_height);
            layout->finger_stick[side][0] = stick_x;
            layout->finger_stick[side][1] = stick_y;
            if (ui->pad != nullptr)
            {
                ui->pad->analog[side][0] = retropad_axis(stick_x);
                ui->pad->analog[side][1] = retropad_axis(stick_y);
            }
        }
    }
    play_grace(ui, layout, finger_parts, on_dpad, &held_now);
    layout->held = held_now;
    layout->played = true;
}

void pad_layout_draw(const TouchUi* ui, const PadFrame* frame, PadLayout* layout)
{
    if (!layout->played)
    {
        pad_layout_play(ui, frame, layout);
    }
    layout->played = false;   // the next frame is played again
    for (int32_t i = 0; i < layout->count && i < PAD_MAX_PARTS; i++)
    {
        PadPart shown;   // the action / menu button with the frontend's label
        if (!pad_layout_shown_part(layout, i, &shown))
        {
            continue;
        }
        shown.label_pixel = pad_layout_label_pixel(ui, frame, layout, &shown);
        const PadPart* part = &shown;
        // Where it's drawn: the part's place on whole pixels (the fingers
        // keep the exact rectangle: pad_layout_play).
        float draw_x = 0.0f;
        float draw_y = 0.0f;
        float draw_width = 0.0f;
        float draw_height = 0.0f;
        PadSide open = PadSide::none;
        pad_layout_part_screen_rect(ui, frame, layout, i, part, &draw_x, &draw_y, &draw_width, &draw_height, &open);
        bool touched = (layout->held & (1u << static_cast<uint32_t>(i))) != 0;
        float stick_x = 0.0f;
        float stick_y = 0.0f;
        bool on_gamepad = lit_part(ui, part, &stick_x, &stick_y);
        if (touched && part->kind == PadPartKind::stick)
        {
            int32_t side = part->group == PadGroup::right_stick ? 1 : 0;
            stick_x = layout->finger_stick[side][0];
            stick_y = layout->finger_stick[side][1];
        }
        PadPart drawn = *part;   // a six-face style's L / R take the face colors
        drawn.group = pad_layout_color_group(layout, part);
        pad_part_draw_open(ui, &drawn, draw_x, draw_y, draw_width, draw_height, layout->alpha, touched || on_gamepad,
                           layout->overlay, stick_x, stick_y, layout->look, open);
    }
}
