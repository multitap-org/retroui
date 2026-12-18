// The connection HUD's plain parts (stats_hud.h): the level's table, the
// card's place and its light corner snap, and the finger that moves it, which
// leaves a finger on a pad's button to the pad.

#include <cmath>
#include <cstdio>
#include <cstring>

#include "pad_layouts.h"
#include "retropad.h"
#include "stats_hud.h"
#include "touch_fingers.h"
#include "touch_ui.h"

static int g_failures = 0;

static void check(bool ok, const char* what)
{
    if (!ok)
    {
        std::printf("FAILED: %s\n", what);
        g_failures++;
    }
}

static bool near(float a, float b)
{
    return std::fabs(a - b) < 0.001f;
}

static StatsHudLevel level_of(uint32_t ping_ms, float loss, bool sent_known, float arriving)
{
    StatsHudSignal signal;
    signal.ready = true;
    signal.ping_ms = ping_ms;
    signal.loss = loss;
    signal.sent_known = sent_known;
    signal.arriving = arriving;
    return stats_hud_level(&signal);
}

static void test_level()
{
    StatsHudSignal off;
    StatsHudLevel level = stats_hud_level(&off);
    check(level.tone == StatsHudTone::off && level.bars == 0, "level: not ready is off, no bars");

    level = level_of(20, 0.0f, true, 1.0f);
    check(level.tone == StatsHudTone::good && level.bars == 4, "level: 20 ms, no loss, all arriving: 4 white");
    level = level_of(49, 0.009f, true, 0.95f);
    check(level.bars == 4, "level: just under every 4-bar limit");
    level = level_of(50, 0.0f, true, 1.0f);
    check(level.tone == StatsHudTone::worse && level.bars == 3, "level: 50 ms is 3 amber");
    level = level_of(20, 0.01f, true, 1.0f);
    check(level.bars == 3, "level: 1% loss is 3");
    level = level_of(20, 0.0f, true, 0.94f);
    check(level.bars == 3, "level: 94% arriving is 3");
    level = level_of(20, 0.0f, false, 0.10f);
    check(level.bars == 4, "level: arriving doesn't count before the host's numbers");
    level = level_of(120, 0.004f, true, 1.0f);
    check(level.tone == StatsHudTone::bad && level.bars == 2, "level: 120 ms is 2 red");
    level = level_of(20, 0.05f, true, 1.0f);
    check(level.bars == 2, "level: 5% loss is 2");
    level = level_of(140, 0.032f, true, 0.8f);
    check(level.tone == StatsHudTone::bad && level.bars == 2, "level: 140 ms, 3.2%, 80%: 2");
    level = level_of(150, 0.0f, true, 1.0f);
    check(level.tone == StatsHudTone::bad && level.bars == 1, "level: 150 ms is 1 red");
    level = level_of(20, 0.0f, true, 0.5f);
    check(level.bars == 1, "level: half the frames arriving is 1");
}

