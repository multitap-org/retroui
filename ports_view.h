#pragma once

// Who plays on which port, drawn the same in every frontend (Andrés,
// 2026-11-20; piccoletto's DEVICES look, its port LEDs and ping):
//
//   TABS   one per port, all the same width, at the bottom left. When the
//          frontend reports a change (ports_view_pop) every tab rises to its
//          first line (the port's LEDs, P1, a link's ping) and the ports that
//          changed rise whole (who is on them); about 3 s later they go down.
//          With `peek` they stay at their first line (piccolo's menu).
//          Animated, behind every window; more than 4 overlap.
//   BOARD  a sheet from the bottom, 40% of the screen, sliding up (the
//          frontend dims the game behind it):
//          a column per port (OUT first, when shown: DISCONNECTED), scrolled sideways when
//          they don't fit; with `rows` (a phone held upright) a row per port
//          instead, scrolled up and down. A click / tap picks a chip, a click on another
//          column asks to move it there, DONE closes. The frontend does the
//          moving (its router, or the host).
//
// MULTIPORT (Andrés, 2026-12-08): one device can be on several ports, a chip
// in each of their columns (the same key). Those copies get a line under the
// whole chip; the pick is a key and a column (the copy). The board's title
// bar has LINK (a copy on another port; ADD MAPPING for a device that adds a
// player instead, the keyboard) and UNLINK (this copy off) for touch.
//
// GUI (Andrés, 2026-12-15/16): the devices that drive the interface, apart
// from the ports, carry a small pixel pointer (the flag) at their chip's end,
// on every copy; dimmed on one that always drives it (the keyboard). Touch
// gets a GUI button in the title bar, after UNLINK: lit when the pick is in
// GUI, greyed where it can't change (the frontend says which).
//
// LINK CABLE CONSOLES (Andrés, 2026-12-08; cards 2026-12-16): a row of
// console cards above the ports, one over each port that has a console:
// the port cards' look, shorter. Its title is the console's name (GBA 2) and
// it has one chip: START (dimmed while the console can't start yet), or STOP
// once it runs, held to stop (the hold's ring fills on it). Over the game's
// own port a card with its name and no chip (`main`: the columns line up).
// No console anywhere: no row. The frontend names the consoles, says what
// each card shows and how far STOP is held; the view draws them and reports
// a tap on a chip (touch). A pad presses one from the frontend's side
// (ACCEPT, by that port's own controller, or the cursor's).
//
// A PAD'S CURSOR (Andrés, 2026-12-16): the pad's D-pad moves a cursor over
// a grid: LEFT / RIGHT between the columns (OUT too), UP / DOWN between a
// column's chips; UP from the first one reaches its console card (DOWN
// comes back), where LEFT / RIGHT go card to card. The cursor is the pick
// when it's on a chip; an empty column, or a console card, can hold it too
// (`cursor_free`). A grabbed chip (`grabbed`, the frontend's to set) is drawn
// lifted: raised over its shadow, outlined, the same in every theme.
//
// The frontend fills the columns (rebuilding them when who is where changes,
// never per frame) and says what changed; the view keeps its own animation,
// the pick and the board's scroll, and reports picks and moves
// (PortsViewBoardInput). No input router, no network.

#include <cstdint>
#include <string>
#include <vector>

#include "bottom_sheet.h"
#include "retro_ui_font.h"

constexpr uint32_t PORTS_VIEW_MAX_PORTS = 8;

struct PortsViewChip
{
    uint32_t    key = 0;            // the frontend's name for it (picks, moves)
    std::string label;
    bool        gone = false;       // went away: greyed with OFF until the tabs go down
    bool        yours = false;      // the viewer's own (a bar on its left: a phone's pads)
    bool        linked = false;     // MULTIPORT: one of its device's copies on several ports (a line under it)
    bool        adds = false;       // LINK adds one more player instead (the keyboard): ADD MAPPING
    bool        gui = false;        // drives the interface: the GUI flag at its end
    bool        gui_dim = false;    // ...dimmed: it always does (the keyboard), it can't be taken out
    bool        no_remap = false;   // REMAP greyed: it has no remap of its own (the touch pad: its EDIT LAYOUT)
    // An activity LED at its right (Andrés, 2026-12-15: which mouse is
    // which), lit while its device is used. The frontend sets `active`
    // every frame (ports_view keeps nothing of it).
    bool        shows_activity = false;
    bool        active = false;
    bool        has_ping = false;   // played over a link: its line shows "41 MS" and the bars
    bool        ping_known = false;
    uint32_t    ping_ms = 0;
};

