#include "pad_glyphs.h"

#include <cstring>

#include <SDL3/SDL.h>

// A PNG's alpha into rows of bits; a 16 x 16 one is doubled.
static bool read_png(const char* path, uint32_t* rows)
{
    SDL_Surface* png = SDL_LoadPNG(path);
    SDL_Surface* pixels = png != nullptr ? SDL_ConvertSurface(png, SDL_PIXELFORMAT_ARGB8888) : nullptr;
    int side = static_cast<int>(PAD_GLYPH_SIDE);
    bool ok = pixels != nullptr && pixels->w == pixels->h && (pixels->w == side || pixels->w == side / 2);
    for (int y = 0; ok && y < side; y++)
    {
        int step = side / pixels->w;
        const uint8_t* line = static_cast<const uint8_t*>(pixels->pixels) + (y / step) * pixels->pitch;
        rows[y] = 0;
        for (int x = 0; x < side; x++)
        {
            uint32_t argb = 0;
            std::memcpy(&argb, line + (x / step) * 4, sizeof(argb));
            rows[y] |= (argb >> 24) >= 128u ? 0x80000000u >> static_cast<uint32_t>(x) : 0u;
        }
    }
    SDL_DestroySurface(pixels);
    SDL_DestroySurface(png);
    return ok;
}

// -1: there's none ("" too).
static int32_t index_of(const PadGlyphs* glyphs, const char* id)
{
    for (size_t i = 0; id[0] != '\0' && i < glyphs->glyphs.size(); i++)
    {
        if (glyphs->glyphs[i].id == id)
        {
            return static_cast<int32_t>(i);
        }
    }
    return -1;
}

void pad_glyphs_load(PadGlyphs* glyphs, const char* folder)
{
    glyphs->glyphs.clear();
    for (uint32_t i = 0; i < PAD_GLYPHS_BUILTIN_COUNT; i++)
    {
        PadGlyph glyph;
        glyph.id = PAD_GLYPHS_BUILTIN[i].id;
        std::memcpy(glyph.rows, PAD_GLYPHS_BUILTIN[i].rows, sizeof(glyph.rows));
        glyphs->glyphs.push_back(glyph);
    }
    if (folder[0] == '\0')
    {
        return;
    }
    int count = 0;
    char** files = SDL_GlobDirectory(folder, "*.png", SDL_GLOB_CASEINSENSITIVE, &count);
    for (int i = 0; files != nullptr && i < count; i++)
    {
        PadGlyph glyph;
        glyph.own = true;
        glyph.id = std::string(files[i], std::strlen(files[i]) - 4);
        std::string path = std::string(folder) + "/" + files[i];
        if (!read_png(path.c_str(), glyph.rows))
        {
            SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "glyphs: %s isn't a 32 x 32 or 16 x 16 PNG", path.c_str());
            continue;
        }
        int32_t shipped = index_of(glyphs, glyph.id.c_str());
        if (shipped >= 0)
        {
            glyphs->glyphs[static_cast<size_t>(shipped)] = glyph;
        }
        else
        {
            glyphs->glyphs.push_back(glyph);
        }
    }
    SDL_free(files);
}

const PadGlyph* pad_glyphs_find(const PadGlyphs* glyphs, const char* id)
{
    int32_t index = index_of(glyphs, id);
    return index >= 0 ? &glyphs->glyphs[static_cast<size_t>(index)] : nullptr;
}
