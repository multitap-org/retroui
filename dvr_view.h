#pragma once

// The rewind DVR's strip, drawn the same in every frontend (Andrés,
// 2026-11-21; the look of the ports' tabs: flat cards the game shows
// through, chips with a darker lip, no bevels). Draw only: the frontend
// moves through its history, makes the thumbnails and fills this in.
//
//   HEADER   the title chip (DVR), what it does (PAUSED, ▶ PLAYING, ◀◀ PLAYING
//            BACK, in a column of its own so nothing shifts), the mode,
//            CURRENT / PREVIOUS (only when there are two), how much is
//            recorded, where the cursor is, and RESUME GAME, the one header
//            button. Nothing is focused: every key acts by itself.
//   STRIP    thumbnails along the bottom (the cursor's timeline), the
//            selected one bigger in the middle; the ones after the cursor
//            darker. A track under them with the cursor between two. Only
//            the timeline the cursor is on is drawn; where another one
//            leaves it, a stub rises from the track with its tag (off the
//            screen: the tag at the edge, pointing out).
//            A move that hits either end of the history bounces the selected
//            one toward that end, its border blinking red and white
//            (Andrés: "bounce it a bit").
//   HINTS    two rows: moving on top, acting below. Gamepad: key chips and
//            what they do. Touch: big buttons (the on-screen pad is hidden
//            while the DVR is open).
//
// The two ways out, FORK FROM HERE and RESUME GAME, are held (Andrés,
// 2026-12-02): the frontend counts the time, whatever holds them (a key, the
// mouse, a finger: DvrViewInput::held), and their key fills meanwhile.
//
// The game isn't drawn here: the frontend draws it shrunk into the space
// above (dvr_view_height says how much the strip takes).
//
// Its HUD (the PLAY state icon, why it didn't open) is hud_view's.

#include <cstddef>
#include <cstdint>

#include "retro_ui_font.h"

constexpr uint32_t DVR_VIEW_MAX_THUMBS = 15;
constexpr uint32_t DVR_VIEW_MAX_HINTS  = 6;   // in a row
constexpr uint32_t DVR_VIEW_ROWS       = 2;   // moving, acting
constexpr uint32_t DVR_VIEW_HOLDS      = 3;   // the LEGEND's
constexpr uint32_t DVR_VIEW_LABEL_MAX  = 16;

struct DvrViewThumb
{
    uint64_t texture = 0;      // the GUI's handle; 0: not made yet (an empty card)
    float    u_max   = 1.0f;   // the part of the texture with the picture
    float    v_max   = 1.0f;
    char     label[DVR_VIEW_LABEL_MAX] = {};   // its time ("-0:30")
    bool     after   = false;  // after the cursor: kept until FORK FROM HERE
};

// What a hint does when it's clicked / tapped (the frontend also maps its
// gamepad buttons to these).
enum class DvrViewAction : uint8_t
{
    none,
    back,             // one step back (frame / snapshot)
    forward,
    fork_here,        // held: play on from the cursor
    watch,            // held: from the start of what's recorded, playing
    pause,            // pressed: stop it
    resume_game,      // held: back to the present, the DVR closes
    switch_timeline,  // UP / DOWN: to the other timeline
    jump_back,        // L: 5 s back (CONTINUOUS); the phone's -5 S / ◀◀ (SNAPSHOTS: the oldest)
    jump_forward,     // R: 5 s on; the phone's +5 S / ▶▶ (SNAPSHOTS: the newest)
};

// Which RetroPad face button a key is: the chip takes that button's color in
// the palette (face_a / b / x / y). Any other key is none.
enum class DvrViewFace : uint8_t
{
    none,
    a,   // east
    b,   // south
    x,   // north
    y,   // west
};

// The palette's color for a face button (the button's plain face for none).
uint32_t dvr_view_face_color(DvrViewFace face);

struct DvrViewHint
{
    const char*   key    = "";   // the button's name (gamepad); unused for touch
    DvrViewFace   face   = DvrViewFace::none;   // the key's face button, if it is one
    const char*   label  = "";
    bool          lit    = false;   // on (PAUSE while it plays)
    bool          hold   = false;   // held, not pressed: DvrViewInput::held, `fill` shown, the ring before the key
    float         fill   = 0.0f;    // how much of the hold is done (0..1)
    DvrViewAction action = DvrViewAction::none;
};

// A hint's words as drawn in a button (touch): a held one's with the hold's
// ring before them (every held action's sign, filling with `fill`).
const char* dvr_view_hint_words(const DvrViewHint* hint, char* out, size_t out_size);
// A held hint's ring (filling with `fill`), drawn on its own before the key
// (or the words) in the accent color (Andrés, 2026-12-17); false (and
// nothing) for a hint that isn't held.
bool dvr_view_hint_ring(const DvrViewHint* hint, char out[4]);

