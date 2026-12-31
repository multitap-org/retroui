#include "hud_view.h"

#include <cmath>
#include <cstdio>
#include <cstring>

#include "host_utf8.h"
#include "key_text.h"
#include "pixel_font.h"
#include "pixel_font_imgui.h"   // the hold ring
#include "retro_ui.h"
#include "touch_fingers.h"

constexpr float CHIP = 11.0f;             // the title chip
constexpr float CHIP_LIP = 2.0f;          // a chip's bottom rows, darker (piccoletto's buttons)
constexpr float CHIP_PADDING = 4.0f;
constexpr float KEY = 10.0f;              // the key chip on the second line
constexpr float RING_GAP = 2.0f;          // a held key's ring to its chip
constexpr float WORD_GAP = 4.0f;          // between the second line's parts, the title line's
constexpr float PAD_LEFT = 6.0f;          // inside a card, after its coloured edge
constexpr float PAD_RIGHT = 5.0f;
constexpr float PAD_TOP = 3.0f;
constexpr float EDGE = 2.0f;              // the card's coloured left edge
constexpr float BAR = 2.0f;               // the countdown bar
constexpr float SECOND_LINE = 13.0f;      // from one line's top to the next's (the title chip's to the second line's)
constexpr float ONE_LINE_HEIGHT = 17.0f;  // each further line adds SECOND_LINE
constexpr float ICON_GLYPH = 7.0f;        // the icon's picture, centred in its chip
constexpr float SLIDE = 12.0f;            // a new card slides in this far from the right
constexpr uint64_t SLIDE_MS = 150;        // like QUICK MENU's slide

constexpr const char* ELLIPSIS = "\xE2\x80\xA6";   // U+2026: a wrapped title cut short

constexpr uint32_t CARD_ALPHA = 0xC8000000u;
constexpr uint32_t RED_INK = 0xFFE05050u;

static void copy_text(char* out, size_t size, const char* text)
{
    const char* source = text != nullptr ? text : "";
    size_t length = host_utf8_cut(source, std::strlen(source), size - 1);   // (half a character would draw as an extra box)
    std::snprintf(out, size, "%.*s", static_cast<int>(length), source);
}

// A key named inside a card's words, as the second line's key chip.
static constexpr KeyTextChip WORDS_KEY = {};

static float text_width(const char* text)
{
    return key_text_width(text, &WORDS_KEY);
}

static bool has_second_line(const HudCard* card)
{
    return card->before[0] != '\0' || card->key[0] != '\0' || card->after[0] != '\0' || card->steps > 0;
}

// The width of `text`'s first `length` bytes.
static float prefix_width(const char* text, size_t length)
{
    char prefix[sizeof(HudCard::title) + 4] = {};
    std::snprintf(prefix, sizeof(prefix), "%.*s", static_cast<int>(length), text);
    return text_width(prefix);
}

// Where to cut `text` to fit `room`: the last space whose words before it fit
// (never one in a key's name); 0: none.
static size_t words_that_fit(const char* text, float room)
{
    size_t cut = 0;
    for (size_t i = 1; text[0] != '\0' && text[i] != '\0'; i++)
    {
        if (text[i] != ' ' || text[i - 1] == ' ' || key_text_inside(text, i))
        {
            continue;
        }
        if (prefix_width(text, i) > room)
        {
            break;
        }
        cut = i;
    }
    return cut;
}

// The byte after the UTF-8 character at `index` (`index` itself at the end).
static size_t next_character(const char* text, size_t index)
{
    if (text[index] == '\0')
    {
        return index;
    }
    index++;
    while ((static_cast<unsigned char>(text[index]) & 0xC0u) == 0x80u)
    {
        index++;
    }
    return index;
}

// `length` back over the spaces before it.
static size_t trim_spaces(const char* text, size_t length)
{
    while (length > 0 && text[length - 1] == ' ')
    {
        length--;
    }
    return length;
}

// A line's room inside a card `width` wide; the title line's, less its chip and corner.
static float line_room(float width)
{
    return width - PAD_LEFT - PAD_RIGHT;
}

static float title_room(const HudCard* card, float width)
{
    float room = line_room(width);
    if (card->chip[0] != '\0')
    {
        room -= text_width(card->chip) + 2.0f * CHIP_PADDING + WORD_GAP;
    }
    if (card->corner[0] != '\0')
    {
        room -= text_width(card->corner) + WORD_GAP;
    }
    return room;
}

