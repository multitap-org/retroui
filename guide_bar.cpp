// The button guide's line (guide_bar.h). Moved from piccolo's
// widgets/button_guide_bar.cpp (2026-12-17), which now fills it.

#include "guide_bar.h"

#include <cmath>
#include <cstdio>
#include <cstring>

#include "key_text.h"
#include "pixel_font.h"
#include "pixel_font_imgui.h"   // the hold ring
#include "retro_ui.h"
#include "side_panel.h"   // SIDE_PANEL_GUIDE: the line's height everywhere

// Retro pixels.
constexpr float CHIP_HEIGHT = 11.0f;
constexpr float CHIP_PADDING = 3.0f;
constexpr float CHIP_LIP = 1.0f;
constexpr float KEY_GAP = 2.0f;     // between two keys of one item, and before its word
constexpr float ITEM_GAP = 7.0f;    // between items
constexpr float SIDE_GAP = 5.0f;    // inside the line's ends
constexpr float GLYPH_WIDTH = 9.0f;
constexpr uint32_t LINE_ALPHA = 0xD8000000u;

// The mouse, 9 x 11 retro pixels: '#' its outline, 'l' / 'w' / 'r' its left
// button, wheel and right button (lit when the glyph is theirs).
static const char* const MOUSE_SHAPE[] = {
    "..#####..",
    ".#ll#rr#.",
    "#llwwwrr#",
    "#llwwwrr#",
    "#llwwwrr#",
    "#########",
    "#.......#",
    "#.......#",
    "#.......#",
    ".#.....#.",
    "..#####..",
};
constexpr int32_t MOUSE_ROWS = static_cast<int32_t>(sizeof(MOUSE_SHAPE) / sizeof(MOUSE_SHAPE[0]));

static float text_width(const char* text, float block)
{
    return retro_ui_layer_text_width(text) / block;
}

// The key's ink (its measured width less the last letter's 1-pixel gap) plus
// the padding on each side: centred exactly (a letter is 5 wide, the chip odd).
static float chip_width(const char* key, float block)
{
    return text_width(key, block) - 1.0f + 2.0f * CHIP_PADDING;
}

static float item_width(const GuideBarItem* item, float block)
{
    float width = 0.0f;
    if (item->hold)
    {
        width += text_width(PIXEL_FONT_UTF8_HOLD_RING, block) + KEY_GAP;   // the ring before its keys
    }
    if (item->glyph != GuideBarGlyph::none)
    {
        width += GLYPH_WIDTH + KEY_GAP;
    }
    for (uint32_t k = 0; k < item->key_count; k++)
    {
        width += chip_width(item->keys[k], block) + KEY_GAP;
    }
    width += text_width(item->word, block);
    return width;
}

static float line_width(const GuideBar* bar, const GuideBarItem* items, uint32_t count, float block)
{
    float width = 2.0f * SIDE_GAP;
    if (bar->tail[0] != '\0' && count > 0)
    {
        width += ITEM_GAP + text_width(bar->tail, block);
    }
    for (uint32_t i = 0; i < count; i++)
    {
        width += item_width(&items[i], block) + (i > 0 ? ITEM_GAP : 0.0f);
    }
    return width;
}

static void remove_item(GuideBarItem* items, uint32_t* count, uint32_t index)
{
    for (uint32_t i = index; i + 1 < *count; i++)
    {
        items[i] = items[i + 1];
    }
    (*count)--;
}

// What doesn't fit goes: the extra items, then from the end.
static void fit(const GuideBar* bar, GuideBarItem* items, uint32_t* count, float room, float block)
{
    while (*count > 0 && line_width(bar, items, *count, block) > room)
    {
        uint32_t index = *count - 1;
        for (uint32_t i = 0; i < *count; i++)
        {
            index = items[i].extra ? i : index;
        }
        remove_item(items, count, index);
    }
}

