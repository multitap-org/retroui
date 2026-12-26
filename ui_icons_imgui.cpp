#include "ui_icons_imgui.h"

#include <cmath>
#include <cstdio>

#include <SDL3/SDL.h>

#include "imgui.h"
#include "imgui_internal.h"   // ImFontLoader and the atlas packing functions a loader needs

#include "retro_ui.h"

// The icons' code points in their font: two for each, its pixels and its
// smooth one. Past the ones ImGui gives a meaning to (space, tab, "...").
constexpr uint32_t FIRST_CODEPOINT = 0x100;

static uint32_t icon_codepoint(UiIcon icon, bool smooth)
{
    return FIRST_CODEPOINT + static_cast<uint32_t>(icon) * 2u + (smooth ? 1u : 0u);
}

// The code point itself (0 is ImGui's "not found").
static int loader_glyph_index(ImFontAtlas* atlas, ImFontConfig* src, ImWchar codepoint)
{
    (void)atlas;
    (void)src;
    uint32_t code = static_cast<uint32_t>(codepoint);
    bool found = code >= FIRST_CODEPOINT + 2u && code < FIRST_CODEPOINT + UI_ICON_COUNT * 2u;   // (not `none`)
    return found ? static_cast<int>(code) : 0;
}

static bool loader_load_glyph(ImFontAtlas* atlas, ImFontConfig* src, ImFontBaked* baked, void* loader_data,
                              int glyph_index, ImFontGlyph* out_glyph, float* out_advance_x)
{
    (void)loader_data;
    if (out_advance_x != nullptr)
    {
        *out_advance_x = baked->Size;
        return true;
    }
    out_glyph->AdvanceX = baked->Size;

    // Drawn at the size it takes on screen, as the HD font's letters.
    float density = src->RasterizerDensity * baked->RasterizerDensity;
    int side = static_cast<int>(std::lround(baked->Size * (density > 0.0f ? density : 1.0f)));
    ImFontAtlasRectId pack_id = ImFontAtlasPackAddRect(atlas, side, side);
    if (pack_id == ImFontAtlasRectId_Invalid)
    {
        return false;
    }
    ImTextureRect* rect = ImFontAtlasPackGetRect(atlas, pack_id);
    ImVector<unsigned char>* pixels = &atlas->Builder->TempBuffer;
    pixels->resize(side * side);
    uint32_t code = static_cast<uint32_t>(glyph_index) - FIRST_CODEPOINT;
    if (!ui_icon_shape_draw(static_cast<UiIcon>(code / 2u), side, code % 2u != 0, pixels->Data))
    {
        ImFontAtlasPackDiscardRect(atlas, pack_id);
        return false;
    }
    out_glyph->X0 = 0.0f;
    out_glyph->Y0 = 0.0f;
    out_glyph->X1 = baked->Size;
    out_glyph->Y1 = baked->Size;
    out_glyph->Visible = true;
    out_glyph->PackId = pack_id;
    ImFontAtlasBakedSetFontGlyphBitmap(atlas, baked, src, out_glyph, rect, pixels->Data, ImTextureFormat_Alpha8, side);
    return true;
}

void ui_icons_imgui_add()
{
    static ImFontLoader loader;   // always filled the same: ImGui keeps its address while the font lives
    loader.Name = "piccolo icons";
    loader.FontSrcGetGlyphIndexFromCodepoint = loader_glyph_index;
    loader.FontBakedLoadGlyph = loader_load_glyph;

    ImFontConfig config;
    config.FontLoader = &loader;
    config.SizePixels = 32.0f;   // (only a reference: each is drawn at its own)
    std::snprintf(config.Name, sizeof(config.Name), "%s", "piccolo icons");
    if (ImGui::GetIO().Fonts->AddFont(&config) == nullptr)
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Could not add the icons to ImGui: they won't show");
    }
}

// Found in the atlas, not kept: it goes with ImGui's context. nullptr: never added.
static ImFont* icons_font()
{
    ImFontAtlas* atlas = ImGui::GetIO().Fonts;
    for (int i = 0; i < atlas->Fonts.Size; i++)
    {
        ImFont* font = atlas->Fonts[i];
        const ImFontLoader* loader = font->Sources.Size > 0 ? font->Sources[0]->FontLoader : nullptr;
        if (loader != nullptr && loader->FontBakedLoadGlyph == loader_load_glyph)
        {
            return font;
        }
    }
    return nullptr;
}

void ui_icon_draw(UiIcon icon, float x, float y, float side, uint32_t argb)
{
    side = std::round(side);
    ImFont* font = icon != UiIcon::none && side >= 1.0f ? icons_font() : nullptr;
    if (font == nullptr)
    {
        return;
    }
    ImFontBaked* baked = font->GetFontBaked(side, ImGui::GetFontBaked()->RasterizerDensity);   // the screen's density, as the text has it
    const ImFontGlyph* glyph = baked != nullptr ? baked->FindGlyph(static_cast<ImWchar>(icon_codepoint(icon, retro_ui_hd_font_active()))) : nullptr;
    if (glyph == nullptr || !glyph->Visible)
    {
        return;
    }
    // Its corners go round the other way than a letter's: that's how the text shadows
    // (retro_ui_frame_end.cpp) leave the icons out. Nothing culls by it.
    float left = std::floor(x);
    float top = std::floor(y);
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    draw_list->PrimReserve(6, 4);
    draw_list->PrimQuadUV(ImVec2(left, top), ImVec2(left, top + side), ImVec2(left + side, top + side), ImVec2(left + side, top),
                          ImVec2(glyph->U0, glyph->V0), ImVec2(glyph->U0, glyph->V1), ImVec2(glyph->U1, glyph->V1),
                          ImVec2(glyph->U1, glyph->V0), retro_ui_color_imgui(argb));
}

// The user's picture, a rectangle for each run of pixels.
static void draw_rows(const uint32_t* rows, float x, float y, float side, uint32_t argb)
{
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImU32 color = retro_ui_color_imgui(argb);
    float pixel = side / static_cast<float>(UI_ICON_PICTURE_SIDE);
    uint32_t row = 0;
    while (row < UI_ICON_PICTURE_SIDE)
    {
        // Equal rows together: a 16 x 16 picture is doubled.
        uint32_t end = row + 1;
        while (end < UI_ICON_PICTURE_SIDE && rows[end] == rows[row])
        {
            end++;
        }
        float top = std::floor(y + static_cast<float>(row) * pixel);
        float bottom = std::floor(y + static_cast<float>(end) * pixel);
        uint32_t column = 0;
        while (column < UI_ICON_PICTURE_SIDE)
        {
            uint32_t first = column;
            while (column < UI_ICON_PICTURE_SIDE && (rows[row] & (0x80000000u >> column)) != 0)
            {
                column++;
            }
            if (column > first)
            {
                draw_list->AddRectFilled(ImVec2(std::floor(x + static_cast<float>(first) * pixel), top),
                                         ImVec2(std::floor(x + static_cast<float>(column) * pixel), bottom), color);
            }
            column++;
        }
        row = end;
    }
}

void ui_icon_picture_draw(const UiIconPicture* picture, float x, float y, float side, uint32_t argb)
{
    if (picture->icon != UiIcon::none)
    {
        ui_icon_draw(picture->icon, x, y, side, argb);
    }
    else
    {
        draw_rows(picture->rows, x, y, side, argb);
    }
}
