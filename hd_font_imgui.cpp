#include "hd_font_imgui.h"

#include <cmath>
#include <cstring>

#include <SDL3/SDL.h>

#include "imgui.h"
#include "imgui_internal.h"   // the atlas packing functions a loader needs

#include "font_imgui_internal.h"
#include "hd_glyph_shape.h"
#include "hd_glyphs.h"
#include "pixel_font.h"
#include "pixel_font_imgui.h"

static bool loader_src_init(ImFontAtlas* atlas, ImFontConfig* src)
{
    (void)atlas;
    (void)src;
    return hd_glyphs_init();   // nothing to load: the glyphs are compiled in
}

static bool loader_load_glyph(ImFontAtlas* atlas, ImFontConfig* src, ImFontBaked* baked, void* loader_data,
                              int glyph_index, ImFontGlyph* out_glyph, float* out_advance_x)
{
    (void)loader_data;
    int32_t block = font_imgui_block(baked->Size);
    uint32_t codepoint = static_cast<uint32_t>(glyph_index - 1);
    float advance = static_cast<float>(pixel_font_advance(codepoint) * block);

    // "Advance only" requests (ImGui measuring text) need no bitmap.
    if (out_advance_x != nullptr)
    {
        *out_advance_x = advance;
        return true;
    }
    out_glyph->AdvanceX = advance;

    uint8_t rows[PIXEL_FONT_CELL_HEIGHT] = {};
    if (font_imgui_glyph_blank(codepoint, rows))
    {
        return true;   // space: advance only, nothing to draw
    }

    // The bitmap is drawn at the size it takes on screen: the block times the
    // display's pixel density (ImGui bakes a font per density, e.g. 2 on a
    // HiDPI screen, 1.25 with fractional scaling). Drawn at the block alone
    // it would be magnified by the renderer's linear sampling, which blurs it.
    float density = src->RasterizerDensity * baked->RasterizerDensity;
    if (density <= 0.0f)
    {
        density = 1.0f;
    }
    float raster_block = static_cast<float>(block) * density;
    int width = static_cast<int>(std::lround(static_cast<float>(pixel_font_glyph_width(codepoint)) * raster_block));
    int height = static_cast<int>(std::lround(static_cast<float>(PIXEL_FONT_CELL_HEIGHT) * raster_block));
    ImFontAtlasRectId pack_id = ImFontAtlasPackAddRect(atlas, width, height);
    if (pack_id == ImFontAtlasRectId_Invalid)
    {
        return false;
    }
    ImTextureRect* rect = ImFontAtlasPackGetRect(atlas, pack_id);

    ImVector<unsigned char>* pixels = &atlas->Builder->TempBuffer;
    pixels->resize(width * height);
    hd_glyph_shape_draw(codepoint, raster_block, width, height, pixels->Data);

    // Glyph quad relative to the text position: the whole cell, from the
    // line's top, in the UI's units (the bitmap's pixels / density).
    out_glyph->X0 = 0.0f;
    out_glyph->Y0 = 0.0f;
    out_glyph->X1 = static_cast<float>(pixel_font_glyph_width(codepoint) * block);
    out_glyph->Y1 = static_cast<float>(PIXEL_FONT_CELL_HEIGHT * block);
    out_glyph->Visible = true;
    out_glyph->PackId = pack_id;
    ImFontAtlasBakedSetFontGlyphBitmap(atlas, baked, src, out_glyph, rect, pixels->Data, ImTextureFormat_Alpha8, width);
    return true;
}

ImFont* hd_font_imgui_add()
{
    static ImFontLoader loader;   // always filled the same
    loader.FontSrcInit = loader_src_init;
    loader.FontBakedLoadGlyph = loader_load_glyph;
    ImFontConfig config;
    font_imgui_config(&config, &loader, "piccolo HD font");

    ImFont* font = ImGui::GetIO().Fonts->AddFont(&config);
    if (font == nullptr)
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Could not add the HD font to ImGui: the pixel font stays");
    }
    return font;
}
