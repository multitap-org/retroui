#include "ports_view.h"

#include <cmath>
#include <cstdio>

#include "imgui.h"
#include "pixel_font_imgui.h"
#include "port_indicators.h"
#include "retro_ui.h"
#include "retro_ui_internal.h"

// ---------------------------------------------------------------------------
// Layout, in retro pixels
// ---------------------------------------------------------------------------

// The tabs.
constexpr float TAB_WIDTH    = 96.0f;   // every tab, whatever it shows
constexpr float TAB_OVERLAP  = 24.0f;   // more than 4 tabs: each covers at least this much of the one before
constexpr float TABS_LEFT    = 4.0f;
constexpr float CARD_PADDING = 5.0f;
constexpr float LINE         = 7.0f;    // a line of the pixel font (glyphs 1..5 of it)
constexpr float HEADER       = 9.0f;    // the first line: LEDs, P1, ping
constexpr float CHIP_LIP     = 2.0f;    // a chip's bottom rows, darker (piccoletto's buttons)
constexpr float CHIP_PADDING = 4.0f;
constexpr float YOURS_BAR    = 2.0f;    // marks the viewer's own chips
constexpr float LINKED_LINE  = 2.0f;    // under a linked device's copies
constexpr float GAP          = 3.0f;
constexpr float LIFT         = 2.0f;    // a grabbed chip, raised up and left off its place
constexpr float PEEK         = CARD_PADDING + HEADER;   // risen this far, only the first line shows

// The board (its sheet, title band and cards: bottom_sheet.h).
constexpr float BOARD_MARGIN = BOTTOM_SHEET_MARGIN;
constexpr float BOARD_HEADER = BOTTOM_SHEET_HEADER;
constexpr float BOARD_HINT   = 11.0f;
constexpr float BOARD_GAP    = BOTTOM_SHEET_GAP;
constexpr float DONE_WIDTH   = 40.0f;
constexpr float BAR_BUTTON_PADDING = 6.0f;   // a title bar button's word, from its sides
constexpr float ARROW_WIDTH  = 12.0f;
constexpr uint32_t ROW_CHIPS    = 2;      // rows (upright): chips side by side in a port's row

// Over the game: cards the game shows through (piccoletto's). The frontend
// dims the game behind the board itself (piccolo's BACKDROP), not this.
constexpr uint32_t CARD_ALPHA = RETRO_UI_CARD_ALPHA;
constexpr uint32_t LIT_ALPHA  = RETRO_UI_LIT_ALPHA;   // the tab of a port that changed

// Timing.
constexpr uint64_t POP_MS     = 3000;   // the tabs stay up this long after a change
constexpr uint64_t STAGGER_MS = 35;     // each tab starts moving this much after the one before
constexpr float    EASE_RATE  = 14.0f;  // per second: how fast a tab closes in on where it's going

// ---------------------------------------------------------------------------
// The model
// ---------------------------------------------------------------------------

void ports_view_reset(PortsView* view)
{
    view->port_count = 0;
    view->popped_ms = 0;
    view->has_pick = false;
    view->cursor_free = false;
    view->console_focus = false;
    view->grabbed = false;
    view->scroll = -1.0f;
    for (uint32_t p = 0; p < PORTS_VIEW_MAX_PORTS; p++)
    {
        view->ports[p].chips.clear();
        view->changed[p] = false;
        view->height[p] = 0.0f;
        view->target[p] = 0.0f;
    }
    view->out.chips.clear();
}

void ports_view_pop(PortsView* view, const bool* changed, uint64_t now_ms)
{
    if (view->popped_ms == 0)
    {
        for (uint32_t p = 0; p < PORTS_VIEW_MAX_PORTS; p++)
        {
            view->changed[p] = false;
        }
    }
    uint32_t count = view->port_count < PORTS_VIEW_MAX_PORTS ? view->port_count : PORTS_VIEW_MAX_PORTS;
    for (uint32_t p = 0; p < count; p++)
    {
        view->changed[p] = view->changed[p] || changed[p];
    }
    view->popped_ms = now_ms == 0 ? 1 : now_ms;   // (0 means "not up")
}

bool ports_view_tabs_visible(const PortsView* view)
{
    for (uint32_t p = 0; p < view->port_count && p < PORTS_VIEW_MAX_PORTS; p++)
    {
        if (view->height[p] > 0.0f || view->target[p] > 0.0f)
        {
            return true;
        }
    }
    return false;
}

static bool has_live(const PortsViewColumn* column)
{
    for (size_t i = 0; i < column->chips.size(); i++)
    {
        if (!column->chips[i].gone)
        {
            return true;
        }
    }
    return false;
}

static void drop_gone(PortsViewColumn* column)
{
    for (size_t i = column->chips.size(); i > 0; i--)
    {
        if (column->chips[i - 1].gone)
        {
            column->chips.erase(column->chips.begin() + static_cast<std::ptrdiff_t>(i - 1));
        }
    }
}

// The ports there are room for: port_count, never more than `ports` holds.
static uint32_t shown_ports(const PortsView* view)
{
    return view->port_count < PORTS_VIEW_MAX_PORTS ? view->port_count : PORTS_VIEW_MAX_PORTS;
}

// The board's columns in order: OUT (when shown), then the ports.
static uint32_t board_columns(const PortsView* view)
{
    return shown_ports(view) + (view->show_out ? 1u : 0u);
}

static const PortsViewColumn* board_column(const PortsView* view, uint32_t index, int32_t* port)
{
    if (view->show_out)
    {
        *port = static_cast<int32_t>(index) - 1;
        return index == 0 ? &view->out : &view->ports[index - 1];
    }
    *port = static_cast<int32_t>(index);
    return &view->ports[index];
}

// A live chip of `key` in this column.
static bool column_has(const PortsViewColumn* column, uint32_t key)
{
    for (size_t i = 0; i < column->chips.size(); i++)
    {
        if (column->chips[i].key == key && !column->chips[i].gone)
        {
            return true;
        }
    }
    return false;
}

static const PortsViewColumn* column_of(const PortsView* view, int32_t port)
{
    return port < 0 ? &view->out : &view->ports[port];
}

bool ports_view_find(const PortsView* view, uint32_t key, int32_t* column)
{
    for (uint32_t c = 0; c < board_columns(view); c++)
    {
        int32_t port = 0;
        if (column_has(board_column(view, c, &port), key))
        {
            *column = port;
            return true;
        }
    }
    return false;
}

bool ports_view_picked_column(const PortsView* view, int32_t* column)
{
    if (!view->has_pick)
    {
        return false;
    }
    int32_t shown = static_cast<int32_t>(shown_ports(view));
    bool on_board = view->picked_port == -1 ? view->show_out : (view->picked_port >= 0 && view->picked_port < shown);
    if (on_board && column_has(column_of(view, view->picked_port), view->picked))
    {
        *column = view->picked_port;
        return true;
    }
    return ports_view_find(view, view->picked, column);
}

