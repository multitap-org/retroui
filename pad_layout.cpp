// A touch pad layout's data: the group keys (their names are EDIT LAYOUT's), the user's edits (reset,
// load, save, alpha), the rectangles of parts and groups in dp, the shown part,
// the color group, the frames and dp to retro pixels. How a part looks is in
// pad_layout_parts.cpp; the layout being played is in pad_layout_play.cpp.

#include "pad_layout.h"

#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "retropad.h"
#include "settings_file.h"

// --- Group keys -------------------------------------------------------------

// The mockups put 2 dp in a retro pixel.
constexpr float DP_PER_RETRO_PIXEL = 2.0f;

static const char* const GROUP_KEYS[PAD_GROUP_COUNT] = {"left_shoulders", "right_shoulders", "dpad", "face",
                                                        "center", "left_stick", "right_stick", "second_dpad", "keypad"};

const char* pad_group_key(PadGroup group)
{
    return GROUP_KEYS[static_cast<int32_t>(group)];
}

// --- The user's edits -------------------------------------------------------

void pad_layout_reset(PadLayout* layout)
{
    for (int32_t g = 0; g < PAD_GROUP_COUNT; g++)
    {
        layout->groups[g] = PadGroupEdit{};
    }
    layout->alpha = layout->default_alpha;
    layout->alpha_set = false;
}

// A number from the layouts file, kept in [minimum, maximum]; `fallback`
// when it's missing or not a number.
static float read_float(const SettingsFile* file, const char* section, const char* key, float fallback, float minimum,
                        float maximum)
{
    const char* text = settings_file_get(file, section, key);
    if (text == nullptr)
    {
        return fallback;
    }
    char* end = nullptr;
    float value = std::strtof(text, &end);
    if (end == text || !std::isfinite(value))
    {
        return fallback;
    }
    return value < minimum ? minimum : (value > maximum ? maximum : value);
}

void pad_layout_load(PadLayout* layout, const SettingsFile* file)
{
    pad_layout_reset(layout);
    char key[64];
    for (int32_t g = 0; g < PAD_GROUP_COUNT; g++)
    {
        PadGroupEdit* edit = &layout->groups[g];
        std::snprintf(key, sizeof(key), "%s.x", GROUP_KEYS[g]);
        edit->dx = read_float(file, layout->name, key, 0.0f, -layout->width, layout->width);
        std::snprintf(key, sizeof(key), "%s.y", GROUP_KEYS[g]);
        edit->dy = read_float(file, layout->name, key, 0.0f, -layout->height, layout->height);
        std::snprintf(key, sizeof(key), "%s.size", GROUP_KEYS[g]);
        edit->scale = read_float(file, layout->name, key, 1.0f, PAD_SCALE_MIN, PAD_SCALE_MAX);
        std::snprintf(key, sizeof(key), "%s.hidden", GROUP_KEYS[g]);
        edit->hidden = read_float(file, layout->name, key, 0.0f, 0.0f, 1.0f) > 0.5f;
    }
    // An empty alpha = not set here (the default, which SETTINGS may change).
    const char* alpha = settings_file_get(file, layout->name, "alpha");
    layout->alpha_set = alpha != nullptr && alpha[0] != '\0';
    layout->alpha = read_float(file, layout->name, "alpha", layout->default_alpha, PAD_ALPHA_MIN, 1.0f);
}

void pad_layout_save(const PadLayout* layout, SettingsFile* file)
{
    char key[64];
    char value[32];
    for (int32_t g = 0; g < PAD_GROUP_COUNT; g++)
    {
        const PadGroupEdit* edit = &layout->groups[g];
        std::snprintf(key, sizeof(key), "%s.x", GROUP_KEYS[g]);
        std::snprintf(value, sizeof(value), "%.1f", static_cast<double>(edit->dx));
        settings_file_set(file, layout->name, key, value);
        std::snprintf(key, sizeof(key), "%s.y", GROUP_KEYS[g]);
        std::snprintf(value, sizeof(value), "%.1f", static_cast<double>(edit->dy));
        settings_file_set(file, layout->name, key, value);
        std::snprintf(key, sizeof(key), "%s.size", GROUP_KEYS[g]);
        std::snprintf(value, sizeof(value), "%.2f", static_cast<double>(edit->scale));
        settings_file_set(file, layout->name, key, value);
        std::snprintf(key, sizeof(key), "%s.hidden", GROUP_KEYS[g]);
        settings_file_set(file, layout->name, key, edit->hidden ? "1" : "0");
    }
    std::snprintf(value, sizeof(value), "%.2f", static_cast<double>(layout->alpha));
    settings_file_set(file, layout->name, "alpha", layout->alpha_set ? value : "");
}

void pad_layout_set_default_alpha(PadLayout* layout, float alpha)
{
    layout->default_alpha = alpha;
    if (!layout->alpha_set)
    {
        layout->alpha = alpha;
    }
}


// --- Rectangles in dp -------------------------------------------------------

