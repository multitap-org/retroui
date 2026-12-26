// How a part looks: the colors of its kind, its place on whole window pixels and
// drawing it; pad_block and pad_button, the dp helpers for screens. The layout's
// data is in pad_layout.cpp; the layout being played is in pad_layout_play.cpp.

#include "pad_layout.h"

#include <cmath>
#include <cstring>

#include "pad_shape.h"
#include "pixel_font.h"
#include "retropad.h"

// --- Drawing in dp ----------------------------------------------------------

void pad_block(const TouchUi* ui, const PadFrame* frame, float x, float y, float width, float height, uint32_t argb)
{
    touch_ui_rect(ui, pad_x(frame, x), pad_y(frame, y), pad_size(frame, width), pad_size(frame, height), argb);
}

bool pad_button(const TouchUi* ui, const PadFrame* frame, const char* id, float x, float y, float width, float height,
                const char* label, TouchButton style, TouchText size)
{
    return touch_ui_button(ui, id, pad_x(frame, x), pad_y(frame, y), pad_size(frame, width), pad_size(frame, height), label,
                           style, size);
}

// --- A part's look ----------------------------------------------------------

// The text on a lit part (the yellow is PAD_PART_LIT, pad_layout.h).
constexpr uint32_t PART_LIT_TEXT = 0xFF000000u;

// A held part with a look: never fainter than this, so a press shows
// even on a see-through pad.
constexpr float LIT_ALPHA_MIN = 0.6f;

// The theme's colors for a part's kind (see PadLook): its face, the face
// while held, and its label (for a stick: its nub).
static void kind_colors(const RetroUiPalette* palette, const PadPart* part, uint32_t* face, uint32_t* face_held, uint32_t* text)
{
    if (part->kind == PadPartKind::action || part->kind == PadPartKind::menu || part->group == PadGroup::center ||
        part->group == PadGroup::keypad)
    {
        *face = palette->pad_center;
        *face_held = palette->pad_center_held;
        *text = palette->pad_center_text;
    }
    else if (part->kind == PadPartKind::stick)
    {
        *face = palette->pad_stick;
        *face_held = palette->pad_stick_held;
        *text = palette->pad_stick_nub;
    }
    else if (part->group == PadGroup::dpad || part->group == PadGroup::second_dpad)
    {
        *face = palette->pad_dpad;
        *face_held = palette->pad_dpad_held;
        *text = palette->pad_dpad_text;
    }
    else if (part->group == PadGroup::face)
    {
        // By the RetroPad button; any other face part (a six-face style's
        // C / Z on L / R) takes A's.
        RetroPadButton button = RetroPadButton::a;
        if (!retropad_button_for_part(part->id, &button))
        {
            button = RetroPadButton::a;
        }
        switch (button)
        {
            case RetroPadButton::b:
                *face = palette->pad_b;
                *face_held = palette->pad_b_held;
                *text = palette->pad_b_text;
                break;
            case RetroPadButton::x:
                *face = palette->pad_x;
                *face_held = palette->pad_x_held;
                *text = palette->pad_x_text;
                break;
            case RetroPadButton::y:
                *face = palette->pad_y;
                *face_held = palette->pad_y_held;
                *text = palette->pad_y_text;
                break;
            default:
                *face = palette->pad_a;
                *face_held = palette->pad_a_held;
                *text = palette->pad_a_text;
                break;
        }
    }
    else
    {
        *face = palette->pad_shoulder;
        *face_held = palette->pad_shoulder_held;
        *text = palette->pad_shoulder_text;
    }
}

PadLook pad_buttons_look(const PadButtonsLook* buttons, bool smooth)
{
    PadLook look;
    look.fill = buttons->fill;
    look.border = buttons->border;
    look.labels = buttons->labels;
    look.smooth = smooth;
    return look;
}

// --- A part's place on whole window pixels ----------------------------------