static void draw_mouse(GuideBarGlyph glyph, float x, float y, float block)
{
    const RetroUiPalette* palette = retro_ui_palette();
    char lit = glyph == GuideBarGlyph::mouse_left ? 'l' : glyph == GuideBarGlyph::mouse_wheel ? 'w' : 'r';
    for (int32_t row = 0; row < MOUSE_ROWS; row++)
    {
        for (int32_t column = 0; MOUSE_SHAPE[row][column] != '\0'; column++)
        {
            char part = MOUSE_SHAPE[row][column];
            if (part == '.')
            {
                continue;
            }
            uint32_t color = part == '#' ? palette->text : palette->panel_dark;
            if (part == lit)
            {
                color = palette->check;
            }
            retro_ui_layer_rect((x + static_cast<float>(column)) * block, (y + static_cast<float>(row)) * block, block, block,
                                color);
        }
    }
}

// A key's chip; a face button in the theme's color for it (r2a074).
static void draw_chip(const char* key, GuideBarFace face, bool lit, float x, float y, float width, float block)
{
    const RetroUiPalette* palette = retro_ui_palette();
    uint32_t color = face == GuideBarFace::a   ? palette->face_a
                     : face == GuideBarFace::b ? palette->face_b
                     : face == GuideBarFace::x ? palette->face_x
                     : face == GuideBarFace::y ? palette->face_y
                                               : palette->button_face;
    color = lit ? palette->highlight : color;
    uint32_t label = lit ? palette->text_highlight : (face == GuideBarFace::none ? palette->button_text : retro_ui_color_on(color));
    retro_ui_layer_lipped_face(x * block, y * block, width * block, CHIP_HEIGHT * block, CHIP_LIP * block, color,
                               retro_ui_color_darker(color));
    retro_ui_layer_text((x + CHIP_PADDING) * block, (y + 1.0f) * block, key, label);
}

// A key named in a line of text, as an item's chip.
static constexpr KeyTextChip WORDS_KEY = {CHIP_HEIGHT, CHIP_LIP, CHIP_PADDING, 2.0f * CHIP_PADDING, 0.0f};

static void draw_background(float x, float top, float width, float block)
{
    retro_ui_layer_rect(x * block, top * block, width * block, SIDE_PANEL_GUIDE * block,
                        (retro_ui_palette()->panel_dark & 0x00FFFFFFu) | LINE_ALPHA);
}

// A line of text at the right, in the items' place, a ring before it when
// `ring` is 0..1 (the pixel font's spinner frame for it: REMAP ALL's
// SKIPPING IN 3).
static void draw_text(const char* text, float ring, float right, float screen_height, float block, bool background)
{
    char glyph[4] = {};
    if (ring >= 0.0f)
    {
        float done = ring > 1.0f ? 1.0f : ring;
        uint32_t frame = static_cast<uint32_t>(done * static_cast<float>(PIXEL_FONT_SPINNER_FRAMES - 1) + 0.5f);
        glyph[0] = static_cast<char>(0xEE);
        glyph[1] = static_cast<char>(0x80);
        glyph[2] = static_cast<char>(0x80 + frame);
    }
    float ring_width = glyph[0] != '\0' ? text_width(glyph, block) + 4.0f : 0.0f;
    float top = std::floor(screen_height) - SIDE_PANEL_GUIDE;
    float width = ring_width + key_text_width(text, &WORDS_KEY) + 2.0f * SIDE_GAP;
    float x = std::floor(right - width);
    if (!background)
    {
        draw_background(x, top, width, block);
    }
    float text_y = top + std::floor((SIDE_PANEL_GUIDE - CHIP_HEIGHT) * 0.5f) + 1.0f;
    if (glyph[0] != '\0')
    {
        // The whole ring dim, the part done over it in the pad's held yellow (frame 0 alone is one pixel).
        char full[4] = {static_cast<char>(0xEE), static_cast<char>(0x80), static_cast<char>(0x80 + PIXEL_FONT_SPINNER_FRAMES - 1), 0};
        retro_ui_layer_text((x + SIDE_GAP) * block, text_y * block, full, 0x55FFDC50u);
        retro_ui_layer_text((x + SIDE_GAP) * block, text_y * block, glyph, 0xFFFFDC50u);
    }
    key_text_draw(text, &WORDS_KEY, (x + SIDE_GAP + ring_width) * block, text_y * block, block, retro_ui_palette()->text_highlight, 1.0f);
}

