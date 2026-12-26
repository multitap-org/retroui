#include "pad_extras_view.h"

#include <cmath>

#include "pad_layout.h"
#include "retro_ui.h"

constexpr float GLYPH_SIDE = 16.0f;
constexpr float MENU_FILL = 0.85f;   // an open menu is read over the game whatever the pad's opacity

void pad_glyph_draw(const TouchUi* ui, const PadGlyph* glyph, float x, float y, float side, uint32_t argb)
{
    float pixel = side / static_cast<float>(PAD_GLYPH_SIDE);
    uint32_t row = 0;
    while (row < PAD_GLYPH_SIDE)
    {
        // Equal rows together: the shipped glyphs are 16 x 16 doubled.
        uint32_t end = row + 1;
        while (end < PAD_GLYPH_SIDE && glyph->rows[end] == glyph->rows[row])
        {
            end++;
        }
        uint32_t column = 0;
        while (column < PAD_GLYPH_SIDE)
        {
            uint32_t first = column;
            while (column < PAD_GLYPH_SIDE && (glyph->rows[row] & (0x80000000u >> column)) != 0)
            {
                column++;
            }
            if (column > first)
            {
                touch_ui_rect(ui, x + static_cast<float>(first) * pixel, y + static_cast<float>(row) * pixel,
                              static_cast<float>(column - first) * pixel, static_cast<float>(end - row) * pixel, argb);
            }
            column++;
        }
        row = end;
    }
}

static void centered_text(const TouchUi* ui, const PadExtraRect* rect, float y, const char* text, uint32_t argb)
{
    float wide = touch_ui_text_width(ui, text, TouchText::smaller);
    touch_ui_text(ui, std::floor(rect->x + (rect->width - wide) * 0.5f), y, text, argb, TouchText::smaller);
}

// A button's face: its glyph with the label under it when both fit, else the one there is.
static void draw_button(const TouchUi* ui, const PadExtraRect* rect, const PadExtraFace* face, const PadGlyphs* glyphs,
                        bool held, float rounding, const PadLook* look)
{
    PadPart part = {"##extra", "", 0.0f, 0.0f, 0.0f, 0.0f, PadPartKind::action, TouchText::normal, PadGroup::center};
    // The part's look, with the corners of its own.
    float roundings[PAD_GROUP_COUNT] = {};
    roundings[static_cast<int32_t>(part.group)] = rounding;
    PadLook own;
    if (look != nullptr)
    {
        own = *look;
        own.rounding = roundings;
    }
    pad_part_draw_open(ui, &part, rect->x, rect->y, rect->width, rect->height, 1.0f, held, true, 0.0f, 0.0f,
                       look != nullptr ? &own : nullptr,
                       PadSide::none);
    uint32_t color = retro_ui_color_with_alpha(ui->palette.pad_center_text, held || look == nullptr ? 1.0f : look->labels);
    const PadGlyph* glyph = pad_glyphs_find(glyphs, face->glyph);
    float line = touch_ui_text_height(ui, TouchText::smaller);
    if (glyph == nullptr)
    {
        centered_text(ui, rect, std::floor(rect->y + (rect->height - line) * 0.5f), face->label.c_str(), color);
        return;
    }
    float side = rect->width >= 2.0f * GLYPH_SIDE + 4.0f ? 2.0f * GLYPH_SIDE : GLYPH_SIDE;
    bool both = !face->label.empty() && rect->height >= side + line + 2.0f &&
                touch_ui_text_width(ui, face->label.c_str(), TouchText::smaller) <= rect->width - 2.0f;
    float tall = both ? side + line : side;
    float y = std::floor(rect->y + (rect->height - tall) * 0.5f);
    pad_glyph_draw(ui, glyph, std::floor(rect->x + (rect->width - side) * 0.5f), y, side, color);
    if (both)
    {
        centered_text(ui, rect, y + side, face->label.c_str(), color);
    }
}