// Retro pixels to whole window pixels and back: everything a part draws
// lands on the window's pixel grid, so a label or a nub can sit exactly in
// its middle (Andrés, 2026-11-27: labels were a pixel off at some scales).
static float window_pixels(const TouchUi* ui, float retro)
{
    return std::floor(retro * static_cast<float>(ui->scale) + 0.5f);
}

// A quarter of a window pixel more, so touch_ui's floor (retro * scale)
// lands back on `window`: without it, 823 / 7 * 7 comes out as 822.99...,
// one pixel to the left (Andrés, 2026-12-22: the A was left of center).
static float retro_pixels(const TouchUi* ui, float window)
{
    return (window + 0.25f) / static_cast<float>(ui->scale);
}

// The font's pixel (window pixels) at `size`: the cell is
// PIXEL_FONT_CELL_HEIGHT of them.
static float font_pixel(const TouchUi* ui, TouchText size)
{
    return window_pixels(ui, touch_ui_text_height(ui, size)) / static_cast<float>(PIXEL_FONT_CELL_HEIGHT);
}

// A label's inked width (window pixels): the measured width without the
// gap after its last letter (each glyph advances PIXEL_FONT_ADVANCE, one
// more than its width), which would push it half a pixel left of center.
// At `pixel` window pixels to the font's pixel.
static float label_width(const TouchUi* ui, const char* label, TouchText size, float pixel)
{
    float measured = std::floor(window_pixels(ui, touch_ui_text_width(ui, label, size)) * pixel / font_pixel(ui, size) + 0.5f);
    float gap = static_cast<float>(PIXEL_FONT_ADVANCE - PIXEL_FONT_GLYPH_WIDTH) * pixel;
    return measured > gap ? measured - gap : measured;
}

// The font pixel a part's label is drawn with.
static float part_pixel(const TouchUi* ui, const PadPart* part)
{
    return part->label_pixel > 0.0f ? part->label_pixel : font_pixel(ui, part->size);
}

float pad_layout_label_pixel(const TouchUi* ui, const PadFrame* frame, const PadLayout* layout, const PadPart* shown)
{
    float pixel = font_pixel(ui, shown->size);
    PadGroup group = pad_layout_color_group(layout, shown);
    float edges = 3.0f * window_pixels(ui, 1.0f);   // the outline on both sides and a line's room
    for (int32_t i = 0; i < layout->count; i++)
    {
        PadPart part;
        if (!pad_layout_shown_part(layout, i, &part) || part.label[0] == '\0' || pad_layout_color_group(layout, &part) != group)
        {
            continue;
        }
        float x = 0.0f;
        float y = 0.0f;
        float width = 0.0f;
        float height = 0.0f;
        pad_layout_part_rect(layout, i, &x, &y, &width, &height);
        float room_x = window_pixels(ui, pad_size(frame, width)) - edges;
        float room_y = window_pixels(ui, pad_size(frame, height)) - edges;
        while (pixel > 1.0f && (label_width(ui, part.label, part.size, pixel) > room_x ||
                                static_cast<float>(PIXEL_FONT_GLYPH_HEIGHT) * pixel > room_y))
        {
            pixel = std::ceil(pixel) - 1.0f;   // whole pixels
        }
    }
    return pixel;
}

// `length` (window pixels) grown by one if needed so that `content` fits
// in its middle exactly: the room left on the two sides is even.
static float even_room(float length, float content)
{
    float room = length - content;
    return std::fmod(room, 2.0f) != 0.0f ? length + 1.0f : length;
}

