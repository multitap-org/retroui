// The connection HUD over a streamed game: the squares, the card, its place
// and the finger that moves it (stats_hud.h).

#include "stats_hud.h"

#include <cmath>

#include "pad_layout.h"
#include "pixel_font_imgui.h"   // PIXEL_FONT_UTF8_MENU
#include "port_indicators.h"
#include "touch_fingers.h"

const char* const STATS_HUD_FINGER = "##stats_hud";

// Over the game, not on the theme's panels: fixed colors that read on any
// picture (the mockup's).
static constexpr uint32_t SQUARE_FACE = 0x73101828u;       // see-through dark
static constexpr uint32_t SQUARE_EDGE = 0x59E0E6F0u;
static constexpr uint32_t SQUARE_LIT_FACE = 0xD934507Cu;   // while the card shows
static constexpr uint32_t SQUARE_TEXT = 0xFFE0E6F0u;
static constexpr uint32_t BAR_DIM = 0x47E0E6F0u;
static constexpr uint32_t BAR_AMBER = 0xFFF0B840u;
static constexpr uint32_t BAR_RED = 0xFFF06060u;
static constexpr uint32_t BAR_GREEN = 0xFF3AD46Au;         // the card's good bars (the square's are white)
static constexpr uint32_t CARD_FACE = 0xE60C1220u;
static constexpr uint32_t CARD_EDGE = 0xFF5878A8u;
static constexpr uint32_t CARD_TEXT = 0xFFFFFFFFu;
static constexpr uint32_t CARD_WARN = 0xFFFFD890u;         // the ping line when worse...
static constexpr uint32_t CARD_BAD = 0xFFFFB0A8u;          // ... and bad
static constexpr uint32_t CARD_EXTRA = 0xFFB8C4DCu;

static constexpr float CARD_PAD = 4.0f;       // inside the card
static constexpr float CARD_LINE_GAP = 3.0f;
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

// The room the card's top left moves in: from (left, top), `room_x` x `room_y` (0 when it doesn't fit).
static void card_room(const StatsHudRect* picture, float card_width, float card_height, float* left, float* top, float* room_x,
                      float* room_y)
{
    *left = picture->x + STATS_HUD_MARGIN;
    *top = picture->y + STATS_HUD_MARGIN;
    float free_x = picture->width - 2.0f * STATS_HUD_MARGIN - card_width;
    float free_y = picture->height - 2.0f * STATS_HUD_MARGIN - card_height;
    *room_x = free_x > 0.0f ? free_x : 0.0f;
    *room_y = free_y > 0.0f ? free_y : 0.0f;
}

static float clamp01(float value)
{
    if (!(value > 0.0f))
    {
        return 0.0f;   // (NaN too)
    }
    return value < 1.0f ? value : 1.0f;
}

void stats_hud_place(const StatsHudSpot* spot, const StatsHudRect* picture, float card_width, float card_height, float* x,
                     float* y)
{
    float left = 0.0f;
    float top = 0.0f;
    float room_x = 0.0f;
    float room_y = 0.0f;
    card_room(picture, card_width, card_height, &left, &top, &room_x, &room_y);
    *x = std::floor(left + clamp01(spot->x) * room_x);
    *y = std::floor(top + clamp01(spot->y) * room_y);
}

StatsHudSpot stats_hud_spot_at(float x, float y, const StatsHudRect* picture, float card_width, float card_height)
{
    float left = 0.0f;
    float top = 0.0f;
    float room_x = 0.0f;
    float room_y = 0.0f;
    card_room(picture, card_width, card_height, &left, &top, &room_x, &room_y);
    StatsHudSpot spot;
    spot.x = room_x > 0.0f ? clamp01((x - left) / room_x) : 0.0f;
    spot.y = room_y > 0.0f ? clamp01((y - top) / room_y) : 0.0f;
    // A light snap, only near a corner: both edges close to it.
    float near_x = room_x * spot.x;   // from the left edge, after clamping
    float near_y = room_y * spot.y;
    bool at_left = near_x <= STATS_HUD_SNAP;
    bool at_right = room_x - near_x <= STATS_HUD_SNAP;
    bool at_top = near_y <= STATS_HUD_SNAP;
    bool at_bottom = room_y - near_y <= STATS_HUD_SNAP;
    if ((at_left || at_right) && (at_top || at_bottom))
    {
        spot.x = at_left ? 0.0f : 1.0f;
        spot.y = at_top ? 0.0f : 1.0f;
    }
    return spot;
}

// --- Moving it --------------------------------------------------------------

static bool inside(float x, float y, const StatsHudRect* rect)
{
    return x >= rect->x && x < rect->x + rect->width && y >= rect->y && y < rect->y + rect->height;
}

static TouchFinger* find_finger(TouchFingers* fingers, uint64_t id)
{
    for (int32_t i = 0; i < fingers->count && i < TOUCH_MAX_FINGERS; i++)
    {
        if (fingers->fingers[i].id == id)
        {
            return &fingers->fingers[i];
        }
    }
    return nullptr;
}