void ports_view_pick(PortsView* view, uint32_t key, int32_t column)
{
    view->has_pick = true;
    view->picked = key;
    view->picked_port = column;
    view->done_focus = false;
    view->cursor_free = false;
    view->console_focus = false;
}

// A column's live chips (the greyed ones aren't stops).
static int32_t live_count(const PortsViewColumn* column)
{
    int32_t count = 0;
    for (size_t i = 0; i < column->chips.size(); i++)
    {
        count += column->chips[i].gone ? 0 : 1;
    }
    return count;
}

// `key`'s row among the column's live chips, or -1.
static int32_t live_index(const PortsViewColumn* column, uint32_t key)
{
    int32_t row = 0;
    for (size_t i = 0; i < column->chips.size(); i++)
    {
        if (column->chips[i].gone)
        {
            continue;
        }
        if (column->chips[i].key == key)
        {
            return row;
        }
        row++;
    }
    return -1;
}

// The live chip on `row` (one there is).
static uint32_t live_key(const PortsViewColumn* column, int32_t row)
{
    int32_t at = 0;
    for (size_t i = 0; i < column->chips.size(); i++)
    {
        if (column->chips[i].gone)
        {
            continue;
        }
        if (at == row)
        {
            return column->chips[i].key;
        }
        at++;
    }
    return 0;
}

bool ports_view_console_focusable(const PortsView* view, int32_t port)
{
    if (port < 0 || port >= static_cast<int32_t>(shown_ports(view)))
    {
        return false;
    }
    PortsViewConsole console = view->ports[port].console;
    return console == PortsViewConsole::waiting || console == PortsViewConsole::start || console == PortsViewConsole::owned;
}

// The cursor off every chip, on `port`'s column (its console card: `console`).
static void cursor_free_on(PortsView* view, int32_t port, bool console)
{
    view->has_pick = false;
    view->cursor_free = true;
    view->cursor_port = port;
    view->console_focus = console;
    view->done_focus = false;
}

// The cursor to `port`'s column, on its chip in `row` (its last one when it
// has fewer); an empty column holds it itself.
static void cursor_land(PortsView* view, int32_t port, int32_t row)
{
    const PortsViewColumn* column = column_of(view, port);
    int32_t count = live_count(column);
    if (count == 0)
    {
        cursor_free_on(view, port, false);
        return;
    }
    row = row < 0 ? 0 : (row >= count ? count - 1 : row);
    ports_view_pick(view, live_key(column, row), port);
}

// The board's first column (OUT when shown, else port 1).
static int32_t first_column(const PortsView* view)
{
    return view->show_out ? -1 : 0;
}

bool ports_view_cursor_column(const PortsView* view, int32_t* column)
{
    if (view->cursor_free)
    {
        int32_t shown = static_cast<int32_t>(shown_ports(view));
        bool on_board = view->cursor_port == -1 ? view->show_out : (view->cursor_port >= 0 && view->cursor_port < shown);
        if (on_board)
        {
            *column = view->cursor_port;
        }
        return on_board;
    }
    return ports_view_picked_column(view, column);
}

void ports_view_cursor_across(PortsView* view, int32_t direction)
{
    int32_t from = 0;
    if (!ports_view_cursor_column(view, &from))
    {
        cursor_land(view, first_column(view), 0);
        return;
    }
    if (view->cursor_free && view->console_focus)
    {
        // The console cards' row: to the next card that has a chip.
        int32_t shown = static_cast<int32_t>(shown_ports(view));
        for (int32_t port = from + direction; port >= 0 && port < shown; port += direction)
        {
            if (ports_view_console_focusable(view, port))
            {
                cursor_free_on(view, port, true);
                return;
            }
        }
        return;   // (the ends stop it)
    }
    const PortsViewColumn* column = column_of(view, from);
    int32_t row = view->cursor_free ? 0 : live_index(column, view->picked);
    int32_t index = from + (view->show_out ? 1 : 0) + direction;
    if (index < 0 || index >= static_cast<int32_t>(board_columns(view)))
    {
        return;   // (the ends stop it)
    }
    int32_t port = 0;
    board_column(view, static_cast<uint32_t>(index), &port);
    cursor_land(view, port, row);
}

void ports_view_cursor_updown(PortsView* view, int32_t direction)
{
    int32_t at = 0;
    bool placed = ports_view_cursor_column(view, &at);
    if (view->done_focus || !placed)
    {
        // From DONE (or nowhere) DOWN goes back to the cursor's column: its
        // console card first (the top), then its chips.
        if (direction > 0 || !placed)
        {
            int32_t column = placed ? at : first_column(view);
            if (placed && view->console_focus && ports_view_console_focusable(view, column))
            {
                cursor_free_on(view, column, true);
            }
            else
            {
                cursor_land(view, column, 0);
            }
        }
        return;
    }
    if (view->console_focus)
    {
        // On a console card (the top row): DOWN to its column's first chip;
        // UP only to DONE (touch).
        if (direction > 0)
        {
            cursor_land(view, at, 0);
        }
        else if (view->touch)
        {
            view->done_focus = true;
        }
        return;
    }
    const PortsViewColumn* column = column_of(view, at);
    int32_t count = live_count(column);
    // A free cursor sits above the column's chips (it was empty when it came).
    int32_t row = view->cursor_free ? -1 : live_index(column, view->picked);
    int32_t next = row + direction;
    if (next >= count)
    {
        return;   // (the bottom stops it)
    }
    if (next < 0)
    {
        if (ports_view_console_focusable(view, at))
        {
            cursor_free_on(view, at, true);
        }
        else if (view->touch)
        {
            view->done_focus = true;
        }
        return;
    }
    ports_view_pick(view, live_key(column, next), at);
}

bool ports_view_cycle_copy(PortsView* view)
{
    int32_t from = 0;
    if (!ports_view_picked_column(view, &from) || from < 0)
    {
        return false;
    }
    int32_t shown = static_cast<int32_t>(shown_ports(view));
    for (int32_t step = 1; step < shown; step++)
    {
        int32_t port = (from + step) % shown;
        if (column_has(&view->ports[port], view->picked))
        {
            ports_view_pick(view, view->picked, port);
            return true;
        }
    }
    return false;
}