static void test_place()
{
    StatsHudRect picture;
    picture.x = 10.0f;
    picture.y = 20.0f;
    picture.width = 200.0f;
    picture.height = 100.0f;
    float x = 0.0f;
    float y = 0.0f;
    StatsHudSpot spot;
    stats_hud_place(&spot, &picture, 50.0f, 30.0f, &x, &y);
    check(near(x, 10.0f + STATS_HUD_MARGIN) && near(y, 20.0f + STATS_HUD_MARGIN), "place: the default is the top left corner");
    spot.x = 1.0f;
    spot.y = 1.0f;
    stats_hud_place(&spot, &picture, 50.0f, 30.0f, &x, &y);
    check(near(x, 210.0f - STATS_HUD_MARGIN - 50.0f) && near(y, 120.0f - STATS_HUD_MARGIN - 30.0f), "place: 1, 1 is the bottom right");

    // Free placement in the middle.
    spot = stats_hud_spot_at(80.0f, 50.0f, &picture, 50.0f, 30.0f);
    stats_hud_place(&spot, &picture, 50.0f, 30.0f, &x, &y);
    check(near(x, 80.0f) && near(y, 50.0f), "spot: free in the middle, where it's let go");
    // Near one edge only: no snap.
    spot = stats_hud_spot_at(80.0f, 20.0f + STATS_HUD_MARGIN + 3.0f, &picture, 50.0f, 30.0f);
    stats_hud_place(&spot, &picture, 50.0f, 30.0f, &x, &y);
    check(near(x, 80.0f) && near(y, 27.0f), "spot: near the top edge only stays put");
    // Near a corner: snapped into it.
    spot = stats_hud_spot_at(210.0f - STATS_HUD_MARGIN - 50.0f - 6.0f, 120.0f - STATS_HUD_MARGIN - 30.0f - 5.0f, &picture, 50.0f,
                             30.0f);
    check(near(spot.x, 1.0f) && near(spot.y, 1.0f), "spot: near the bottom right corner snaps into it");
    spot = stats_hud_spot_at(10.0f + STATS_HUD_MARGIN + 7.0f, 20.0f + STATS_HUD_MARGIN + 2.0f, &picture, 50.0f, 30.0f);
    check(near(spot.x, 0.0f) && near(spot.y, 0.0f), "spot: near the top left corner snaps into it");
    // Out of the picture: kept in.
    spot = stats_hud_spot_at(-500.0f, 900.0f, &picture, 50.0f, 30.0f);
    check(near(spot.x, 0.0f) && near(spot.y, 1.0f), "spot: dragged out, kept inside");
    // A picture smaller than the card: at the top left.
    StatsHudRect tiny = picture;
    tiny.width = 20.0f;
    spot = stats_hud_spot_at(50.0f, 50.0f, &tiny, 50.0f, 30.0f);
    check(near(spot.x, 0.0f), "spot: no room across, at the left");
}

static void put_finger(TouchFingers* fingers, uint64_t id, float x, float y)
{
    TouchFinger* finger = &fingers->fingers[fingers->count];
    *finger = TouchFinger{};
    finger->id = id;
    finger->x = x;
    finger->y = y;
    finger->began = true;
    fingers->count++;
}

static void test_drag()
{
    StatsHudRect picture;
    picture.width = 300.0f;
    picture.height = 200.0f;
    StatsHudRect card;
    card.x = STATS_HUD_MARGIN;
    card.y = STATS_HUD_MARGIN;
    card.width = 60.0f;
    card.height = 30.0f;
    StatsHudSpot spot;
    StatsHudDrag drag;
    TouchFingers fingers;

    // A tap (no move): the card stays, nothing to save.
    put_finger(&fingers, 7, 20.0f, 15.0f);
    StatsHudMove move = stats_hud_drag(&drag, &fingers, 1.0f, &card, &picture, nullptr, nullptr, nullptr, &spot);
    check(move == StatsHudMove::none && drag.finger == 7, "drag: a finger on the card takes it");
    check(fingers.fingers[0].owner == STATS_HUD_FINGER, "drag: the finger is the card's (a pad won't take it)");
    fingers.fingers[0].lifted = true;
    move = stats_hud_drag(&drag, &fingers, 1.0f, &card, &picture, nullptr, nullptr, nullptr, &spot);
    check(move == StatsHudMove::none && drag.finger == 0 && near(spot.x, 0.0f), "drag: a tap doesn't move it");
    touch_fingers_end_frame(&fingers);

    // A drag to the middle, at scale 2 (window pixels).
    put_finger(&fingers, 8, 40.0f, 30.0f);   // retro (20, 15)
    stats_hud_drag(&drag, &fingers, 2.0f, &card, &picture, nullptr, nullptr, nullptr, &spot);
    touch_fingers_end_frame(&fingers);
    fingers.fingers[0].x = 2.0f * 136.0f;
    fingers.fingers[0].y = 2.0f * 96.0f;
    move = stats_hud_drag(&drag, &fingers, 2.0f, &card, &picture, nullptr, nullptr, nullptr, &spot);
    check(move == StatsHudMove::moving, "drag: past the threshold it moves");
    float x = 0.0f;
    float y = 0.0f;
    stats_hud_place(&spot, &picture, card.width, card.height, &x, &y);
    check(near(x, 120.0f) && near(y, 85.0f), "drag: the card follows where it was grabbed");
    fingers.fingers[0].lifted = true;
    move = stats_hud_drag(&drag, &fingers, 2.0f, &card, &picture, nullptr, nullptr, nullptr, &spot);
    check(move == StatsHudMove::dropped && drag.finger == 0, "drag: let go after moving: dropped (save it)");
    touch_fingers_end_frame(&fingers);

    // A finger in the squares' place is theirs.
    StatsHudRect keep_out = card;
    spot = StatsHudSpot{};
    put_finger(&fingers, 9, 20.0f, 15.0f);
    stats_hud_drag(&drag, &fingers, 1.0f, &card, &picture, nullptr, nullptr, &keep_out, &spot);
    check(drag.finger == 0 && fingers.fingers[0].owner == nullptr, "drag: a finger on the squares isn't taken");
    fingers.fingers[0].lifted = true;
    touch_fingers_end_frame(&fingers);
}

