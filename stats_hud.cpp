// The connection HUD over a streamed game: the squares, the card, its place
// (stats_hud.h).

#include "stats_hud.h"

#include <cmath>
#include <cstdio>

#include "pad_shape.h"         // the squares, with the pad's corners
#include "port_indicators.h"
#include "retro_ui.h"          // retro_ui_layer_rect
#include "ui_icons_imgui.h"

// Fixed colors, as the card's (stats_hud.h).
static constexpr uint32_t SQUARE_FACE = 0xFF101828u;       // the look's opacities make them see-through
static constexpr uint32_t SQUARE_EDGE = 0xFFE0E6F0u;
static constexpr uint32_t SQUARE_TEXT = 0xFFE0E6F0u;
static constexpr uint32_t BUTTON_FACE = 0xFF34405Cu;       // the card's level button
static constexpr uint32_t BUTTON_HELD = 0xFF5878A8u;
static constexpr uint32_t BAR_DIM = 0x47E0E6F0u;
static constexpr uint32_t BAR_AMBER = 0xFFF0B840u;
static constexpr uint32_t BAR_RED = 0xFFF06060u;
static constexpr uint32_t BAR_GREEN = 0xFF3AD46Au;         // the card's good bars (the square's are white)

static constexpr float CARD_ICON_GAP = 4.0f;  // between the LEDs or bars and their text

// The card's bars, 2 to 5 high: the height of a line's letters.
static constexpr float CARD_BAR_LOWEST = 2.0f;
static constexpr float CARD_BAR_STEP = 1.0f;

// --- The connection's level -------------------------------------------------

StatsHudLevel stats_hud_level(const StatsHudSignal* signal)
{
    StatsHudLevel level;
    if (!signal->ready)
    {
        return level;   // off, no bars
    }
    level.bars = 1;
    constexpr uint32_t STEP_COUNT = static_cast<uint32_t>(sizeof(STATS_HUD_STEPS) / sizeof(STATS_HUD_STEPS[0]));
    for (uint32_t i = 0; i < STEP_COUNT; i++)
    {
        const StatsHudStep* step = &STATS_HUD_STEPS[i];
        bool arriving = !signal->sent_known || signal->arriving >= step->arriving_least;
        if (signal->ping_ms < step->ping_below_ms && signal->loss < step->loss_below && arriving)
        {
            level.bars = step->bars;
            break;
        }
    }
    level.tone = level.bars >= 4 ? StatsHudTone::good : (level.bars == 3 ? StatsHudTone::worse : StatsHudTone::bad);
    return level;
}

// --- The card's place -------------------------------------------------------

void stats_hud_place(StatsHudCorner corner, const StatsHudRect* picture, const StatsHudRect* keep_out, float card_width,
                     float card_height, float* x, float* y)
{
    float left = picture->x + STATS_HUD_MARGIN;
    float top = picture->y + STATS_HUD_MARGIN;
    float right = picture->x + picture->width - STATS_HUD_MARGIN - card_width;
    float bottom = picture->y + picture->height - STATS_HUD_MARGIN - card_height;
    bool at_right = corner == StatsHudCorner::top_right || corner == StatsHudCorner::bottom_right;
    bool at_bottom = corner == StatsHudCorner::bottom_left || corner == StatsHudCorner::bottom_right;
    // (A card bigger than the picture keeps the top left: its first words show.)
    *x = std::floor(at_right && right > left ? right : left);
    *y = std::floor(at_bottom && bottom > top ? bottom : top);
    if (keep_out != nullptr && *x < keep_out->x + keep_out->width && *x + card_width > keep_out->x &&
        *y < keep_out->y + keep_out->height && *y + card_height > keep_out->y)
    {
        *y = stats_hud_card_clear(keep_out, top, bottom + card_height, card_height);
    }
    // A card that grows keeps its top and grows down; up only as far as the
    // bottom needs, never above the top (Andrés, 2026-12-21: "debe crecer
    // siempre desde arriba hacia abajo a menos que no alcance abajo").
    *y = stats_hud_card_top(*y, top, bottom + card_height, card_height);
}