// A group's default bounding box (before the user's change), in dp.
static void default_group_box(const PadLayout* layout, PadGroup group, float* x0, float* y0, float* x1, float* y1)
{
    *x0 = FLT_MAX;
    *y0 = FLT_MAX;
    *x1 = -FLT_MAX;
    *y1 = -FLT_MAX;
    for (int32_t i = 0; i < layout->count; i++)
    {
        const PadPart* part = &layout->parts[i];
        if (part->group != group)
        {
            continue;
        }
        *x0 = part->x < *x0 ? part->x : *x0;
        *y0 = part->y < *y0 ? part->y : *y0;
        *x1 = part->x + part->width > *x1 ? part->x + part->width : *x1;
        *y1 = part->y + part->height > *y1 ? part->y + part->height : *y1;
    }
}

// How much of the screen's extra room a group at `middle` (of `size`) takes:
// 0 in the first third, 0.5 in the middle one, 1 in the last.
static float edge_share(float middle, float size)
{
    if (size <= 0.0f || middle < size / 3.0f)
    {
        return 0.0f;
    }
    return middle > size * 2.0f / 3.0f ? 1.0f : 0.5f;
}

// With a six-button style: the cell (0..5) of a part in the 3 x 2 face, or
// -1. Below A B C on the RetroPad's Y B A, above X Y Z on L X R.
static int32_t six_face_cell(const PadLayout* layout, const PadPart* part)
{
    if (layout->style == nullptr || !layout->style->six_face)
    {
        return -1;
    }
    RetroPadButton button = RetroPadButton::b;
    if (!retropad_button_for_part(part->id, &button))
    {
        return -1;
    }
    switch (button)
    {
        case RetroPadButton::y: return 0;
        case RetroPadButton::b: return 1;
        case RetroPadButton::a: return 2;
        case RetroPadButton::l: return 3;
        case RetroPadButton::x: return 4;
        case RetroPadButton::r: return 5;
        default:                return -1;
    }
}

void pad_layout_part_rect(const PadLayout* layout, int32_t part, float* x, float* y, float* width, float* height)
{
    PadPart cell_part = layout->parts[part];
    const PadPart* p = &cell_part;
    float x0 = 0.0f;
    float y0 = 0.0f;
    float x1 = 0.0f;
    float y1 = 0.0f;
    int32_t cell = six_face_cell(layout, p);
    if (cell >= 0)
    {
        // Six buttons in the face buttons' box, a 3 x 2 grid, each a square
        // a little smaller than its cell; they move and resize as the face.
        cell_part.group = PadGroup::face;
        default_group_box(layout, PadGroup::face, &x0, &y0, &x1, &y1);
        float cell_width = (x1 - x0) / 3.0f;
        float cell_height = (y1 - y0) / 2.0f;
        float side = (cell_width < cell_height ? cell_width : cell_height) * 0.9f;
        int32_t column = cell % 3;
        int32_t row = cell < 3 ? 1 : 0;
        cell_part.x = x0 + cell_width * static_cast<float>(column) + (cell_width - side) * 0.5f;
        cell_part.y = y0 + cell_height * static_cast<float>(row) + (cell_height - side) * 0.5f;
        cell_part.width = side;
        cell_part.height = side;
    }
    else
    {
        default_group_box(layout, p->group, &x0, &y0, &x1, &y1);
    }
    const PadGroupEdit* edit = &layout->groups[static_cast<int32_t>(p->group)];
    // Resized around the group's middle, then moved.
    float middle_x = (x0 + x1) * 0.5f;
    float middle_y = (y0 + y1) * 0.5f;
    // The screen's extra room (extra_width / extra_height): by the group's
    // place in the reference, left / top third none, middle half, the rest all.
    float spread_x = edge_share(middle_x, layout->width) * layout->extra_width;
    float spread_y = edge_share(middle_y, layout->height) * layout->extra_height;
    *x = middle_x + spread_x + edit->dx + (p->x - middle_x) * edit->scale;
    *y = middle_y + spread_y + edit->dy + (p->y - middle_y) * edit->scale;
    *width = p->width * edit->scale;
    *height = p->height * edit->scale;
}

// pad_layout_shown_part, whether its group is hidden or not.
static bool styled_part(const PadLayout* layout, int32_t part, PadPart* shown)
{
    *shown = layout->parts[part];
    if (shown->kind == PadPartKind::action || shown->kind == PadPartKind::menu)
    {
        const char* label = shown->kind == PadPartKind::action ? layout->action_label : layout->menu_label;
        if (label == nullptr)
        {
            return false;
        }
        shown->label = label;
        return true;
    }
    const PadStyle* style = layout->style;
    if (style == nullptr)
    {
        return true;
    }
    if (shown->kind == PadPartKind::stick)
    {
        return style->sticks;
    }
    RetroPadButton button = RetroPadButton::b;
    if (!retropad_button_for_part(shown->id, &button))
    {
        return true;   // the d-pad's middle
    }
    const char* label = style->labels[static_cast<int32_t>(button)];
    if (label == nullptr)
    {
        return false;
    }
    if (label[0] != '\0')
    {
        shown->label = label;
    }
    return true;
}

