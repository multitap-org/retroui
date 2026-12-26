#include "pad_shape.h"

#include <cmath>

#include "imgui.h"

#include "retro_ui.h"   // retro_ui_color_imgui

PadShape pad_shape(float x, float y, float width, float height, float pixel, const PadLook* look, PadSide open)
{
    PadShape shape;
    shape.x = x;
    shape.y = y;
    shape.width = width;
    shape.height = height;
    shape.pixel = pixel < 1.0f ? 1.0f : pixel;
    shape.open = open;
    if (look != nullptr && look->rounding > 0.0f)
    {
        shape.smooth = look->smooth;
        shape.radius = (width < height ? width : height) * 0.5f * (look->rounding < 1.0f ? look->rounding : 1.0f);
        if (!shape.smooth)
        {
            shape.radius = std::floor(shape.radius / shape.pixel) * shape.pixel;   // whole steps, so the corners are all alike
        }
    }
    return shape;
}

float pad_shape_inset(float radius, float pixel, int32_t row)
{
    float from_middle = radius - (static_cast<float>(row) + 0.5f) * pixel;
    if (from_middle <= 0.0f)
    {
        return 0.0f;
    }
    return std::round((radius - std::sqrt(radius * radius - from_middle * from_middle)) / pixel) * pixel;
}

static void box(float left, float top, float right, float bottom, uint32_t argb)
{
    if (right > left && bottom > top)
    {
        ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(left, top), ImVec2(right, bottom), retro_ui_color_imgui(argb));
    }
}

// --- In steps ---------------------------------------------------------------

// A row of the shape's top or bottom band, `row` steps from that edge: from `left` to `right`.
static void row_ends(const PadShape* shape, int32_t row, float* left, float* right)
{
    float inset = pad_shape_inset(shape->radius, shape->pixel, row);
    *left = shape->x + (shape->open == PadSide::left ? 0.0f : inset);
    *right = shape->x + shape->width - (shape->open == PadSide::right ? 0.0f : inset);
}

static void fill_steps(const PadShape* shape, uint32_t argb)
{
    int32_t rows = static_cast<int32_t>(shape->radius / shape->pixel + 0.5f);
    float top = shape->y;
    float bottom = shape->y + shape->height;
    for (int32_t r = 0; r < rows; r++)
    {
        float left = 0.0f;
        float right = 0.0f;
        row_ends(shape, r, &left, &right);
        if (shape->open != PadSide::top)
        {
            box(left, top, right, top + shape->pixel, argb);
            top += shape->pixel;
        }
        if (shape->open != PadSide::bottom)
        {
            box(left, bottom - shape->pixel, right, bottom, argb);
            bottom -= shape->pixel;
        }
    }
    box(shape->x, top, shape->x + shape->width, bottom, argb);
}

// One row of the outline's band: all of it on the edge, then its two ends, as far
// in as the row before it left them.
static void outline_row(const PadShape* shape, int32_t row, float y, uint32_t argb)
{
    float left = 0.0f;
    float right = 0.0f;
    row_ends(shape, row, &left, &right);
    if (row == 0)
    {
        box(left, y, right, y + shape->pixel, argb);
        return;
    }
    float inner = shape->pixel + pad_shape_inset(shape->radius - shape->pixel, shape->pixel, row - 1);
    if (shape->open != PadSide::left)
    {
        box(left, y, shape->x + inner, y + shape->pixel, argb);
    }
    if (shape->open != PadSide::right)
    {
        box(shape->x + shape->width - inner, y, right, y + shape->pixel, argb);
    }
}

static void outline_steps(const PadShape* shape, uint32_t argb)
{
    int32_t rows = static_cast<int32_t>(shape->radius / shape->pixel + 0.5f);
    rows = rows > 0 ? rows : 1;
    float top = shape->y;
    float bottom = shape->y + shape->height;
    for (int32_t r = 0; r < rows; r++)
    {
        if (shape->open != PadSide::top)
        {
            outline_row(shape, r, top, argb);
            top += shape->pixel;
        }
        if (shape->open != PadSide::bottom)
        {
            outline_row(shape, r, bottom - shape->pixel, argb);
            bottom -= shape->pixel;
        }
    }
    if (shape->open != PadSide::left)
    {
        box(shape->x, top, shape->x + shape->pixel, bottom, argb);
    }
    if (shape->open != PadSide::right)
    {
        box(shape->x + shape->width - shape->pixel, top, shape->x + shape->width, bottom, argb);
    }
}

// --- Smooth -----------------------------------------------------------------

static ImDrawFlags round_corners(PadSide open)
{
    switch (open)
    {
        case PadSide::top:
            return ImDrawFlags_RoundCornersBottom;
        case PadSide::bottom:
            return ImDrawFlags_RoundCornersTop;
        case PadSide::left:
            return ImDrawFlags_RoundCornersRight;
        case PadSide::right:
            return ImDrawFlags_RoundCornersLeft;
        case PadSide::none:
            break;
    }
    return ImDrawFlags_RoundCornersAll;
}

// A corner of the path, clockwise from the top left (0): its arc, of `radius`.
static void path_corner(ImDrawList* list, int32_t corner, ImVec2 min, ImVec2 max, float radius)
{
    constexpr float QUARTER = 1.57079633f;
    float x = corner == 0 || corner == 3 ? min.x + radius : max.x - radius;
    float y = corner == 0 || corner == 1 ? min.y + radius : max.y - radius;
    float from = QUARTER * static_cast<float>(corner + 2);
    list->PathArcTo(ImVec2(x, y), radius, from, from + QUARTER);
}

static void outline_smooth(const PadShape* shape, uint32_t argb)
{
    // The stroke is centered on its path: half of it in from the edges.
    float half = shape->pixel * 0.5f;
    float radius = shape->radius > half ? shape->radius - half : 0.0f;
    ImVec2 min(shape->x + (shape->open == PadSide::left ? 0.0f : half), shape->y + (shape->open == PadSide::top ? 0.0f : half));
    ImVec2 max(shape->x + shape->width - (shape->open == PadSide::right ? 0.0f : half),
               shape->y + shape->height - (shape->open == PadSide::bottom ? 0.0f : half));
    ImDrawList* list = ImGui::GetWindowDrawList();
    if (shape->open == PadSide::none)
    {
        list->AddRect(min, max, retro_ui_color_imgui(argb), radius, shape->pixel);
        return;
    }
    // From one end of the open side round to the other: a square corner, two arcs, a square corner.
    int32_t first = shape->open == PadSide::top ? 1 : shape->open == PadSide::right ? 2 : shape->open == PadSide::bottom ? 3 : 0;
    path_corner(list, first, min, max, 0.0f);
    path_corner(list, (first + 1) % 4, min, max, radius);
    path_corner(list, (first + 2) % 4, min, max, radius);
    path_corner(list, (first + 3) % 4, min, max, 0.0f);
    list->PathStroke(retro_ui_color_imgui(argb), shape->pixel);
}

void pad_shape_fill(const PadShape* shape, uint32_t argb)
{
    if (shape->smooth)
    {
        ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(shape->x, shape->y), ImVec2(shape->x + shape->width, shape->y + shape->height),
                                                  retro_ui_color_imgui(argb), shape->radius, round_corners(shape->open));
        return;
    }
    fill_steps(shape, argb);
}

void pad_shape_outline(const PadShape* shape, uint32_t argb)
{
    if (shape->smooth)
    {
        outline_smooth(shape, argb);
        return;
    }
    outline_steps(shape, argb);
}