// Whether face button `index` is one of four around an empty middle, each as
// big as it (Y X B A; not a slant, a row or a square): that middle's place, and
// the button's step from it, across and down.
static bool face_cross(const PadLayout* layout, int32_t index, float* middle_x, float* middle_y, int32_t* across, int32_t* down)
{
    if (layout->parts[index].group != PadGroup::face)
    {
        return false;
    }
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
    pad_layout_part_rect(layout, index, &x, &y, &width, &height);
    float left = x;
    float top = y;
    float right = x + width;
    float bottom = y + height;
    int32_t count = 0;
    for (int32_t i = 0; i < layout->count; i++)   // (the ones a style hides too: they keep the middle)
    {
        if (layout->parts[i].group != PadGroup::face)
        {
            continue;
        }
        float px = 0.0f;
        float py = 0.0f;
        float pw = 0.0f;
        float ph = 0.0f;
        pad_layout_part_rect(layout, i, &px, &py, &pw, &ph);
        left = std::fmin(left, px);
        top = std::fmin(top, py);
        right = std::fmax(right, px + pw);
        bottom = std::fmax(bottom, py + ph);
        count++;
    }
    float slack = width * 0.02f;
    if (count != 4 || std::fabs(right - left - 3.0f * width) > slack || std::fabs(bottom - top - 3.0f * height) > slack)
    {
        return false;
    }
    *middle_x = left + width;
    *middle_y = top + height;
    *across = static_cast<int32_t>(std::lround((x - *middle_x) / width));
    *down = static_cast<int32_t>(std::lround((y - *middle_y) / height));
    return (*across == 0) != (*down == 0);
}