void ports_view_pick_next(PortsView* view, int32_t direction)
{
    // Every live chip in the board's order: a key and its column (a linked
    // device's copies each count). (A few entries, only on a press.)
    std::vector<uint32_t> keys;
    std::vector<int32_t> ports;
    for (uint32_t c = 0; c < board_columns(view); c++)
    {
        int32_t port = 0;
        const PortsViewColumn* list = board_column(view, c, &port);
        for (size_t i = 0; i < list->chips.size(); i++)
        {
            if (!list->chips[i].gone)
            {
                keys.push_back(list->chips[i].key);
                ports.push_back(port);
            }
        }
    }
    int32_t picked_port = 0;
    bool has_pick = ports_view_picked_column(view, &picked_port);
    int32_t at = -1;
    for (size_t i = 0; i < keys.size(); i++)
    {
        at = has_pick && keys[i] == view->picked && ports[i] == picked_port ? static_cast<int32_t>(i) : at;
    }
    int32_t size = static_cast<int32_t>(keys.size());
    // With touch, DONE is a stop too, before the first chip (UP from the
    // first one, DOWN from the last one, reach it); else it wraps around.
    if (!view->touch && size > 0)
    {
        int32_t next = at < 0 ? 0 : (at + direction + size) % size;
        ports_view_pick(view, keys[static_cast<size_t>(next)], ports[static_cast<size_t>(next)]);
        return;
    }
    if (view->done_focus || size == 0)
    {
        view->done_focus = size == 0;
        if (size > 0)
        {
            size_t first = direction > 0 ? 0 : static_cast<size_t>(size - 1);
            ports_view_pick(view, keys[first], ports[first]);
        }
        return;
    }
    int32_t next = at < 0 ? 0 : at + direction;
    if (next < 0 || next >= size)
    {
        view->done_focus = true;
        return;
    }
    ports_view_pick(view, keys[static_cast<size_t>(next)], ports[static_cast<size_t>(next)]);
}

// ---------------------------------------------------------------------------
// Drawing pieces (window pixels; `block` = one retro pixel)
// ---------------------------------------------------------------------------

// One LED per port, the port's own lit when someone is on it. Returns the width.
static float draw_leds(float x, float y, float block, uint32_t count, uint32_t port, bool lit)
{
    int32_t lit_index = lit ? static_cast<int32_t>(port) : -1;
    return port_indicators_draw_leds(x, y + block, block, count, lit_index, retro_ui_palette()->panel_dark);
}

// Three rising bars, bottoms level with the letters', ending at `right`.
static void draw_ping_bars(float right, float y, float block, bool known, uint32_t ping_ms)
{
    port_indicators_draw_ping(right - port_indicators_ping_width(block), y + 6.0f * block, block, known, ping_ms,
                              retro_ui_palette()->panel_dark);
}

// The bars and "12 MS" ending at `right`: the first linked chip's.
static void draw_ping(const PortsViewColumn* column, const PortsViewText* text, float right, float y, float block)
{
    for (size_t i = 0; i < column->chips.size(); i++)
    {
        const PortsViewChip* chip = &column->chips[i];
        if (!chip->has_ping || chip->gone)
        {
            continue;
        }
        float x = right;
        if (chip->ping_known)
        {
            char number[24];
            std::snprintf(number, sizeof(number), text->ping, static_cast<unsigned>(chip->ping_ms));
            x -= retro_ui_layer_text_width(number);
            retro_ui_layer_text(x, y, number, ping_color(chip->ping_ms));
            x -= 3.0f * block;
        }
        draw_ping_bars(x, y, block, chip->ping_known, chip->ping_ms);
        return;
    }
}

// A resting button's face and text, as every other button's (retro_ui_widgets:
// the theme's button_idle when it has one), and the one disabled look
// (field_face, text_disabled).
static uint32_t rest_face(const RetroUiPalette* palette)
{
    return palette->button_idle != palette->button_face ? palette->button_idle : palette->button_face;
}

static uint32_t rest_text(const RetroUiPalette* palette)
{
    return palette->button_idle != palette->button_face ? palette->button_idle_text : palette->button_text;
}

// GUI's flag: a pixel pointer, 5 x 6 retro pixels ('#' drawn).
constexpr float GUI_FLAG_WIDTH = 5.0f;
static const char* const GUI_FLAG[] = {
    "#....",
    "##...",
    "###..",
    "####.",
    "##...",
    "#.#..",
};

static void draw_gui_flag(float x, float y, float block, uint32_t color)
{
    for (size_t row = 0; row < sizeof(GUI_FLAG) / sizeof(GUI_FLAG[0]); row++)
    {
        for (size_t column = 0; GUI_FLAG[row][column] != '\0'; column++)
        {
            if (GUI_FLAG[row][column] == '#')
            {
                retro_ui_layer_rect(x + static_cast<float>(column) * block, y + static_cast<float>(row) * block, block, block, color);
            }
        }
    }
}

// A chip as a flat button with a lip (the picked one in the highlight). A
// grabbed one (`lifted`) is raised off its place, its shadow left there, and
// outlined in the theme's edge (every theme has both).
static void draw_chip(const PortsView* view, const PortsViewChip* chip, const PortsViewText* text, float x, float y,
                      float width, float block, bool picked, bool lifted)
{
    const RetroUiPalette* palette = retro_ui_palette();
    uint32_t face = chip->gone ? palette->field_face : (picked ? palette->highlight : rest_face(palette));
    uint32_t color = chip->gone ? palette->text_disabled : (picked ? palette->text_highlight : rest_text(palette));
    float height = view->chip_height * block;
    float lip = CHIP_LIP * block;
    if (lifted)
    {
        retro_ui_layer_rect(x + LIFT * block, y, width, height, retro_ui_color_set_alpha(palette->text_shadow, LIT_ALPHA));
        x -= LIFT * block;
        y -= LIFT * block;
    }
    retro_ui_layer_lipped_face(x, y, width, height, lip, face, retro_ui_color_darker(face));
    if (lifted)
    {
        retro_ui_layer_outline(x - block, y - block, width + 2.0f * block, height + 2.0f * block, block, palette->edge);
    }
    if (chip->yours && !chip->gone)
    {
        // With rounded corners the bar stops short of them.
        float inset = retro_ui_rounded() ? static_cast<float>(palette->corner_radius) * block : 0.0f;
        retro_ui_layer_rect(x, y + inset, YOURS_BAR * block, height - 2.0f * inset, palette->text_highlight);
    }
    if (chip->linked && !chip->gone)
    {
        // MULTIPORT: a line under the whole chip, over its lip (Andrés, 2026-12-08).
        float inset = retro_ui_rounded() ? static_cast<float>(palette->corner_radius) * block : 0.0f;
        retro_ui_layer_rect(x + inset, y + height - LINKED_LINE * block, width - 2.0f * inset, LINKED_LINE * block, color);
    }
    float text_y = y + std::floor((view->chip_height - CHIP_LIP - LINE) * 0.5f) * block;
    float right = x + width - CHIP_PADDING * block;
    if (chip->gone)
    {
        right -= retro_ui_layer_text_width(text->off);
        retro_ui_layer_text(right, text_y, text->off, palette->text_disabled);
        right -= 3.0f * block;
    }
    else if (chip->has_ping)
    {
        draw_ping_bars(right, text_y, block, chip->ping_known, chip->ping_ms);
        right -= port_indicators_ping_width(block) + 3.0f * block;
    }
    if (chip->gui && !chip->gone)
    {
        // GUI: the pointer flag (Andrés, 2026-12-16), dimmed where it can't be taken out.
        right -= GUI_FLAG_WIDTH * block;
        draw_gui_flag(right, text_y, block, chip->gui_dim ? palette->text_disabled : color);
        right -= 3.0f * block;
    }
    if (chip->shows_activity && !chip->gone)
    {
        // One LED, lit while the device is used (port_indicators: a port's LED).
        right -= PORT_LED_SIZE * block;
        port_indicators_draw_leds(right, text_y + block, block, 1, chip->active ? 0 : -1, palette->panel_dark);
        right -= 3.0f * block;
    }
    float left = x + CHIP_PADDING * block;
    retro_ui_layer_clip(left, y, right - left, height);
    retro_ui_layer_text(left, text_y, chip->label.c_str(), color);
    retro_ui_layer_unclip();
}