// The title over its lines, the one rule for every card (hud_view.h).
struct TitleLines
{
    char     first[sizeof(HudCard::title)] = {};
    char     second[sizeof(HudCard::title) + 4] = {};   // + "…"
    uint32_t count = 1;
    bool     cut = false;   // the second line ends in "…"
};

// `text`, too wide for `room`: as much of it as fits with "…" after it.
static void cut_text(char* out, size_t size, const char* text, float room)
{
    size_t length = std::strlen(text);
    size_t keep = 0;
    for (size_t i = next_character(text, 0); i <= length && i > 0; i = next_character(text, i))
    {
        char candidate[sizeof(HudCard::title) + 4] = {};
        std::snprintf(candidate, sizeof(candidate), "%.*s%s", static_cast<int>(trim_spaces(text, i)), text, ELLIPSIS);
        if (text_width(candidate) > room)
        {
            break;
        }
        keep = i;
        if (i == length)
        {
            break;
        }
    }
    std::snprintf(out, size, "%.*s%s", static_cast<int>(trim_spaces(text, keep)), text, ELLIPSIS);
}

static void split_title(const HudCard* card, float width, TitleLines* lines)
{
    const char* title = card->title;
    size_t length = std::strlen(title);
    float room = title_room(card, width);
    if (text_width(title) <= room)
    {
        std::snprintf(lines->first, sizeof(lines->first), "%s", title);
        return;
    }
    // At a space; with none, as many characters as fit.
    size_t cut = words_that_fit(title, room);
    size_t rest = cut;
    if (cut == 0)
    {
        for (size_t i = next_character(title, 0); i <= length && i > 0; i = next_character(title, i))
        {
            if (prefix_width(title, i) > room)
            {
                break;
            }
            cut = i;
            rest = i;
            if (i == length)
            {
                break;
            }
        }
    }
    while (title[rest] == ' ')
    {
        rest++;
    }
    std::snprintf(lines->first, sizeof(lines->first), "%.*s", static_cast<int>(trim_spaces(title, cut)), title);
    const char* second = title + rest;
    if (second[0] == '\0')
    {
        return;
    }
    lines->count = 2;
    if (text_width(second) <= line_room(width))
    {
        std::snprintf(lines->second, sizeof(lines->second), "%s", second);
        return;
    }
    cut_text(lines->second, sizeof(lines->second), second, line_room(width));   // too wide for a second line too
    lines->cut = true;
}

void hud_view_clear(HudStack* stack)
{
    stack->card_count = 0;
    stack->icon_count = 0;
}

bool hud_view_add_card(HudStack* stack, const HudCard* card)
{
    if (stack->card_count >= HUD_VIEW_MAX_CARDS)
    {
        return false;
    }
    stack->cards[stack->card_count] = *card;
    stack->card_count++;
    return true;
}

bool hud_view_add_icon(HudStack* stack, HudIcon icon, const char* label)
{
    if (stack->icon_count >= HUD_VIEW_MAX_ICONS)
    {
        return false;
    }
    HudIconChip* chip = &stack->icons[stack->icon_count];
    chip->icon = icon;
    copy_text(chip->label, sizeof(chip->label), label);
    stack->icon_count++;
    return true;
}

float hud_view_fade(uint64_t age_ms, uint64_t shown_ms, uint64_t fade_ms)
{
    if (age_ms <= shown_ms)
    {
        return 1.0f;
    }
    if (age_ms >= shown_ms + fade_ms)
    {
        return 0.0f;
    }
    return 1.0f - static_cast<float>(age_ms - shown_ms) / static_cast<float>(fade_ms);
}

bool hud_view_timed_alpha(uint64_t since_ms, uint64_t now_ms, float* alpha)
{
    if (since_ms == 0 || now_ms < since_ms || now_ms - since_ms >= HUD_VIEW_CARD_MS + HUD_VIEW_CARD_FADE_MS)
    {
        return false;
    }
    *alpha = hud_view_fade(now_ms - since_ms, HUD_VIEW_CARD_MS, HUD_VIEW_CARD_FADE_MS);
    return true;
}

