#include "hd_glyph_shape.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "hd_glyphs.h"
#include "pixel_font.h"

// How the outline is made. A glyph is a picture of on / off squares (the
// hand-drawn half pixels). Rounding each square on its own, as the HD font
// first did, keeps every step of a staircase: curves (the 6's hook, the S)
// and diagonals (the 7, the slash) came out jagged. Instead the picture's
// outline is traced as closed loops along the squares' sides, and then:
//   1. each loop is replaced by the polygon through the midpoints of its unit
//      sides: a straight side stays exactly where it was (strokes keep their
//      width and the letter its grid), each corner is cut at 45 degrees, and
//      a staircase of single steps becomes a straight diagonal;
//   2. that polygon is smoothed by subdivision (a B-spline of degree 4,
//      Lane-Riesenfeld): its corners and the kinks between steps of a curve
//      become round, its straight runs stay straight. The curve strays only a
//      fraction of a square from the polygon, so a one-square gap (N, K, M)
//      stays open.
// The loops are then filled (even-odd: holes stay holes) with 8 x 8 samples
// per output pixel, at the size the glyph has on screen, so the edges are
// anti-aliased and sharp, never a small bitmap magnified.

// The smoothing. The degree sets how far a corner spreads along the outline:
// 2 (Chaikin's corner cutting) leaves the 6's hook and the S kinked, 4 turns
// them into curves while E, T and H keep firm corners; 6 makes every letter
// a blob. Each round doubles the points; after 3 the polygon's sides are far
// below an output pixel at any UI scale.
constexpr int32_t HD_SHAPE_SMOOTHING_DEGREE = 4;
constexpr int32_t HD_SHAPE_SMOOTHING_ROUNDS = 3;

// Coverage is sampled on a grid of this many points per side in each output pixel.
constexpr int32_t HD_SHAPE_SAMPLES = 8;

// Below two output pixels per retro pixel a half pixel is smaller than an
// output pixel: there is no room to round, and the pixel font's own squares
// are drawn (at a block of 1, exactly the pixel font).
constexpr float HD_SHAPE_MIN_ROUNDED_BLOCK = 2.0f;

// The picture: `columns` x `row_count` squares, bit (columns - 1 - x) of
// rows[y] = square (x, y).
struct HdShapeGrid
{
    uint16_t rows[HD_CELL_ROWS] = {};
    int32_t columns = 0;
    int32_t row_count = 0;
};

// One side of a square on the outline, from corner (x0, y0) to (x1, y1), in
// squares; the lit square is on its right (y grows downwards), so the loops
// run clockwise around ink and anticlockwise around holes.
struct HdShapeSide
{
    int32_t x0 = 0;
    int32_t y0 = 0;
    int32_t x1 = 0;
    int32_t y1 = 0;
    bool used = false;
};

struct HdShapePoint
{
    float x = 0.0f;
    float y = 0.0f;
};

// A closed outline: the last point joins the first.
struct HdShapeLoop
{
    std::vector<HdShapePoint> points;
};

static bool grid_lit(const HdShapeGrid* grid, int32_t x, int32_t y)
{
    if (x < 0 || x >= grid->columns || y < 0 || y >= grid->row_count)
    {
        return false;
    }
    return ((static_cast<uint32_t>(grid->rows[y]) >> static_cast<uint32_t>(grid->columns - 1 - x)) & 1u) != 0;
}

