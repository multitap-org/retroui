// The connection HUD over a streamed game: the squares, the card, its place
// (stats_hud.h).

#include "stats_hud.h"

#include <cmath>

#include "pixel_font_imgui.h"   // PIXEL_FONT_UTF8_MENU
#include "port_indicators.h"

// Fixed colors, as the card's (stats_hud.h).
static constexpr uint32_t SQUARE_FACE = 0x73101828u;       // see-through dark
static constexpr uint32_t SQUARE_EDGE = 0x59E0E6F0u;
static constexpr uint32_t SQUARE_LIT_FACE = 0xD934507Cu;   // while the card shows
static constexpr uint32_t SQUARE_TEXT = 0xFFE0E6F0u;
static constexpr uint32_t BAR_DIM = 0x47E0E6F0u;
static constexpr uint32_t BAR_AMBER = 0xFFF0B840u;
static constexpr uint32_t BAR_RED = 0xFFF06060u;
static constexpr uint32_t BAR_GREEN = 0xFF3AD46Au;         // the card's good bars (the square's are white)

static constexpr float CARD_ICON_GAP = 4.0f;  // between the LEDs or bars and their text

// The square's bars: 2 wide, 1 apart, 3 to 9 high.
static constexpr float SQUARE_BAR_WIDTH = 2.0f;
static constexpr float SQUARE_BAR_GAP = 1.0f;
// The card's: the same widths, 2 to 5 high, the height of a line's letters.
static constexpr float CARD_BARS_WIDTH = 4.0f * SQUARE_BAR_WIDTH + 3.0f * SQUARE_BAR_GAP;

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
        *y = std::floor(keep_out->y + keep_out->height + STATS_HUD_MARGIN);
    }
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

// Four rising bars from x, bottoms at `bottom`, the first `level->bars` lit.
static void draw_bars(const TouchUi* ui, float x, float bottom, const StatsHudLevel* level, float lowest, float step, uint32_t good)
{
    uint32_t lit = tone_color(level->tone, good);
    for (uint32_t i = 0; i < STATS_HUD_BARS; i++)
    {
        float height = lowest + step * static_cast<float>(i);
        float bar_x = x + static_cast<float>(i) * (SQUARE_BAR_WIDTH + SQUARE_BAR_GAP);
        touch_ui_rect(ui, bar_x, bottom - height, SQUARE_BAR_WIDTH, height, i < level->bars ? lit : BAR_DIM);
    }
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

void stats_hud_card_size(const TouchUi* ui, const StatsHudCard* card, float* width, float* height)
{
    float who = card->who[0] != '\0' ? leds_width() + CARD_ICON_GAP + touch_ui_text_width(ui, card->who, TouchText::normal) : 0.0f;
    float ping = CARD_BARS_WIDTH + CARD_ICON_GAP + touch_ui_text_width(ui, card->ping, TouchText::normal);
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
    int32_t lines = card_lines(card);
    float line = touch_ui_text_height(ui, TouchText::normal);
    *width = std::ceil(widest) + 2.0f * STATS_HUD_CARD_PAD;
    *height = static_cast<float>(lines) * line + static_cast<float>(lines - 1) * STATS_HUD_CARD_LINE_GAP + 2.0f * STATS_HUD_CARD_PAD;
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
    draw_bars(ui, left, line_y + 7.0f, &card->level, 2.0f, 1.0f, BAR_GREEN);
    uint32_t ping_argb = STATS_HUD_CARD_TEXT;
    if (card->level.tone == StatsHudTone::worse)
    {
        ping_argb = STATS_HUD_CARD_WARN;
    }
    else if (card->level.tone == StatsHudTone::bad)
    {
        ping_argb = STATS_HUD_CARD_BAD;
    }
    touch_ui_text(ui, left + CARD_BARS_WIDTH + CARD_ICON_GAP, line_y, card->ping, ping_argb, TouchText::normal);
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

StatsHudRect stats_hud_menu_rect(const TouchUi* ui)
{
    StatsHudRect rect;
    rect.x = touch_ui_width(ui) - STATS_HUD_SQUARE_MARGIN - STATS_HUD_SQUARE;
    rect.y = STATS_HUD_SQUARE_MARGIN;
    rect.width = STATS_HUD_SQUARE;
    rect.height = STATS_HUD_SQUARE;
    return rect;
}

StatsHudRect stats_hud_square_rect(const TouchUi* ui)
{
    StatsHudRect rect = stats_hud_menu_rect(ui);
    rect.x -= STATS_HUD_SQUARE + STATS_HUD_SQUARE_GAP;
    return rect;
}

StatsHudRect stats_hud_squares_rect(const TouchUi* ui)
{
    StatsHudRect rect = stats_hud_square_rect(ui);
    rect.width = 2.0f * STATS_HUD_SQUARE + STATS_HUD_SQUARE_GAP;
    return rect;
}

// A see-through square and its tap (the face is drawn here, the button only takes the tap).
static bool square(const TouchUi* ui, const char* id, const StatsHudRect* rect, bool lit)
{
    touch_ui_rect(ui, rect->x, rect->y, rect->width, rect->height, lit ? SQUARE_LIT_FACE : SQUARE_FACE);
    touch_ui_outline(ui, rect->x, rect->y, rect->width, rect->height, 1.0f, lit ? ui->palette.highlight : SQUARE_EDGE);
    return touch_ui_button(ui, id, rect->x, rect->y, rect->width, rect->height, "", TouchButton::plain, TouchText::normal);
}

bool stats_hud_square(const TouchUi* ui, const char* id, const StatsHudLevel* level, bool lit)
{
    StatsHudRect rect = stats_hud_square_rect(ui);
    bool tapped = square(ui, id, &rect, lit);
    // White while all is well, amber then red (stats_hud_level); 3 to 9 high, centered.
    float bars_x = std::floor(rect.x + (rect.width - CARD_BARS_WIDTH) * 0.5f);
    float bottom = std::floor(rect.y + (rect.height + 9.0f) * 0.5f);
    draw_bars(ui, bars_x, bottom, level, 3.0f, 2.0f, SQUARE_TEXT);
    return tapped;
}

bool stats_hud_menu_square(const TouchUi* ui, const char* id)
{
    StatsHudRect rect = stats_hud_menu_rect(ui);
    bool tapped = square(ui, id, &rect, false);
    const char* glyph = PIXEL_FONT_UTF8_MENU;
    float text_width = touch_ui_text_width(ui, glyph, TouchText::normal);
    touch_ui_text(ui, std::floor(rect.x + (rect.width - text_width) * 0.5f),
                  touch_ui_centered_text_y(ui, rect.y, rect.height, TouchText::normal), glyph, SQUARE_TEXT, TouchText::normal);
    return tapped;
}