// A message over the lines of a card `width` wide (hud_view_card_text).
static void split_message(HudCard* card, const char* text, float width)
{
    copy_text(card->title, sizeof(card->title), text);
    card->before[0] = '\0';
    float room = line_room(width);
    if (text_width(card->title) <= room)
    {
        return;
    }
    size_t cut = words_that_fit(card->title, room);
    if (cut == 0)
    {
        return;   // one long word: clipped on the title line
    }
    // Two lines: the rest goes on the second. Longer: the title keeps two (it wraps), the rest is the third.
    const char* rest = card->title + cut + 1;
    if (text_width(rest) > room)
    {
        size_t second = words_that_fit(rest, room);
        cut += second > 0 ? 1 + second : 0;
    }
    // (At the whole width it stays too long: hud_view_card_fits tells the tests.)
    rest = card->title + cut + 1;
    if (width < HUD_VIEW_CARD_WIDTH && text_width(rest) > room)
    {
        cut_text(card->before, sizeof(card->before), rest, room);
    }
    else
    {
        copy_text(card->before, sizeof(card->before), rest);
    }
    card->title[cut] = '\0';
}

void hud_view_card_text(HudCard* card, const char* text)
{
    split_message(card, text, HUD_VIEW_CARD_WIDTH);
    card->message = true;
}

// `card` as a card `width` wide shows it: the widgets split a message for the
// whole width, before the area is known, so a narrower card splits it again (in `narrow`).
static const HudCard* card_at_width(const HudCard* card, float width, HudCard* narrow)
{
    if (!card->message || width >= HUD_VIEW_CARD_WIDTH)
    {
        return card;
    }
    char text[sizeof(HudCard::title) + sizeof(HudCard::before)] = {};
    std::snprintf(text, sizeof(text), "%s%s%s", card->title, card->before[0] != '\0' ? " " : "", card->before);
    *narrow = *card;
    split_message(narrow, text, width);
    return narrow;
}

uint32_t hud_view_card_title_lines(const HudCard* card, char* first, size_t first_size, char* second, size_t second_size,
                                   float width)
{
    HudCard narrow;
    TitleLines lines = {};
    split_title(card_at_width(card, width, &narrow), width, &lines);
    copy_text(first, first_size, lines.first);
    copy_text(second, second_size, lines.second);
    return lines.count;
}

float hud_view_card_height(const HudCard* card, float width)
{
    HudCard narrow;
    card = card_at_width(card, width, &narrow);
    TitleLines lines = {};
    split_title(card, width, &lines);
    uint32_t count = lines.count + (card->line[0] != '\0' ? 1u : 0u) + (has_second_line(card) ? 1u : 0u);
    return ONE_LINE_HEIGHT + SECOND_LINE * static_cast<float>(count - 1);
}

// The second line's parts, left to right, as draw_card lays them out.
static float key_width(const HudCard* card)
{
    return text_width(card->key) + 2.0f * CHIP_PADDING;
}

static bool has_ring(const HudCard* card)
{
    return card->hold && (card->key[0] != '\0' || card->before[0] != '\0');
}

// The gap after the ring: a chip's when the key comes next, a word's before words.
static float ring_gap(const HudCard* card)
{
    return card->before[0] == '\0' ? RING_GAP : WORD_GAP;
}

static float second_line_width(const HudCard* card)
{
    float width = 0.0f;
    if (has_ring(card))
    {
        width += text_width(PIXEL_FONT_UTF8_HOLD_RING) + ring_gap(card);
    }
    if (card->before[0] != '\0')
    {
        width += text_width(card->before) + WORD_GAP;
    }
    if (card->key[0] != '\0')
    {
        width += key_width(card) + WORD_GAP;
    }
    if (card->after[0] != '\0')
    {
        width += text_width(card->after);
    }
    else if (width > 0.0f)
    {
        width -= WORD_GAP;   // nothing after the last gap
    }
    return width;
}

bool hud_view_card_fits(const HudCard* card)
{
    TitleLines lines = {};
    split_title(card, HUD_VIEW_CARD_WIDTH, &lines);
    float room = line_room(HUD_VIEW_CARD_WIDTH);
    bool title = !lines.cut && text_width(lines.first) <= title_room(card, HUD_VIEW_CARD_WIDTH) && text_width(lines.second) <= room;
    return title && text_width(card->line) <= room && (card->steps > 0 || second_line_width(card) <= room);
}

// Newer cards go below older ones: a card's place counts the cards newer
// than it (later since_ms; the same since_ms: added later).
static bool newer(const HudStack* stack, uint32_t a, uint32_t b)
{
    uint64_t since_a = stack->cards[a].since_ms;
    uint64_t since_b = stack->cards[b].since_ms;
    return since_a > since_b || (since_a == since_b && a > b);
}