bool pad_layout_shown_part(const PadLayout* layout, int32_t part, PadPart* shown)
{
    return styled_part(layout, part, shown) && !layout->groups[static_cast<int32_t>(pad_layout_color_group(layout, shown))].hidden;
}

bool pad_layout_offers_group(const PadLayout* layout, PadGroup group)
{
    for (int32_t i = 0; i < layout->count; i++)
    {
        PadPart shown;
        if (styled_part(layout, i, &shown) && pad_layout_color_group(layout, &shown) == group)
        {
            return true;
        }
    }
    return false;
}

PadGroup pad_layout_color_group(const PadLayout* layout, const PadPart* part)
{
    if (six_face_cell(layout, part) >= 0)
    {
        return PadGroup::face;
    }
    return part->group;
}

uint32_t pad_layout_arm_way(const PadLayout* layout, int32_t part)
{
    const PadPart* arm = &layout->parts[part];
    if (arm->group != PadGroup::dpad && arm->group != PadGroup::second_dpad)
    {
        return 0;
    }
    for (int32_t i = 0; i < layout->count; i++)
    {
        const PadPart* middle = &layout->parts[i];
        RetroPadButton button = RetroPadButton::b;
        if (middle->group != arm->group || retropad_button_for_part(middle->id, &button))
        {
            continue;   // (the middle square is the one with no button)
        }
        float half = arm->width * 0.5f;
        RetroPadButton way = arm->y < middle->y - half   ? RetroPadButton::up
                             : arm->y > middle->y + half ? RetroPadButton::down
                             : arm->x < middle->x - half ? RetroPadButton::left
                                                         : RetroPadButton::right;
        return i == part ? 0 : 1u << static_cast<uint32_t>(way);
    }
    return 0;
}

// Whether part `part` is shown and sits in `group`: a six-face style's L / R
// in the face buttons' (where pad_layout_part_rect puts them), never in
// their shoulders' with the hidden L2 / R2 (a box spanning both, R23).
static bool part_in_group(const PadLayout* layout, int32_t part, PadGroup group)
{
    PadPart shown;
    if (!pad_layout_shown_part(layout, part, &shown))
    {
        return false;
    }
    return pad_layout_color_group(layout, &layout->parts[part]) == group;
}

bool pad_layout_has_group(const PadLayout* layout, PadGroup group)
{
    for (int32_t i = 0; i < layout->count; i++)
    {
        if (part_in_group(layout, i, group))
        {
            return true;
        }
    }
    return false;
}

void pad_layout_group_rect(const PadLayout* layout, PadGroup group, float* x, float* y, float* width, float* height)
{
    *x = 0.0f;
    *y = 0.0f;
    *width = 0.0f;
    *height = 0.0f;
    if (!pad_layout_has_group(layout, group))
    {
        return;
    }
    float x0 = FLT_MAX;
    float y0 = FLT_MAX;
    float x1 = -FLT_MAX;
    float y1 = -FLT_MAX;
    for (int32_t i = 0; i < layout->count; i++)
    {
        if (!part_in_group(layout, i, group))
        {
            continue;
        }
        float px = 0.0f;
        float py = 0.0f;
        float pw = 0.0f;
        float ph = 0.0f;
        pad_layout_part_rect(layout, i, &px, &py, &pw, &ph);
        x0 = px < x0 ? px : x0;
        y0 = py < y0 ? py : y0;
        x1 = px + pw > x1 ? px + pw : x1;
        y1 = py + ph > y1 ? py + ph : y1;
    }
    *x = x0;
    *y = y0;
    *width = x1 - x0;
    *height = y1 - y0;
}

// --- Frames -----------------------------------------------------------------

PadFrame pad_frame_fit_into(float width, float height, float x, float y, float room_width, float room_height)
{
    float scale_x = room_width / (width / DP_PER_RETRO_PIXEL);
    float scale_y = room_height / (height / DP_PER_RETRO_PIXEL);
    float scale = scale_x < scale_y ? scale_x : scale_y;
    PadFrame frame = {};
    frame.dp_scale = scale / DP_PER_RETRO_PIXEL;
    frame.x = std::floor(x + (room_width - width * frame.dp_scale) * 0.5f);
    frame.y = std::floor(y + (room_height - height * frame.dp_scale) * 0.5f);
    return frame;
}

PadFrame pad_frame_fit(const TouchUi* ui, float width, float height)
{
    return pad_frame_fit_into(width, height, 0.0f, 0.0f, touch_ui_width(ui), touch_ui_height(ui));
}

PadFrame pad_frame_fit_bottom(const TouchUi* ui, float width, float height)
{
    PadFrame frame = pad_frame_fit(ui, width, height);
    frame.y = std::floor(touch_ui_height(ui) - height * frame.dp_scale);
    return frame;
}

float pad_x(const PadFrame* frame, float dp)
{
    return frame->x + dp * frame->dp_scale;
}

float pad_y(const PadFrame* frame, float dp)
{
    return frame->y + dp * frame->dp_scale;
}

float pad_size(const PadFrame* frame, float dp)
{
    return dp * frame->dp_scale;
}