struct DvrViewText
{
    const char* title     = "";   // the chip: "DVR"
    const char* state     = "";   // "PAUSED" / "▶ PLAYING" / "◀◀ PLAYING BACK"
    const char* widest_state = "";   // the widest of them: the column's width
    const char* mode      = "";   // "MODE: CONTINUOUS" / "MODE: SNAPSHOTS EVERY 10 S"
    const char* timeline  = "";   // the one the cursor is on: "CURRENT" / "PREVIOUS" ("" = there is one)
    const char* recorded  = "";   // "RECORDED: 4:12"
    const char* readout   = "";   // where the cursor is: "-0:27.8"
    const char* fork_tag  = "";   // where the other timeline leaves: "PREVIOUS ▲"
    const char* resume_key = "";  // the header button's key: "HOLD A" ("" = none, touch)
    DvrViewFace resume_face = DvrViewFace::none;   // its face button, if it is one
    const char* resume    = "";   // "RESUME GAME"
    bool        resume_held = true;   // held (the ring before it); the keyboard's Escape is pressed
    const char* legend = "";   // the label over the phone's actions: "LEGEND"
};

struct DvrView
{
    DvrViewThumb thumbs[DVR_VIEW_MAX_THUMBS];
    uint32_t     count    = 0;
    uint32_t     selected = 0;
    float        between  = 0.0f;   // the cursor from the selected thumbnail toward the next (0..1)
    bool         playing  = false;  // time passes, either way (the state's words stand out)
    float        aspect   = 8.0f / 7.0f;   // the pictures' width / height
    DvrViewHint  hints[DVR_VIEW_ROWS][DVR_VIEW_MAX_HINTS];
    uint32_t     hint_count[DVR_VIEW_ROWS] = {};
    // The phone's LEGEND (dvr_view_draw_phone): what moves, then the three
    // holds (WATCH REPLAY or PAUSE, FORK FROM HERE, RESUME GAME). By touch
    // the moves have no keys: the first four share a line.
    DvrViewHint  legend_moves[DVR_VIEW_MAX_HINTS];
    uint32_t     legend_move_count = 0;
    DvrViewHint  legend_holds[DVR_VIEW_HOLDS];
    bool         legend_touch = false;   // a finger drives
    float        fork_fill   = 0.0f;   // FORK FROM HERE held: 0..1
    float        resume_fill = 0.0f;   // RESUME GAME held
    bool         covered  = false;  // a question is over it (the phone's panel doesn't come to the front)
    bool         touch    = false;  // big buttons, smaller thumbnails
    int32_t      bump_direction = 0;      // a move hit the end: -1 the oldest, 1 the newest (0: none)
    float        bump_seconds   = 0.0f;   // since it did (the bounce lasts DVR_VIEW_BUMP_SECONDS)

    // Two timelines: where the other one leaves, along the track in
    // thumbnails (the index of the thumbnail at or before it plus the way to
    // the next, 0..1; before the first or after the last it goes on at the
    // thumbnails' spacing).
    bool  timelines = false;
    float fork_at   = 0.0f;
};

constexpr float DVR_VIEW_BUMP_SECONDS = 0.45f;
constexpr uint32_t DVR_VIEW_BUMP_RED = 0xFF4F5AFFu;   // the bounce's red border (desktop and phone)

// What the mouse / a finger did this frame.
struct DvrViewInput
{
    DvrViewAction action  = DvrViewAction::none;
    DvrViewAction held    = DvrViewAction::none;   // the way out (a hold) under the mouse / a finger now
    int32_t       clicked = -1;   // a thumbnail clicked (go there)
    // The phone's strip, dragged (Andrés, 2026-11-26): while a finger holds
    // it, how far it is from where it went down and how far it moved this
    // frame, in thumbnails (positive: the finger went right, toward older).
    bool          dragging   = false;
    float         drag_from  = 0.0f;
    float         drag_moved = 0.0f;
};

// Window pixels the strip takes at the bottom.
float dvr_view_height(const DvrView* view, int32_t scale);

// The strip, above every window (it is one: the DVR's GUI).
void dvr_view_draw(const DvrView* view, RetroUiFont* pixel_font, int32_t scale, const DvrViewText* text,
                   DvrViewInput* input);

// ---------------------------------------------------------------------------
// The phone (piccolo's phone UI; Andrés, 2026-11-26, mockup
// https://claude.ai/artifact/1bqKXHsjJcgiDSmSxey9K3): the same view at touch
// size, in touch_ui's look. Upright the game keeps its place at the top and
// the panel takes the room under it (where the on-screen pad was); sideways
// the game shrinks to the left with the strip under it and the buttons go
// in a column at the right. The actions are lines of text under a LEGEND
// label at the bottom, not buttons (Andrés, 2026-12-03, mockup
// docs/mockups/dvr, 2a): what moves with its keys (by touch a line of
// arrows and steps), then the three holds, the whole width each, filling
// while held by a key or by a finger on the line.
// Retro pixels at the touch scale (touch_ui_scale_for).

struct DvrPhoneAreas
{
    bool  upright = false;
    float game_x = 0.0f;     // the game's room (the frontend fits the picture in it)
    float game_y = 0.0f;
    float game_width = 0.0f;
    float game_height = 0.0f;
};

// Where the game goes on a `width` x `height` screen (retro pixels) for a
// picture `game_aspect` wide per unit of height, the panel taking the rest.
void dvr_view_phone_areas(const DvrView* view, float width, float height, float game_aspect, DvrPhoneAreas* areas);

// The panel and the strip, in an overlay window (they take the taps). Its
// areas from dvr_view_phone_areas with the same screen.
void dvr_view_draw_phone(const DvrView* view, RetroUiFont* pixel_font, int32_t scale, const DvrViewText* text,
                         const DvrPhoneAreas* areas, DvrViewInput* input);