float stats_hud_card_clear(const StatsHudRect* keep_out, float top, float bottom, float card_height)
{
    float under = std::floor(keep_out->y + keep_out->height + STATS_HUD_MARGIN);
    float over = std::floor(keep_out->y - STATS_HUD_MARGIN - card_height);
    return under + card_height > bottom && over >= top ? over : under;
}

float stats_hud_card_top(float y, float top, float bottom, float card_height)
{
    float lowest = std::floor(bottom - card_height);
    y = y < lowest ? y : lowest;
    return y > top ? y : std::floor(top);
}

// --- Drawing ----------------------------------------------------------------

// The level's color: `good` is the caller's (white on the square, green on the card).
static uint32_t tone_color(StatsHudTone tone, uint32_t good)
{
    switch (tone)
    {
        case StatsHudTone::off:   return BAR_DIM;
        case StatsHudTone::good:  return good;
        case StatsHudTone::worse: return BAR_AMBER;
        case StatsHudTone::bad:   return BAR_RED;
    }
    return BAR_DIM;
}

// The card's rising bars from x, bottoms at `bottom`, the first `level->bars` lit.
static void draw_card_bars(const TouchUi* ui, float x, float bottom, const StatsHudLevel* level)
{
    uint32_t lit = tone_color(level->tone, BAR_GREEN);
    for (uint32_t i = 0; i < STATS_HUD_BARS; i++)
    {
        float height = CARD_BAR_LOWEST + CARD_BAR_STEP * static_cast<float>(i);
        float bar_x = x + static_cast<float>(i) * (STATS_HUD_BAR_WIDTH + STATS_HUD_BAR_GAP);
        touch_ui_rect(ui, bar_x, bottom - height, STATS_HUD_BAR_WIDTH, height, i < level->bars ? lit : BAR_DIM);
    }
}

// The graph's (piccolo's fps_meter.cpp draws the same one).
static constexpr float GRAPH_WIDTH = 90.0f;
static constexpr float GRAPH_HEIGHT = 18.0f;
static constexpr float GRAPH_USUALS = 3.0f;       // the usual time fits this many times in its height
static constexpr float GRAPH_LATE = 1.3f;
static constexpr float GRAPH_VERY_LATE = 2.5f;
static constexpr float GRAPH_DASH = 3.0f;
static constexpr float GRAPH_LABEL_GAP = 8.0f;
static constexpr uint32_t GRAPH_BAR = 0xFF7F96C8u;
static constexpr uint32_t GRAPH_LINE = 0x99C8D4ECu;
static constexpr uint32_t GRAPH_BASE = 0xFF3A4868u;

StatsHudTone stats_hud_graph_tone(float ms, float usual_ms)
{
    if (usual_ms <= 0.0f || ms <= GRAPH_LATE * usual_ms)
    {
        return StatsHudTone::good;
    }
    return ms > GRAPH_VERY_LATE * usual_ms ? StatsHudTone::bad : StatsHudTone::worse;
}

float stats_hud_graph_height(float ms, float usual_ms)
{
    return usual_ms > 0.0f ? std::fmin(ms / (GRAPH_USUALS * usual_ms), 1.0f) : 0.0f;
}

// The graph's own room, its line of text too (without the gap after it).
static float graph_room(const TouchUi* ui)
{
    return GRAPH_HEIGHT + 3.0f + touch_ui_text_height(ui, TouchText::normal);
}

// The dashed line's time, under the graph at the right.
static void graph_usual_text(const StatsHudCard* card, char* out, size_t size)
{
    std::snprintf(out, size, "- - %.0f MS", static_cast<double>(card->graph_usual_ms));
}