// A port's console card (the link cable's consoles).
enum class PortsViewConsole
{
    none,
    main,      // the game's own console (GBA 1): its name, no chip
    waiting,   // START, dimmed: the console can't start yet (the one before it isn't running)
    start,     // START: starts the console this port will play
    owned,     // the port plays that console: STOP (held)
};

struct PortsViewColumn
{
    std::vector<PortsViewChip> chips;
    PortsViewConsole console = PortsViewConsole::none;
    std::string      console_name;        // the console's short name: GBA 2 (its card's title)
    float            console_held = 0.0f; // owned: how far STOP is held (0 .. 1; the ring)
};

// The words, in the frontend's language (the formats take one %u). They
// are used as printf formats: a translation must keep the English text's
// conversions (frontends-common's localization refuses one that doesn't).
struct PortsViewText
{
    const char* tab = "P%u";
    const char* port = "PORT %u";
    const char* ping = "%u MS";
    const char* nobody = "DISABLED";   // an empty port (Andrés, 2026-12-08: never NOBODY)
    const char* off = "OFF";
    const char* out = "OUT";
    const char* title = "DEVICES";
    const char* done = "DONE";
    const char* help = "";
    const char* header_hint = "";   // the title bar's right, before DONE (e.g. "START: REMAP" and its hold ring); only if it fits
    const char* move_here = "MOVE HERE";   // rows: on the ports a picked chip can go to
    const char* remap = "REMAP";   // touch: the title bar's REMAP, for the picked chip
    const char* link = "LINK";     // ...LINK: a copy of it on another port
    const char* unlink = "UNLINK"; // ...UNLINK: this copy off its port
    const char* add_mapping = "ADD MAPPING";   // ...LINK's place on a chip that `adds`
    const char* start = "START";   // a console card's chip while it doesn't run
    const char* stop = "STOP";     // ...once it runs (held)
    const char* gui = "GUI";       // touch: GUI in or out for the picked chip
};

struct PortsView
{
    // Filled by the frontend.
    uint32_t        port_count = 0;      // 0: nothing is drawn
    PortsViewColumn ports[PORTS_VIEW_MAX_PORTS];
    PortsViewColumn out;                 // on no port (the board's first column)
    bool            show_out = true;     // the board shows OUT
    float           chip_height = 15.0f; // retro pixels (taller for touch)
    // A phone held upright (the frontend sets it): the board has a row per
    // port, under each other, instead of columns side by side (Andrés,
    // 2026-11-26: five columns don't fit upright); two chips a line.
    bool            rows = false;
    // Touch or the mouse was used last (Andrés, r2a049): REMAP (the picked
    // chip) and DONE in the title bar; a pad or the keyboard has neither
    // (its hint bar says its keys) and UP / DOWN stop at no DONE.
    bool            touch = false;
    // Retro pixels kept free under the board (the button guide's line,
    // r2a038 / r2a041: they never overlap).
    float           bottom_room = 0.0f;
    // `help` (PortsViewText) in the theme's lit color: a warning (a pad
    // that isn't in GUI pressed something).
    bool            help_lit = false;
    // Touch's GUI button, for the pick (set by the frontend every frame):
    // lit (the pick is in GUI) and usable (a tap may change it).
    bool            gui_lit = false;
    bool            gui_usable = false;

    // Nobody is on a port yet (the frontend sets it every frame): every tab
    // stays up, whole, until somebody is.
    bool            waiting = false;

    // The tabs (ports_view keeps these).
    uint64_t popped_ms = 0;                        // when they rose for a change (0 = not up)
    bool     changed[PORTS_VIEW_MAX_PORTS] = {};   // these rise whole
    float    height[PORTS_VIEW_MAX_PORTS] = {};    // risen now (retro pixels; animated)
    float    target[PORTS_VIEW_MAX_PORTS] = {};
    uint64_t target_ms[PORTS_VIEW_MAX_PORTS] = {}; // when it may start toward `target` (staggered)
    uint64_t last_draw_ms = 0;
    float    screen_width = 0.0f;                  // retro pixels, at the last draw (the tabs overlap to fit)

