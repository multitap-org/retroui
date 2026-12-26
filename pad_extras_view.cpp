#include "pad_extras_view.h"

#include <cmath>

#include "imgui.h"

#include "pad_layout.h"
#include "retro_ui.h"
#include "ui_icons_imgui.h"

constexpr float GLYPH_SIDE = 16.0f;      // a menu's, in retro pixels
constexpr float GLYPH_SHARE = 0.73f;     // of a button's side, at most (16 of 22: as the squares')
constexpr float EMPTY_FILL = 0.35f;
constexpr float MENU_FILL = 0.85f;   // an open menu is read over the game whatever the pad's opacity

void pad_glyph_draw(const TouchUi* ui, const PadGlyph* glyph, float x, float y, float side, uint32_t argb)
{
    float scale = static_cast<float>(ui->scale);
    ui_icon_picture_draw(&glyph->picture, std::floor(x * scale), std::floor(y * scale), side * scale, argb);
}

static void centered_text(const TouchUi* ui, const PadExtraRect* rect, float y, const char* text, uint32_t argb)
{
    float wide = touch_ui_text_width(ui, text, TouchText::smaller);
    touch_ui_text(ui, std::floor(rect->x + (rect->width - wide) * 0.5f), y, text, argb, TouchText::smaller);
}