// How tall a column's card is: padding, its first line, its chips (or
// NOBODY), padding.
static float card_height(const PortsView* view, const PortsViewColumn* column)
{
    size_t rows = column->chips.size();
    float content = rows == 0 ? LINE : static_cast<float>(rows) * (view->chip_height + GAP) - GAP;
    return CARD_PADDING + HEADER + GAP + content + CARD_PADDING;
}

// A port's tab: its card (the console cards are the board's only).
static float tab_height(const PortsView* view, const PortsViewColumn* column)
{
    return card_height(view, column);
}

// Rows (upright): a port's card, its chips two a line.
static float row_card_height(const PortsView* view, const PortsViewColumn* column)
{
    size_t lines = (column->chips.size() + ROW_CHIPS - 1) / ROW_CHIPS;
    float content = lines == 0 ? LINE : static_cast<float>(lines) * (view->chip_height + GAP) - GAP;
    return CARD_PADDING + HEADER + GAP + content + CARD_PADDING;
}

// A console card (the link cable's), retro pixels: a port card with one
// chip. The game's own (`main`) is as tall, so the row lines up.
static float console_card_height(const PortsView* view)
{
    return CARD_PADDING + HEADER + GAP + view->chip_height + CARD_PADDING;
}

// The board has the console cards' row: a shown port has a console.
static bool has_console_row(const PortsView* view)
{
    uint32_t shown = shown_ports(view);
    for (uint32_t p = 0; p < shown; p++)
    {
        if (view->ports[p].console != PortsViewConsole::none)
        {
            return true;
        }
    }
    return false;
}

// The pointer is down inside the rect, and went down there (a held STOP,
// touch or mouse): a finger sliding onto it holds nothing (as dvr_view's).
static bool held_in(float x, float y, float width, float height)
{
    const ImGuiIO& io = ImGui::GetIO();
    ImVec2 down = io.MouseClickedPos[0];
    return io.MouseDown[0] && io.MousePos.x >= x && io.MousePos.x < x + width && io.MousePos.y >= y &&
           io.MousePos.y < y + height && down.x >= x && down.x < x + width && down.y >= y && down.y < y + height;
}

// A pad's cursor on an empty column: a chip's place, outlined in the edge.
static void draw_empty_cursor(const PortsView* view, float x, float y, float width, float block)
{
    retro_ui_layer_outline(x, y, width, view->chip_height * block, block, retro_ui_palette()->edge);
}

// Port `port`'s console card at (x, y), `width` x `height` (window pixels):
// the console's name, then its chip. START in the highlight (greyed while
// the console can't start: `waiting`); STOP with its hold ring, filling while
// it's held; the game's own console (`main`) has none. A tap on START (or a
// held STOP) goes to `input` when `clicks` (inside the board's view).
static void draw_console_card(const PortsView* view, const PortsViewColumn* column, const PortsViewText* text, int32_t port,
                              float x, float y, float width, float height, float block, bool clicks,
                              PortsViewBoardInput* input)
{
    if (column->console == PortsViewConsole::none || port < 0)
    {
        return;
    }
    bool focused = view->cursor_free && view->console_focus && view->cursor_port == port && !view->done_focus;
    const RetroUiPalette* palette = retro_ui_palette();
    bottom_sheet_draw_card(x, y, width, height, focused, block);
    retro_ui_layer_clip(x, y, width, height);   // (a narrow card cuts its own text)
    float line_x = x + CARD_PADDING * block;
    float line_y = y + CARD_PADDING * block;
    retro_ui_layer_text(line_x, line_y, column->console_name.c_str(), palette->text_disabled);
    retro_ui_layer_unclip();
    if (column->console == PortsViewConsole::main)
    {
        return;
    }
    float chip_x = line_x;
    float chip_y = line_y + (HEADER + GAP) * block;
    float chip_width = width - 2.0f * CARD_PADDING * block;
    float chip_height = view->chip_height * block;
    bool start = column->console == PortsViewConsole::start;
    bool waiting = column->console == PortsViewConsole::waiting;
    uint32_t face = start ? palette->highlight : (waiting ? palette->field_face : rest_face(palette));
    uint32_t color = start ? palette->text_highlight : (waiting ? palette->text_disabled : rest_text(palette));
    retro_ui_layer_lipped_face(chip_x, chip_y, chip_width, chip_height, CHIP_LIP * block, face, retro_ui_color_darker(face));
    if (focused)
    {
        // A pad's cursor on it: the focus outline (ACCEPT presses it).
        retro_ui_layer_outline(chip_x - block, chip_y - block, chip_width + 2.0f * block, chip_height + 2.0f * block, block,
                               palette->edge);
    }
    float text_y = chip_y + std::floor((view->chip_height - CHIP_LIP - LINE) * 0.5f) * block;
    float left = chip_x + CHIP_PADDING * block;
    retro_ui_layer_clip(left, chip_y, chip_width - 2.0f * CHIP_PADDING * block, chip_height);
    if (column->console == PortsViewConsole::owned)
    {
        retro_ui_layer_text(left, text_y, text->stop, color);
        // STOP acts when held: its ring after it, as every held action's, filling while held.
        char ring[4] = {};
        pixel_font_imgui_hold_ring(column->console_held, ring);
        left += retro_ui_layer_text_width(text->stop) + 3.0f * block;
        retro_ui_layer_text(left, text_y, ring, column->console_held > 0.0f ? palette->check : color);
    }
    else
    {
        retro_ui_layer_text(left, text_y, text->start, color);
    }
    retro_ui_layer_unclip();
    if (!clicks || waiting)
    {
        return;
    }
    if (retro_ui_internal_clicked_in(chip_x, chip_y, chip_width, chip_height))
    {
        input->console = true;
        input->port = port;
    }
    if (!start && held_in(chip_x, chip_y, chip_width, chip_height))
    {
        input->console_down = true;
        input->port = port;
    }
}

// ---------------------------------------------------------------------------
// Tabs
// ---------------------------------------------------------------------------

// From one tab to the next: a whole tab; more than 4 overlap; and they
// overlap more when they still don't fit the screen (a phone held upright).
static float tab_step(const PortsView* view)
{
    uint32_t count = shown_ports(view);
    float step = count > 4 ? TAB_WIDTH - TAB_OVERLAP : TAB_WIDTH;
    if (count > 1 && view->screen_width > 0.0f)
    {
        float fits = (view->screen_width - 2.0f * TABS_LEFT - TAB_WIDTH) / static_cast<float>(count - 1);
        step = fits < step ? std::floor(fits) : step;
    }
    return step < 1.0f ? 1.0f : step;
}

float ports_view_tabs_right(const PortsView* view)
{
    uint32_t count = shown_ports(view);
    return count == 0 ? 0.0f : TABS_LEFT + static_cast<float>(count - 1) * tab_step(view) + TAB_WIDTH;
}

