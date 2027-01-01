#include "pad_extras.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "pad_align.h"
#include "settings_file.h"

constexpr float AREA_WIDTH = 90.0f;
constexpr float AREA_HEIGHT = 60.0f;
constexpr float ENTRY_SIDE = 24.0f;
constexpr float HEXAGON_INNER = 17.0f;   // to its sides: nothing is picked inside it
constexpr float HEXAGON_DEPTH = 31.0f;   // a sector's
constexpr float SECTOR_GAP = 1.0f;       // half of what is left between two sectors
constexpr float ROW_WIDTH = 96.0f;
constexpr float ROW_HEIGHT = 16.0f;
constexpr float MENU_GAP = 6.0f;
constexpr float EDGE = 2.0f;
constexpr float TAP_TRAVEL = 4.0f;
constexpr uint64_t TAP_MS = 250;
constexpr float TURN = 6.2831853f;
constexpr float TAN_30 = 0.57735027f;
constexpr float COS_30 = 0.86602540f;

static const char OWNER[] = "extra";   // TouchFinger::owner, compared by address

static const char* const KINDS[PAD_EXTRA_KIND_COUNT] = {"combo", "macro", "turbo", "hotkey", "key", "mouse"};
static const char* const SHAPES[static_cast<int32_t>(PadExtraShape::count)] = {"button", "ring", "list", "mouse_area"};

static float clamped(float value, float low, float high)
{
    return value < low ? low : value > high ? high : value;
}

size_t pad_extra_entries_max(PadExtraShape shape)
{
    return shape == PadExtraShape::ring ? PAD_EXTRA_RING_MAX : shape == PadExtraShape::list ? PAD_EXTRA_LIST_MAX : 0;
}

void pad_extras_share(PadExtras* extras, float size, float rounding)
{
    for (size_t i = 0; i < extras->extras.size(); i++)
    {
        PadExtra* extra = &extras->extras[i];
        if (extra->shape != PadExtraShape::mouse_area)
        {
            extra->size = size;
            extra->rounding = rounding;
        }
    }
}

bool pad_extra_is_menu(const PadExtra* extra)
{
    return extra->shape == PadExtraShape::ring || extra->shape == PadExtraShape::list;
}

// ---------------------------------------------------------------------------
// The file: "1.shape = ring", "1.plays = key:F1", "1.entry2.plays = ..."

static const char* get(const SettingsFile* file, const char* section, const char* key)
{
    const char* value = settings_file_get(file, section, key);
    return value != nullptr ? value : "";
}

static void read_action(const SettingsFile* file, const char* section, const std::string* prefix, PadExtraAction* action)
{
    std::string plays = get(file, section, (*prefix + "plays").c_str());
    size_t colon = plays.find(':');
    std::string kind = plays.substr(0, colon);
    for (int32_t k = 0; k < PAD_EXTRA_KIND_COUNT; k++)
    {
        if (kind == KINDS[k])
        {
            action->kind = static_cast<PadExtraKind>(k);
        }
    }
    action->id = colon == std::string::npos ? "" : plays.substr(colon + 1);
    action->label = get(file, section, (*prefix + "label").c_str());
    action->glyph = get(file, section, (*prefix + "glyph").c_str());
}

void pad_extras_load(PadExtras* extras, const SettingsFile* file, const char* section)
{
    extras->extras.clear();
    for (size_t i = 0; i < PAD_EXTRAS_MAX; i++)
    {
        std::string prefix = std::to_string(i + 1) + ".";
        const char* shape = settings_file_get(file, section, (prefix + "shape").c_str());
        if (shape == nullptr)
        {
            break;
        }
        PadExtra extra;
        for (int32_t s = 0; s < static_cast<int32_t>(PadExtraShape::count); s++)
        {
            extra.shape = std::strcmp(shape, SHAPES[s]) == 0 ? static_cast<PadExtraShape>(s) : extra.shape;
        }
        read_action(file, section, &prefix, &extra.action);
        std::sscanf(get(file, section, (prefix + "place").c_str()), "%f %f %f %f", &extra.x[0], &extra.y[0], &extra.x[1], &extra.y[1]);
        for (int32_t side = 0; side < 2; side++)
        {
            extra.x[side] = std::isfinite(extra.x[side]) ? clamped(extra.x[side], 0.0f, 1.0f) : 0.5f;
            extra.y[side] = std::isfinite(extra.y[side]) ? clamped(extra.y[side], 0.0f, 1.0f) : 0.5f;
        }
        float size = std::strtof(get(file, section, (prefix + "size").c_str()), nullptr);
        extra.size = size > 0.0f ? clamped(size, PAD_EXTRA_SIZE_MIN, PAD_EXTRA_SIZE_MAX) : 1.0f;
        for (size_t e = 0; pad_extra_is_menu(&extra) && e < PAD_EXTRA_LIST_MAX; e++)
        {
            std::string entry = prefix + "entry" + std::to_string(e + 1) + ".";
            if (settings_file_get(file, section, (entry + "plays").c_str()) == nullptr)
            {
                break;
            }
            extra.entries.emplace_back();
            read_action(file, section, &entry, &extra.entries.back());
        }
        if (extra.entries.size() > pad_extra_entries_max(extra.shape))
        {
            extra.shape = PadExtraShape::list;   // a ring of 8 from before 2026-12-26: none of them is lost
        }
        extras->extras.push_back(extra);
    }
}