float hud_view_card_width(const HudArea* area)
{
    float room = area->right - 2.0f * HUD_VIEW_MARGIN;
    return room > 0.0f && room < HUD_VIEW_CARD_WIDTH ? std::floor(room) : HUD_VIEW_CARD_WIDTH;
}

HudRect hud_view_card_rect(const HudStack* stack, const HudArea* area, uint32_t index)
{
    HudRect rect = {};
    if (index >= stack->card_count)
    {
        return rect;
    }
    rect.width = hud_view_card_width(area);
    float below = 0.0f;
    for (uint32_t i = 0; i < stack->card_count; i++)
    {
        if (i != index && newer(stack, i, index))
        {
            below += hud_view_card_height(&stack->cards[i], rect.width) + HUD_VIEW_GAP;
        }
    }
    rect.height = hud_view_card_height(&stack->cards[index], rect.width);
    rect.x = area->right - HUD_VIEW_MARGIN - rect.width;
    rect.y = area->bottom - below - rect.height;
    rect.shown = rect.y >= area->top && rect.x >= 0.0f;
    return rect;
}

static const char* const FINGER_OWNER = "hud card";   // TouchFinger::owner: a finger a card took

uint32_t hud_view_finger_hold(const HudStack* stack, const HudArea* area, TouchFingers* fingers, float scale)
{
    float block = scale > 0.0f ? scale : 1.0f;
    uint32_t held = 0;
    for (int32_t f = 0; f < fingers->count; f++)
    {
        TouchFinger* finger = &fingers->fingers[f];
        float x = finger->x / block;
        float y = finger->y / block;
        uint32_t under = 0;
        for (uint32_t i = 0; i < stack->card_count && under == 0; i++)
        {
            HudRect rect = hud_view_card_rect(stack, area, i);
            bool inside = rect.shown && x >= rect.x && x < rect.x + rect.width && y >= rect.y && y < rect.y + rect.height;
            under = inside ? stack->cards[i].press_id : 0;
        }
        if (finger->began && finger->owner == nullptr && under != 0)
        {
            finger->owner = FINGER_OWNER;   // went down on the card: the card's
        }
        if (finger->owner == FINGER_OWNER && !finger->lifted && held == 0)
        {
            held = under;
        }
    }
    return held;
}

static float icon_width(const HudIconChip* chip)
{
    if (chip->label[0] == '\0')
    {
        return HUD_VIEW_ICON;
    }
    return HUD_VIEW_ICON + text_width(chip->label) + 2.0f;
}

HudRect hud_view_icon_rect(const HudStack* stack, const HudArea* area, uint32_t index)
{
    HudRect rect = {};
    if (index >= stack->icon_count)
    {
        return rect;
    }
    // Top left, left to right: never under a panel, which comes from the
    // right (Andrés, 2026-12-21: "así nunca van a chocar").
    float left = HUD_VIEW_MARGIN;
    for (uint32_t i = 0; i < index; i++)
    {
        left += icon_width(&stack->icons[i]) + HUD_VIEW_GAP;
    }
    rect.width = icon_width(&stack->icons[index]);
    rect.height = HUD_VIEW_ICON;
    rect.x = left;
    rect.y = area->top + HUD_VIEW_MARGIN;
    rect.shown = rect.x + rect.width <= area->right && rect.y + rect.height <= area->bottom;
    return rect;
}