void pad_layout_part_screen_rect(const TouchUi* ui, const PadFrame* frame, const PadLayout* layout, int32_t index,
                                 const PadPart* shown, float* x, float* y, float* width, float* height, PadSide* open)
{
    *open = PadSide::none;
    float rx = 0.0f;
    float ry = 0.0f;
    float rw = 0.0f;
    float rh = 0.0f;
    pad_layout_part_rect(layout, index, &rx, &ry, &rw, &rh);
    // A d-pad: one cell size for all five squares, laid out from the
    // middle one, so every square is the same size at any scale (rounding
    // each on its own made them differ by a pixel, and the arrows with them).
    PadGroup group = layout->parts[index].group;
    bool square = group == PadGroup::dpad || group == PadGroup::second_dpad;
    int32_t middle = -1;
    for (int32_t i = 0; square && i < layout->count; i++)
    {
        RetroPadButton button = RetroPadButton::b;
        if (layout->parts[i].group == group && !retropad_button_for_part(layout->parts[i].id, &button))
        {
            middle = i;
        }
    }
    if (middle >= 0)
    {
        float mx = 0.0f;
        float my = 0.0f;
        float mw = 0.0f;
        float mh = 0.0f;
        pad_layout_part_rect(layout, middle, &mx, &my, &mw, &mh);
        float cx = window_pixels(ui, pad_x(frame, mx));
        float cy = window_pixels(ui, pad_y(frame, my));
        float cw = window_pixels(ui, pad_size(frame, mw));
        float ch = window_pixels(ui, pad_size(frame, mh));
        // Room for an arrow in the middle of each (they're all one glyph wide).
        float glyph = static_cast<float>(PIXEL_FONT_GLYPH_WIDTH) * part_pixel(ui, shown);
        cw = even_room(cw, glyph);
        ch = even_room(ch, static_cast<float>(PIXEL_FONT_GLYPH_HEIGHT) * part_pixel(ui, shown));
        // With a look the arms sit on the middle's edge, one line of the
        // outline over the other (Andrés, 2026-11-27: two outlines side by
        // side made the d-pad's lines twice as thick): the side toward the
        // middle is left open, the middle draws it.
        float overlap = layout->look != nullptr ? window_pixels(ui, 1.0f) : 0.0f;
        float left = cx;
        float top = cy;
        uint32_t way = pad_layout_arm_way(layout, index);
        if (way == 1u << static_cast<uint32_t>(RetroPadButton::up))
        {
            top = cy - ch + overlap;
            *open = overlap > 0.0f ? PadSide::bottom : PadSide::none;
        }
        else if (way == 1u << static_cast<uint32_t>(RetroPadButton::down))
        {
            top = cy + ch - overlap;
            *open = overlap > 0.0f ? PadSide::top : PadSide::none;
        }
        else if (way == 1u << static_cast<uint32_t>(RetroPadButton::left))
        {
            left = cx - cw + overlap;
            *open = overlap > 0.0f ? PadSide::right : PadSide::none;
        }
        else if (way == 1u << static_cast<uint32_t>(RetroPadButton::right))
        {
            left = cx + cw - overlap;
            *open = overlap > 0.0f ? PadSide::left : PadSide::none;
        }
        *x = retro_pixels(ui, left);
        *y = retro_pixels(ui, top);
        *width = retro_pixels(ui, cw);
        *height = retro_pixels(ui, ch);
        return;
    }
    // The face buttons in a cross, as the d-pad: one size for the four, laid out
    // from the empty middle, each corner toward it one pixel shared with the
    // button beside it (Andrés, 2026-12-26: without a fill they were seen apart).
    float cross_x = 0.0f;
    float cross_y = 0.0f;
    int32_t across = 0;
    int32_t down = 0;
    if (face_cross(layout, index, &cross_x, &cross_y, &across, &down))
    {
        float glyph = static_cast<float>(PIXEL_FONT_GLYPH_WIDTH) * part_pixel(ui, shown);   // (a letter each)
        float cell_width = even_room(window_pixels(ui, pad_size(frame, rw)), glyph);
        float cell_height = even_room(window_pixels(ui, pad_size(frame, rh)),
                                      static_cast<float>(PIXEL_FONT_GLYPH_HEIGHT) * part_pixel(ui, shown));
        float overlap = layout->look != nullptr ? window_pixels(ui, 1.0f) : 0.0f;
        *x = retro_pixels(ui, window_pixels(ui, pad_x(frame, cross_x)) + static_cast<float>(across) * (cell_width - overlap));
        *y = retro_pixels(ui, window_pixels(ui, pad_y(frame, cross_y)) + static_cast<float>(down) * (cell_height - overlap));
        *width = retro_pixels(ui, cell_width);
        *height = retro_pixels(ui, cell_height);
        return;
    }
    // Any other part: its edges on the window's pixels, grown by a pixel
    // where its label (or a stick's nub, centered the same way in
    // pad_part_draw_open) wouldn't sit exactly in the middle.
    float left = window_pixels(ui, pad_x(frame, rx));
    float top = window_pixels(ui, pad_y(frame, ry));
    float w = window_pixels(ui, pad_x(frame, rx + rw)) - left;
    float h = window_pixels(ui, pad_y(frame, ry + rh)) - top;
    if (shown->label[0] != '\0')
    {
        w = even_room(w, label_width(ui, shown->label, shown->size, part_pixel(ui, shown)));
        h = even_room(h, static_cast<float>(PIXEL_FONT_GLYPH_HEIGHT) * part_pixel(ui, shown));
    }
    *x = retro_pixels(ui, left);
    *y = retro_pixels(ui, top);
    *width = retro_pixels(ui, w);
    *height = retro_pixels(ui, h);
}

// --- Drawing a part ---------------------------------------------------------

