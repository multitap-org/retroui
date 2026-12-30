// The pad's loose buttons and menus (pad_extras.h): kept in a file and read
// back, every entry on the screen, a menu opened, slid over and picked, the
// mouse area's movement and tap.

#include "pad_extras.h"

#include "pad_align.h"
#include "pad_glyphs.h"
#include "settings_file.h"
#include "test_check.h"

static PadExtra menu_of(PadExtraShape shape, size_t entries, float x, float y)
{
    PadExtra extra;
    extra.shape = shape;
    extra.x[0] = extra.x[1] = x;
    extra.y[0] = extra.y[1] = y;
    for (size_t e = 0; e < entries; e++)
    {
        PadExtraAction action;
        action.kind = PadExtraKind::hotkey;
        action.id = "hotkey.save_state";
        extra.entries.push_back(action);
    }
    return extra;
}

static void test_file()
{
    PadExtras extras;
    extras.extras.push_back(menu_of(PadExtraShape::ring, 2, 0.25f, 0.75f));
    extras.extras[0].entries[1].kind = PadExtraKind::key;
    extras.extras[0].entries[1].id = "Keypad :";
    extras.extras[0].entries[1].label = "ASK = YES";
    extras.extras[0].entries[1].glyph = "sword";
    PadExtra turbo;
    turbo.action.kind = PadExtraKind::turbo;
    turbo.action.id = "8";
    turbo.size = 1.5f;
    extras.extras.push_back(turbo);
    PadExtra area = menu_of(PadExtraShape::mouse_area, 0, 0.5f, 0.5f);
    area.size = 2.0f;
    extras.extras.push_back(area);
    SettingsFile file;
    pad_extras_save(&extras, &file, "buttons:snes9x");
    std::string text;
    settings_file_to_text(&file, "test", &text);
    SettingsFile again;
    settings_file_parse(&again, text.c_str(), text.size(), "test");
    PadExtras read;
    pad_extras_load(&read, &again, "buttons:snes9x");
    check(read.extras.size() == 3, "all come back");
    if (read.extras.size() == 3)
    {
        check(read.extras[0].shape == PadExtraShape::ring && read.extras[0].entries.size() == 2, "the menu and its entries");
        check(read.extras[0].x[0] > 0.24f && read.extras[0].x[0] < 0.26f, "its place");
        check(read.extras[0].entries[1].kind == PadExtraKind::key && read.extras[0].entries[1].id == "Keypad :", "an id with a colon");
        check(read.extras[0].entries[1].label == "ASK = YES" && read.extras[0].entries[1].glyph == "sword", "label and glyph");
        check(read.extras[1].action.kind == PadExtraKind::turbo && read.extras[1].size == 1.0f, "the turbo, its size not its own");
        check(read.extras[2].size > 1.9f, "the area and its size");
    }
    extras.extras.erase(extras.extras.begin());
    extras.extras.pop_back();
    pad_extras_save(&extras, &again, "buttons:snes9x");
    pad_extras_load(&read, &again, "buttons:snes9x");
    check(read.extras.size() == 1 && read.extras[0].entries.empty(), "a deleted one leaves nothing behind");
    // A ring of 8, from when it could have them: a linear menu with all of them.
    settings_file_set(&again, "buttons:old", "1.shape", "ring");
    for (int e = 1; e <= 8; e++)
    {
        settings_file_set(&again, "buttons:old", ("1.entry" + std::to_string(e) + ".plays").c_str(), "key:F1");
    }
    pad_extras_load(&read, &again, "buttons:old");
    check(read.extras.size() == 1 && read.extras[0].shape == PadExtraShape::list && read.extras[0].entries.size() == 8, "a ring too big is a list");
    pad_extras_load(&read, &again, "buttons:other");
    check(read.extras.empty(), "another core has its own");
}

// The buttons and menus have one size and corners; an area keeps its size.
static void test_share()
{
    PadExtras extras;
    extras.extras.push_back(menu_of(PadExtraShape::ring, 2, 0.5f, 0.5f));
    extras.extras.push_back(menu_of(PadExtraShape::mouse_area, 0, 0.5f, 0.5f));
    extras.extras.emplace_back();
    pad_extras_share(&extras, 1.5f, 0.5f);
    check(extras.extras[0].size == 1.5f && extras.extras[2].size == 1.5f && extras.extras[2].rounding == 0.5f, "shared by buttons and menus");
    check(extras.extras[1].size == 1.0f && extras.extras[1].rounding == 0.0f, "not by a mouse area");
}