static void write_action(SettingsFile* file, const char* section, const std::string* prefix, const PadExtraAction* action)
{
    std::string plays = std::string(KINDS[static_cast<int32_t>(action->kind)]) + ":" + action->id;
    settings_file_set(file, section, (*prefix + "plays").c_str(), plays.c_str());
    if (!action->label.empty())
    {
        settings_file_set(file, section, (*prefix + "label").c_str(), action->label.c_str());
    }
    if (!action->glyph.empty())
    {
        settings_file_set(file, section, (*prefix + "glyph").c_str(), action->glyph.c_str());
    }
}

void pad_extras_save(const PadExtras* extras, SettingsFile* file, const char* section)
{
    int32_t at = settings_file_find_section(file, section);
    if (at >= 0)
    {
        file->sections[static_cast<size_t>(at)].entries.clear();
    }
    for (size_t i = 0; i < extras->extras.size(); i++)
    {
        const PadExtra* extra = &extras->extras[i];
        std::string prefix = std::to_string(i + 1) + ".";
        char text[96];
        settings_file_set(file, section, (prefix + "shape").c_str(), SHAPES[static_cast<int32_t>(extra->shape)]);
        write_action(file, section, &prefix, &extra->action);
        std::snprintf(text, sizeof(text), "%.4f %.4f %.4f %.4f", static_cast<double>(extra->x[0]),
                      static_cast<double>(extra->y[0]), static_cast<double>(extra->x[1]), static_cast<double>(extra->y[1]));
        settings_file_set(file, section, (prefix + "place").c_str(), text);
        if (extra->shape == PadExtraShape::mouse_area)   // (the others' is shared: pad_extras_share)
        {
            std::snprintf(text, sizeof(text), "%.2f", static_cast<double>(extra->size));
            settings_file_set(file, section, (prefix + "size").c_str(), text);
        }
        for (size_t e = 0; e < extra->entries.size(); e++)
        {
            std::string entry = prefix + "entry" + std::to_string(e + 1) + ".";
            write_action(file, section, &entry, &extra->entries[e]);
        }
    }
}

static bool same_action(const PadExtraAction* a, const PadExtraAction* b)
{
    return a->kind == b->kind && a->id == b->id && a->label == b->label && a->glyph == b->glyph;
}

bool pad_extra_same(const PadExtra* a, const PadExtra* b)
{
    if (a->shape != b->shape || a->entries.size() != b->entries.size() || !same_action(&a->action, &b->action))
    {
        return false;
    }
    for (size_t e = 0; e < a->entries.size(); e++)
    {
        if (!same_action(&a->entries[e], &b->entries[e]))
        {
            return false;
        }
    }
    return true;
}

size_t pad_extras_keep_index(const PadExtras* kept, const PadExtra* extra)
{
    for (size_t i = 0; i < kept->extras.size(); i++)
    {
        if (pad_extra_same(&kept->extras[i], extra))
        {
            return i;
        }
    }
    for (size_t i = 0; i < kept->extras.size(); i++)
    {
        const PadExtra* other = &kept->extras[i];
        if (!extra->action.label.empty() && other->action.label == extra->action.label && pad_extra_is_menu(other) == pad_extra_is_menu(extra))
        {
            return i;
        }
    }
    return kept->extras.size() < PAD_EXTRAS_MAX ? kept->extras.size() : PAD_EXTRAS_MAX;
}

// ---------------------------------------------------------------------------
// Places

static bool inside(const PadExtraRect* rect, float x, float y)
{
    return x >= rect->x && x < rect->x + rect->width && y >= rect->y && y < rect->y + rect->height;
}

