// The connection HUD's plain parts (stats_hud.h): the level's table, the
// card's place and its light corner snap, and the finger that moves it, which
// leaves a finger on a pad's button to the pad.

#include <cmath>
#include <cstdio>
#include <cstring>

#include "pad_layouts.h"
#include "retropad.h"
#include "stats_hud.h"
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
    stats_hud_place(StatsHudCorner::top_left, &picture, nullptr, 50.0f, 30.0f, &x, &y);
    check(near(x, 10.0f + STATS_HUD_MARGIN) && near(y, 20.0f + STATS_HUD_MARGIN), "place: the top left corner");
    stats_hud_place(StatsHudCorner::bottom_right, &picture, nullptr, 50.0f, 30.0f, &x, &y);
    check(near(x, 210.0f - STATS_HUD_MARGIN - 50.0f) && near(y, 120.0f - STATS_HUD_MARGIN - 30.0f), "place: the bottom right");

    // The squares at the top right: the card under them, only there.
    StatsHudRect squares;
    squares.x = 160.0f;
    squares.y = 22.0f;
    squares.width = 48.0f;
    squares.height = 22.0f;
    stats_hud_place(StatsHudCorner::top_right, &picture, &squares, 50.0f, 30.0f, &x, &y);
    check(near(x, 210.0f - STATS_HUD_MARGIN - 50.0f) && near(y, 44.0f + STATS_HUD_MARGIN), "place: under the squares");
    stats_hud_place(StatsHudCorner::top_left, &picture, &squares, 50.0f, 30.0f, &x, &y);
    check(near(y, 20.0f + STATS_HUD_MARGIN), "place: beside them it stays at the top");
    // Under the squares a tall card goes up only as far as the bottom needs.
    stats_hud_place(StatsHudCorner::top_right, &picture, &squares, 50.0f, 70.0f, &x, &y);
    check(near(y, 120.0f - STATS_HUD_MARGIN - 70.0f), "place: under the squares, up only as needed");
    // At the bottom right: the card over them.
    StatsHudRect low = squares;
    low.y = 94.0f;
    stats_hud_place(StatsHudCorner::bottom_right, &picture, &low, 50.0f, 30.0f, &x, &y);
    check(near(y, 94.0f - STATS_HUD_MARGIN - 30.0f), "place: over the squares at the bottom");
    check(near(stats_hud_card_top(50.0f, 20.0f, 200.0f, 30.0f), 50.0f), "card top: a card that fits keeps its top");
    check(near(stats_hud_card_top(50.0f, 20.0f, 200.0f, 170.0f), 30.0f), "card top: up only as far as the bottom needs");
    check(near(stats_hud_card_top(50.0f, 20.0f, 200.0f, 400.0f), 20.0f), "card top: never above the top");
    // A picture smaller than the card: at the top left.
    picture.width = 20.0f;
    stats_hud_place(StatsHudCorner::bottom_right, &picture, nullptr, 50.0f, 120.0f, &x, &y);
    check(near(x, 10.0f + STATS_HUD_MARGIN) && near(y, 20.0f + STATS_HUD_MARGIN), "place: no room, the top left");
}

static void test_graph()
{
    check(stats_hud_graph_tone(48.0f, 48.0f) == StatsHudTone::good && stats_hud_graph_tone(70.0f, 48.0f) == StatsHudTone::worse &&
              stats_hud_graph_tone(130.0f, 48.0f) == StatsHudTone::bad && stats_hud_graph_tone(130.0f, 0.0f) == StatsHudTone::good,
          "graph: amber past 1.3 times the usual, red past 2.5");
    check(near(stats_hud_graph_height(48.0f, 48.0f), 1.0f / 3.0f) && near(stats_hud_graph_height(999.0f, 48.0f), 1.0f) &&
              near(stats_hud_graph_height(10.0f, 0.0f), 0.0f),
          "graph: the usual a third up, never over the top");
}

int main()
{
    test_graph();
    test_level();
    test_place();
    if (g_failures > 0)
    {
        std::printf("stats hud: %d checks failed\n", g_failures);
        return 1;
    }
    std::printf("stats hud: all checks passed\n");
    return 0;
}