static void draw_tab(const PortsView* view, uint32_t port, const PortsViewText* text, float block, float screen_height)
{
    const RetroUiPalette* palette = retro_ui_palette();
    const PortsViewColumn* column = &view->ports[port];
    bool lit = view->changed[port] && view->popped_ms != 0;
    float x = (TABS_LEFT + static_cast<float>(port) * tab_step(view)) * block;
    float y = screen_height - view->height[port] * block;
    float width = TAB_WIDTH * block;
    // The whole card; what hasn't risen yet is below the window's edge.
    retro_ui_layer_face(x, y, width, tab_height(view, column) * block,
                        retro_ui_color_set_alpha(palette->panel_face, lit ? LIT_ALPHA : CARD_ALPHA));

    // First line: the LEDs, P1, a link's ping.
    float line_x = x + CARD_PADDING * block;
    float line_y = y + CARD_PADDING * block;
    float leds = draw_leds(line_x, line_y, block, view->port_count, port, has_live(column));
    char name[16];
    std::snprintf(name, sizeof(name), text->tab, static_cast<unsigned>(port + 1));
    retro_ui_layer_text(line_x + leds + 4.0f * block, line_y, name, lit ? palette->text_highlight : palette->text_disabled);
    draw_ping(column, text, x + width - CARD_PADDING * block, line_y, block);

    // Who is on it.
    float chip_y = line_y + (HEADER + GAP) * block;
    float chip_width = width - 2.0f * CARD_PADDING * block;
    if (column->chips.empty())
    {
        retro_ui_layer_text(line_x, chip_y, text->nobody, palette->text_disabled);
    }
    for (size_t i = 0; i < column->chips.size(); i++)
    {
        draw_chip(view, &column->chips[i], text, line_x, chip_y, chip_width, block, false, false);
        chip_y += (view->chip_height + GAP) * block;
    }
}

void ports_view_draw_tabs(PortsView* view, ImFont* pixel_font, int32_t scale, const PortsViewText* text, bool peek,
                          bool hidden, bool front, uint64_t now_ms)
{
    uint32_t count = view->port_count < PORTS_VIEW_MAX_PORTS ? view->port_count : PORTS_VIEW_MAX_PORTS;
    float dt = view->last_draw_ms == 0 || now_ms < view->last_draw_ms
                   ? 0.0f
                   : static_cast<float>(now_ms - view->last_draw_ms) / 1000.0f;
    dt = dt > 0.1f ? 0.1f : dt;   // (a stall doesn't jump them)
    view->last_draw_ms = now_ms;
    view->screen_width = ImGui::GetIO().DisplaySize.x / static_cast<float>(scale > 0 ? scale : 1);
    if (view->popped_ms != 0 && now_ms - view->popped_ms >= POP_MS)
    {
        view->popped_ms = 0;   // going down; the greyed chips go once they're down
    }
    // Where each tab goes: hidden, its first line, or whole.
    bool any_up = false;
    for (uint32_t p = 0; p < count; p++)
    {
        float target = 0.0f;
        if (!hidden && view->popped_ms != 0)
        {
            target = view->changed[p] ? tab_height(view, &view->ports[p]) : PEEK;
        }
        else if (!hidden && peek)
        {
            target = PEEK;
        }
        if (target != view->target[p])
        {
            view->target[p] = target;
            view->target_ms[p] = now_ms + static_cast<uint64_t>(p) * STAGGER_MS;
        }
        if (now_ms >= view->target_ms[p])
        {
            float distance = view->target[p] - view->height[p];
            view->height[p] += distance * (1.0f - std::exp(-EASE_RATE * dt));
            if (std::fabs(view->target[p] - view->height[p]) < 0.25f)
            {
                view->height[p] = view->target[p];
            }
        }
        any_up = any_up || view->height[p] > 0.0f;
    }
    // Down to their first line (or gone): the greyed chips go now.
    bool settled = view->popped_ms == 0;
    for (uint32_t p = 0; p < count && settled; p++)
    {
        settled = view->height[p] <= PEEK;
    }
    if (settled)
    {
        for (uint32_t p = 0; p < PORTS_VIEW_MAX_PORTS; p++)
        {
            drop_gone(&view->ports[p]);
        }
    }
    if (!any_up)
    {
        return;
    }
    float block = static_cast<float>(scale);
    float screen_height = ImGui::GetIO().DisplaySize.y;
    retro_ui_begin_layer("##ports_tabs", pixel_font, scale, front);
    if (view->popped_ms != 0 && !peek)
    {
        retro_ui_layer_is_popup();   // a controller came or went: over the button guide while it shows (r2a041)
    }
    // The ones that changed last, so they're on top where tabs overlap.
    for (uint32_t pass = 0; pass < 2; pass++)
    {
        for (uint32_t p = 0; p < count; p++)
        {
            bool lit = view->changed[p] && view->popped_ms != 0;
            if ((pass == 1) == lit && view->height[p] > 0.0f)
            {
                draw_tab(view, p, text, block, screen_height);
            }
        }
    }
    retro_ui_end_layer();
}

// ---------------------------------------------------------------------------
// Board
// ---------------------------------------------------------------------------

void ports_view_open_board(PortsView* view)
{
    bottom_sheet_open(&view->sheet);
    view->scroll = -1.0f;
    view->done_focus = false;
    view->cursor_free = false;
    view->console_focus = false;
    view->grabbed = false;
}

// The picked copy's chip (nullptr: none).
static const PortsViewChip* picked_chip(const PortsView* view)
{
    int32_t port = 0;
    if (!ports_view_picked_column(view, &port))
    {
        return nullptr;
    }
    const PortsViewColumn* column = column_of(view, port);
    for (size_t i = 0; i < column->chips.size(); i++)
    {
        if (column->chips[i].key == view->picked && !column->chips[i].gone)
        {
            return &column->chips[i];
        }
    }
    return nullptr;
}

// A button of the title bar (touch): as wide as DONE, or its word.
static float bar_button_width(const char* label, float block)
{
    float width = std::ceil(retro_ui_layer_text_width(label) + 2.0f * BAR_BUTTON_PADDING * block);
    return width > DONE_WIDTH * block ? width : DONE_WIDTH * block;
}

// Drawn as a chip or the console's STOP (the same face, lip and text color,
// the text above the lip), greyed when it can't be used, in the highlight
// when `lit` (GUI: the pick is in it); true when tapped (and usable).
static bool bar_button(float x, float y, float width, float height, float block, const char* label, bool usable, bool lit)
{
    const RetroUiPalette* palette = retro_ui_palette();
    uint32_t face = lit ? palette->highlight : (usable ? rest_face(palette) : palette->field_face);
    retro_ui_layer_lipped_face(x, y, width, height, CHIP_LIP * block, face, retro_ui_color_darker(face));
    float text_y = y + std::floor((height / block - CHIP_LIP - LINE) * 0.5f) * block;
    float label_width = retro_ui_layer_text_width(label);
    float label_x = label_width < width ? x + std::floor((width - label_width) * 0.5f) : x;
    retro_ui_layer_clip(x, y, width, height);   // a bar too narrow for the words cuts them here
    uint32_t label_color = lit ? palette->text_highlight : (usable ? rest_text(palette) : palette->text_disabled);
    retro_ui_layer_text(label_x, text_y, label, label_color);
    retro_ui_layer_unclip();
    return usable && retro_ui_internal_clicked_in(x, y, width, height);
}