static void draw_graph(const TouchUi* ui, const StatsHudCard* card, float x, float y, float width)
{
    float bottom = y + GRAPH_HEIGHT;
    float gap = 1.0f / static_cast<float>(ui->scale);   // one window pixel
    for (uint32_t i = 0; i < STATS_HUD_COLUMNS; i++)
    {
        float left = width * static_cast<float>(i) / static_cast<float>(STATS_HUD_COLUMNS);
        float right = width * static_cast<float>(i + 1) / static_cast<float>(STATS_HUD_COLUMNS);
        float height = GRAPH_HEIGHT * stats_hud_graph_height(card->graph_ms[i], card->graph_usual_ms);
        if (height > 0.0f)
        {
            touch_ui_rect(ui, x + left, bottom - height, right - left - gap, height,
                          tone_color(stats_hud_graph_tone(card->graph_ms[i], card->graph_usual_ms), GRAPH_BAR));
        }
    }
    touch_ui_rect(ui, x, bottom, width, 1.0f, GRAPH_BASE);
    float line_y = std::floor(bottom - GRAPH_HEIGHT / GRAPH_USUALS);
    for (float dash = 0.0f; dash < width; dash += 2.0f * GRAPH_DASH)
    {
        touch_ui_rect(ui, x + dash, line_y, std::fmin(GRAPH_DASH, width - dash), 1.0f, GRAPH_LINE);
    }
    char usual[24];
    graph_usual_text(card, usual, sizeof(usual));
    touch_ui_text(ui, x, bottom + 3.0f, card->graph_label, STATS_HUD_CARD_EXTRA, TouchText::normal);
    touch_ui_text(ui, x + width - touch_ui_text_width(ui, usual, TouchText::normal), bottom + 3.0f, usual, STATS_HUD_CARD_EXTRA,
                  TouchText::normal);
}

static float leds_width()
{
    return static_cast<float>(STATS_HUD_PORTS) * PORT_LED_SIZE + static_cast<float>(STATS_HUD_PORTS - 1) * PORT_LED_GAP;
}

// The card's lines that show: the ping, and the others when not empty.
static int32_t card_lines(const StatsHudCard* card)
{
    int32_t lines = 1 + (card->who[0] != '\0' ? 1 : 0) + (card->rate[0] != '\0' ? 1 : 0) + (card->extra[0] != '\0' ? 1 : 0);
    for (uint32_t i = 0; i < STATS_HUD_MORE; i++)
    {
        lines += card->more[i][0] != '\0' ? 1 : 0;
    }
    return lines;
}

// A card of one line has its button beside it.
static bool button_beside(const StatsHudCard* card)
{
    return card->button_lines > 0 && card_lines(card) == 1 && card->graph_label == nullptr;
}

void stats_hud_card_size(const TouchUi* ui, const StatsHudCard* card, float* width, float* height)
{
    float who = card->who[0] != '\0' ? leds_width() + CARD_ICON_GAP + touch_ui_text_width(ui, card->who, TouchText::normal) : 0.0f;
    float ping = STATS_HUD_BARS_WIDTH + CARD_ICON_GAP + touch_ui_text_width(ui, card->ping, TouchText::normal);
    float rate = touch_ui_text_width(ui, card->rate, TouchText::normal);
    float extra = touch_ui_text_width(ui, card->extra, TouchText::normal);
    float widest = who;
    widest = ping > widest ? ping : widest;
    widest = rate > widest ? rate : widest;
    widest = extra > widest ? extra : widest;
    for (uint32_t i = 0; i < STATS_HUD_MORE; i++)
    {
        float more = touch_ui_text_width(ui, card->more[i], TouchText::normal);
        widest = more > widest ? more : widest;
    }
    if (card->graph_label != nullptr)
    {
        char usual[24];
        graph_usual_text(card, usual, sizeof(usual));
        float under = touch_ui_text_width(ui, card->graph_label, TouchText::normal) + GRAPH_LABEL_GAP +
                      touch_ui_text_width(ui, usual, TouchText::normal);
        widest = std::fmax(widest, std::fmax(GRAPH_WIDTH, under));
    }
    int32_t lines = card_lines(card);
    float line = touch_ui_text_height(ui, TouchText::normal);
    *width = std::ceil(widest) + 2.0f * STATS_HUD_CARD_PAD;
    *height = static_cast<float>(lines) * line + static_cast<float>(lines - 1) * STATS_HUD_CARD_LINE_GAP + 2.0f * STATS_HUD_CARD_PAD +
              (card->graph_label != nullptr ? graph_room(ui) + STATS_HUD_CARD_LINE_GAP : 0.0f);
    if (button_beside(card))
    {
        *width += STATS_HUD_BUTTON + STATS_HUD_BUTTON_GAP;
        *height = std::fmax(line, STATS_HUD_BUTTON) + 2.0f * STATS_HUD_CARD_PAD;
    }
    else if (card->button_lines > 0)
    {
        *height += STATS_HUD_CARD_LINE_GAP + STATS_HUD_BUTTON;
    }
}

