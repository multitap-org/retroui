#pragma once

// The connection HUD over a streamed game (Andrés, 2026-12-18; the mockup:
// piccolo-agents docs/mockups/piccoletto-hud): see-through squares at the top
// right of the picture, or under it on a screen held upright (Andrés,
// 2026-12-25), and a card that one of them shows and hides.
//
//   +--------------------------------- [pad] [▂▄▆█] [☰] +
//   | +--------------------------+                       |
//   | | ■□□□ GUEST · PORT 1      |                       |
//   | | ▂▄▆█ 20 MS · 0% LOSS     |    (the game)         |
//   | | 60 FPS · 2.4 MBPS        |                       |
//   | +--------------------------+                       |
//
// The HUD square is also the basic indicator: its four bars are white while
// all is well, amber then red with fewer bars as the connection gets worse
// (stats_hud_level: one table for piccoletto's app and its web page). The
// menu square shows ☰ and opens the frontend's menu; the pad's, a gamepad,
// shows and hides the touch controls. The card has a small button for its next
// level, as piccolo's STATISTICS (fps_meter.h). It reads top to
// bottom in a fixed order: the port's LEDs and who this device is, the ping
// with its bars and loss, the frame rate and bitrate, then a line of losses
// only while there are any. It stays in a corner of the picture, the one the
// frontend's POSITION says (Andrés, 2026-12-18; only the web page's is dragged).
//
// Only the widget: the frontend formats the card's lines in its language and
// keeps its own numbers (piccoletto's REMOTE PLAY). piccolo's STATISTICS is a
// card of its own, with other lines, that shares this one's measures, its
// graph's rules and its level button. Retro pixels throughout; drawn with
// touch_ui inside the caller's screen. Layering is the caller's: picture,
// then the card, then the pad, so a pad's buttons stay on top and keep working.

#include <cstdint>

#include "pad_layout.h"   // PadButtonsLook
#include "touch_ui.h"
#include "ui_icons.h"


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
constexpr float STATS_HUD_SQUARE_GAP = 4.0f;     // between two of them
constexpr float STATS_HUD_MARGIN = 4.0f;         // the card from the picture's edges

// The card's four bars.
constexpr float STATS_HUD_BAR_WIDTH = 2.0f;
constexpr float STATS_HUD_BAR_GAP = 1.0f;
constexpr float STATS_HUD_BARS_WIDTH = static_cast<float>(STATS_HUD_BARS) * (STATS_HUD_BAR_WIDTH + STATS_HUD_BAR_GAP) - STATS_HUD_BAR_GAP;

struct StatsHudRect
{
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
};

enum class StatsHudCorner
{
    top_left,
    top_right,
    bottom_left,
    bottom_right,
};

// The card's top left in `corner` of `picture` (STATS_HUD_MARGIN in). Where it
// would cover `keep_out` (the squares; nullptr: none) it goes under them,
// or over them when they are at the bottom (stats_hud_card_clear).
void stats_hud_place(StatsHudCorner corner, const StatsHudRect* picture, const StatsHudRect* keep_out, float card_width,
                     float card_height, float* x, float* y);

// The top that keeps a card off `keep_out`: under it, or over it when there is
// no room under it but there is over it.
float stats_hud_card_clear(const StatsHudRect* keep_out, float top, float bottom, float card_height);

// A card's top for its wanted top `y`, kept between `top` and `bottom` (the
// lowest its bottom edge may go): the card grows down, and goes up only as far
// as the bottom needs, never above `top`. Every HUD card over a game follows it.
float stats_hud_card_top(float y, float top, float bottom, float card_height);

// --- Drawing ----------------------------------------------------------------

// The card's look, for every HUD card over a game (piccolo's STATISTICS too,
// fps_meter.h). Over the game, not on the theme's panels: fixed colors that
// read on any picture (the mockup's). Retro pixels.
constexpr uint32_t STATS_HUD_CARD_FACE = 0xE60C1220u;
constexpr uint32_t STATS_HUD_CARD_EDGE = 0xFF5878A8u;
constexpr uint32_t STATS_HUD_AMBER = 0xFFF0B840u;       // bars and the graph's columns: worse than they should be...
constexpr uint32_t STATS_HUD_RED = 0xFFF06060u;         // ... and bad
constexpr uint32_t STATS_HUD_CARD_EDGE_WARN = STATS_HUD_AMBER;   // a line of it isn't well
constexpr uint32_t STATS_HUD_CARD_TEXT = 0xFFFFFFFFu;
constexpr uint32_t STATS_HUD_CARD_WARN = 0xFFFFD890u;   // a line that isn't as it should...
constexpr uint32_t STATS_HUD_CARD_BAD = 0xFFFFB0A8u;    // ... and a bad one
constexpr uint32_t STATS_HUD_CARD_EXTRA = 0xFFB8C4DCu;
constexpr float    STATS_HUD_CARD_PAD = 4.0f;           // inside the card
constexpr float    STATS_HUD_CARD_LINE_GAP = 3.0f;

// The button that changes a card's level, at its bottom left (beside the text
// on a card of one line). It draws a signal's three rising bars
// (port_indicators.h), as many lit as the level: one, two or three (Andrés, 2026-12-31; it
// drew one, two or three lines before).
constexpr float STATS_HUD_BUTTON = 13.0f;      // its side
constexpr float STATS_HUD_BUTTON_GAP = 3.0f;   // to what is beside it