// A glyph's side on a button `width` wide (Andrés, 2026-12-26: it shrinks and
// grows with its button), by steps an icon's pixels, or a 16 x 16 picture's,
// always fit whole (ui_icon_pixel).
static float glyph_side(const TouchUi* ui, float width)
{
    float scale = static_cast<float>(ui->scale);
    float pixel = std::floor(width * GLYPH_SHARE * scale / GLYPH_SIDE);
    return pixel >= 1.0f ? pixel * GLYPH_SIDE / scale : width * GLYPH_SHARE;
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
    const PadGlyph* glyph = pad_glyphs_find(glyphs, face->glyph.c_str());
    float line = touch_ui_text_height(ui, TouchText::smaller);
    if (glyph == nullptr)
    {
        float y = std::floor(rect->y + (rect->height - line) * 0.5f);
        if (touch_ui_text_width(ui, face->label.c_str(), TouchText::smaller) <= rect->width)
        {
            centered_text(ui, rect, y, face->label.c_str(), color);
        }
        else
        {
            touch_ui_text_fit(ui, rect->x + 1.0f, y, rect->width - 2.0f, face->label.c_str(), color, TouchText::smaller);
        }
        return;
    }
    float side = glyph_side(ui, rect->width);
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

// A menu's entry on its face: the glyph, or the label where there is none.
static void draw_entry(const TouchUi* ui, const PadExtraRect* rect, const PadExtraFace* face, const PadGlyphs* glyphs, uint32_t color)
{
    const PadGlyph* glyph = pad_glyphs_find(glyphs, face->glyph.c_str());
    if (glyph != nullptr)
    {
        pad_glyph_draw(ui, glyph, rect->x + (rect->width - GLYPH_SIDE) * 0.5f, rect->y + (rect->height - GLYPH_SIDE) * 0.5f, GLYPH_SIDE, color);
        return;
    }
    float line = touch_ui_text_height(ui, TouchText::smaller);
    touch_ui_text_fit(ui, rect->x + 1.0f, std::floor(rect->y + (rect->height - line) * 0.5f), rect->width - 2.0f, face->label.c_str(),
                      color, TouchText::smaller);
}

static void draw_linear(const TouchUi* ui, const PadExtra* extra, const PadExtraFaces* faces, const PadGlyphs* glyphs,
                        int32_t picked, float width, float height)
{
    const RetroUiPalette* palette = &ui->palette;
    float line = touch_ui_text_height(ui, TouchText::smaller);
    for (size_t e = 0; e < extra->entries.size() && e < faces->entries.size(); e++)
    {
        PadExtraRect rect = pad_extra_entry_rect(extra, e, width, height);
        const PadExtraFace* face = &faces->entries[e];
        const PadGlyph* glyph = pad_glyphs_find(glyphs, face->glyph.c_str());
        bool lit = static_cast<int32_t>(e) == picked || face->on;
        uint32_t color = lit ? palette->text_highlight : palette->text;
        touch_ui_face(ui, rect.x, rect.y, rect.width, rect.height,
                      lit ? palette->highlight : retro_ui_color_with_alpha(palette->panel_face, MENU_FILL));
        if (glyph != nullptr)
        {
            pad_glyph_draw(ui, glyph, rect.x + 2.0f, rect.y, GLYPH_SIDE, color);
        }
        touch_ui_text_fit(ui, rect.x + GLYPH_SIDE + 6.0f, std::floor(rect.y + (rect.height - line) * 0.5f),
                          rect.width - GLYPH_SIDE - 8.0f, face->label.c_str(), color, TouchText::smaller);
    }
}

// A sector of the hexagon, a line of retro pixels at a time.
static void draw_sector(const TouchUi* ui, const PadExtraHexagon* hexagon, size_t sector, uint32_t argb)
{
    for (float y = -hexagon->outer; y < hexagon->outer; y += 1.0f)
    {
        float left = 0.0f;
        float right = 0.0f;
        if (!pad_extra_sector_line(hexagon, sector, y + 0.5f, &left, &right))
        {
            continue;
        }
        left = std::round(left);
        right = std::round(right);
        if (right > left)
        {
            touch_ui_rect(ui, hexagon->x + left, hexagon->y + y, right - left, 1.0f, argb);
        }
    }
}

// The same sector of a circle, with soft edges (SMOOTH; Andrés, 2026-12-26):
// an arc as thick as the sector is deep.
static void draw_smooth_sector(const TouchUi* ui, const PadExtraHexagon* hexagon, size_t sector, uint32_t argb)
{
    constexpr float TURN = 6.2831853f;
    float scale = static_cast<float>(ui->scale);
    float middle = (hexagon->inner + hexagon->outer) * 0.5f;
    float each = TURN / static_cast<float>(PAD_EXTRA_RING_MAX);
    float way = each * static_cast<float>(sector) - TURN * 0.25f;   // up for the first one, then clockwise
    float half = each * 0.5f - 1.0f / middle;                       // (a retro pixel less: the gap between two)
    ImDrawList* list = ImGui::GetWindowDrawList();
    list->PathArcTo(ImVec2(hexagon->x * scale, hexagon->y * scale), middle * scale, way - half, way + half);
    list->PathStroke(retro_ui_color_imgui(argb), (hexagon->outer - hexagon->inner) * scale);
}

// The sectors with no entry are fainter. `smooth`: a circle, not a hexagon.
static void draw_radial(const TouchUi* ui, const PadExtra* extra, const PadExtraFaces* faces, const PadGlyphs* glyphs,
                        int32_t picked, bool smooth, float width, float height)
{
    const RetroUiPalette* palette = &ui->palette;
    PadExtraHexagon hexagon = pad_extra_hexagon(extra, width, height);
    size_t count = extra->entries.size() < faces->entries.size() ? extra->entries.size() : faces->entries.size();
    for (size_t s = 0; s < PAD_EXTRA_RING_MAX; s++)
    {
        bool lit = static_cast<int32_t>(s) == picked || (s < count && faces->entries[s].on);
        uint32_t face = lit ? palette->highlight : retro_ui_color_with_alpha(palette->panel_face, s < count ? MENU_FILL : EMPTY_FILL);
        if (smooth)
        {
            draw_smooth_sector(ui, &hexagon, s, face);
        }
        else
        {
            draw_sector(ui, &hexagon, s, face);
        }
        if (s < count)
        {
            PadExtraRect rect = pad_extra_entry_rect(extra, s, width, height);
            draw_entry(ui, &rect, &faces->entries[s], glyphs, lit ? palette->text_highlight : palette->text);
        }
    }
    if (picked < 0 || static_cast<size_t>(picked) >= count)
    {
        return;
    }
    // Its entries are glyphs: the lit one's name goes over it (under it without room).
    const char* name = faces->entries[static_cast<size_t>(picked)].label.c_str();
    float line = touch_ui_text_height(ui, TouchText::normal);
    float wide = touch_ui_text_width(ui, name, TouchText::normal) + 8.0f;
    float x = std::floor(std::fmax(0.0f, std::fmin(hexagon.x - wide * 0.5f, width - wide)));
    float y = hexagon.y - hexagon.outer - line - 8.0f;
    if (y < 0.0f)
    {
        y = std::fmin(hexagon.y + hexagon.outer + 4.0f, height - line - 4.0f);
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
        const PadExtra* extra = &extras->extras[i];
        if (play->plays[i].held && extra->shape == PadExtraShape::ring)
        {
            draw_radial(ui, extra, &(*faces)[i], glyphs, play->plays[i].entry, look != nullptr && look->smooth, width, height);
        }
        else if (play->plays[i].held && extra->shape == PadExtraShape::list)
        {
            draw_linear(ui, extra, &(*faces)[i], glyphs, play->plays[i].entry, width, height);
        }
    }
}