int32_t pad_screen_side(float width, float height)
{
    return width > height ? 1 : 0;
}

PadExtraRect pad_extra_rect(const PadExtra* extra, float width, float height)
{
    int32_t side = pad_screen_side(width, height);
    bool area = extra->shape == PadExtraShape::mouse_area;
    PadExtraRect rect;
    rect.width = std::floor(std::fmin((area ? AREA_WIDTH : PAD_EXTRA_SIDE) * extra->size, width));
    rect.height = std::floor(std::fmin((area ? AREA_HEIGHT : PAD_EXTRA_SIDE) * extra->size, height));
    rect.x = std::floor(clamped(extra->x[side] * width - rect.width * 0.5f, 0.0f, width - rect.width));
    rect.y = std::floor(clamped(extra->y[side] * height - rect.height * 0.5f, 0.0f, height - rect.height));
    return rect;
}

static bool on_another(const PadExtras* extras, size_t index, float width, float height)
{
    PadExtraRect rect = pad_extra_rect(&extras->extras[index], width, height);
    for (size_t i = 0; i < extras->extras.size(); i++)
    {
        PadExtraRect other = pad_extra_rect(&extras->extras[i], width, height);
        if (i != index && pad_rects_overlap(&rect, &other))
        {
            return true;
        }
    }
    return false;
}

void pad_extras_find_place(PadExtras* extras, size_t index, float width, float height)
{
    constexpr int32_t ROWS = 4;
    constexpr int32_t COLUMNS = 9;
    constexpr float SIDEWAYS_Y = 0.72f;
    PadExtra* extra = &extras->extras[index];
    int32_t side = pad_screen_side(width, height);
    PadExtraRect rect = pad_extra_rect(extra, width, height);
    float middle_y = side == 1 ? SIDEWAYS_Y : 0.5f;
    for (int32_t i = 0; i < ROWS * COLUMNS; i++)
    {
        // The middle, one to its right, one to its left, two...; then the row over it.
        int32_t column = i % COLUMNS;
        float steps = static_cast<float>((column + 1) / 2) * (column % 2 != 0 ? 1.0f : -1.0f);
        extra->x[side] = clamped(0.5f + steps * (rect.width + PAD_ALIGN_GAP) / width, 0.0f, 1.0f);
        extra->y[side] = clamped(middle_y - static_cast<float>(i / COLUMNS) * (rect.height + PAD_ALIGN_GAP) / height, 0.0f, 1.0f);
        if (!on_another(extras, index, width, height))
        {
            return;
        }
    }
    extra->x[side] = 0.5f;   // (no room at all)
    extra->y[side] = middle_y;
}

void pad_extras_unstack(PadExtras* extras, float width, float height)
{
    constexpr float SAME = 0.0005f;
    int32_t side = pad_screen_side(width, height);
    for (size_t i = 1; i < extras->extras.size(); i++)
    {
        const PadExtra* extra = &extras->extras[i];
        bool stacked = false;
        for (size_t j = 0; j < i; j++)
        {
            const PadExtra* other = &extras->extras[j];
            stacked = stacked || (std::fabs(extra->x[side] - other->x[side]) < SAME && std::fabs(extra->y[side] - other->y[side]) < SAME);
        }
        if (stacked)
        {
            pad_extras_find_place(extras, i, width, height);
        }
    }
}

PadExtraHexagon pad_extra_hexagon(const PadExtra* extra, float width, float height)
{
    PadExtraRect button = pad_extra_rect(extra, width, height);
    PadExtraHexagon hexagon;
    hexagon.inner = std::fmax(HEXAGON_INNER, std::floor(button.width * 0.5f));
    hexagon.outer = hexagon.inner + HEXAGON_DEPTH;
    // The whole of it stays on the screen: near an edge its middle moves in.
    float across = std::ceil(hexagon.outer / COS_30) + EDGE;
    float up = hexagon.outer + EDGE;
    float x = button.x + button.width * 0.5f;
    float y = button.y + button.height * 0.5f;
    hexagon.x = std::floor(width >= 2.0f * across ? clamped(x, across, width - across) : width * 0.5f);
    hexagon.y = std::floor(height >= 2.0f * up ? clamped(y, up, height - up) : height * 0.5f);
    return hexagon;
}

// The way out through a sector's side: up for the first one, then clockwise.
static void sector_way(size_t sector, float* x, float* y)
{
    float angle = TURN * static_cast<float>(sector) / static_cast<float>(PAD_EXTRA_RING_MAX) - TURN * 0.25f;
    *x = std::cos(angle);
    *y = std::sin(angle);
}