static void draw_menu(const TouchUi* ui, const PadExtra* extra, const PadExtraFaces* faces, const PadGlyphs* glyphs,
                      int32_t picked, float width, float height)
{
    const RetroUiPalette* palette = &ui->palette;
    for (size_t e = 0; e < extra->entries.size() && e < faces->entries.size(); e++)
    {
        PadExtraRect rect = pad_extra_entry_rect(extra, e, width, height);
        const PadExtraFace* face = &faces->entries[e];
        const PadGlyph* glyph = pad_glyphs_find(glyphs, face->glyph);
        bool lit = static_cast<int32_t>(e) == picked;
        uint32_t color = lit ? palette->text_highlight : palette->text;
        touch_ui_face(ui, rect.x, rect.y, rect.width, rect.height,
                      lit ? palette->highlight : retro_ui_color_with_alpha(palette->panel_face, MENU_FILL));
        float line = touch_ui_text_height(ui, TouchText::smaller);
        if (extra->shape == PadExtraShape::list)
        {
            if (glyph != nullptr)
            {
                pad_glyph_draw(ui, glyph, rect.x + 2.0f, rect.y, GLYPH_SIDE, color);
            }
            touch_ui_text_fit(ui, rect.x + GLYPH_SIDE + 6.0f, std::floor(rect.y + (rect.height - line) * 0.5f),
                              rect.width - GLYPH_SIDE - 8.0f, face->label.c_str(), color, TouchText::smaller);
        }
        else if (glyph != nullptr)
        {
            pad_glyph_draw(ui, glyph, rect.x + (rect.width - GLYPH_SIDE) * 0.5f, rect.y + (rect.height - GLYPH_SIDE) * 0.5f,
                           GLYPH_SIDE, color);
        }
        else
        {
            touch_ui_text_fit(ui, rect.x + 1.0f, std::floor(rect.y + (rect.height - line) * 0.5f), rect.width - 2.0f,
                              face->label.c_str(), color, TouchText::smaller);
        }
    }
    // A ring's entries are glyphs: the lit one's name goes over the ring (under it without room).
    if (extra->shape != PadExtraShape::ring || picked < 0 || static_cast<size_t>(picked) >= faces->entries.size())
    {
        return;
    }
    PadExtraRect top = pad_extra_entry_rect(extra, 0, width, height);
    const char* name = faces->entries[static_cast<size_t>(picked)].label.c_str();
    float line = touch_ui_text_height(ui, TouchText::normal);
    float wide = touch_ui_text_width(ui, name, TouchText::normal) + 8.0f;
    float x = std::floor(std::fmax(0.0f, std::fmin(top.x + (top.width - wide) * 0.5f, width - wide)));
    float y = top.y - line - 8.0f;
    if (y < 0.0f)
    {
        float lowest = 0.0f;
        for (size_t e = 0; e < extra->entries.size(); e++)
        {
            PadExtraRect rect = pad_extra_entry_rect(extra, e, width, height);
            lowest = std::fmax(lowest, rect.y + rect.height);
        }
        y = std::fmin(lowest + 4.0f, height - line - 4.0f);
    }
    touch_ui_face(ui, x, y, wide, line + 4.0f, palette->panel_face);
    touch_ui_text(ui, x + 4.0f, y + 2.0f, name, palette->text_highlight, TouchText::normal);
}

void pad_extras_draw(const TouchUi* ui, const PadExtras* extras, const std::vector<PadExtraFaces>* faces,
                     const PadGlyphs* glyphs, const PadExtrasPlay* play, const PadLook* look)
{
    float width = touch_ui_width(ui);
    float height = touch_ui_height(ui);
    size_t count = extras->extras.size() < faces->size() ? extras->extras.size() : faces->size();
    for (size_t i = 0; i < count; i++)
    {
        const PadExtra* extra = &extras->extras[i];
        PadExtraRect rect = pad_extra_rect(extra, width, height);
        bool held = play != nullptr && i < PAD_EXTRAS_MAX && play->plays[i].held;
        draw_button(ui, &rect, &(*faces)[i].button, glyphs, held, extra->rounding, look);
    }
    // The open menus over every button.
    for (size_t i = 0; play != nullptr && i < count && i < PAD_EXTRAS_MAX; i++)
    {
        if (play->plays[i].held && pad_extra_is_menu(&extras->extras[i]))
        {
            draw_menu(ui, &extras->extras[i], &(*faces)[i], glyphs, play->plays[i].entry, width, height);
        }
    }
}