void pad_part_draw_open(const TouchUi* ui, const PadPart* part, float x, float y, float width, float height, float alpha,
                        bool held, bool overlay, float stick_x, float stick_y, const PadLook* look, PadSide open)
{
    const RetroUiPalette* palette = &ui->palette;
    uint32_t face = overlay ? palette->button_face : palette->field_face;
    uint32_t text = overlay ? palette->text_highlight : palette->field_text;
    uint32_t nub = overlay ? palette->field_face : palette->button_face;
    uint32_t lit = PAD_PART_LIT;
    uint32_t lit_text = PART_LIT_TEXT;
    float face_alpha = alpha;
    float nub_alpha = alpha;
    float text_alpha = alpha;
    if (look != nullptr)
    {
        // A stick's third color is its nub, the others' their label.
        kind_colors(palette, part, &face, &lit, &text);
        nub = text;
        lit_text = text;   // held label: its color at full opacity
        face_alpha = held && look->fill < LIT_ALPHA_MIN ? LIT_ALPHA_MIN : look->fill;
        nub_alpha = held ? 1.0f : look->labels;
        text_alpha = held ? 1.0f : look->labels;
    }
    // An open side (a d-pad arm's, toward the middle): neither face nor
    // outline on its last line, which is the middle's outline.
    float line = window_pixels(ui, 1.0f);
    PadCorners corners;
    if (look != nullptr && look->rounding != nullptr)
    {
        corners = PadCorners{look->rounding[static_cast<int32_t>(part->group)], look->smooth};
    }
    PadShape shape = pad_shape(window_pixels(ui, x), window_pixels(ui, y), window_pixels(ui, width), window_pixels(ui, height), line,
                               corners, open);
    PadShape inside = shape;
    inside.x += open == PadSide::left ? line : 0.0f;
    inside.y += open == PadSide::top ? line : 0.0f;
    inside.width -= open == PadSide::left || open == PadSide::right ? line : 0.0f;
    inside.height -= open == PadSide::top || open == PadSide::bottom ? line : 0.0f;
    pad_shape_fill(&inside, retro_ui_color_with_alpha(held ? lit : face, face_alpha));
    if (look != nullptr && look->border > 0.0f)
    {
        pad_shape_outline(&shape, retro_ui_color_with_alpha(palette->pad_border, look->border));
    }
    if (part->kind == PadPartKind::stick)
    {
        // The nub: its own color (the body's without a look), 40% of the block, in the middle at
        // rest, pushed toward the block's edges as the stick is.
        // (In window pixels, sized so it sits exactly in the middle at rest.)
        float block_width = window_pixels(ui, width);
        float block_height = window_pixels(ui, height);
        float nub_width = std::floor(block_width * 0.4f);
        float nub_height = std::floor(block_height * 0.4f);
        nub_width = std::fmod(block_width - nub_width, 2.0f) != 0.0f ? nub_width + 1.0f : nub_width;
        nub_height = std::fmod(block_height - nub_height, 2.0f) != 0.0f ? nub_height + 1.0f : nub_height;
        float travel_x = (block_width - nub_width) * 0.5f;
        float travel_y = (block_height - nub_height) * 0.5f;
        float nub_x = window_pixels(ui, x) + std::floor(travel_x + stick_x * travel_x);
        float nub_y = window_pixels(ui, y) + std::floor(travel_y + stick_y * travel_y);
        PadShape nub_shape = pad_shape(nub_x, nub_y, nub_width, nub_height, line, corners, PadSide::none);
        pad_shape_fill(&nub_shape, retro_ui_color_with_alpha(nub, nub_alpha));
    }
    if (part->label[0] != '\0')
    {
        // In the middle to the window pixel: the label's width, and its
        // letters' height (the cell has PIXEL_FONT_MARK_ROWS above them for
        // accents), in the room pad_layout_part_screen_rect left even.
        float pixel = part_pixel(ui, part);
        float text_width = label_width(ui, part->label, part->size, pixel);
        float letters = static_cast<float>(PIXEL_FONT_GLYPH_HEIGHT) * pixel;
        float text_x = window_pixels(ui, x) + std::floor((window_pixels(ui, width) - text_width) * 0.5f);
        float text_y = window_pixels(ui, y) + std::floor((window_pixels(ui, height) - letters) * 0.5f) -
                       static_cast<float>(PIXEL_FONT_MARK_ROWS) * pixel;
        touch_ui_text_pixels(ui, retro_pixels(ui, text_x), retro_pixels(ui, text_y), part->label,
                             retro_ui_color_with_alpha(held ? lit_text : text, text_alpha), pixel);
    }
}