    // The board.
    bool     has_pick = false;
    uint32_t picked = 0;                 // a chip's key
    int32_t  picked_port = -1;           // ...and its column (-1 OUT): a linked device has a copy in several
    float    scroll = -1.0f;             // window pixels (-1: placed at once next draw)
    float    scroll_target = 0.0f;
    BottomSheet sheet;                    // the board's sheet (bottom_sheet.h: SCREEN MANAGER's too)
    bool     done_focus = false;          // UP / DOWN reached DONE (a pad's A takes it; the pick isn't lit)
    // A pad's cursor off any chip (has_pick false): on column `cursor_port`
    // (-1 OUT), empty, or on its console card (`console_focus`).
    bool     cursor_free = false;
    int32_t  cursor_port = 0;
    bool     console_focus = false;
    bool     grabbed = false;             // the pick is carried: drawn lifted
};

// No game: nothing shown, nothing remembered.
void ports_view_reset(PortsView* view);

// Who is where changed: the tabs rise, `changed` ports (port_count of them)
// whole. Another change while they're up adds to it and keeps them up.
void ports_view_pop(PortsView* view, const bool* changed, uint64_t now_ms);

// Where the tabs end, retro pixels from the screen's left (0: no tabs).
float ports_view_tabs_right(const PortsView* view);
// The tabs are up or moving (the frontend refreshes pings meanwhile).
bool ports_view_tabs_visible(const PortsView* view);

// The tabs, behind every window. `peek`: at their first line when nothing
// changed (whole while `waiting`); `hidden`: down (the board covers them); `front`: above every
// window (a frontend that draws its screens in a window), else behind them.
void ports_view_draw_tabs(PortsView* view, RetroUiFont* pixel_font, int32_t scale, const PortsViewText* text, bool peek,
                          bool hidden, bool front, uint64_t now_ms);

// The column a chip is in (-1 = OUT; its first, when linked), or false.
bool ports_view_find(const PortsView* view, uint32_t key, int32_t* column);

// The picked copy's column (picked_port while that column has it, else the
// chip's first), or false: nothing picked, or it's gone.
bool ports_view_picked_column(const PortsView* view, int32_t* column);

// Picks the copy of `key` in `column`.
void ports_view_pick(PortsView* view, uint32_t key, int32_t column);

// CYCLE LINKED PORT: the pick goes to its device's next copy (to the right,
// around). False when it has no other.
bool ports_view_cycle_copy(PortsView* view);

// The column a pad's cursor is in (the pick's, or the free cursor's), or false.
bool ports_view_cursor_column(const PortsView* view, int32_t* column);

// A pad's LEFT / RIGHT (`direction` -1 / 1): the cursor to the next column,
// on its chip in the same row (its last one when it has fewer; none: the
// column itself); on a console card, to the next console card. It stops at
// the ends. Nothing on the board yet: the first column's first chip.
void ports_view_cursor_across(PortsView* view, int32_t direction);

// A pad's UP / DOWN: the column's chip above or below; UP from the first one
// (or an empty column) reaches its console card, when it has one with a chip,
// DOWN from the card the first chip again. It stops at the ends, except that
// with `touch` UP from the top reaches DONE (done_focus; DOWN leaves it).
void ports_view_cursor_updown(PortsView* view, int32_t direction);

// UP / DOWN on a pad (before the cursor): the next chip in the board's order; with `touch`,
// DONE is a stop before the first one (done_focus), so it can be reached.
void ports_view_pick_next(PortsView* view, int32_t direction);

// What a click / tap on the board asked for (drawn this frame).
struct PortsViewBoardInput
{
    bool     done = false;     // DONE, or a tap over the sheet
    bool     remap = false;    // touch: REMAP for `key` (the picked chip)
    bool     move = false;     // move `key`'s copy on `from` to `port` (-1 = OUT)
    bool     link = false;     // touch: LINK (or ADD MAPPING) for `key` on `from`
    bool     unlink = false;   // touch: UNLINK, `key`'s copy on `from`
    bool     gui = false;      // touch: GUI in / out for `key`
    bool     console = false;  // touch: `port`'s console chip (START: start it; STOP: the frontend holds it)
    bool     console_down = false;   // ...STOP pressed now (the mouse / finger held on it)
    uint32_t key = 0;
    int32_t  port = -1;
    int32_t  from = -1;
};

// The board opens: it slides up from the bottom again (and scrolls to the pick).
void ports_view_open_board(PortsView* view);

// A console card that has a chip (START, dimmed or not, or STOP): the
// cursor can stop on it.
bool ports_view_console_focusable(const PortsView* view, int32_t port);

// The board, above everything: a sheet from the bottom (40% of the screen,
// more only if a column needs it); a click on a chip picks it.
void ports_view_draw_board(PortsView* view, RetroUiFont* pixel_font, int32_t scale, const PortsViewText* text, uint64_t now_ms,
                           PortsViewBoardInput* input);