StatsHudRect stats_hud_card_button(const TouchUi* ui, const StatsHudCard* card, float x, float y)
{
    StatsHudRect rect;
    if (card->button_lines == 0)
    {
        return rect;
    }
    float width = 0.0f;
    float height = 0.0f;
    stats_hud_card_size(ui, card, &width, &height);
    float gap = std::floor(STATS_HUD_BUTTON_GAP / 2.0f);
    rect.width = STATS_HUD_CARD_PAD + STATS_HUD_BUTTON + gap;
    rect.height = gap + STATS_HUD_BUTTON + STATS_HUD_CARD_PAD;
    rect.x = x;
    rect.y = y + height - rect.height;
    return rect;
}

static void draw_button(const TouchUi* ui, const StatsHudCard* card, float x, float y)
{
    touch_ui_rect(ui, x, y, STATS_HUD_BUTTON, STATS_HUD_BUTTON, card->button_held ? BUTTON_HELD : BUTTON_FACE);
    uint32_t lines = card->button_lines < STATS_HUD_BUTTON_LINES ? card->button_lines : STATS_HUD_BUTTON_LINES;
    float left = x + (STATS_HUD_BUTTON - STATS_HUD_BUTTON_WIDTHS[0]) / 2.0f;
    float height = STATS_HUD_BUTTON_LINE_STEP * static_cast<float>(lines - 1) + 1.0f;
    float top = y + std::floor((STATS_HUD_BUTTON - height) / 2.0f);
    for (uint32_t i = 0; i < lines; i++)
    {
        touch_ui_rect(ui, left, top + STATS_HUD_BUTTON_LINE_STEP * static_cast<float>(i), STATS_HUD_BUTTON_WIDTHS[i], 1.0f, STATS_HUD_CARD_TEXT);
    }
}

