#include "ui_icons.h"

#include <vector>

#include <SDL3/SDL.h>

constexpr int32_t DRAWN_SIDE = 128;      // the PNGs'
constexpr int32_t SHOWN_LEAST = 32;      // an icon's own pixels, at least
constexpr int32_t SMOOTH_SAMPLES = 4;    // across a screen pixel, and down
constexpr float   HALF_COVERED = 127.0f;

// The PNG's alpha, DRAWN_SIDE x DRAWN_SIDE bytes.
static bool read_drawing(const UiIconFile* file, std::vector<uint8_t>* alpha)
{
    SDL_Surface* png = file->bytes != nullptr ? SDL_LoadPNG_IO(SDL_IOFromConstMem(file->bytes, file->size), true) : nullptr;
    SDL_Surface* pixels = png != nullptr ? SDL_ConvertSurface(png, SDL_PIXELFORMAT_RGBA32) : nullptr;
    bool ok = pixels != nullptr && pixels->w == DRAWN_SIDE && pixels->h == DRAWN_SIDE;
    if (ok)
    {
        alpha->resize(static_cast<size_t>(DRAWN_SIDE * DRAWN_SIDE));
        for (int32_t y = 0; y < DRAWN_SIDE; y++)
        {
            const uint8_t* line = static_cast<const uint8_t*>(pixels->pixels) + y * pixels->pitch;
            for (int32_t x = 0; x < DRAWN_SIDE; x++)
            {
                (*alpha)[static_cast<size_t>(y * DRAWN_SIDE + x)] = line[x * 4 + 3];   // (RGBA32: bytes in that order)
            }
        }
    }
    SDL_DestroySurface(pixels);
    SDL_DestroySurface(png);
    return ok;
}

// The coverage at (x, y), in the drawing's pixels from its top left: between the four around it.
static float coverage_at(const std::vector<uint8_t>* alpha, float x, float y)
{
    float column = SDL_clamp(x - 0.5f, 0.0f, static_cast<float>(DRAWN_SIDE - 1));
    float row = SDL_clamp(y - 0.5f, 0.0f, static_cast<float>(DRAWN_SIDE - 1));
    int32_t left = static_cast<int32_t>(column);
    int32_t top = static_cast<int32_t>(row);
    int32_t right = SDL_min(left + 1, DRAWN_SIDE - 1);
    int32_t bottom = SDL_min(top + 1, DRAWN_SIDE - 1);
    float across = column - static_cast<float>(left);
    float down = row - static_cast<float>(top);
    const uint8_t* above = alpha->data() + top * DRAWN_SIDE;
    const uint8_t* below = alpha->data() + bottom * DRAWN_SIDE;
    float upper = static_cast<float>(above[left]) * (1.0f - across) + static_cast<float>(above[right]) * across;
    float lower = static_cast<float>(below[left]) * (1.0f - across) + static_cast<float>(below[right]) * across;
    return upper * (1.0f - down) + lower * down;
}

int32_t ui_icon_pixel(int32_t side)
{
    int32_t pixel = side / SHOWN_LEAST;
    while (pixel > 1 && side % pixel != 0)
    {
        pixel--;
    }
    return pixel > 1 ? pixel : 1;
}

bool ui_icon_shape_draw(UiIcon icon, int32_t side, bool smooth, unsigned char* pixels)
{
    const UiIconFile* file = &UI_ICON_FILES[static_cast<uint32_t>(icon)];
    std::vector<uint8_t> alpha;
    if (!read_drawing(file, &alpha))
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "icons: %s can't be read: %s", file->name, SDL_GetError());
        return false;
    }
    int32_t pixel = ui_icon_pixel(side);
    float step = static_cast<float>(DRAWN_SIDE) / static_cast<float>(side);   // the drawing's pixels in a screen one
    for (int32_t y = 0; y < side; y++)
    {
        for (int32_t x = 0; x < side; x++)
        {
            float covered = 0.0f;
            if (smooth)
            {
                for (int32_t sample = 0; sample < SMOOTH_SAMPLES * SMOOTH_SAMPLES; sample++)
                {
                    float across = (static_cast<float>(sample % SMOOTH_SAMPLES) + 0.5f) / static_cast<float>(SMOOTH_SAMPLES);
                    float down = (static_cast<float>(sample / SMOOTH_SAMPLES) + 0.5f) / static_cast<float>(SMOOTH_SAMPLES);
                    covered += coverage_at(&alpha, (static_cast<float>(x) + across) * step, (static_cast<float>(y) + down) * step);
                }
                covered /= static_cast<float>(SMOOTH_SAMPLES * SMOOTH_SAMPLES);
            }
            else
            {
                // On or off by the middle of the icon's pixel it is in: a line as wide as one always shows.
                float half = static_cast<float>(pixel) * 0.5f;
                float middle_x = static_cast<float>(x / pixel * pixel) + half;
                float middle_y = static_cast<float>(y / pixel * pixel) + half;
                covered = coverage_at(&alpha, middle_x * step, middle_y * step) >= HALF_COVERED ? 255.0f : 0.0f;
            }
            pixels[y * side + x] = static_cast<unsigned char>(covered + 0.5f);
        }
    }
    return true;
}