// A row's console card above it (rows, upright: the console cards' row
// laid out the same way as the ports), window pixels with the gap after it;
// 0: none.
static float row_console_height(const PortsView* view, const PortsViewColumn* column, int32_t port, float block)
{
    if (port < 0 || column->console == PortsViewConsole::none)
    {
        return 0.0f;
    }
    return (console_card_height(view) + BOARD_GAP) * block;
}

// Rows (a phone held upright): a card per port across the width, under each
// other, scrolled up and down to keep the pick in view; a port's console
// card over its own. A tap on a chip picks it (again: puts it down); a tap
// on another port's row moves it there (those rows say MOVE HERE meanwhile).
static void draw_rows(PortsView* view, const PortsViewText* text, float x, float y, float width, float height, float block,
                      PortsViewBoardInput* input)
{
    const RetroUiPalette* palette = retro_ui_palette();
    float gap = BOARD_GAP * block;
    uint32_t rows = board_columns(view);
    int32_t picked_port = 0;
    bool has_pick = ports_view_picked_column(view, &picked_port);

    int32_t cursor_port = 0;
    bool cursor_placed = ports_view_cursor_column(view, &cursor_port);
    // Where each row starts, and the cursor's row kept in view.
    float total = 0.0f;
    float pick_top = 0.0f;
    float pick_bottom = 0.0f;
    for (uint32_t r = 0; r < rows; r++)
    {
        int32_t port = 0;
        const PortsViewColumn* column = board_column(view, r, &port);
        float console = row_console_height(view, column, port, block);
        float card = row_card_height(view, column) * block;
        if (cursor_placed && port == cursor_port)
        {
            pick_top = total;
            pick_bottom = total + console + card;
        }
        total += console + card + gap;
    }
    total -= gap;
    float max_scroll = total > height ? total - height : 0.0f;
    if (cursor_placed)
    {
        if (pick_top < view->scroll_target)
        {
            view->scroll_target = pick_top;
        }
        else if (pick_bottom > view->scroll_target + height)
        {
            view->scroll_target = pick_bottom - height;
        }
    }
    view->scroll_target = view->scroll_target < 0.0f ? 0.0f : (view->scroll_target > max_scroll ? max_scroll : view->scroll_target);
    if (view->scroll < 0.0f)
    {
        view->scroll = view->scroll_target;
    }
    view->scroll += (view->scroll_target - view->scroll) * 0.25f;
    if (std::fabs(view->scroll_target - view->scroll) < 0.5f)
    {
        view->scroll = view->scroll_target;
    }

    retro_ui_layer_clip(x, y, width, height);
    float row_y = y - std::floor(view->scroll);
    for (uint32_t r = 0; r < rows; r++)
    {
        int32_t port = 0;
        const PortsViewColumn* column = board_column(view, r, &port);
        float card = row_card_height(view, column) * block;
        bool in_view = retro_ui_internal_clicked_in(x, y, width, height) || held_in(x, y, width, height);
        float console = row_console_height(view, column, port, block);
        if (console > 0.0f)
        {
            draw_console_card(view, column, text, port, x, row_y, width, console - gap, block, in_view, input);
            row_y += console;
        }
        bool target = has_pick && port != picked_port && !column_has(column, view->picked);   // (a port that has it takes no copy)
        // The picked chip's own port outlined (the others say MOVE HERE).
        bool cursor_here = (has_pick && port == picked_port) ||
                           (view->cursor_free && !view->console_focus && port == view->cursor_port);
        bottom_sheet_draw_card(x, row_y, width, card, cursor_here, block);
        float line_x = x + CARD_PADDING * block;
        float line_y = row_y + CARD_PADDING * block;
        float right = x + width - CARD_PADDING * block;
        if (port < 0)
        {
            retro_ui_layer_text(line_x, line_y, text->out, palette->text_disabled);
        }
        else
        {
            char title[32];
            float leds = draw_leds(line_x, line_y, block, view->port_count, static_cast<uint32_t>(port), has_live(column));
            std::snprintf(title, sizeof(title), text->port, static_cast<unsigned>(port + 1));
            retro_ui_layer_text(line_x + leds + 4.0f * block, line_y, title, palette->text_disabled);
        }
        if (target)
        {
            retro_ui_layer_text(right - retro_ui_layer_text_width(text->move_here), line_y, text->move_here, palette->edge);
        }
        else if (port >= 0)
        {
            draw_ping(column, text, right, line_y, block);
        }
        float chip_y = line_y + (HEADER + GAP) * block;
        float chip_width = std::floor((width - 2.0f * CARD_PADDING * block - gap * static_cast<float>(ROW_CHIPS - 1)) /
                                      static_cast<float>(ROW_CHIPS));
        bool chip_clicked = false;
        if (column->chips.empty() && port >= 0)
        {
            retro_ui_layer_text(line_x, chip_y, text->nobody, palette->text_disabled);   // (OUT's own name says it)
        }
        if (cursor_here && !has_live(column) && !view->console_focus && !view->done_focus)
        {
            draw_empty_cursor(view, line_x, chip_y, chip_width, block);
        }
        for (size_t i = 0; i < column->chips.size(); i++)
        {
            const PortsViewChip* chip = &column->chips[i];
            float chip_x = line_x + static_cast<float>(i % ROW_CHIPS) * (chip_width + gap);
            float this_y = chip_y + static_cast<float>(i / ROW_CHIPS) * (view->chip_height + GAP) * block;
            bool picked = has_pick && chip->key == view->picked && port == picked_port;
            draw_chip(view, chip, text, chip_x, this_y, chip_width, block, picked && !view->done_focus, picked && view->grabbed);
            if (!chip->gone && retro_ui_internal_clicked_in(chip_x, this_y, chip_width, view->chip_height * block) &&
                retro_ui_internal_clicked_in(x, y, width, height))
            {
                ports_view_pick(view, chip->key, port);
                view->has_pick = !picked;   // (a tap on the picked one puts it down)
                view->grabbed = false;
                chip_clicked = true;
            }
        }
        if (!chip_clicked && target && retro_ui_internal_clicked_in(x, row_y, width, card) && retro_ui_internal_clicked_in(x, y, width, height))
        {
            input->move = true;
            input->key = view->picked;
            input->port = port;
            input->from = picked_port;
        }
        row_y += card + gap;
    }
    retro_ui_layer_unclip();
}