// The graph of a card's last second.
constexpr float STATS_HUD_GRAPH_WIDTH = 90.0f;    // at least
constexpr float STATS_HUD_GRAPH_HEIGHT = 18.0f;
constexpr float STATS_HUD_GRAPH_USUALS = 3.0f;    // the usual time fits this many times in its height
constexpr float STATS_HUD_GRAPH_DASH = 3.0f;      // of the line at the usual time, and between two

// The squares' icons (ui_icons.h), this big in them.
constexpr float STATS_HUD_ICON_SIDE = 16.0f;

// What a square shows or hides is hidden: its icon this opaque. The faces are
// all the same (Andrés, 2026-12-26).
constexpr float STATS_HUD_ICON_OFF = 0.45f;

constexpr uint32_t STATS_HUD_PORTS = 4;

constexpr uint32_t STATS_HUD_MORE = 6;
constexpr uint32_t STATS_HUD_COLUMNS = 60;   // the graph's

// What the card says, in the frontend's words (UTF-8, cut to fit).
struct StatsHudCard
{
    StatsHudLevel level;
    int32_t       port_lit = -1;   // the lit LED, 0..STATS_HUD_PORTS - 1; -1: none (a spectator)
    char          who[48] = {};    // "GUEST · PORT 1", "WATCHING"; empty: no line
    char          ping[48] = {};   // after the bars: "20 MS · 0% LOSS"
    char          rate[48] = {};   // "60 FPS · 2.4 MBPS"; empty: no line
    char          extra[48] = {};  // "LOST 12 · GAPS 3"; empty: no line
    // A longer level's lines, under all of them.
    char          more[STATS_HUD_MORE][48] = {};   // empty: no line
    StatsHudTone  more_tone = StatsHudTone::off;   // the last one's color (off: as the others)
    // A graph of the last second, under the first `graph_after` of those
    // lines: as piccolo's STATISTICS (fps_meter.h), a third up is the usual
    // time (a dashed line), and the columns well over it are amber or red.
    const char*   graph_label = nullptr;           // nullptr: no graph
    uint32_t      graph_after = 0;
    float         graph_usual_ms = 0.0f;
    float         graph_ms[STATS_HUD_COLUMNS] = {};   // oldest first; 0: nothing there
    uint32_t      button_lines = 0;                   // the level's button: its lit bars, 1..PING_BARS (0: no button)
    bool          button_held = false;                // a finger is on it
};

// A graph's column against the usual time: amber past 1.3 times, red past 2.5
// (else good). The height it has, 0..1 of the graph's.
StatsHudTone stats_hud_graph_tone(float ms, float usual_ms);
float stats_hud_graph_height(float ms, float usual_ms);

// The card's size for what it says.
void stats_hud_card_size(const TouchUi* ui, const StatsHudCard* card, float* width, float* height);

// The card with its top left at (x, y).
void stats_hud_card_draw(const TouchUi* ui, const StatsHudCard* card, float x, float y);

// The level's button, for both frontends' cards: its face with its top left at
// (x, y), and its bars, the first `level` in `ink` and the others dim. Window
// pixels; `block`: how many a retro pixel is.
void stats_hud_level_button_draw(float x, float y, float block, uint32_t level, uint32_t face, uint32_t ink);

// Where a finger presses the level's button of a card at (x, y): the card's
// whole corner, since the button alone is small for one. Empty without a button.
StatsHudRect stats_hud_card_button(const TouchUi* ui, const StatsHudCard* card, float x, float y);

// A row's square `index`, from the left; as wide as the row is tall.
StatsHudRect stats_hud_square_of(const StatsHudRect* row, uint32_t index);

// What is in a square, for both frontends' (piccolo's have the pad's look). Here
// `square` is in window pixels, and what is in it grows and shrinks with it: an
// icon, and the HUD's four bars, the first `bars` in `argb` and the others dim.
void stats_hud_icon_draw(const StatsHudRect* square, UiIcon icon, uint32_t argb);
void stats_hud_bars_draw(const StatsHudRect* square, uint32_t bars, uint32_t argb);
// The arrow that folds the row and opens it, pointing `left` or right.
void stats_hud_arrow_draw(const StatsHudRect* square, bool left, uint32_t argb);

// How the squares look: their opacities and corners, and SMOOTH.
struct StatsHudSquaresLook
{
    PadButtonsLook buttons;
    bool           smooth = false;
};

// Each draws its square at `rect`; true when tapped (`id` nullptr: only
// drawn). The HUD's: the level's bars, dimmed while the card is hidden.
bool stats_hud_square(const TouchUi* ui, const StatsHudSquaresLook* look, const char* id, const StatsHudRect* rect, const StatsHudLevel* level, bool on);
// The touch controls' (a gamepad), dimmed while they are hidden.
bool stats_hud_pad_square(const TouchUi* ui, const StatsHudSquaresLook* look, const char* id, const StatsHudRect* rect, bool on);
// The one that turns the screen (↻).
bool stats_hud_rotate_square(const TouchUi* ui, const StatsHudSquaresLook* look, const char* id, const StatsHudRect* rect);
// The menu's (☰).
bool stats_hud_menu_square(const TouchUi* ui, const StatsHudSquaresLook* look, const char* id, const StatsHudRect* rect);
// The one that folds the row (hud_squares.h).
bool stats_hud_arrow_square(const TouchUi* ui, const StatsHudSquaresLook* look, const char* id, const StatsHudRect* rect, bool left);