// The icon's 7 x 7 picture at (x, y) in window pixels.
static void draw_icon_glyph(HudIcon icon, float x, float y, float block, uint32_t color)
{
    switch (icon)
    {
        case HudIcon::play:
            for (int32_t row = 0; row < 7; row++)
            {
                float width = static_cast<float>(4 - std::abs(3 - row) + 1);
                retro_ui_layer_rect(x + block, y + static_cast<float>(row) * block, width * block, block, color);
            }
            break;
        case HudIcon::pause:
            retro_ui_layer_rect(x + block, y, 2.0f * block, 7.0f * block, color);
            retro_ui_layer_rect(x + 4.0f * block, y, 2.0f * block, 7.0f * block, color);
            break;
        case HudIcon::rec:
        {
            static const int32_t WIDTHS[7] = {3, 5, 7, 7, 7, 5, 3};
            for (int32_t row = 0; row < 7; row++)
            {
                float width = static_cast<float>(WIDTHS[row]);
                retro_ui_layer_rect(x + std::floor((7.0f - width) * 0.5f) * block, y + static_cast<float>(row) * block,
                                    width * block, block, color);
            }
            break;
        }
        case HudIcon::rewind:
        case HudIcon::fast_forward:
            for (int32_t row = 0; row < 7; row++)
            {
                float width = static_cast<float>(4 - std::abs(3 - row));
                float row_y = y + static_cast<float>(row) * block;
                if (icon == HudIcon::fast_forward)
                {
                    retro_ui_layer_rect(x, row_y, width * block, block, color);
                    retro_ui_layer_rect(x + 4.0f * block, row_y, width * block, block, color);
                }
                else
                {
                    retro_ui_layer_rect(x + (3.0f - width) * block, row_y, width * block, block, color);
                    retro_ui_layer_rect(x + (7.0f - width) * block, row_y, width * block, block, color);
                }
            }
            break;
        case HudIcon::slow_motion:
            retro_ui_layer_rect(x, y, 2.0f * block, 7.0f * block, color);
            for (int32_t row = 0; row < 7; row++)
            {
                float width = static_cast<float>(4 - std::abs(3 - row));
                retro_ui_layer_rect(x + 3.0f * block, y + static_cast<float>(row) * block, width * block, block, color);
            }
            break;
        case HudIcon::gamepad:
        {
            // A pad: its D-pad and a button cut out, two grips.
            static const char* const ROWS[7] = {".......", ".#####.", "##.##.#", "#...###", "##.####", "##...##", "#.....#"};
            for (int32_t row = 0; row < 7; row++)
            {
                for (int32_t column = 0; column < 7; column++)
                {
                    if (ROWS[row][column] == '#')
                    {
                        retro_ui_layer_rect(x + static_cast<float>(column) * block, y + static_cast<float>(row) * block,
                                            block, block, color);
                    }
                }
            }
            break;
        }
        case HudIcon::no_input:
        {
            // A ring with a bar across it.
            static const char* const ROWS[7] = {"..###..", ".##..#.", "#.#...#", "#..#..#", "#...#.#", ".#..##.", "..###.."};
            for (int32_t row = 0; row < 7; row++)
            {
                for (int32_t column = 0; column < 7; column++)
                {
                    if (ROWS[row][column] == '#')
                    {
                        retro_ui_layer_rect(x + static_cast<float>(column) * block, y + static_cast<float>(row) * block,
                                            block, block, color);
                    }
                }
            }
            break;
        }
    }
}

static void draw_icons(const HudStack* stack, const HudArea* area, float block)
{
    const RetroUiPalette* palette = retro_ui_palette();
    for (uint32_t i = 0; i < stack->icon_count; i++)
    {
        HudRect rect = hud_view_icon_rect(stack, area, i);
        if (!rect.shown)
        {
            continue;
        }
        const HudIconChip* chip = &stack->icons[i];
        // REC and the NO sign aren't states of play: a dark chip, in red.
        bool red = chip->icon == HudIcon::rec || chip->icon == HudIcon::no_input;
        uint32_t face = red ? retro_ui_color_set_alpha(palette->panel_dark, CARD_ALPHA) : palette->highlight;
        uint32_t ink = red ? RED_INK : palette->text_highlight;
        float x = rect.x * block;
        float y = rect.y * block;
        retro_ui_layer_rect(x, y, rect.width * block, (rect.height - CHIP_LIP) * block, face);
        retro_ui_layer_rect(x, y + (rect.height - CHIP_LIP) * block, rect.width * block, CHIP_LIP * block,
                            retro_ui_color_darker(face));
        float inset = std::floor((HUD_VIEW_ICON - ICON_GLYPH) * 0.5f);
        draw_icon_glyph(chip->icon, x + inset * block, y + (inset - 1.0f) * block, block, ink);
        if (chip->label[0] != '\0')
        {
            retro_ui_layer_text(x + (HUD_VIEW_ICON - 1.0f) * block, y + 2.0f * block, chip->label, palette->text_highlight);
        }
    }
}