void ports_view_draw_board(PortsView* view, ImFont* pixel_font, int32_t scale, const PortsViewText* text, uint64_t now_ms,
                           PortsViewBoardInput* input)
{
    *input = PortsViewBoardInput{};
    if (view->port_count == 0)
    {
        return;
    }
    const RetroUiPalette* palette = retro_ui_palette();
    float block = static_cast<float>(scale);

    // A sheet from the bottom (where the tabs are): 40% of the screen, taller
    // (up to 70%) only if the tallest column needs it; it slides up.
    float tallest = 0.0f;
    float stacked = 0.0f;   // rows: all of them, one under the other
    for (uint32_t c = 0; c < board_columns(view); c++)
    {
        int32_t port = 0;
        const PortsViewColumn* column = board_column(view, c, &port);
        float height = card_height(view, column);
        tallest = height > tallest ? height : tallest;
        stacked += row_card_height(view, column) + (c > 0 ? BOARD_GAP : 0.0f);
        stacked += row_console_height(view, column, port, 1.0f);
    }
    // The console cards' row over the columns (the link cable).
    bool console_row = has_console_row(view);
    float console_row_height = console_row ? console_card_height(view) + BOARD_GAP : 0.0f;
    float content_needed = view->rows ? stacked : console_row_height + tallest;
    bool hint_row = text->help != nullptr && text->help[0] != '\0';   // (piccolo's is in the hint bar)
    float hint_room = hint_row ? BOARD_HINT + BOARD_GAP : 0.0f;
    float needed = 2.0f * BOARD_MARGIN + BOARD_HEADER + hint_room + BOARD_GAP + content_needed;
    BottomSheetPlace place;
    bottom_sheet_place(&view->sheet, needed, view->bottom_room, scale, now_ms, &place);
    retro_ui_begin_layer("##ports_board", pixel_font, scale, true);
    retro_ui_layer_is_popup();   // over the button guide
    bottom_sheet_draw_backdrop(&place);

    // The title bar with DONE, and the hint under it (piccoletto's).
    float margin = place.margin;
    float gap = place.gap;
    float inner_width = place.inner_width;
    float header_y = place.header_y;
    float header_height = place.header_height;
    float done_width = DONE_WIDTH * block;
    float text_offset = std::floor((BOARD_HEADER - LINE) * 0.5f) * block;
    // Touch: REMAP, LINK (ADD MAPPING on a chip that adds), UNLINK and GUI
    // for the picked chip, then DONE, at the bar's right (r2a049; MULTIPORT
    // 2026-12-08; GUI 2026-12-16).
    const PortsViewChip* pick_chip = picked_chip(view);
    int32_t pick_port = 0;
    bool on_port = ports_view_picked_column(view, &pick_port) && pick_port >= 0;
    const char* link_label = pick_chip != nullptr && pick_chip->adds ? text->add_mapping : text->link;
    float remap_width = bar_button_width(text->remap, block);
    float link_width = bar_button_width(link_label, block);
    float unlink_width = bar_button_width(text->unlink, block);
    float gui_width = bar_button_width(text->gui, block);
    float buttons_width = view->touch ? remap_width + link_width + unlink_width + gui_width + done_width + 5.0f * gap : 0.0f;
    // Narrower still (an upright phone in Spanish): the five share the bar,
    // each its part of their widths (its word cut at its edge), and no title.
    if (buttons_width > inner_width)
    {
        float words = buttons_width - 5.0f * gap;
        float share = (inner_width - 5.0f * gap) / words;
        share = share > 0.0f ? share : 0.0f;
        remap_width = std::floor(remap_width * share);
        link_width = std::floor(link_width * share);
        unlink_width = std::floor(unlink_width * share);
        gui_width = std::floor(gui_width * share);
        done_width = std::floor(done_width * share);
        buttons_width = remap_width + link_width + unlink_width + gui_width + done_width + 5.0f * gap;
    }
    // A narrow screen (a phone upright, a long word): the buttons keep their
    // room and the title is cut at the bar's end, never drawn under them.
    float bar_width = inner_width - buttons_width > 0.0f ? inner_width - buttons_width : 0.0f;
    bottom_sheet_draw_title(&place, bar_width, text->title, text->header_hint);
    float done_x = margin + inner_width - done_width;
    if (view->touch)
    {
        float gui_x = done_x - gap - gui_width;
        float unlink_x = gui_x - gap - unlink_width;
        float link_x = unlink_x - gap - link_width;
        float remap_x = link_x - gap - remap_width;
        bool usable = pick_chip != nullptr && on_port;
        if (bar_button(remap_x, header_y, remap_width, header_height, block, text->remap, pick_chip != nullptr, false))
        {
            input->remap = true;
            input->key = view->picked;
        }
        if (bar_button(link_x, header_y, link_width, header_height, block, link_label, usable, false))
        {
            input->link = true;
            input->key = view->picked;
            input->from = pick_port;
        }
        if (bar_button(unlink_x, header_y, unlink_width, header_height, block, text->unlink,
                       usable && pick_chip->linked, false))
        {
            input->unlink = true;
            input->key = view->picked;
            input->from = pick_port;
        }
        if (bar_button(gui_x, header_y, gui_width, header_height, block, text->gui, pick_chip != nullptr && view->gui_usable,
                       pick_chip != nullptr && view->gui_lit))
        {
            input->gui = true;
            input->key = view->picked;
        }
        retro_ui_layer_lipped_face(done_x, header_y, done_width, header_height, CHIP_LIP * block, palette->highlight,
                                   retro_ui_color_darker(palette->highlight));
        if (view->done_focus)
        {
            // Reached with UP / DOWN: an outline in the text color (A takes it).
            uint32_t edge = palette->text_highlight;
            if (retro_ui_rounded())
            {
                retro_ui_layer_outline(done_x - block, header_y - block, done_width + 2.0f * block, header_height + 2.0f * block, block, edge);
            }
            else
            {
                retro_ui_layer_rect(done_x - block, header_y - block, done_width + 2.0f * block, block, edge);
                retro_ui_layer_rect(done_x - block, header_y + header_height, done_width + 2.0f * block, block, edge);
                retro_ui_layer_rect(done_x - block, header_y, block, header_height, edge);
                retro_ui_layer_rect(done_x + done_width, header_y, block, header_height, edge);
            }
        }
        retro_ui_layer_text(done_x + std::floor((done_width - retro_ui_layer_text_width(text->done)) * 0.5f),
                            header_y + text_offset - block, text->done, palette->text_highlight);
        input->done = retro_ui_internal_clicked_in(done_x, header_y, done_width, header_height);
    }
    float hint_y = header_y + header_height + gap;
    float hint_height = hint_row ? BOARD_HINT * block : 0.0f;
    if (hint_row)
    {
        retro_ui_layer_rect(margin, hint_y, inner_width, hint_height, retro_ui_color_set_alpha(palette->panel_dark, CARD_ALPHA));
        retro_ui_layer_clip(margin, hint_y, inner_width, hint_height);
        retro_ui_layer_text(margin + 6.0f * block, hint_y + std::floor((BOARD_HINT - LINE) * 0.5f) * block, text->help,
                            view->help_lit ? palette->lit : palette->text_disabled);
        retro_ui_layer_unclip();
        hint_height += gap;
    }

    // The columns side by side; scrolled when they don't fit.
    float content_y = hint_y + hint_height;
    float content_height = place.top + place.height - content_y - margin;   // (down to the sheet's bottom)
    content_height = content_height < 0.0f ? 0.0f : content_height;
    if (view->rows)
    {
        draw_rows(view, text, margin, content_y, inner_width, content_height, block, input);
        retro_ui_end_layer();
        return;
    }
    uint32_t columns = board_columns(view);
    float column_width = (inner_width - static_cast<float>(columns - 1) * gap) / static_cast<float>(columns);
    column_width = std::floor(column_width);   // every column fits: no sideways scroll (Andrés, r2a067)
    float total = static_cast<float>(columns) * column_width + static_cast<float>(columns - 1) * gap;
    float max_scroll = total > inner_width ? total - inner_width : 0.0f;
    int32_t picked_port = 0;
    bool has_pick = ports_view_picked_column(view, &picked_port);
    int32_t cursor_port = 0;
    if (ports_view_cursor_column(view, &cursor_port))
    {
        // The cursor's column in the middle (as far as it goes).
        uint32_t picked_column = static_cast<uint32_t>(cursor_port + (view->show_out ? 1 : 0));
        float center = static_cast<float>(picked_column) * (column_width + gap) + column_width * 0.5f;
        view->scroll_target = center - inner_width * 0.5f;
    }
    view->scroll_target = view->scroll_target < 0.0f ? 0.0f : (view->scroll_target > max_scroll ? max_scroll : view->scroll_target);
    if (view->scroll < 0.0f)
    {
        view->scroll = view->scroll_target;
    }
    view->scroll += (view->scroll_target - view->scroll) * 0.25f;
    if (std::fabs(view->scroll_target - view->scroll) < 0.5f)
    {
        view->scroll = view->scroll_target;
    }
    // Cards as tall as the tallest (measured above), so they line up; the
    // console cards' row above them.
    float console_card = console_row ? console_card_height(view) * block : 0.0f;
    float ports_y = content_y + (console_row ? console_card + gap : 0.0f);
    float ports_height = content_y + content_height - ports_y;
    ports_height = ports_height < 0.0f ? 0.0f : ports_height;
    float card = tallest * block;
    card = card > ports_height ? ports_height : card;

    retro_ui_layer_clip(margin, content_y, inner_width, content_height);
    // Clicks count only inside the clip, as the drawing: not in the side
    // margins, nor on the part of a column scrolled out of view.
    bool click_in_view = retro_ui_internal_clicked_in(margin, content_y, inner_width, content_height);
    for (uint32_t c = 0; c < columns; c++)
    {
        int32_t port = 0;
        const PortsViewColumn* column = board_column(view, c, &port);
        float x = margin + static_cast<float>(c) * (column_width + gap) - std::floor(view->scroll);
        if (x + column_width < margin || x > margin + inner_width)
        {
            continue;
        }
        if (console_row)
        {
            bool console_clicks = click_in_view || held_in(margin, content_y, inner_width, content_height);
            draw_console_card(view, column, text, port, x, content_y, column_width, console_card, block, console_clicks, input);
        }
        // The picked chip's own port outlined (Andrés: the active one, not the targets; the
        // other columns still take the tap that moves it there, r2a047).
        bool cursor_here = (has_pick && port == picked_port) ||
                           (view->cursor_free && !view->console_focus && port == view->cursor_port);
        bottom_sheet_draw_card(x, ports_y, column_width, card, cursor_here, block);
        retro_ui_layer_clip(x, ports_y, column_width, card);   // (a narrow column cuts its own text, never the next one's)
        float line_x = x + CARD_PADDING * block;
        float line_y = ports_y + CARD_PADDING * block;
        if (port < 0)
        {
            retro_ui_layer_text(line_x, line_y, text->out, palette->text_disabled);
        }
        else
        {
            char title[32];
            float leds = draw_leds(line_x, line_y, block, view->port_count, static_cast<uint32_t>(port), has_live(column));
            std::snprintf(title, sizeof(title), text->port, static_cast<unsigned>(port + 1));
            retro_ui_layer_text(line_x + leds + 4.0f * block, line_y, title, palette->text_disabled);
            draw_ping(column, text, x + column_width - CARD_PADDING * block, line_y, block);
        }
        float chip_y = line_y + (HEADER + GAP) * block;
        float chip_width = column_width - 2.0f * CARD_PADDING * block;
        bool chip_clicked = false;
        if (column->chips.empty() && port >= 0)
        {
            retro_ui_layer_text(line_x, chip_y, text->nobody, palette->text_disabled);   // (OUT's own name says it)
        }
        if (cursor_here && !has_live(column) && !view->console_focus && !view->done_focus)
        {
            draw_empty_cursor(view, line_x, chip_y, chip_width, block);
        }
        for (size_t i = 0; i < column->chips.size(); i++)
        {
            const PortsViewChip* chip = &column->chips[i];
            bool picked = has_pick && chip->key == view->picked && port == picked_port;
            draw_chip(view, chip, text, line_x, chip_y, chip_width, block, picked && !view->done_focus, picked && view->grabbed);
            if (!chip->gone && click_in_view && retro_ui_internal_clicked_in(line_x, chip_y, chip_width, view->chip_height * block))
            {
                // A click picks it; another click on it puts it down.
                ports_view_pick(view, chip->key, port);
                view->has_pick = !picked;
                view->grabbed = false;
                chip_clicked = true;
            }
            chip_y += (view->chip_height + GAP) * block;
        }
        retro_ui_layer_unclip();
        // A click on the column (its port card, under the console cards) moves the pick there.
        if (!chip_clicked && has_pick && port != picked_port && !column_has(column, view->picked) && click_in_view &&
            retro_ui_internal_clicked_in(x, ports_y, column_width, ports_height))
        {
            input->move = true;
            input->key = view->picked;
            input->port = port;
            input->from = picked_port;
        }
    }
    retro_ui_layer_unclip();

    // Arrows where there are more columns (the pixel font's triangles).
    float arrow_width = ARROW_WIDTH * block;
    float arrow_y = ports_y + std::floor((card - LINE * block) * 0.5f);
    if (view->scroll > 0.5f)
    {
        retro_ui_layer_rect(margin, ports_y, arrow_width, card, retro_ui_color_set_alpha(palette->panel_dark, LIT_ALPHA));
        retro_ui_layer_text(margin + 3.0f * block, arrow_y, PIXEL_FONT_UTF8_ARROW_LEFT, palette->text_highlight);
    }
    if (view->scroll < max_scroll - 0.5f)
    {
        float arrow_x = margin + inner_width - arrow_width;
        retro_ui_layer_rect(arrow_x, ports_y, arrow_width, card, retro_ui_color_set_alpha(palette->panel_dark, LIT_ALPHA));
        retro_ui_layer_text(arrow_x + 3.0f * block, arrow_y, PIXEL_FONT_UTF8_ARROW_RIGHT, palette->text_highlight);
    }
    retro_ui_end_layer();
}
