#pragma once

// The connection HUD over a streamed game (Andrés, 2026-12-18; the mockup:
// piccolo-agents docs/mockups/piccoletto-hud): two see-through squares at the
// top right of the picture and a card that one of them shows and hides.
//
//   +--------------------------------------- [▂▄▆█] [☰] +
//   | +--------------------------+                       |
//   | | ■□□□ GUEST · PORT 1      |                       |
//   | | ▂▄▆█ 20 MS · 0% LOSS     |    (the game)         |
//   | | 60 FPS · 2.4 MBPS        |                       |
//   | +--------------------------+                       |
//
// The HUD square is also the basic indicator: its four bars are white while
// all is well, amber then red with fewer bars as the connection gets worse
// (stats_hud_level: one table for piccoletto's app and its web page). The
// menu square shows ☰ and opens the frontend's menu. The card reads top to
// bottom in a fixed order: the port's LEDs and who this device is, the ping
// with its bars and loss, the frame rate and bitrate, then a line of losses
// only while there are any. A finger moves it (stats_hud_drag): anywhere in
// the picture, with a light snap near the picture's corners; its place is a
// StatsHudSpot the frontend keeps (one per orientation).
//
// Only the widget: the frontend formats the card's lines in its language and
// keeps its own numbers (piccoletto's REMOTE PLAY; piccolo's STATISTICS chip
// will draw the same card in levels). Retro pixels throughout; drawn with
// touch_ui inside the caller's screen. Layering is the caller's: picture,
// then the card, then the pad, so a pad's buttons stay on top and keep working.

#include <cstdint>

#include "touch_ui.h"

struct PadFrame;
struct PadLayout;
struct TouchFingers;

// --- The connection's level -------------------------------------------------

constexpr uint32_t STATS_HUD_BARS = 4;

// One table, the web page's too (the coordinator, 2026-12-18): a level holds
// while the ping is under its ms, the loss under its percent and the frames
// arriving at least its share of what the host sent. The worst of the three
// gives the bars.
struct StatsHudStep
{
    uint32_t bars;
    uint32_t ping_below_ms;
    float    loss_below;       // 0..1
    float    arriving_least;   // 0..1 of the frames the host sent
};
constexpr StatsHudStep STATS_HUD_STEPS[] = {
    {4, 50, 0.01f, 0.95f},
    {3, 100, 0.03f, 0.85f},
    {2, 150, 0.08f, 0.60f},
};   // else 1 bar

enum class StatsHudTone
{
    off,     // the link isn't ready: every bar dim
    good,    // 4 bars: white on the square
    worse,   // 3 bars: amber
    bad,     // 2 or 1: red
};

struct StatsHudLevel
{
    StatsHudTone tone = StatsHudTone::off;
    uint32_t     bars = 0;   // lit, 0..STATS_HUD_BARS
};

// What the level is read from.
struct StatsHudSignal
{
    bool     ready = false;          // the link is up (else: off)
    uint32_t ping_ms = 0;            // round trip
    float    loss = 0.0f;            // packets lost, 0..1
    bool     sent_known = false;     // the host sends its numbers: `arriving` counts only then
    float    arriving = 1.0f;        // frames that arrived whole / frames the host sent, 0..1
};

StatsHudLevel stats_hud_level(const StatsHudSignal* signal);

// --- The card's place -------------------------------------------------------

constexpr float STATS_HUD_SQUARE = 22.0f;        // a square's side (44 dp)
constexpr float STATS_HUD_SQUARE_MARGIN = 4.0f;  // from the screen's top right
constexpr float STATS_HUD_SQUARE_GAP = 4.0f;     // between the two
constexpr float STATS_HUD_MARGIN = 4.0f;         // the card from the picture's edges
constexpr float STATS_HUD_SNAP = 10.0f;          // a card this near a corner snaps into it
constexpr float STATS_HUD_MOVE = 3.0f;           // a finger moves this far before the card follows (else a tap)

struct StatsHudRect
{
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
};

// Where the card is: its share of the room it can move in (0..1 each way,
// 0, 0 the top left corner; the default). Shares, not pixels, so a picture
// of another size keeps the card in the same place.
struct StatsHudSpot
{
    float x = 0.0f;
    float y = 0.0f;
};

// The card's top left for `spot` inside `picture` (STATS_HUD_MARGIN in).
void stats_hud_place(const StatsHudSpot* spot, const StatsHudRect* picture, float card_width, float card_height, float* x,
                     float* y);