// Every side between a lit square and an unlit one (or the picture's edge).
static void collect_sides(const HdShapeGrid* grid, std::vector<HdShapeSide>* sides)
{
    for (int32_t y = 0; y < grid->row_count; y++)
    {
        for (int32_t x = 0; x < grid->columns; x++)
        {
            if (!grid_lit(grid, x, y))
            {
                continue;
            }
            if (!grid_lit(grid, x, y - 1))
            {
                sides->push_back({.x0 = x, .y0 = y, .x1 = x + 1, .y1 = y});            // top, going right
            }
            if (!grid_lit(grid, x + 1, y))
            {
                sides->push_back({.x0 = x + 1, .y0 = y, .x1 = x + 1, .y1 = y + 1});    // right, going down
            }
            if (!grid_lit(grid, x, y + 1))
            {
                sides->push_back({.x0 = x + 1, .y0 = y + 1, .x1 = x, .y1 = y + 1});    // bottom, going left
            }
            if (!grid_lit(grid, x - 1, y))
            {
                sides->push_back({.x0 = x, .y0 = y + 1, .x1 = x, .y1 = y});            // left, going up
            }
        }
    }
}

// Which side the loop takes after `current`. Only where two squares touch
// corner to corner can there be two: then turn left, which joins the two lit
// squares (a one-square diagonal stays one stroke).
static int32_t next_side(const std::vector<HdShapeSide>* sides, const HdShapeSide* current)
{
    int32_t dx = current->x1 - current->x0;
    int32_t dy = current->y1 - current->y0;
    int32_t found = -1;
    for (size_t i = 0; i < sides->size(); i++)
    {
        const HdShapeSide* side = &(*sides)[i];
        if (side->used || side->x0 != current->x1 || side->y0 != current->y1)
        {
            continue;
        }
        // Left turn (y down): the new direction is (dy, -dx).
        if (side->x1 - side->x0 == dy && side->y1 - side->y0 == -dx)
        {
            return static_cast<int32_t>(i);
        }
        found = static_cast<int32_t>(i);
    }
    return found;
}

// Chains the sides into closed loops, each the midpoints of its sides.
static void trace_loops(std::vector<HdShapeSide>* sides, bool smooth, std::vector<HdShapeLoop>* loops)
{
    for (size_t start = 0; start < sides->size(); start++)
    {
        if ((*sides)[start].used)
        {
            continue;
        }
        HdShapeLoop loop;
        int32_t index = static_cast<int32_t>(start);
        while (index >= 0)
        {
            HdShapeSide* side = &(*sides)[static_cast<size_t>(index)];
            side->used = true;
            if (smooth)
            {
                loop.points.push_back({.x = 0.5f * static_cast<float>(side->x0 + side->x1),
                                       .y = 0.5f * static_cast<float>(side->y0 + side->y1)});
            }
            else
            {
                loop.points.push_back({.x = static_cast<float>(side->x0), .y = static_cast<float>(side->y0)});
            }
            index = next_side(sides, side);
        }
        loops->push_back(loop);
    }
}

// One round of Lane-Riesenfeld subdivision of the given degree: every side
// is split at its middle, then each point moves to the middle of it and the
// next, degree - 1 times. Degree 2 is Chaikin's corner cutting; a higher
// degree spreads each corner over more of the outline. Points on a straight
// run stay on it.
static void smooth_loop(HdShapeLoop* loop, int32_t degree)
{
    std::vector<HdShapePoint> split;
    size_t count = loop->points.size();
    split.reserve(count * 2);
    for (size_t i = 0; i < count; i++)
    {
        HdShapePoint a = loop->points[i];
        HdShapePoint b = loop->points[(i + 1) % count];
        split.push_back(a);
        split.push_back({.x = 0.5f * (a.x + b.x), .y = 0.5f * (a.y + b.y)});
    }
    for (int32_t pass = 1; pass < degree; pass++)
    {
        HdShapePoint first = split[0];
        for (size_t i = 0; i < split.size(); i++)
        {
            HdShapePoint next = i + 1 < split.size() ? split[i + 1] : first;
            split[i] = {.x = 0.5f * (split[i].x + next.x), .y = 0.5f * (split[i].y + next.y)};
        }
    }
    loop->points = split;
}

static bool float_less(float a, float b)
{
    return a < b;
}