// A set to pick from: the same one isn't in it twice, wherever it was on the screen.
static void test_keep()
{
    PadExtras kept;
    PadExtra menu = menu_of(PadExtraShape::ring, 2, 0.2f, 0.2f);
    check(pad_extras_keep_index(&kept, &menu) == 0, "keep: the first");
    kept.extras.push_back(menu);
    menu.x[0] = 0.9f;
    check(pad_extra_same(&kept.extras[0], &menu) && pad_extras_keep_index(&kept, &menu) == 0, "keep: moved, it is the same one");
    menu.entries.pop_back();
    check(!pad_extra_same(&kept.extras[0], &menu) && pad_extras_keep_index(&kept, &menu) == 1, "keep: another one goes after it");
    kept.extras[0].action.label = "STATES";
    menu.action.label = "STATES";
    check(pad_extras_keep_index(&kept, &menu) == 0, "keep: with the same label it takes its place");
    PadExtra button;
    button.action.label = "STATES";
    check(pad_extras_keep_index(&kept, &button) == 1, "keep: but a button's isn't a menu's");
    kept.extras.resize(PAD_EXTRAS_MAX, menu);
    check(pad_extras_keep_index(&kept, &button) == PAD_EXTRAS_MAX, "keep: no room");
}

// The hexagon: its middle and its empty sectors pick nothing, and its sectors don't overlap.
static void test_hexagon()
{
    PadExtra extra = menu_of(PadExtraShape::ring, 4, 0.5f, 0.5f);
    PadExtraHexagon hexagon = pad_extra_hexagon(&extra, 420.0f, 195.0f);
    check(pad_extra_entry_at(&extra, hexagon.x, hexagon.y, 420.0f, 195.0f) == -1, "the middle picks nothing");
    check(pad_extra_entry_at(&extra, hexagon.x, hexagon.y - 80.0f, 420.0f, 195.0f) == 0, "far up: the first one");
    PadExtraRect empty = pad_extra_entry_rect(&extra, 5, 420.0f, 195.0f);
    check(pad_extra_entry_at(&extra, empty.x + 12.0f, empty.y + 12.0f, 420.0f, 195.0f) == -1, "an empty sector picks nothing");
    bool apart = true;
    for (float y = -hexagon.outer + 0.5f; y < hexagon.outer; y += 1.0f)
    {
        for (size_t s = 0; s < PAD_EXTRA_RING_MAX; s++)
        {
            float left = 0.0f;
            float right = 0.0f;
            float other_left = 0.0f;
            float other_right = 0.0f;
            bool here = pad_extra_sector_line(&hexagon, s, y, &left, &right);
            for (size_t o = s + 1; here && o < PAD_EXTRA_RING_MAX; o++)
            {
                apart = apart && (!pad_extra_sector_line(&hexagon, o, y, &other_left, &other_right) || other_right <= left || other_left >= right);
            }
        }
    }
    check(apart, "the sectors don't overlap");
}

// Buttons added in the middle: each its own place, both ways up.
static void test_find_place()
{
    PadExtras extras;
    for (size_t i = 0; i < 12; i++)
    {
        extras.extras.emplace_back();
    }
    const float screens[][2] = {{195.0f, 420.0f}, {420.0f, 195.0f}};
    for (size_t s = 0; s < 2; s++)
    {
        float width = screens[s][0];
        float height = screens[s][1];
        extras.extras[0].x[s] = 0.1f;   // moved by the user
        pad_extras_unstack(&extras, width, height);
        bool apart = true;
        for (size_t i = 0; i < extras.extras.size(); i++)
        {
            PadExtraRect rect = pad_extra_rect(&extras.extras[i], width, height);
            for (size_t j = 0; j < i; j++)
            {
                PadExtraRect other = pad_extra_rect(&extras.extras[j], width, height);
                apart = apart && !pad_rects_overlap(&rect, &other);
            }
        }
        check(apart && extras.extras[0].x[s] < 0.11f, "stacked buttons come apart, a moved one stays");
    }
}

static void test_places()
{
    const float places[][2] = {{0.0f, 0.0f}, {1.0f, 0.0f}, {0.0f, 1.0f}, {1.0f, 1.0f}, {0.5f, 0.5f}};
    const float screens[][2] = {{195.0f, 420.0f}, {420.0f, 195.0f}};
    bool on_screen = true;
    bool own = true;
    for (int s = 0; s < 2; s++)
    {
        for (int p = 0; p < 5; p++)
        {
            for (int k = 0; k < 2; k++)
            {
                PadExtraShape shape = k == 0 ? PadExtraShape::ring : PadExtraShape::list;
                PadExtra extra = menu_of(shape, pad_extra_entries_max(shape), places[p][0], places[p][1]);
                float width = screens[s][0];
                float height = screens[s][1];
                for (size_t e = 0; e < extra.entries.size(); e++)
                {
                    PadExtraRect rect = pad_extra_entry_rect(&extra, e, width, height);
                    on_screen = on_screen && rect.x >= 0.0f && rect.y >= 0.0f && rect.x + rect.width <= width &&
                                rect.y + rect.height <= height;
                    int32_t at = pad_extra_entry_at(&extra, rect.x + rect.width * 0.5f, rect.y + rect.height * 0.5f, width, height);
                    own = own && at == static_cast<int32_t>(e);
                }
            }
        }
    }
    check(on_screen, "every entry on the screen, from any corner");
    check(own, "an entry's middle picks it");
}

