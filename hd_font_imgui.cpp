#include "hd_font_imgui.h"

#include <cmath>
#include <cstdio>

#include <SDL3/SDL.h>

#include "imgui.h"
#include "imgui_internal.h"   // ImFontLoader, the stb_truetype loader we wrap

#include "pixel_font.h"
#include "pixel_font_imgui.h"

// M PLUS 1 Code is 1.235 em tall (ascent + descent) and ImGui scales a font so
// that height is the requested size; its capitals are 0.73 em. This factor
// makes them 6 retro pixels tall at a font size of 8 per retro pixel:
// 6 / 8 / (0.73 / 1.235) = 1.27.
constexpr float HD_FONT_SIZE_SCALE = 1.27f;

// Where the TTF is not used (the pixel font draws them instead): everything
// from U+0100 up to the General Punctuation block's start, the C1 controls,
// and everything after General Punctuation (the arrows, the PUA spinner, the
// symbols). What stays is ASCII, Latin-1 and punctuation.
static const ImWchar HD_FONT_EXCLUDE[] = {0x0080, 0x009F, 0x0100, 0x200F, 0x2070, 0xFFFF, 0};

static const ImFontLoader* g_stb_loader = nullptr;
static ImFontLoader g_loader;

// The same whole-pixel block the pixel font uses for a font size.
static int32_t block_size(float font_size)
{
    int32_t size = static_cast<int32_t>(font_size / PIXEL_FONT_IMGUI_UNIT);
    return size < 1 ? 1 : size;
}

// Lowercase asks for its capital's glyph, as the pixel font draws it.
static int loader_glyph_index(ImFontAtlas* atlas, ImFontConfig* src, ImWchar codepoint)
{
    uint32_t capital = pixel_font_to_capital(static_cast<uint32_t>(codepoint));
    return g_stb_loader->FontSrcGetGlyphIndexFromCodepoint(atlas, src, static_cast<ImWchar>(capital));
}

// stb_truetype sets the line from the font's own metrics; the grid wants the
// pixel font's: 7 pixels above the baseline, 1 below.
static bool loader_baked_init(ImFontAtlas* atlas, ImFontConfig* src, ImFontBaked* baked, void* loader_data)
{
    if (!g_stb_loader->FontBakedInit(atlas, src, baked, loader_data))
    {
        return false;
    }
    if (!src->MergeMode)
    {
        float block = static_cast<float>(block_size(baked->Size));
        baked->Ascent = block * static_cast<float>(PIXEL_FONT_CELL_HEIGHT - 1);
        baked->Descent = -block;
    }
    return true;
}

// Every glyph advances one cell; its drawing is centered in it (on a whole
// pixel, so it doesn't blur sideways).
static bool loader_load_glyph(ImFontAtlas* atlas, ImFontConfig* src, ImFontBaked* baked, void* loader_data,
                              int glyph_index, ImFontGlyph* out_glyph, float* out_advance_x)
{
    float cell = static_cast<float>(PIXEL_FONT_ADVANCE * block_size(baked->Size));
    if (!g_stb_loader->FontBakedLoadGlyph(atlas, src, baked, loader_data, glyph_index, out_glyph, out_advance_x))
    {
        return false;
    }
    if (out_advance_x != nullptr)
    {
        *out_advance_x = cell;
        return true;
    }
    float shift = std::floor((cell - out_glyph->AdvanceX) * 0.5f + 0.5f);
    out_glyph->X0 += shift;
    out_glyph->X1 += shift;
    out_glyph->AdvanceX = cell;
    return true;
}

ImFont* hd_font_imgui_add(const char* ttf_path)
{
    g_stb_loader = ImFontAtlasGetFontLoaderForStbTruetype();
    g_loader = *g_stb_loader;
    g_loader.Name = "piccolo HD font";
    g_loader.FontSrcGetGlyphIndexFromCodepoint = loader_glyph_index;
    g_loader.FontBakedInit = loader_baked_init;
    g_loader.FontBakedLoadGlyph = loader_load_glyph;

    // ImGui asserts on a file it can't open: look first (ImFileOpen takes UTF-8 paths on Windows too).
    ImFileHandle file = ImFileOpen(ttf_path, "rb");
    if (file == nullptr)
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "The HD font %s is missing: the pixel font stays", ttf_path);
        return nullptr;
    }
    ImFileClose(file);

    ImFontConfig config;
    config.FontLoader = &g_loader;
    config.SizePixels = PIXEL_FONT_IMGUI_UNIT;
    config.ExtraSizeScale = HD_FONT_SIZE_SCALE;
    config.PixelSnapH = true;
    config.GlyphExcludeRanges = HD_FONT_EXCLUDE;
    std::snprintf(config.Name, sizeof(config.Name), "%s", "piccolo HD font");

    ImFont* font = ImGui::GetIO().Fonts->AddFontFromFileTTF(ttf_path, PIXEL_FONT_IMGUI_UNIT, &config);
    if (font == nullptr)
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Could not load the HD font %s: the pixel font stays", ttf_path);
        return nullptr;
    }
    if (!pixel_font_imgui_merge_into_last())
    {
        return nullptr;
    }
    return font;
}