// Fills the loops (in output pixels after scaling by `square`) into
// `pixels`: one byte of coverage each, sampled HD_SHAPE_SAMPLES^2 times.
static void fill_loops(const std::vector<HdShapeLoop>* loops, float square, int32_t width, int32_t height,
                       unsigned char* pixels)
{
    constexpr int32_t SAMPLE_COUNT = HD_SHAPE_SAMPLES * HD_SHAPE_SAMPLES;
    std::vector<int32_t> counts(static_cast<size_t>(width));
    std::vector<float> crossings;
    for (int32_t py = 0; py < height; py++)
    {
        for (size_t i = 0; i < counts.size(); i++)
        {
            counts[i] = 0;
        }
        for (int32_t sy = 0; sy < HD_SHAPE_SAMPLES; sy++)
        {
            // The sample row, in squares.
            float y = (static_cast<float>(py) + (static_cast<float>(sy) + 0.5f) / HD_SHAPE_SAMPLES) / square;
            crossings.clear();
            for (size_t l = 0; l < loops->size(); l++)
            {
                const std::vector<HdShapePoint>* points = &(*loops)[l].points;
                size_t count = points->size();
                for (size_t i = 0; i < count; i++)
                {
                    HdShapePoint a = (*points)[i];
                    HdShapePoint b = (*points)[(i + 1) % count];
                    // Half-open in y, so a corner on the row counts once.
                    bool crosses = (a.y <= y && y < b.y) || (b.y <= y && y < a.y);
                    if (crosses)
                    {
                        float t = (y - a.y) / (b.y - a.y);
                        crossings.push_back((a.x + t * (b.x - a.x)) * square);
                    }
                }
            }
            std::sort(crossings.begin(), crossings.end(), float_less);
            // Even-odd: inside between crossing 0 and 1, 2 and 3...
            for (size_t i = 0; i + 1 < crossings.size(); i += 2)
            {
                // Sample columns whose centre (j + 0.5) / SAMPLES lies in [left, right).
                float left = crossings[i] * HD_SHAPE_SAMPLES - 0.5f;
                float right = crossings[i + 1] * HD_SHAPE_SAMPLES - 0.5f;
                int32_t first = static_cast<int32_t>(std::ceil(left));
                int32_t end = static_cast<int32_t>(std::ceil(right));
                first = first < 0 ? 0 : first;
                end = end > width * HD_SHAPE_SAMPLES ? width * HD_SHAPE_SAMPLES : end;
                for (int32_t j = first; j < end; j++)
                {
                    counts[static_cast<size_t>(j / HD_SHAPE_SAMPLES)]++;
                }
            }
        }
        for (int32_t px = 0; px < width; px++)
        {
            int32_t covered = counts[static_cast<size_t>(px)];
            pixels[py * width + px] = static_cast<unsigned char>((covered * 255 + SAMPLE_COUNT / 2) / SAMPLE_COUNT);
        }
    }
}

// The hold ring is drawn as a shape, not from its picture: a 10 x 10 picture
// can only hold a ring one half pixel thin, which the smoothing turns into a
// thin slanted diamond. Every frame is the same ring, the HD O's size and
// stroke (5 half pixels of radius, 2 thick): the part not filled yet is
// faint, the part filled (clockwise from the top) solid. At rest nothing is
// filled. -1 for a code point that is not the ring.
constexpr float HD_RING_OUTER = 5.0f;    // half pixels
constexpr float HD_RING_STROKE = 2.0f;   // half pixels, the letters' stroke
constexpr float HD_RING_FAINT = 0.45f;   // coverage of the part not filled

static float ring_progress(uint32_t codepoint)
{
    if (codepoint == PIXEL_FONT_HOLD_RING)
    {
        return 0.0f;
    }
    if (codepoint >= PIXEL_FONT_SPINNER_FIRST && codepoint < PIXEL_FONT_SPINNER_FIRST + PIXEL_FONT_SPINNER_FRAMES)
    {
        // Frame n of 11 fills n + 1 twelfths: the last is almost closed.
        return static_cast<float>(codepoint - PIXEL_FONT_SPINNER_FIRST + 1) /
               static_cast<float>(PIXEL_FONT_SPINNER_FRAMES + 1);
    }
    return -1.0f;
}

