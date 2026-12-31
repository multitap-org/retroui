#pragma once

// The HUD over the game: what HUD widgets show, drawn the same in every
// frontend (Andrés, 2026-11-21; piccolo-agents design-notes "Widgets: the API
// in code"). HUD widgets take no input and never pause; any number show at
// once. Two stacks, so nothing they show overlaps:
//
//   STATE ICONS     top left: small square chips, one per state (PLAY,
//                   PAUSED, REC, REWINDING, FAST FORWARD with its speed, the
//                   NO sign while no input is taken), left to right in the
//                   order they were added; panels come from the right, so
//                   they never cover them (Andrés, 2026-12-21).
//   NOTIFICATIONS   bottom right: short-lived cards of one width (a
//                   controller with no remap, why the DVR didn't open),
//                   the newest at the bottom, older ones pushed up; cards
//                   that don't fit above the area's top aren't drawn (the
//                   oldest first).
//
//   + [||][>>x4] ---------------------------------------------+
//   |                                                         |
//   |                      (the game)       +---------------+ |
//   |                                       |[PORT 2] DUAL  5| |
//   |                                       |o [START] REMAP | |
//   |                                       +---------------+ |
//   |                                       |[PORT 1] SN30  2| |
//   |                                       |o [START] REMAP | |
//   | [P1][P2] status line                  +---------------+ |
//   +---------------------------------------------------------+
//
// Every frame the frontend clears a HudStack, each HUD widget adds what it
// shows, and the frontend draws it once, behind every window, inside a
// HudArea: where the stacks may go this frame (the frontend shrinks it for
// the menu bar, QUICK MENU, the DVR's strip, the on-screen pad...). Layout is
// in retro pixels and needs no ImGui (tests/hud_view_test.cpp); nothing is
// allocated.

#include <cstddef>
#include <cstdint>

#include "retro_ui_font.h"

struct TouchFingers;

constexpr uint32_t HUD_VIEW_MAX_CARDS = 8;
constexpr uint32_t HUD_VIEW_MAX_ICONS = 8;
// Retro pixels, every card: the link cable card's lines fit it unclipped,
// "[GBA 1] REQUESTING LINK CABLE  10" / "[RETURN]o ACCEPT" (Andrés,
// 2026-12-16). Narrower only on a screen narrower than it.
constexpr float    HUD_VIEW_CARD_WIDTH = 192.0f;
constexpr float    HUD_VIEW_MARGIN = 6.0f;         // from the area's sides
constexpr float    HUD_VIEW_GAP = 3.0f;            // between cards, between icons
constexpr float    HUD_VIEW_ICON = 13.0f;          // an icon chip's height (and width without a label)
constexpr uint32_t HUD_VIEW_MAX_STEPS = 20;        // a card's row of steps
constexpr uint32_t HUD_VIEW_MAX_STEP_LABELS = 8;   // steps that may hold a label (piccolo's ZOOM: eight)

enum class HudIcon
{
    play,           // the game plays on (after the DVR's PLAY FROM HERE)
    pause,
    rec,
    rewind,
    fast_forward,
    slow_motion,    // a bar and PLAY's arrow
    no_input,       // the traffic NO sign: no input is taken (piccolo's MEASURE AGAIN)
    gamepad,        // a pad: trying a remap (piccolo's remapper TEST)
};

// A notification card: a title line (a chip, a title, a corner note such as a
// countdown) and an optional second line "before [key] after" (a key chip in
// the middle when `key` isn't empty). Texts are copied in (UTF-8, cut to fit).
// Every card (Andrés, 2026-12-16): the title line says what happened, the
// second line, if any, is its action. A title too wide for its line wraps
// (Andrés, 2026-12-16), the same on every card: at the last space that fits
// (inside a word when none does) onto a line of its own below, the card's
// full width, cut with "…" when that is too wide too; the chip and the corner
// stay on the first line, the action moves down to the last. At most two
// title lines, so three in all. An action that acts when held
// (`hold`) has the hold ring right before its key chip, as every held action
// (it was "HOLD [START] TO ..."; Andrés, 2026-12-17: before, in the accent
// color): "o [START] ACCEPT", solid at rest, filling with `key_fill`; without
// a key (a finger's line, "TAP AND HOLD HERE TO ACCEPT") the ring comes
// before `before`. A card with a `press_id` takes a
// finger or the mouse: held on the card, it holds like the key
// (hud_view_finger_hold).
//
// Or, as the second line, a row of steps (piccolo's VOLUME and ZOOM, the
// level widgets): `steps` boxes across the card, the first `steps_lit` lit
// (a level), or the one at `step_marked` lit (a choice); a box with a label
// shows it (ZOOM: -1 AUTO +1 +2).
struct HudCard
{
    char     chip[16] = {};      // the title chip ("PORT 1"); empty: no chip
    // After it ("SN30 PRO"); wraps onto a second line when too wide. A key named in it (key_text_mark) is a
    // chip; in `before` too.
    char     title[96] = {};
    char     corner[16] = {};    // right of the title line ("5", "SILENCIO")
    char     line[80] = {};      // a line of its own under the title, in the accent color (a name that matters); empty: none
    char     before[48] = {};    // the last line; all three empty: none
    char     key[16] = {};
    char     after[24] = {};
    float    key_fill = 0.0f;    // 0..1 of the key chip lit (a button being held); with `hold`, of its ring
    bool     hold = false;       // the key acts when held: the hold ring before its chip (the chip lit while held)
    uint32_t press_id = 0;       // not 0: a finger or the mouse held on the card holds it (the frontend's id for it)
    float    bar = -1.0f;        // 0..1: a countdown bar along the bottom; < 0: none
    uint32_t steps = 0;          // a row of steps as the second line (<= HUD_VIEW_MAX_STEPS); 0: none
    uint32_t steps_lit = 0;      // the first ones lit: a level
    int32_t  step_marked = -1;   // this one lit: a choice (-1: none)
    char     step_labels[HUD_VIEW_MAX_STEP_LABELS][8] = {};   // the first steps' labels; empty: a plain box
    float    alpha = 1.0f;       // the widget fades its card out with this
    uint64_t since_ms = 0;       // when it appeared: it slides in, and orders the stack
    bool     message = false;    // `title` and `before` are one text (hud_view_card_text)
};

