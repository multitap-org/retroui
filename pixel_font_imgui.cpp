#include "pixel_font_imgui.h"

#include <cstdio>
#include <cstring>

#include <SDL3/SDL.h>

#include "imgui.h"
#include "imgui_internal.h"   // ImFontLoader and the atlas packing functions a loader needs

#include "pixel_font.h"
#include "ui_icons_imgui.h"

// Whole-number pixel size of one font pixel for a requested font size.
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
    return true;   // nothing to load: the glyphs are compiled in
}

// Line metrics: the 8-pixel cell is the line (2 rows for accents above the
// letter, 1 below it).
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

    int width = pixel_font_glyph_width(codepoint) * block;
    int height = PIXEL_FONT_CELL_HEIGHT * block;
    ImFontAtlasRectId pack_id = ImFontAtlasPackAddRect(atlas, width, height);
    if (pack_id == ImFontAtlasRectId_Invalid)
    {
        return false;
    }
    ImTextureRect* rect = ImFontAtlasPackGetRect(atlas, pack_id);

    // One byte of coverage per pixel: 255 = on, 0 = off. No anti-aliasing on purpose.
    ImVector<unsigned char>* pixels = &atlas->Builder->TempBuffer;
    pixels->resize(width * height);
    std::memset(pixels->Data, 0, static_cast<size_t>(width * height));
    bool ring = pixel_font_is_ring(codepoint);
    for (int32_t y = 0; y < PIXEL_FONT_CELL_HEIGHT; y++)
    {
        for (int32_t x = 0; x < pixel_font_glyph_width(codepoint); x++)
        {
            // (The ring: solid or faint pixels, still whole blocks.)
            uint8_t coverage = ring ? pixel_font_ring_pixel(codepoint, x, y)
                                    : (((static_cast<uint32_t>(rows[y]) >> static_cast<uint32_t>(PIXEL_FONT_GLYPH_WIDTH - 1 - x)) & 1u) != 0 ? 255 : 0);
            if (coverage == 0)
            {
                continue;
            }
            for (int32_t by = 0; by < block; by++)
            {
                std::memset(pixels->Data + (y * block + by) * width + x * block, coverage, static_cast<size_t>(block));
            }
        }
    }

    // Glyph quad relative to the text position: the whole cell, from the line's top.
    out_glyph->X0 = 0.0f;
    out_glyph->Y0 = 0.0f;
    out_glyph->X1 = static_cast<float>(width);
    out_glyph->Y1 = static_cast<float>(height);
    out_glyph->Visible = true;
    out_glyph->PackId = pack_id;
    ImFontAtlasBakedSetFontGlyphBitmap(atlas, baked, src, out_glyph, rect, pixels->Data, ImTextureFormat_Alpha8, width);
    return true;
}

// The loader and the config both ways of adding the font share.
static void pixel_font_config(ImFontConfig* config, bool merge)
{
    static ImFontLoader loader;   // always filled the same: ImGui keeps its address while the font lives
    loader.Name = "piccolo pixel font";
    loader.FontSrcInit = loader_src_init;
    loader.FontSrcGetGlyphIndexFromCodepoint = loader_glyph_index;
    loader.FontBakedInit = loader_baked_init;
    loader.FontBakedLoadGlyph = loader_load_glyph;

    config->FontLoader = &loader;
    config->SizePixels = PIXEL_FONT_IMGUI_UNIT;
    config->PixelSnapH = true;
    config->MergeMode = merge;
    std::snprintf(config->Name, sizeof(config->Name), "%s", "piccolo pixel font");
}

ImFont* pixel_font_imgui_add()
{
    ImFontConfig config;
    pixel_font_config(&config, false);

    ImFont* font = ImGui::GetIO().Fonts->AddFont(&config);
    if (font == nullptr)
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Could not add the pixel font to ImGui");
    }
    ui_icons_imgui_add();   // after it: ImGui's first font is the default one
    return font;
}

void pixel_font_imgui_spinner(float progress, char out[4])
{
    out[0] = '\0';
    if (progress <= 0.0f)
    {
        return;
    }
    uint32_t frame = static_cast<uint32_t>(progress * static_cast<float>(PIXEL_FONT_SPINNER_FRAMES));
    frame = frame >= PIXEL_FONT_SPINNER_FRAMES ? PIXEL_FONT_SPINNER_FRAMES - 1 : frame;
    uint32_t codepoint = PIXEL_FONT_SPINNER_FIRST + frame;   // U+E000..: three UTF-8 bytes
    out[0] = static_cast<char>(0xE0 | (codepoint >> 12));
    out[1] = static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F));
    out[2] = static_cast<char>(0x80 | (codepoint & 0x3F));
    out[3] = '\0';
}

void pixel_font_imgui_hold_ring(float progress, char out[4])
{
    if (progress <= 0.0f)
    {
        std::snprintf(out, 4, "%s", PIXEL_FONT_UTF8_HOLD_RING);
        return;
    }
    pixel_font_imgui_spinner(progress, out);
}

size_t pixel_font_imgui_ring_bytes(const char* text)
{
    // U+E000..U+E00C: the spinner's frames and the ring at rest, EE 80 80 .. EE 80 8C.
    static_assert(PIXEL_FONT_SPINNER_FIRST == 0xE000 && PIXEL_FONT_HOLD_RING < 0xE040, "one lead of two bytes");
    if (static_cast<unsigned char>(text[0]) != 0xEE || static_cast<unsigned char>(text[1]) != 0x80)
    {
        return 0;
    }
    uint32_t glyph = PIXEL_FONT_SPINNER_FIRST + (static_cast<unsigned char>(text[2]) & 0x3Fu);
    bool ring = glyph < PIXEL_FONT_SPINNER_FIRST + PIXEL_FONT_SPINNER_FRAMES || glyph == PIXEL_FONT_HOLD_RING;
    return ring ? 3 : 0;
}