// The ring in the letter's place of the cell, anti-aliased with the same
// samples as the letters.
static void draw_ring(float progress, float square, int32_t width, int32_t height, unsigned char* pixels)
{
    constexpr int32_t SAMPLE_COUNT = HD_SHAPE_SAMPLES * HD_SHAPE_SAMPLES;
    constexpr float TURN = 6.28318530718f;
    float center_x = HD_RING_OUTER * square;
    float center_y = (static_cast<float>(HD_MARK_ROWS) + HD_RING_OUTER) * square;
    float outer = HD_RING_OUTER * square;
    float inner = (HD_RING_OUTER - HD_RING_STROKE) * square;
    float filled_angle = progress * TURN;
    for (int32_t py = 0; py < height; py++)
    {
        for (int32_t px = 0; px < width; px++)
        {
            float covered = 0.0f;
            for (int32_t sy = 0; sy < HD_SHAPE_SAMPLES; sy++)
            {
                for (int32_t sx = 0; sx < HD_SHAPE_SAMPLES; sx++)
                {
                    float x = static_cast<float>(px) + (static_cast<float>(sx) + 0.5f) / HD_SHAPE_SAMPLES - center_x;
                    float y = static_cast<float>(py) + (static_cast<float>(sy) + 0.5f) / HD_SHAPE_SAMPLES - center_y;
                    float distance = std::sqrt(x * x + y * y);
                    if (distance < inner || distance > outer)
                    {
                        continue;
                    }
                    // Clockwise from the top (y grows downwards).
                    float angle = std::atan2(x, -y);
                    angle = angle < 0.0f ? angle + TURN : angle;
                    covered += angle < filled_angle ? 1.0f : HD_RING_FAINT;
                }
            }
            pixels[py * width + px] = static_cast<unsigned char>(std::lround(covered * 255.0f / SAMPLE_COUNT));
        }
    }
}

void hd_glyph_shape_draw(uint32_t codepoint, float block, int32_t width, int32_t height, unsigned char* pixels)
{
    float progress = ring_progress(codepoint);
    if (progress >= 0.0f)
    {
        // Half pixels at every size: the ring keeps its shape at a block of 1 too.
        draw_ring(progress, block / 2.0f, width, height, pixels);
        return;
    }

    HdShapeGrid grid;
    bool smooth = block >= HD_SHAPE_MIN_ROUNDED_BLOCK;
    float square = block;
    if (smooth)
    {
        // The hand-drawn picture, or the pixel font's glyph with each pixel
        // doubled (hd_glyph_rows): half pixels either way.
        hd_glyph_rows(codepoint, grid.rows);
        grid.columns = HD_GLYPH_COLUMNS;
        grid.row_count = HD_CELL_ROWS;
        square = block / 2.0f;
    }
    else
    {
        uint8_t small[PIXEL_FONT_CELL_HEIGHT] = {};
        pixel_font_glyph_rows(codepoint, small);
        for (int32_t y = 0; y < PIXEL_FONT_CELL_HEIGHT; y++)
        {
            grid.rows[y] = small[y];
        }
        grid.columns = PIXEL_FONT_GLYPH_WIDTH;
        grid.row_count = PIXEL_FONT_CELL_HEIGHT;
    }

    std::vector<HdShapeSide> sides;
    collect_sides(&grid, &sides);
    std::vector<HdShapeLoop> loops;
    trace_loops(&sides, smooth, &loops);
    if (smooth)
    {
        for (size_t l = 0; l < loops.size(); l++)
        {
            for (int32_t round = 0; round < HD_SHAPE_SMOOTHING_ROUNDS; round++)
            {
                smooth_loop(&loops[l], HD_SHAPE_SMOOTHING_DEGREE);
            }
        }
    }
    fill_loops(&loops, square, width, height, pixels);
}