// `left`..`right` cut to where a * x >= b.
static void keep_side(float a, float b, float* left, float* right)
{
    constexpr float FLAT = 0.0001f;
    if (a > FLAT)
    {
        *left = std::fmax(*left, b / a);
    }
    else if (a < -FLAT)
    {
        *right = std::fmin(*right, b / a);
    }
    else if (b > 0.0f)
    {
        *right = *left;   // nothing of this line
    }
}

bool pad_extra_sector_line(const PadExtraHexagon* hexagon, size_t sector, float y, float* left, float* right)
{
    float way_x = 0.0f;
    float way_y = 0.0f;
    sector_way(sector, &way_x, &way_y);
    *left = -2.0f * hexagon->outer;
    *right = 2.0f * hexagon->outer;
    // Out: from `inner` to `outer`. Across: as far from the sector's middle as
    // it is wide there, a gap less.
    float out = way_y * y;
    float across = way_x * y;
    keep_side(way_x, hexagon->inner - out, left, right);
    keep_side(-way_x, out - hexagon->outer, left, right);
    keep_side(way_x * TAN_30 + way_y, SECTOR_GAP + across - out * TAN_30, left, right);
    keep_side(way_x * TAN_30 - way_y, SECTOR_GAP - across - out * TAN_30, left, right);
    return *right > *left;
}

PadExtraRect pad_extra_entry_rect(const PadExtra* extra, size_t entry, float width, float height)
{
    PadExtraRect rect;
    if (extra->shape != PadExtraShape::list)
    {
        PadExtraHexagon hexagon = pad_extra_hexagon(extra, width, height);
        float way_x = 0.0f;
        float way_y = 0.0f;
        sector_way(entry, &way_x, &way_y);
        float out = (hexagon.inner + hexagon.outer) * 0.5f;
        rect.width = ENTRY_SIDE;
        rect.height = ENTRY_SIDE;
        rect.x = std::round(hexagon.x + way_x * out - ENTRY_SIDE * 0.5f);
        rect.y = std::round(hexagon.y + way_y * out - ENTRY_SIDE * 0.5f);
        return rect;
    }
    PadExtraRect button = pad_extra_rect(extra, width, height);
    float middle_x = button.x + button.width * 0.5f;
    float middle_y = button.y + button.height * 0.5f;
    rect.width = std::fmin(ROW_WIDTH, width - 2.0f * EDGE);
    rect.height = ROW_HEIGHT;
    // On the side with more room, the column's middle at the button's.
    float beside = middle_x < width * 0.5f ? button.x + button.width + MENU_GAP : button.x - MENU_GAP - rect.width;
    rect.x = std::floor(clamped(beside, EDGE, std::fmax(EDGE, width - rect.width - EDGE)));
    float tall = static_cast<float>(extra->entries.size()) * ROW_HEIGHT;
    float top = clamped(middle_y - tall * 0.5f, EDGE, std::fmax(EDGE, height - tall - EDGE));
    rect.y = std::floor(top) + static_cast<float>(entry) * ROW_HEIGHT;
    return rect;
}

static int32_t sector_at(const PadExtra* extra, float x, float y, float width, float height)
{
    PadExtraHexagon hexagon = pad_extra_hexagon(extra, width, height);
    int32_t farthest = -1;
    float farthest_out = hexagon.inner;
    for (size_t s = 0; s < PAD_EXTRA_RING_MAX; s++)
    {
        float way_x = 0.0f;
        float way_y = 0.0f;
        sector_way(s, &way_x, &way_y);
        float out = (x - hexagon.x) * way_x + (y - hexagon.y) * way_y;
        if (out >= farthest_out)
        {
            farthest = static_cast<int32_t>(s);
            farthest_out = out;
        }
    }
    return farthest >= 0 && static_cast<size_t>(farthest) < extra->entries.size() ? farthest : -1;
}

int32_t pad_extra_entry_at(const PadExtra* extra, float x, float y, float width, float height)
{
    if (extra->shape != PadExtraShape::list)
    {
        return sector_at(extra, x, y, width, height);
    }
    // On an entry: that one, even where the menu had to cover its button.
    int32_t nearest = -1;
    float nearest_distance = 0.0f;
    for (size_t e = 0; e < extra->entries.size(); e++)
    {
        PadExtraRect rect = pad_extra_entry_rect(extra, e, width, height);
        if (inside(&rect, x, y))
        {
            return static_cast<int32_t>(e);
        }
        float distance = std::fabs(y - (rect.y + rect.height * 0.5f));
        if (nearest < 0 || distance < nearest_distance)
        {
            nearest = static_cast<int32_t>(e);
            nearest_distance = distance;
        }
    }
    PadExtraRect button = pad_extra_rect(extra, width, height);
    return inside(&button, x, y) ? -1 : nearest;
}