// The row of steps: boxes as tall as the key chip, a retro pixel apart,
// lit in the highlight color; a label centred in its box.
static void draw_steps(const HudCard* card, float x, float y, float width, float block, float fade)
{
    const RetroUiPalette* palette = retro_ui_palette();
    uint32_t steps = card->steps > HUD_VIEW_MAX_STEPS ? HUD_VIEW_MAX_STEPS : card->steps;
    float box = std::floor((width / block - static_cast<float>(steps - 1)) / static_cast<float>(steps));
    for (uint32_t i = 0; i < steps; i++)
    {
        bool lit = i < card->steps_lit || static_cast<int32_t>(i) == card->step_marked;
        float box_x = x + static_cast<float>(i) * (box + 1.0f) * block;
        uint32_t face = retro_ui_color_with_alpha(lit ? palette->highlight : palette->field_face, fade);
        retro_ui_layer_rect(box_x, y, box * block, (KEY - CHIP_LIP) * block, face);
        retro_ui_layer_rect(box_x, y + (KEY - CHIP_LIP) * block, box * block, CHIP_LIP * block, retro_ui_color_darker(face));
        const char* label = i < HUD_VIEW_MAX_STEP_LABELS ? card->step_labels[i] : "";
        if (label[0] != '\0')
        {
            float label_x = box_x + std::floor((box - text_width(label)) * 0.5f) * block;
            retro_ui_layer_text(label_x, y, label, retro_ui_color_with_alpha(lit ? palette->text_highlight : palette->text_disabled, fade));
        }
    }
}

