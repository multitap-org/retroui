#include "hd_font_imgui.h"

#include <cmath>
#include <cstdio>
#include <cstring>

#include <SDL3/SDL.h>

#include "imgui.h"
#include "imgui_internal.h"   // ImFontLoader and the atlas packing functions a loader needs

#include "hd_glyph_shape.h"
#include "hd_glyphs.h"
#include "pixel_font.h"
#include "pixel_font_imgui.h"

// Same whole-pixel block the pixel font uses for a font size.
static int32_t block_size(float font_size)
{
    int32_t size = static_cast<int32_t>(font_size / PIXEL_FONT_IMGUI_UNIT);
    return size < 1 ? 1 : size;
}

// ImGui reserves glyph index 0 for "not found", so index = code point + 1.
static int loader_glyph_index(ImFontAtlas* atlas, ImFontConfig* src, ImWchar codepoint)
{
    (void)atlas;
    (void)src;
    uint8_t rows[PIXEL_FONT_CELL_HEIGHT] = {};
    // pixel_font_glyph_rows() maps lowercase to capitals itself.
    bool found = pixel_font_glyph_rows(static_cast<uint32_t>(codepoint), rows);
    return found ? static_cast<int>(codepoint) + 1 : 0;
}

static bool loader_src_init(ImFontAtlas* atlas, ImFontConfig* src)
{
    (void)atlas;
    (void)src;
    return hd_glyphs_init();   // nothing to load: the glyphs are compiled in
}

// The pixel font's line: the 8-pixel cell (7 above the baseline, 1 below).
static bool loader_baked_init(ImFontAtlas* atlas, ImFontConfig* src, ImFontBaked* baked, void* loader_data)
{
    (void)atlas;
    (void)loader_data;
    if (!src->MergeMode)
    {
        float block = static_cast<float>(block_size(baked->Size));
        baked->Ascent = block * static_cast<float>(PIXEL_FONT_CELL_HEIGHT - 1);
        baked->Descent = -block;
    }
    return true;
}

static bool loader_load_glyph(ImFontAtlas* atlas, ImFontConfig* src, ImFontBaked* baked, void* loader_data,
                              int glyph_index, ImFontGlyph* out_glyph, float* out_advance_x)
{
    (void)loader_data;
    int32_t block = block_size(baked->Size);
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
    pixel_font_glyph_rows(codepoint, rows);
    bool any_pixel = false;
    for (int32_t y = 0; y < PIXEL_FONT_CELL_HEIGHT; y++)
    {
        any_pixel = any_pixel || rows[y] != 0;
    }
    if (!any_pixel)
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
    static ImFontLoader loader;   // always filled the same: ImGui keeps its address while the font lives
    loader.Name = "piccolo HD font";
    loader.FontSrcInit = loader_src_init;
    loader.FontSrcGetGlyphIndexFromCodepoint = loader_glyph_index;
    loader.FontBakedInit = loader_baked_init;
    loader.FontBakedLoadGlyph = loader_load_glyph;

    ImFontConfig config;
    config.FontLoader = &loader;
    config.SizePixels = PIXEL_FONT_IMGUI_UNIT;
    config.PixelSnapH = true;
    std::snprintf(config.Name, sizeof(config.Name), "%s", "piccolo HD font");

    ImFont* font = ImGui::GetIO().Fonts->AddFont(&config);
    if (font == nullptr)
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Could not add the HD font to ImGui: the pixel font stays");
    }
    return font;
}