// One line of items, right aligned at `right`, its top at `top` (retro pixels).
// `last`: the bottom line, which ends with the tail.
static void draw_items(const GuideBar* bar, const GuideBarItem* items, uint32_t count, float right, float top, float block,
                       bool background, bool last)
{
    const RetroUiPalette* palette = retro_ui_palette();
    float width = line_width(bar, items, count, block);
    float x = std::floor(right - width);
    if (!background)
    {
        draw_background(x, top, width, block);
    }
    x += SIDE_GAP;
    float chip_y = top + std::floor((SIDE_PANEL_GUIDE - CHIP_HEIGHT) * 0.5f);
    float text_y = (chip_y + 1.0f) * block;
    for (uint32_t i = 0; i < count; i++)
    {
        const GuideBarItem* item = &items[i];
        bool lit = item->held > 0.0f;
        x += i > 0 ? ITEM_GAP : 0.0f;
        if (item->hold)
        {
            // Before the keys, the ring every held action has (Andrés, 2026-12-16: no "(HOLD)" words;
            // 2026-12-17: before, in the accent color, at rest and filling while held).
            char ring[4] = {};
            pixel_font_imgui_hold_ring(item->held, ring);
            retro_ui_layer_text(x * block, text_y, ring, palette->check);
            x += text_width(ring, block) + KEY_GAP;
        }
        if (item->glyph != GuideBarGlyph::none)
        {
            draw_mouse(item->glyph, x, chip_y, block);
            x += GLYPH_WIDTH + KEY_GAP;
        }
        for (uint32_t k = 0; k < item->key_count; k++)
        {
            float chip = chip_width(item->keys[k], block);
            draw_chip(item->keys[k], item->faces[k], lit, x, chip_y, chip, block);
            x += chip + KEY_GAP;
        }
        // White on a dark band, dark on a light one (r2a069): the band is panel_dark in every theme.
        uint32_t on_band = retro_ui_color_on(palette->panel_dark);
        retro_ui_layer_text(x * block, text_y, item->word, on_band);
        x += text_width(item->word, block);
    }
    if (last && bar->tail[0] != '\0')
    {
        retro_ui_layer_text((x + ITEM_GAP) * block, text_y, bar->tail, palette->text_disabled);
    }
}

// Upright, a line that doesn't fit takes two. Returns where the items split
// (count: one line).
static uint32_t split_items(const GuideBar* bar, const GuideBarItem* items, uint32_t count, float room, float block)
{
    if (line_width(bar, items, count, block) <= room)
    {
        return count;
    }
    for (uint32_t k = count - 1; k >= 1; k--)
    {
        if (line_width(bar, items, k, block) <= room && line_width(bar, items + k, count - k, block) <= room)
        {
            return k;
        }
    }
    return count;
}

// A note too wide for one line, upright: cut at the space nearest its middle.
static bool split_note(const char* note, char* first, char* second, size_t size)
{
    size_t length = std::strlen(note);
    size_t best = 0;
    for (size_t i = 1; i + 1 < length; i++)
    {
        bool nearer = best == 0 || (i > length / 2 ? i - length / 2 : length / 2 - i) < (best > length / 2 ? best - length / 2 : length / 2 - best);
        best = note[i] == ' ' && nearer ? i : best;
    }
    if (best == 0 || best >= size || length - best >= size)
    {
        return false;
    }
    std::memcpy(first, note, best);
    first[best] = '\0';
    std::snprintf(second, size, "%s", note + best + 1);
    return true;
}