// The pad is on top: a finger on its button under the card is the pad's.
static void test_pad_on_top()
{
    PadLayouts* layouts = new PadLayouts{};
    pad_layouts_init(layouts);
    PadLayout* layout = pad_layouts_get(layouts, PadLayoutId::remote_overlay_landscape);
    PadFrame frame = pad_frame_fit_into(layout->width, layout->height, 0.0f, 0.0f, 422.0f, 195.0f);
    int32_t a = -1;
    for (int32_t i = 0; i < layout->count; i++)
    {
        if (std::strcmp(layout->parts[i].id, "##a") == 0)
        {
            a = i;
        }
    }
    check(a >= 0, "pad: the landscape overlay has A");
    if (a < 0)
    {
        delete layouts;
        return;
    }
    float left = 0.0f;
    float top = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
    pad_layout_part_rect(layout, a, &left, &top, &width, &height);
    float a_x = pad_x(&frame, left + width * 0.5f);
    float a_y = pad_y(&frame, top + height * 0.5f);
    check(pad_layout_part_at(&frame, layout, a_x, a_y), "pad: A's middle is a part");
    check(!pad_layout_part_at(&frame, layout, 211.0f, 60.0f), "pad: the picture's middle isn't");

    // The card over A: a finger on A stays free and A is pressed.
    StatsHudRect picture;
    picture.width = 422.0f;
    picture.height = 195.0f;
    StatsHudRect card;
    card.x = a_x - 30.0f;
    card.y = a_y - 15.0f;
    card.width = 60.0f;
    card.height = 30.0f;
    StatsHudSpot spot;
    StatsHudDrag drag;
    TouchFingers fingers;
    put_finger(&fingers, 3, a_x, a_y);
    stats_hud_drag(&drag, &fingers, 1.0f, &card, &picture, &frame, layout, nullptr, &spot);
    check(drag.finger == 0 && fingers.fingers[0].owner == nullptr, "pad: a finger on A under the card stays the pad's");
    RetroPad pad;
    TouchUi ui;
    ui.scale = 1;
    ui.fingers = &fingers;
    ui.pad = &pad;
    pad_layout_play(&ui, &frame, layout);
    check((pad.buttons & (1u << static_cast<uint32_t>(RetroPadButton::a))) != 0, "pad: A works under the card");
    delete layouts;
}

int main()
{
    test_level();
    test_place();
    test_drag();
    test_pad_on_top();
    if (g_failures > 0)
    {
        std::printf("stats hud: %d checks failed\n", g_failures);
        return 1;
    }
    std::printf("stats hud: all checks passed\n");
    return 0;
}