void stats_hud_card_draw(const TouchUi* ui, const StatsHudCard* card, float x, float y)
{
    float width = 0.0f;
    float height = 0.0f;
    stats_hud_card_size(ui, card, &width, &height);
    touch_ui_rect(ui, x, y, width, height, STATS_HUD_CARD_FACE);
    // Something isn't well: the edge says it too, as piccolo's STATISTICS.
    bool trouble = card->more_tone == StatsHudTone::worse || card->more_tone == StatsHudTone::bad;
    touch_ui_outline(ui, x, y, width, height, 1.0f, trouble ? STATS_HUD_CARD_EDGE_WARN : STATS_HUD_CARD_EDGE);
    float line = touch_ui_text_height(ui, TouchText::normal);
    float left = x + STATS_HUD_CARD_PAD;
    float line_y = y + STATS_HUD_CARD_PAD;
    if (card->button_lines > 0)
    {
        draw_button(ui, card, left, y + height - STATS_HUD_CARD_PAD - STATS_HUD_BUTTON);
    }
    if (button_beside(card))
    {
        left += STATS_HUD_BUTTON + STATS_HUD_BUTTON_GAP;
        line_y = std::floor(y + (height - line) * 0.5f);
    }

    // Who: the port's LED lit (none for a spectator), in the accent color.
    if (card->who[0] != '\0')
    {
        float block = static_cast<float>(ui->scale);
        float leds = port_indicators_draw_leds(std::floor(left * block), std::floor((line_y + 2.0f) * block), block, STATS_HUD_PORTS,
                                               card->port_lit, ui->palette.panel_dark) / block;
        touch_ui_text(ui, left + leds + CARD_ICON_GAP, line_y, card->who, ui->palette.section, TouchText::normal);
        line_y += line + STATS_HUD_CARD_LINE_GAP;
    }

    // The ping: the bars and the line in the level's color (bottoms level with the letters').
    draw_card_bars(ui, left, line_y + 7.0f, &card->level);
    uint32_t ping_argb = STATS_HUD_CARD_TEXT;
    if (card->level.tone == StatsHudTone::worse)
    {
        ping_argb = STATS_HUD_CARD_WARN;
    }
    else if (card->level.tone == StatsHudTone::bad)
    {
        ping_argb = STATS_HUD_CARD_BAD;
    }
    touch_ui_text(ui, left + STATS_HUD_BARS_WIDTH + CARD_ICON_GAP, line_y, card->ping, ping_argb, TouchText::normal);
    line_y += line + STATS_HUD_CARD_LINE_GAP;

    if (card->rate[0] != '\0')
    {
        touch_ui_text(ui, left, line_y, card->rate, STATS_HUD_CARD_TEXT, TouchText::normal);
        line_y += line + STATS_HUD_CARD_LINE_GAP;
    }
    if (card->extra[0] != '\0')
    {
        touch_ui_text(ui, left, line_y, card->extra, STATS_HUD_CARD_EXTRA, TouchText::normal);
        line_y += line + STATS_HUD_CARD_LINE_GAP;
    }
    for (uint32_t i = 0; i < STATS_HUD_MORE; i++)
    {
        if (card->graph_label != nullptr && i == card->graph_after)
        {
            draw_graph(ui, card, left, line_y, width - 2.0f * STATS_HUD_CARD_PAD);
            line_y += graph_room(ui) + STATS_HUD_CARD_LINE_GAP;
        }
        if (card->more[i][0] == '\0')
        {
            continue;
        }
        bool last = i + 1 == STATS_HUD_MORE;
        touch_ui_text(ui, left, line_y, card->more[i], last && card->more_tone != StatsHudTone::off ? tone_color(card->more_tone, BAR_GREEN) : STATS_HUD_CARD_TEXT,
                      TouchText::normal);
        line_y += line + STATS_HUD_CARD_LINE_GAP;
    }
}

StatsHudRect stats_hud_square_of(const StatsHudRect* row, uint32_t index)
{
    StatsHudRect rect = *row;
    rect.x += static_cast<float>(index) * (row->height + STATS_HUD_SQUARE_GAP);
    rect.width = row->height;
    return rect;
}

// A see-through square and its tap (the face is drawn here, the button only takes the tap).
static bool square(const TouchUi* ui, const StatsHudSquaresLook* look, const char* id, const StatsHudRect* rect)
{
    PadCorners corners = {look->buttons.rounding, look->smooth};
    float block = static_cast<float>(ui->scale);
    PadShape shape = pad_shape(std::floor(rect->x * block), std::floor(rect->y * block), rect->width * block, rect->height * block, block,
                               corners, PadSide::none);
    pad_shape_fill(&shape, retro_ui_color_with_alpha(SQUARE_FACE, look->buttons.fill));
    pad_shape_outline(&shape, retro_ui_color_with_alpha(SQUARE_EDGE, look->buttons.border));
    return id != nullptr &&
           touch_ui_button(ui, id, rect->x, rect->y, rect->width, rect->height, "", TouchButton::plain, TouchText::normal);
}

// An icon's side in its square: STATS_HUD_ICON_SIDE in one of STATS_HUD_SQUARE,
// bigger and smaller with it by whole pixels of the icon.
static float icon_side(const StatsHudRect* square)
{
    float pixel = std::floor(square->width / STATS_HUD_SQUARE);
    return pixel >= 1.0f ? pixel * STATS_HUD_ICON_SIDE : square->width * STATS_HUD_ICON_SIDE / STATS_HUD_SQUARE;
}

void stats_hud_icon_draw(const StatsHudRect* square, UiIcon icon, uint32_t argb)
{
    float side = icon_side(square);
    ui_icon_draw(icon, square->x + (square->width - side) * 0.5f, square->y + (square->height - side) * 0.5f, side, argb);
}