static void frame(const PadExtras* extras, PadExtrasPlay* play, TouchFingers* fingers, uint64_t now_ms)
{
    pad_extras_play(extras, play, fingers, 420.0f, 195.0f, 2.0f, now_ms);
}

static void next(TouchFingers* fingers, float x, float y, bool lifted)
{
    fingers->fingers[0].began = false;
    fingers->fingers[0].x = x * 2.0f;
    fingers->fingers[0].y = y * 2.0f;
    fingers->fingers[0].lifted = lifted;
    fingers->presses = 0;
    fingers->crossings = 0;
}

static void down(TouchFingers* fingers, float x, float y)
{
    *fingers = TouchFingers{};
    fingers->count = 1;
    next(fingers, x, y, false);
    fingers->fingers[0].id = 7;
    fingers->fingers[0].began = true;
}

static void test_play()
{
    PadExtras extras;
    extras.extras.push_back(menu_of(PadExtraShape::ring, 4, 0.5f, 0.5f));
    PadExtra area;
    area.shape = PadExtraShape::mouse_area;
    area.x[1] = 0.85f;
    extras.extras.push_back(area);
    PadExtrasPlay play;
    TouchFingers fingers;

    down(&fingers, 210.0f, 97.0f);
    frame(&extras, &play, &fingers, 0);
    check(play.plays[0].held && play.plays[0].entry == -1 && fingers.presses == 1, "the menu opens under the finger");
    check(fingers.fingers[0].owner != nullptr, "the finger is the menu's, not the pad's");
    PadExtraRect second = pad_extra_entry_rect(&extras.extras[0], 1, 420.0f, 195.0f);
    next(&fingers, second.x + 12.0f, second.y + 12.0f, false);
    frame(&extras, &play, &fingers, 16);
    check(play.plays[0].entry == 1 && fingers.crossings == 1, "sliding to an entry lights it");
    next(&fingers, second.x + 12.0f, second.y + 12.0f, true);
    frame(&extras, &play, &fingers, 32);
    check(!play.plays[0].held && play.plays[0].picked == 1, "letting go picks it");
    fingers.count = 0;
    frame(&extras, &play, &fingers, 48);
    check(play.plays[0].picked == -1, "once");

    down(&fingers, 210.0f, 97.0f);
    frame(&extras, &play, &fingers, 100);
    next(&fingers, 210.0f, 97.0f, true);
    frame(&extras, &play, &fingers, 116);
    check(play.plays[0].picked == -1, "letting go on the button picks nothing");

    down(&fingers, 357.0f, 97.0f);
    frame(&extras, &play, &fingers, 200);
    next(&fingers, 357.0f, 97.0f, true);
    frame(&extras, &play, &fingers, 260);
    check(play.plays[1].tapped, "a tap on the mouse area");
    down(&fingers, 357.0f, 97.0f);
    frame(&extras, &play, &fingers, 300);
    next(&fingers, 377.0f, 97.0f, false);
    frame(&extras, &play, &fingers, 316);
    check(play.mouse_dx > 39.0f && play.mouse_dx < 41.0f, "a slide moves the mouse, in window pixels");
    next(&fingers, 377.0f, 97.0f, true);
    frame(&extras, &play, &fingers, 332);
    check(!play.plays[1].tapped && play.mouse_dx == 0.0f, "a slide isn't a tap");
    fingers.count = 0;
    frame(&extras, &play, &fingers, 340);
    down(&fingers, 357.0f, 97.0f);
    fingers.fingers[0].lifted = true;
    frame(&extras, &play, &fingers, 350);
    check(play.plays[1].tapped, "down and up in one frame is a tap too");

    down(&fingers, 20.0f, 20.0f);
    frame(&extras, &play, &fingers, 400);
    check(fingers.fingers[0].owner == nullptr && !play.plays[0].held, "elsewhere the finger is the pad's");
}

int main()
{
    test_file();
    test_places();
    test_find_place();
    test_share();
    test_keep();
    test_hexagon();
    test_play();
    PadGlyphs glyphs;
    pad_glyphs_load(&glyphs, "");
    check(pad_glyphs_find(&glyphs, "fast_forward") != nullptr && pad_glyphs_find(&glyphs, "") == nullptr, "the shipped glyphs");
    return test_result("pad extras");
}