static void draw_card(const HudCard* card, HudRect rect, float block, uint64_t now_ms)
{
    HudCard narrow;
    card = card_at_width(card, rect.width, &narrow);
    const RetroUiPalette* palette = retro_ui_palette();
    float in = retro_ui_ease_out(now_ms, card->since_ms, SLIDE_MS);
    float fade = card->alpha * in;
    float x = (rect.x + std::floor((1.0f - in) * SLIDE)) * block;
    float y = rect.y * block;
    float width = rect.width * block;
    float height = rect.height * block;

    retro_ui_layer_rect(x, y, width, height, retro_ui_color_with_alpha(retro_ui_color_set_alpha(palette->panel_dark, CARD_ALPHA), fade));
    retro_ui_layer_rect(x, y, EDGE * block, height, retro_ui_color_with_alpha(palette->highlight, fade));

    // The title line: chip, title, corner.
    float line_x = x + PAD_LEFT * block;
    float chip_y = y + PAD_TOP * block;
    if (card->chip[0] != '\0')
    {
        float chip_width = (text_width(card->chip) + 2.0f * CHIP_PADDING) * block;
        uint32_t face = retro_ui_color_with_alpha(palette->highlight, fade);
        retro_ui_layer_rect(line_x, chip_y, chip_width, (CHIP - CHIP_LIP) * block, face);
        retro_ui_layer_rect(line_x, chip_y + (CHIP - CHIP_LIP) * block, chip_width, CHIP_LIP * block, retro_ui_color_darker(face));
        retro_ui_layer_text(line_x + CHIP_PADDING * block, chip_y + block, card->chip,
                            retro_ui_color_with_alpha(palette->text_highlight, fade));
        line_x += chip_width + 4.0f * block;
    }
    TitleLines lines = {};
    split_title(card, rect.width, &lines);
    float corner_width = card->corner[0] != '\0' ? (text_width(card->corner) + 4.0f) * block : 0.0f;
    retro_ui_layer_clip(line_x, y, x + width - PAD_RIGHT * block - corner_width - line_x, height);
    key_text_draw(lines.first, &WORDS_KEY, line_x, chip_y + 2.0f * block, block, palette->text, fade);
    retro_ui_layer_unclip();
    // The title's wrapped rest: a line of its own, the card's full width.
    if (lines.count > 1)
    {
        float rest_x = x + PAD_LEFT * block;
        retro_ui_layer_clip(rest_x, y, width - (PAD_LEFT + PAD_RIGHT) * block, height);
        key_text_draw(lines.second, &WORDS_KEY, rest_x, chip_y + (SECOND_LINE + 1.0f) * block, block, palette->text, fade);
        retro_ui_layer_unclip();
    }
    // The second line (the action) is always the last.
    float action_y = chip_y + SECOND_LINE * static_cast<float>(lines.count) * block;
    if (card->line[0] != '\0')
    {
        float line_left = x + PAD_LEFT * block;
        retro_ui_layer_clip(line_left, y, width - (PAD_LEFT + PAD_RIGHT) * block, height);
        retro_ui_layer_text(line_left, action_y + block, card->line, retro_ui_color_with_alpha(palette->check, fade));
        retro_ui_layer_unclip();
        action_y += SECOND_LINE * block;
    }
    if (card->corner[0] != '\0')
    {
        float corner_x = x + width - PAD_RIGHT * block - text_width(card->corner) * block;
        retro_ui_layer_text(corner_x, chip_y + 2.0f * block, card->corner, retro_ui_color_with_alpha(palette->text_disabled, fade));
    }

    // The second line: (ring) before [key] after.
    if (has_second_line(card))
    {
        float second_y = action_y;
        float second_x = x + PAD_LEFT * block;
        retro_ui_layer_clip(second_x, y, width - (PAD_LEFT + PAD_RIGHT) * block, height);
        if (has_ring(card))
        {
            // Before the key (or the finger's words), as every held action's (Andrés, 2026-12-17); in the
            // accent color, at rest and filling while held: it stands out by its color, not its size.
            float fill = card->key_fill < 0.0f ? 0.0f : (card->key_fill > 1.0f ? 1.0f : card->key_fill);
            char ring[4] = {};
            pixel_font_imgui_hold_ring(fill, ring);
            retro_ui_layer_text(second_x, second_y + block, ring, retro_ui_color_with_alpha(palette->check, fade));
            second_x += (text_width(ring) + ring_gap(card)) * block;
        }
        if (card->before[0] != '\0')
        {
            key_text_draw(card->before, &WORDS_KEY, second_x, second_y + block, block, palette->text, fade);
            second_x += (text_width(card->before) + WORD_GAP) * block;
        }
        if (card->key[0] != '\0')
        {
            float chip_width = key_width(card) * block;
            uint32_t face = retro_ui_color_with_alpha(palette->button_face, fade);
            retro_ui_layer_rect(second_x, second_y, chip_width, (KEY - CHIP_LIP) * block, face);
            float fill = card->key_fill < 0.0f ? 0.0f : (card->key_fill > 1.0f ? 1.0f : card->key_fill);
            // A held key: lit while held, its ring filling (the button guide's way); else the chip fills.
            float lit = card->hold ? (fill > 0.0f ? 1.0f : 0.0f) : fill;
            if (lit > 0.0f)
            {
                retro_ui_layer_rect(second_x, second_y, std::floor(chip_width * lit), (KEY - CHIP_LIP) * block,
                                    retro_ui_color_with_alpha(palette->highlight, fade));
            }
            retro_ui_layer_rect(second_x, second_y + (KEY - CHIP_LIP) * block, chip_width, CHIP_LIP * block,
                                retro_ui_color_darker(face));
            retro_ui_layer_text(second_x + CHIP_PADDING * block, second_y, card->key,
                                retro_ui_color_with_alpha(card->hold && lit > 0.0f ? palette->text_highlight : palette->button_text, fade));
            second_x += chip_width + WORD_GAP * block;
        }
        if (card->after[0] != '\0')
        {
            retro_ui_layer_text(second_x, second_y + block, card->after, retro_ui_color_with_alpha(palette->text, fade));
        }
        retro_ui_layer_unclip();
    }

    if (card->steps > 0)
    {
        draw_steps(card, x + PAD_LEFT * block, action_y, width - (PAD_LEFT + PAD_RIGHT) * block, block,
                   fade);
    }

    if (card->bar >= 0.0f)
    {
        float bar = card->bar > 1.0f ? 1.0f : card->bar;
        float bar_y = y + height - BAR * block;
        float bar_width = width - EDGE * block;
        retro_ui_layer_rect(x + EDGE * block, bar_y, bar_width, BAR * block, retro_ui_color_with_alpha(palette->field_face, fade));
        retro_ui_layer_rect(x + EDGE * block, bar_y, std::floor(bar_width * bar), BAR * block,
                            retro_ui_color_with_alpha(palette->highlight, fade));
    }
}

void hud_view_draw(const HudStack* stack, const HudArea* area, ImFont* pixel_font, int32_t scale, uint64_t now_ms,
                   bool front)
{
    if (stack->card_count == 0 && stack->icon_count == 0)
    {
        return;
    }
    float block = static_cast<float>(scale > 0 ? scale : 1);
    retro_ui_begin_layer("##hud", pixel_font, scale, front);
    draw_icons(stack, area, block);
    for (uint32_t i = 0; i < stack->card_count; i++)
    {
        HudRect rect = hud_view_card_rect(stack, area, i);
        if (rect.shown)
        {
            draw_card(&stack->cards[i], rect, block, now_ms);
        }
    }
    retro_ui_end_layer();
}