void stats_hud_arrow_draw(const StatsHudRect* square, bool left, uint32_t argb)
{
    // A triangle of STEPS columns, each a step taller than the one before it on both sides.
    constexpr int32_t STEPS = 4;
    float step = std::fmax(1.0f, std::floor(icon_side(square) / 12.0f));
    float x = std::floor(square->x + (square->width - static_cast<float>(STEPS) * step) * 0.5f);
    float middle = std::floor(square->y + square->height * 0.5f);
    for (int32_t i = 0; i < STEPS; i++)
    {
        float half = static_cast<float>(left ? i + 1 : STEPS - i) * step;
        retro_ui_layer_rect(x + static_cast<float>(i) * step, middle - half, step, 2.0f * half, argb);
    }
}

void stats_hud_bars_draw(const StatsHudRect* square, uint32_t bars, uint32_t argb)
{
    // The icons' measures (they are 32 across): bars of 5 with 2 between them, 6 to 24
    // high. Drawn here and not one of them because each is lit apart.
    float unit = icon_side(square) / 32.0f;
    float width = std::round(5.0f * unit);
    float step = width + std::fmax(1.0f, std::round(2.0f * unit));
    float left = std::floor(square->x + (square->width - step * static_cast<float>(STATS_HUD_BARS - 1) - width) * 0.5f);
    float bottom = std::floor(square->y + (square->height + 24.0f * unit) * 0.5f);
    for (uint32_t i = 0; i < STATS_HUD_BARS; i++)
    {
        float height = std::round(6.0f * unit * static_cast<float>(i + 1));
        retro_ui_layer_rect(left + step * static_cast<float>(i), bottom - height, width, height, i < bars ? argb : BAR_DIM);
    }
}

// A square's place in window pixels.
static StatsHudRect window_rect(const TouchUi* ui, const StatsHudRect* rect)
{
    float block = static_cast<float>(ui->scale);
    return {std::floor(rect->x * block), std::floor(rect->y * block), rect->width * block, rect->height * block};
}

bool stats_hud_square(const TouchUi* ui, const StatsHudSquaresLook* look, const char* id, const StatsHudRect* rect, const StatsHudLevel* level, bool on)
{
    bool tapped = square(ui, look, id, rect);
    // White while all is well, amber then red (stats_hud_level).
    StatsHudRect window = window_rect(ui, rect);
    uint32_t lit = retro_ui_color_with_alpha(tone_color(level->tone, SQUARE_TEXT), look->buttons.labels * (on ? 1.0f : STATS_HUD_ICON_OFF));
    stats_hud_bars_draw(&window, level->bars, lit);
    return tapped;
}

static bool icon_square(const TouchUi* ui, const StatsHudSquaresLook* look, const char* id, const StatsHudRect* rect, UiIcon icon, bool on)
{
    bool tapped = square(ui, look, id, rect);
    StatsHudRect window = window_rect(ui, rect);
    stats_hud_icon_draw(&window, icon,
                        retro_ui_color_with_alpha(SQUARE_TEXT, look->buttons.labels * (on ? 1.0f : STATS_HUD_ICON_OFF)));
    return tapped;
}

bool stats_hud_pad_square(const TouchUi* ui, const StatsHudSquaresLook* look, const char* id, const StatsHudRect* rect, bool on)
{
    return icon_square(ui, look, id, rect, UiIcon::gamepad, on);
}

bool stats_hud_rotate_square(const TouchUi* ui, const StatsHudSquaresLook* look, const char* id, const StatsHudRect* rect)
{
    return icon_square(ui, look, id, rect, UiIcon::rotate, true);
}

bool stats_hud_menu_square(const TouchUi* ui, const StatsHudSquaresLook* look, const char* id, const StatsHudRect* rect)
{
    return icon_square(ui, look, id, rect, UiIcon::menu, true);
}

bool stats_hud_arrow_square(const TouchUi* ui, const StatsHudSquaresLook* look, const char* id, const StatsHudRect* rect, bool left)
{
    bool tapped = square(ui, look, id, rect);
    StatsHudRect window = window_rect(ui, rect);
    stats_hud_arrow_draw(&window, left, retro_ui_color_with_alpha(SQUARE_TEXT, look->buttons.labels));
    return tapped;
}
