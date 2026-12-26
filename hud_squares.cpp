#include "hud_squares.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "pad_align.h"

constexpr float PROBE_STEP = STATS_HUD_SQUARE * 0.25f;   // between the points looked at for a pad button under the row
constexpr float PAD_GAP = 4.0f;                          // between the picture and the pad when the row is elsewhere

static_assert(PAD_EXTRA_SIDE == STATS_HUD_SQUARE && PAD_ALIGN_GAP == STATS_HUD_SQUARE_GAP, "the loose buttons are as the squares");

static size_t side_of(float width, float height)
{
    return width > height ? 1 : 0;
}

float hud_squares_gap(const HudSquaresPlace* place)
{
    return place->moved[0] ? PAD_GAP : STATS_HUD_SQUARE + 2.0f * STATS_HUD_SQUARE_MARGIN;
}

static bool on_pad_button(const HudSquaresRoom* room, float x, float y)
{
    for (float at_y = y; at_y <= y + STATS_HUD_SQUARE; at_y += PROBE_STEP)
    {
        for (float at_x = x; at_x <= x + room->row_width; at_x += PROBE_STEP)
        {
            if (pad_layout_part_at(room->frame, room->layout, at_x, at_y) ||
                (room->extras != nullptr && pad_extras_at(room->extras, at_x, at_y, room->width, room->height) >= 0))
            {
                return true;
            }
        }
    }
    return false;
}

StatsHudRect hud_squares_rect(const HudSquaresPlace* place, const HudSquaresRoom* room)
{
    size_t side = side_of(room->width, room->height);
    StatsHudRect row;
    row.width = room->row_width;
    row.height = STATS_HUD_SQUARE;
    if (place->moved[side])
    {
        // (To the nearest: a share read from the file is a little off, and would lose a pixel.)
        row.x = std::round(place->x[side] * (room->width - row.width));
        row.y = std::round(place->y[side] * (room->height - row.height));
        return row;
    }
    float corner = room->width - STATS_HUD_SQUARE_MARGIN - row.width;
    row.x = corner;
    row.y = STATS_HUD_SQUARE_MARGIN;
    if (room->pad_below)
    {
        row.y += room->picture_height;
        return row;
    }
    if (side == 1)
    {
        row.y = room->height - row.height - STATS_HUD_SQUARE_MARGIN;
    }
    while (row.x >= 0.0f && on_pad_button(room, row.x, row.y))
    {
        row.x -= STATS_HUD_SQUARE + STATS_HUD_SQUARE_GAP;
    }
    row.x = row.x < 0.0f ? corner : row.x;   // the pad covers the whole row: the corner, where they are looked for
    return row;
}

static float share(float value, float room)
{
    float at = room > 0.0f ? value / room : 0.0f;
    return at < 0.0f ? 0.0f : (at > 1.0f ? 1.0f : at);
}

void hud_squares_move(HudSquaresPlace* place, const StatsHudRect* row, float dx, float dy, float width, float height)
{
    size_t side = side_of(width, height);
    // (From where it is: the share itself keeps what whole pixels would lose.)
    float room_x = width - row->width;
    float room_y = height - row->height;
    float x = place->moved[side] ? place->x[side] * room_x : row->x;
    float y = place->moved[side] ? place->y[side] * room_y : row->y;
    place->moved[side] = true;
    place->x[side] = share(x + dx, room_x);
    place->y[side] = share(y + dy, room_y);
}

void hud_squares_reset(HudSquaresPlace* place, float width, float height)
{
    place->moved[side_of(width, height)] = false;
}

static const char* const SECTION = "squares";
static const char* const KEYS[2][2] = {{"upright_x", "upright_y"}, {"sideways_x", "sideways_y"}};

static bool read_share(const SettingsFile* file, const char* key, float* out)
{
    const char* text = settings_file_get(file, SECTION, key);
    if (text == nullptr)
    {
        return false;
    }
    char* end = nullptr;
    float value = std::strtof(text, &end);
    *out = share(value, 1.0f);
    return end != text;
}

void hud_squares_load(HudSquaresPlace* place, const SettingsFile* file)
{
    for (size_t side = 0; side < 2; side++)
    {
        place->moved[side] = read_share(file, KEYS[side][0], &place->x[side]) && read_share(file, KEYS[side][1], &place->y[side]);
    }
    read_share(file, "rounding", &place->rounding);
}

void hud_squares_save(const HudSquaresPlace* place, SettingsFile* file)
{
    for (size_t side = 0; side < 2; side++)
    {
        char x[16] = "auto";
        char y[16] = "auto";
        if (place->moved[side])
        {
            std::snprintf(x, sizeof(x), "%.4f", static_cast<double>(place->x[side]));
            std::snprintf(y, sizeof(y), "%.4f", static_cast<double>(place->y[side]));
        }
        settings_file_set(file, SECTION, KEYS[side][0], x);
        settings_file_set(file, SECTION, KEYS[side][1], y);
    }
    char rounding[16];
    std::snprintf(rounding, sizeof(rounding), "%.2f", static_cast<double>(place->rounding));
    settings_file_set(file, SECTION, "rounding", rounding);
}