void guide_bar_draw(const GuideBar* bar, RetroUiFont* pixel_font, int32_t scale, float left, float right,
                    float screen_height, bool row)
{
    bool strip = bar->strip && !row;
    if (!bar->shown && !strip)
    {
        retro_ui_set_guide_height(0.0f);
        return;
    }
    // At UI HELP SIZE, as the help bars (Andrés, 2026-12-21: "la barra haz que
    // use ui help size"): the measures that came in the UI's retro pixels go
    // to the help's, and the line's height goes back to the UI's.
    int32_t help_scale = retro_ui_help_scale(scale);
    float to_help = static_cast<float>(scale) / static_cast<float>(help_scale);
    left *= to_help;
    right *= to_help;
    screen_height *= to_help;
    float block = static_cast<float>(help_scale);
    retro_ui_begin_layer("##button_guide", pixel_font, help_scale, true);
    bool upright = screen_height > right;
    bool text = bar->text[0] != '\0' || bar->text_short[0] != '\0';
    GuideBarItem items[GUIDE_BAR_ITEMS_MAX];
    uint32_t count = 0;
    if (bar->shown && !text)
    {
        count = bar->count < GUIDE_BAR_ITEMS_MAX ? bar->count : GUIDE_BAR_ITEMS_MAX;
        for (uint32_t i = 0; i < count; i++)
        {
            items[i] = bar->items[i];
        }
    }
    // How many lines: two, upright, for items or a note that don't fit one.
    uint32_t split = count;
    char first[GUIDE_BAR_NOTE_MAX] = {};
    char second[GUIDE_BAR_NOTE_MAX] = {};
    bool note = count == 0 && bar->shown && !text && bar->note[0] != '\0';
    bool note_split = false;
    if (upright && note && text_width(bar->note, block) + 2.0f * SIDE_GAP > right - left)
    {
        note_split = split_note(bar->note, first, second, sizeof(first));
    }
    if (upright && count > 0)
    {
        split = split_items(bar, items, count, right - left, block);
    }
    float lines = note_split || split < count ? 2.0f : 1.0f;
    retro_ui_set_guide_height(lines * SIDE_PANEL_GUIDE / to_help);
    bool background = row || strip;
    if (strip)
    {
        // (Down to the last window pixel: the height isn't always a whole number of retro pixels.)
        float from = screen_height * block - lines * SIDE_PANEL_GUIDE * block;
        retro_ui_layer_rect(0.0f, from, right * block, lines * SIDE_PANEL_GUIDE * block, retro_ui_palette()->panel_dark | 0xFF000000u);
    }
    if (bar->shown && text)
    {
        bool fits = bar->text[0] != '\0' && key_text_width(bar->text, &WORDS_KEY) + 2.0f * SIDE_GAP <= right - left;
        const char* line = fits || bar->text_short[0] == '\0' ? bar->text : bar->text_short;
        draw_text(line, -1.0f, right, screen_height, block, background);
        retro_ui_end_layer();
        return;
    }
    if (note)
    {
        if (note_split)
        {
            draw_text(first, bar->note_ring, right, screen_height - SIDE_PANEL_GUIDE, block, background);
            draw_text(second, -1.0f, right, screen_height, block, background);
        }
        else
        {
            draw_text(bar->note, bar->note_ring, right, screen_height, block, background);
        }
        retro_ui_end_layer();
        return;
    }
    float top = std::floor(screen_height) - SIDE_PANEL_GUIDE;
    if (split < count)
    {
        draw_items(bar, items, split, right, top - SIDE_PANEL_GUIDE, block, background, false);
        draw_items(bar, items + split, count - split, right, top, block, background, true);
        retro_ui_end_layer();
        return;
    }
    fit(bar, items, &count, right - left, block);
    if (count > 0)
    {
        draw_items(bar, items, count, right, top, block, background, true);
    }
    retro_ui_end_layer();
}