int32_t pad_extras_at(const PadExtras* extras, float x, float y, float width, float height)
{
    for (size_t i = extras->extras.size(); i > 0; i--)
    {
        PadExtraRect rect = pad_extra_rect(&extras->extras[i - 1], width, height);
        if (inside(&rect, x, y))
        {
            return static_cast<int32_t>(i - 1);
        }
    }
    return -1;
}

// ---------------------------------------------------------------------------
// Playing

static TouchFinger* find_finger(TouchFingers* fingers, uint64_t id)
{
    for (int32_t f = 0; f < fingers->count; f++)
    {
        if (fingers->fingers[f].id == id && fingers->fingers[f].owner == OWNER)
        {
            return &fingers->fingers[f];
        }
    }
    return nullptr;
}

void pad_extras_play(const PadExtras* extras, PadExtrasPlay* play, TouchFingers* fingers, float width, float height,
                     float scale, uint64_t now_ms)
{
    play->mouse_dx = 0.0f;
    play->mouse_dy = 0.0f;
    size_t count = extras->extras.size() < PAD_EXTRAS_MAX ? extras->extras.size() : PAD_EXTRAS_MAX;
    for (size_t i = 0; i < PAD_EXTRAS_MAX; i++)
    {
        play->plays[i].picked = -1;
        play->plays[i].tapped = false;
        if (i >= count)
        {
            play->plays[i] = PadExtraPlay{};
        }
    }
    for (int32_t f = 0; f < fingers->count; f++)
    {
        TouchFinger* finger = &fingers->fingers[f];
        int32_t on = finger->began && finger->owner == nullptr
                         ? pad_extras_at(extras, finger->x / scale, finger->y / scale, width, height)
                         : -1;
        if (on < 0 || static_cast<size_t>(on) >= count)
        {
            continue;
        }
        finger->owner = OWNER;
        PadExtraPlay* one = &play->plays[on];
        if (one->held)
        {
            continue;   // another finger has it: this one does nothing
        }
        *one = PadExtraPlay{};
        one->held = true;
        one->finger = finger->id;
        one->last_x = finger->x;
        one->last_y = finger->y;
        one->down_ms = now_ms;
        fingers->presses++;
    }
    for (size_t i = 0; i < count; i++)
    {
        const PadExtra* extra = &extras->extras[i];
        PadExtraPlay* one = &play->plays[i];
        if (!one->held)
        {
            continue;
        }
        const TouchFinger* finger = find_finger(fingers, one->finger);
        if (finger == nullptr)
        {
            *one = PadExtraPlay{};   // gone without a lift (the fingers were cleared): nothing is picked
            continue;
        }
        if (extra->shape == PadExtraShape::mouse_area)
        {
            float dx = finger->x - one->last_x;
            float dy = finger->y - one->last_y;
            play->mouse_dx += dx;
            play->mouse_dy += dy;
            one->travel += std::sqrt(dx * dx + dy * dy) / scale;
        }
        one->last_x = finger->x;
        one->last_y = finger->y;
        if (pad_extra_is_menu(extra))
        {
            PadExtraRect button = pad_extra_rect(extra, width, height);
            one->left = one->left || !inside(&button, finger->x / scale, finger->y / scale);
            int32_t entry = one->left ? pad_extra_entry_at(extra, finger->x / scale, finger->y / scale, width, height) : -1;
            fingers->crossings += entry >= 0 && entry != one->entry ? 1 : 0;   // a tick from one to the next
            one->entry = entry;
        }
        // A button's tap inside one frame (`began` and `lifted` together) is
        // held for it; a menu or the mouse area ends with the lift.
        if (finger->lifted && !(finger->began && extra->shape == PadExtraShape::button))
        {
            int32_t picked = one->entry;
            bool tapped = extra->shape == PadExtraShape::mouse_area && one->travel <= TAP_TRAVEL &&
                          now_ms - one->down_ms <= TAP_MS;
            *one = PadExtraPlay{};
            one->picked = picked;
            one->tapped = tapped;
        }
    }
}