// The spot of a card whose top left is at (x, y): kept inside the picture,
// snapped into a corner when both its edges are within STATS_HUD_SNAP of it.
StatsHudSpot stats_hud_spot_at(float x, float y, const StatsHudRect* picture, float card_width, float card_height);

// --- Moving it --------------------------------------------------------------

// The finger that moves the card.
struct StatsHudDrag
{
    uint64_t finger = 0;     // its id; 0: none
    bool     moving = false; // it went past STATS_HUD_MOVE
    float    grab_x = 0.0f;  // where it took the card, from the card's top left
    float    grab_y = 0.0f;
    float    start_x = 0.0f; // where it went down (retro pixels)
    float    start_y = 0.0f;
};

enum class StatsHudMove
{
    none,
    moving,    // *spot follows the finger
    dropped,   // let go after moving: the frontend saves *spot
};

// The id a finger that moves the card is owned by (TouchFinger::owner), so
// a pad doesn't take it as it slides over the buttons.
extern const char* const STATS_HUD_FINGER;

// Every frame the card shows, before the pad plays (pad_layout_play): a
// finger that goes down on the card takes it, unless it lands on a pad's part
// (`frame` and `layout`; nullptr: no pad) or in `keep_out` (the squares;
// nullptr: none). While it moves, *spot follows it. `scale`: window pixels
// per retro pixel (finger positions are in window pixels).
StatsHudMove stats_hud_drag(StatsHudDrag* drag, TouchFingers* fingers, float scale, const StatsHudRect* card,
                            const StatsHudRect* picture, const PadFrame* frame, const PadLayout* layout,
                            const StatsHudRect* keep_out, StatsHudSpot* spot);

// --- Drawing ----------------------------------------------------------------

// The card's look, for every HUD card over a game (piccolo's STATISTICS too,
// fps_meter.h). Over the game, not on the theme's panels: fixed colors that
// read on any picture (the mockup's). Retro pixels.
constexpr uint32_t STATS_HUD_CARD_FACE = 0xE60C1220u;
constexpr uint32_t STATS_HUD_CARD_EDGE = 0xFF5878A8u;
constexpr uint32_t STATS_HUD_CARD_TEXT = 0xFFFFFFFFu;
constexpr uint32_t STATS_HUD_CARD_WARN = 0xFFFFD890u;   // a line that isn't as it should...
constexpr uint32_t STATS_HUD_CARD_BAD = 0xFFFFB0A8u;    // ... and a bad one
constexpr uint32_t STATS_HUD_CARD_EXTRA = 0xFFB8C4DCu;
constexpr float    STATS_HUD_CARD_PAD = 4.0f;           // inside the card
constexpr float    STATS_HUD_CARD_LINE_GAP = 3.0f;

constexpr uint32_t STATS_HUD_PORTS = 4;

// What the card says, in the frontend's words (UTF-8, cut to fit).
struct StatsHudCard
{
    StatsHudLevel level;
    int32_t       port_lit = -1;   // the lit LED, 0..STATS_HUD_PORTS - 1; -1: none (a spectator)
    char          who[48] = {};    // "GUEST · PORT 1", "WATCHING"
    char          ping[48] = {};   // after the bars: "20 MS · 0% LOSS"
    char          rate[48] = {};   // "60 FPS · 2.4 MBPS"; empty: no line
    char          extra[48] = {};  // "LOST 12 · GAPS 3"; empty: no line
};

// The card's size for what it says.
void stats_hud_card_size(const TouchUi* ui, const StatsHudCard* card, float* width, float* height);

// The card with its top left at (x, y).
void stats_hud_card_draw(const TouchUi* ui, const StatsHudCard* card, float x, float y);

// Where the squares go: the HUD square left of the menu square, at the
// screen's top right.
StatsHudRect stats_hud_square_rect(const TouchUi* ui);
StatsHudRect stats_hud_menu_rect(const TouchUi* ui);
// Both, for stats_hud_drag's keep_out.
StatsHudRect stats_hud_squares_rect(const TouchUi* ui);

// The HUD square: the level's bars, lit while the card shows. True when tapped.
bool stats_hud_square(const TouchUi* ui, const char* id, const StatsHudLevel* level, bool lit);

// The menu square (☰). True when tapped.
bool stats_hud_menu_square(const TouchUi* ui, const char* id);