StatsHudMove stats_hud_drag(StatsHudDrag* drag, TouchFingers* fingers, float scale, const StatsHudRect* card,
                            const StatsHudRect* picture, const PadFrame* frame, const PadLayout* layout,
                            const StatsHudRect* keep_out, StatsHudSpot* spot)
{
    if (fingers == nullptr || scale <= 0.0f)
    {
        *drag = StatsHudDrag{};
        return StatsHudMove::none;
    }
    if (drag->finger == 0)
    {
        // A new finger on the card takes it, unless the pad (on top) or the squares have it.
        for (int32_t i = 0; i < fingers->count && i < TOUCH_MAX_FINGERS; i++)
        {
            TouchFinger* finger = &fingers->fingers[i];
            float x = finger->x / scale;
            float y = finger->y / scale;
            if (!finger->began || finger->lifted || finger->owner != nullptr || finger->id == 0 || !inside(x, y, card))
            {
                continue;
            }
            if (keep_out != nullptr && inside(x, y, keep_out))
            {
                continue;
            }
            if (frame != nullptr && layout != nullptr && pad_layout_part_at(frame, layout, x, y))
            {
                continue;
            }
            finger->owner = STATS_HUD_FINGER;
            drag->finger = finger->id;
            drag->moving = false;
            drag->grab_x = x - card->x;
            drag->grab_y = y - card->y;
            drag->start_x = x;
            drag->start_y = y;
            break;
        }
        if (drag->finger == 0)
        {
            return StatsHudMove::none;
        }
    }
    TouchFinger* finger = find_finger(fingers, drag->finger);
    if (finger == nullptr)
    {
        // Gone without a lift seen (the fingers were cleared): where it was.
        bool moved = drag->moving;
        *drag = StatsHudDrag{};
        return moved ? StatsHudMove::dropped : StatsHudMove::none;
    }
    finger->owner = STATS_HUD_FINGER;
    float x = finger->x / scale;
    float y = finger->y / scale;
    if (!drag->moving && (std::fabs(x - drag->start_x) > STATS_HUD_MOVE || std::fabs(y - drag->start_y) > STATS_HUD_MOVE))
    {
        drag->moving = true;
    }
    if (drag->moving)
    {
        *spot = stats_hud_spot_at(x - drag->grab_x, y - drag->grab_y, picture, card->width, card->height);
    }
    if (finger->lifted)
    {
        bool moved = drag->moving;
        *drag = StatsHudDrag{};
        return moved ? StatsHudMove::dropped : StatsHudMove::none;
    }
    return drag->moving ? StatsHudMove::moving : StatsHudMove::none;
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

// The card's lines that show: who, ping, then rate and extra when not empty.
static int32_t card_lines(const StatsHudCard* card)
{
    return 2 + (card->rate[0] != '\0' ? 1 : 0) + (card->extra[0] != '\0' ? 1 : 0);
}

void stats_hud_card_size(const TouchUi* ui, const StatsHudCard* card, float* width, float* height)
{
    float who = leds_width() + CARD_ICON_GAP + touch_ui_text_width(ui, card->who, TouchText::normal);
    float ping = CARD_BARS_WIDTH + CARD_ICON_GAP + touch_ui_text_width(ui, card->ping, TouchText::normal);
    float rate = touch_ui_text_width(ui, card->rate, TouchText::normal);
    float extra = touch_ui_text_width(ui, card->extra, TouchText::normal);
    float widest = who;
    widest = ping > widest ? ping : widest;
    widest = rate > widest ? rate : widest;
    widest = extra > widest ? extra : widest;
    int32_t lines = card_lines(card);
    float line = touch_ui_text_height(ui, TouchText::normal);
    *width = std::ceil(widest) + 2.0f * CARD_PAD;
    *height = static_cast<float>(lines) * line + static_cast<float>(lines - 1) * CARD_LINE_GAP + 2.0f * CARD_PAD;
}

void stats_hud_card_draw(const TouchUi* ui, const StatsHudCard* card, float x, float y)
{
    float width = 0.0f;
    float height = 0.0f;
    stats_hud_card_size(ui, card, &width, &height);
    touch_ui_rect(ui, x, y, width, height, CARD_FACE);
    touch_ui_outline(ui, x, y, width, height, 1.0f, CARD_EDGE);
    float line = touch_ui_text_height(ui, TouchText::normal);
    float left = x + CARD_PAD;
    float line_y = y + CARD_PAD;

    // Who: the port's LED lit (none for a spectator), in the accent color.
    float block = static_cast<float>(ui->scale);
    float leds = port_indicators_draw_leds(std::floor(left * block), std::floor((line_y + 2.0f) * block), block, STATS_HUD_PORTS,
                                           card->port_lit, ui->palette.panel_dark) / block;
    touch_ui_text(ui, left + leds + CARD_ICON_GAP, line_y, card->who, ui->palette.section, TouchText::normal);
    line_y += line + CARD_LINE_GAP;

    // The ping: the bars and the line in the level's color (bottoms level with the letters').
    draw_bars(ui, left, line_y + 7.0f, &card->level, 2.0f, 1.0f, BAR_GREEN);
    uint32_t ping_argb = CARD_TEXT;
    if (card->level.tone == StatsHudTone::worse)
    {
        ping_argb = CARD_WARN;
    }
    else if (card->level.tone == StatsHudTone::bad)
    {
        ping_argb = CARD_BAD;
    }
    touch_ui_text(ui, left + CARD_BARS_WIDTH + CARD_ICON_GAP, line_y, card->ping, ping_argb, TouchText::normal);
    line_y += line + CARD_LINE_GAP;

    if (card->rate[0] != '\0')
    {
        touch_ui_text(ui, left, line_y, card->rate, CARD_TEXT, TouchText::normal);
        line_y += line + CARD_LINE_GAP;
    }
    if (card->extra[0] != '\0')
    {
        touch_ui_text(ui, left, line_y, card->extra, CARD_EXTRA, TouchText::normal);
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