struct HudIconChip
{
    HudIcon icon = HudIcon::pause;
    char    label[16] = {};      // after the icon ("x4", "START" and the ring); empty: a square chip
};

struct HudStack
{
    HudCard     cards[HUD_VIEW_MAX_CARDS];
    uint32_t    card_count = 0;
    HudIconChip icons[HUD_VIEW_MAX_ICONS];
    uint32_t    icon_count = 0;
};

// Where the stacks may go this frame, in retro pixels from the screen's top
// left: icons hang from (right, top), cards stand on (right, bottom).
struct HudArea
{
    float right = 0.0f;    // usually the screen's width; QUICK MENU's left edge while it's up
    float top = 0.0f;      // below the menu bar while it shows
    float bottom = 0.0f;   // above the status line, the DVR's strip, the on-screen pad
};

struct HudRect
{
    float x = 0.0f;
    float y = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
    bool  shown = false;   // false: it didn't fit
};

// Every frame, before the widgets add to it.
void hud_view_clear(HudStack* stack);

// What a HUD widget shows this frame. False when the stack is full (it isn't shown).
bool hud_view_add_card(HudStack* stack, const HudCard* card);
bool hud_view_add_icon(HudStack* stack, HudIcon icon, const char* label);

// A plain message as a card's text: on the title line, and wrapped at a
// space onto a second and a third line when it's wider than the card (split
// for the whole width; a narrower card splits it again when it is drawn).
void hud_view_card_text(HudCard* card, const char* text);

// A card's alpha `age_ms` after it came: whole for `shown_ms`, then down to 0 over `fade_ms`.
float hud_view_fade(uint64_t age_ms, uint64_t shown_ms, uint64_t fade_ms);

// A card up for a moment since `since_ms` (0: never): 2.5 s, then it fades
// out in half a second. False when it isn't up; else its alpha.
constexpr uint64_t HUD_VIEW_CARD_MS = 2500;
constexpr uint64_t HUD_VIEW_CARD_FADE_MS = 500;
bool hud_view_timed_alpha(uint64_t since_ms, uint64_t now_ms, float* alpha);

// A card's height in retro pixels (one to three lines: the title's one or
// two, then the second line), `width` wide.
float hud_view_card_height(const HudCard* card, float width = HUD_VIEW_CARD_WIDTH);

// How wide the cards are in `area`: HUD_VIEW_CARD_WIDTH, or what there is on a narrower screen.
float hud_view_card_width(const HudArea* area);

// The title as the card draws it: the first line's part and the wrapped rest
// ("" when it fits one line; ending in "…" when cut), `width` wide. Returns its lines, 1 or 2.
uint32_t hud_view_card_title_lines(const HudCard* card, char* first, size_t first_size, char* second, size_t second_size,
                                   float width = HUD_VIEW_CARD_WIDTH);

// Whether a card's title (on its one or two lines, not cut) and second line
// fit its width unclipped (tests check every card's text with it).
bool hud_view_card_fits(const HudCard* card);

// The fingers (the mouse's left button is one) on the cards with a
// `press_id`, every frame before the pads play them: a finger that goes down
// on such a card is the card's (the pads and the game don't take it). While
// it stays on the card, that card's press_id comes back (its hold runs, as
// its key held); lifted or slid off, 0 (the hold lets go: cancelled).
// `scale`: display pixels per retro pixel.
uint32_t hud_view_finger_hold(const HudStack* stack, const HudArea* area, TouchFingers* fingers, float scale);

// Where a card / an icon goes in `area` (retro pixels, before any slide-in).
HudRect hud_view_card_rect(const HudStack* stack, const HudArea* area, uint32_t index);
HudRect hud_view_icon_rect(const HudStack* stack, const HudArea* area, uint32_t index);

// Both stacks, behind every window, at `scale` window pixels per retro pixel.
void hud_view_draw(const HudStack* stack, const HudArea* area, RetroUiFont* pixel_font, int32_t scale, uint64_t now_ms,
                   bool front = false);   // `front`: over every window, else behind them
