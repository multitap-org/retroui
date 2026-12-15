#include "hd_glyph_shape.h"

#include <cmath>
#include <cstring>

#include "hd_glyphs.h"
#include "pixel_font.h"

// Rounding, in half pixels (the grid the glyphs are drawn on: one lit half
// pixel is 1.0 wide). A convex corner (both neighbours beside it are off) is cut
// by a quarter circle of this radius; a concave one (both neighbours lit) is
// filled by a fillet. The hand-drawn glyphs already have their big curves in
// the picture, so this only smooths the steps: half a half pixel.
constexpr float HD_FONT_CONVEX_RADIUS = 0.5f;
constexpr float HD_FONT_CONCAVE_RADIUS = 0.5f;
// The doubled 5x5 fallback glyphs are 2x2 blocks: they get the rounding the
// font always had, a full half pixel (half of a retro pixel).
constexpr float HD_FONT_BLOCKY_CONVEX_RADIUS = 1.0f;
constexpr float HD_FONT_BLOCKY_CONCAVE_RADIUS = 1.0f;

// Coverage is sampled on a grid of this many points per side in each output pixel.
constexpr int32_t HD_FONT_SAMPLES = 4;

// Is the half pixel at (x, y) lit? Outside the cell it is not.
static bool half_lit(const uint16_t rows[HD_CELL_ROWS], int32_t x, int32_t y)
{
    if (x < 0 || x >= HD_GLYPH_COLUMNS || y < 0 || y >= HD_CELL_ROWS)
    {
        return false;
    }
    return ((static_cast<uint32_t>(rows[y]) >> static_cast<uint32_t>(HD_GLYPH_COLUMNS - 1 - x)) & 1u) != 0;
}

// Is the point (fx, fy), in half pixels from the cell's top left, inside the
// rounded shape? A lit half pixel is a square minus its convex corners; an
// unlit one gets its concave corners filled.
static bool point_inside(const uint16_t rows[HD_CELL_ROWS], float fx, float fy, float convex, float concave)
{
    int32_t x = static_cast<int32_t>(std::floor(fx));
    int32_t y = static_cast<int32_t>(std::floor(fy));
    float u = fx - static_cast<float>(x);   // 0..1 inside the half pixel
    float v = fy - static_cast<float>(y);
    bool lit = half_lit(rows, x, y);

    // Which corner of this half pixel the point is nearest, and the neighbours beside it.
    int32_t step_x = u < 0.5f ? -1 : 1;
    int32_t step_y = v < 0.5f ? -1 : 1;
    bool side_x = half_lit(rows, x + step_x, y);
    bool side_y = half_lit(rows, x, y + step_y);

    float radius = 0.0f;
    if (lit && !side_x && !side_y)
    {
        radius = convex;
    }
    else if (!lit && side_x && side_y)
    {
        radius = concave;
    }
    if (radius <= 0.0f)
    {
        return lit;
    }

    // Distance from the corner, along each side; only the corner square of
    // `radius` is rounded, the rest of the half pixel keeps its state.
    float to_corner_x = step_x < 0 ? u : 1.0f - u;
    float to_corner_y = step_y < 0 ? v : 1.0f - v;
    if (to_corner_x >= radius || to_corner_y >= radius)
    {
        return lit;
    }
    float dx = radius - to_corner_x;
    float dy = radius - to_corner_y;
    bool inside_circle = dx * dx + dy * dy <= radius * radius;
    // Lit: the circle is the shape, the sliver outside it is cut. Unlit: the
    // fillet fills the sliver outside the circle, which is what joins the strokes.
    return lit ? inside_circle : !inside_circle;
}

// Fills `pixels` (width x height, one byte of coverage each) with the glyph
// drawn on the half pixel grid; `half` is the size of a half pixel in window
// pixels (block / 2, so 1.5 at a block of 3: the sampling handles fractions).
static void draw_rounded(const uint16_t rows[HD_CELL_ROWS], float half, bool hand_drawn, int32_t width, int32_t height,
                         unsigned char* pixels)
{
    float convex = hand_drawn ? HD_FONT_CONVEX_RADIUS : HD_FONT_BLOCKY_CONVEX_RADIUS;
    float concave = hand_drawn ? HD_FONT_CONCAVE_RADIUS : HD_FONT_BLOCKY_CONCAVE_RADIUS;
    for (int32_t py = 0; py < height; py++)
    {
        for (int32_t px = 0; px < width; px++)
        {
            int32_t covered = 0;
            for (int32_t sy = 0; sy < HD_FONT_SAMPLES; sy++)
            {
                for (int32_t sx = 0; sx < HD_FONT_SAMPLES; sx++)
                {
                    float fx = (static_cast<float>(px) + (static_cast<float>(sx) + 0.5f) / HD_FONT_SAMPLES) / half;
                    float fy = (static_cast<float>(py) + (static_cast<float>(sy) + 0.5f) / HD_FONT_SAMPLES) / half;
                    if (point_inside(rows, fx, fy, convex, concave))
                    {
                        covered++;
                    }
                }
            }
            pixels[py * width + px] = static_cast<unsigned char>((covered * 255 + HD_FONT_SAMPLES * HD_FONT_SAMPLES / 2) /
                                                                 (HD_FONT_SAMPLES * HD_FONT_SAMPLES));
        }
    }
}

// Is the pixel font's pixel at (x, y) lit?
static bool pixel_lit(const uint8_t rows[PIXEL_FONT_CELL_HEIGHT], int32_t x, int32_t y)
{
    return ((static_cast<uint32_t>(rows[y]) >> static_cast<uint32_t>(PIXEL_FONT_GLYPH_WIDTH - 1 - x)) & 1u) != 0;
}

// Plain squares, as the pixel font draws (no room to round at one pixel per block).
static void draw_plain(const uint8_t rows[PIXEL_FONT_CELL_HEIGHT], int32_t block, int32_t width, int32_t height,
                       unsigned char* pixels)
{
    std::memset(pixels, 0, static_cast<size_t>(width * height));
    for (int32_t y = 0; y < PIXEL_FONT_CELL_HEIGHT; y++)
    {
        for (int32_t x = 0; x < PIXEL_FONT_GLYPH_WIDTH; x++)
        {
            if (!pixel_lit(rows, x, y))
            {
                continue;
            }
            for (int32_t by = 0; by < block; by++)
            {
                std::memset(pixels + (y * block + by) * width + x * block, 255, static_cast<size_t>(block));
            }
        }
    }
}

void hd_glyph_shape_draw(uint32_t codepoint, int32_t block, int32_t width, int32_t height, unsigned char* pixels)
{
    uint8_t rows[PIXEL_FONT_CELL_HEIGHT] = {};
    pixel_font_glyph_rows(codepoint, rows);
    if (block >= 2)
    {
        // Half-pixel grid: each half pixel is block / 2 window pixels.
        uint16_t half_rows[HD_CELL_ROWS] = {};
        bool hand_drawn = hd_glyph_rows(codepoint, half_rows);
        draw_rounded(half_rows, static_cast<float>(block) / 2.0f, hand_drawn, width, height, pixels);
    }
    else
    {
        draw_plain(rows, block, width, height, pixels);
    }
}
