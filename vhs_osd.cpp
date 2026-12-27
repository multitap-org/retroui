// The VHS look's words and tracking bar (vhs_osd.h).

#include "vhs_osd.h"

#include <cmath>
#include <cstdio>

#include "imgui.h"
#include "retro_ui_internal.h"

constexpr float MARGIN_X = 0.08f;    // of the picture
constexpr float MARGIN_Y = 0.07f;
constexpr float TEXT_SIZES = 160.0f; // a picture this many retro pixels wide has text at 1x
constexpr float LINE = 7.0f;         // retro pixels
constexpr float LINE_STEP = 10.0f;
constexpr float GAP = 6.0f;          // between the text and the bar, at least
constexpr float BAR_LEAST = 0.2f;    // the text gets smaller before the bar is shorter than this
constexpr uint32_t WHITE = 0xFFFFFFFFu;
constexpr uint32_t BLACK = 0xFF000000u;
constexpr uint32_t BAR_FACE = 0x80000000u;

void vhs_osd_time(int64_t seconds, bool back, char* text, size_t size)
{
    int64_t shown = seconds < 0 ? -seconds : seconds;
    char sign = back ? '-' : '+';
    int hours = static_cast<int>(shown / 3600);
    int minutes = static_cast<int>(shown / 60 % 60);
    int rest = static_cast<int>(shown % 60);
    if (hours > 0)
    {
        std::snprintf(text, size, "%c%d:%02d:%02d", sign, hours, minutes, rest);
    }
    else
    {
        std::snprintf(text, size, "%c%d:%02d", sign, minutes, rest);
    }
}

void vhs_osd_fill(VhsOsd* osd, const VhsEffect* effect, const VhsOsdWords* words, const VhsOsdFacts* facts)
{
    osd->top_left[0] = '\0';
    osd->top_right[0][0] = '\0';
    osd->top_right[1][0] = '\0';
    osd->bottom_left[0] = '\0';
    osd->bar_width = 0.0f;
    osd->marker = effect->marker;
    osd->alpha = effect->level;
    switch (effect->mode)
    {
    case VhsMode::none:
        osd->alpha = 0.0f;
        break;
    case VhsMode::connecting:
    case VhsMode::signal_back:
        std::snprintf(osd->top_left, sizeof(osd->top_left), "%s \xE2\x96\xB6", words->play);
        std::snprintf(osd->bottom_left, sizeof(osd->bottom_left), "%s",
                      effect->mode == VhsMode::connecting ? words->connecting : words->signal_back);
        osd->bar_width = VHS_OSD_BAR;
        break;
    case VhsMode::reconnecting:
        std::snprintf(osd->top_left, sizeof(osd->top_left), "%s", words->pause);
        std::snprintf(osd->top_right[0], sizeof(osd->top_right[0]), "%s", words->weak_signal);
        std::snprintf(osd->top_right[1], sizeof(osd->top_right[1]), "%s %u MS", words->ping, static_cast<unsigned>(facts->ping_ms));
        if (facts->seconds_left > 0)
        {
            std::snprintf(osd->bottom_left, sizeof(osd->bottom_left), "%s %u", words->reconnecting,
                          static_cast<unsigned>(facts->seconds_left));
        }
        else
        {
            std::snprintf(osd->bottom_left, sizeof(osd->bottom_left), "%s", words->reconnecting);
        }
        osd->bar_width = VHS_OSD_BAR_SHORT;
        break;
    case VhsMode::rewind:
        std::snprintf(osd->top_left, sizeof(osd->top_left), "\xE2\x97\x80\xE2\x97\x80 %s", words->rewind);
        vhs_osd_time(static_cast<int64_t>(facts->seconds), true, osd->bottom_left, sizeof(osd->bottom_left));
        osd->bar_width = VHS_OSD_BAR;
        break;
    case VhsMode::fast_forward:
        // No bar: nothing to measure against.
        std::snprintf(osd->top_left, sizeof(osd->top_left), "\xE2\x96\xB6\xE2\x96\xB6 %s", words->fast_forward);
        vhs_osd_time(static_cast<int64_t>(facts->seconds), false, osd->bottom_left, sizeof(osd->bottom_left));
        break;
    case VhsMode::play:
        std::snprintf(osd->top_left, sizeof(osd->top_left), "%s \xE2\x96\xB6", words->play);
        break;
    case VhsMode::slow_motion:
        std::snprintf(osd->top_left, sizeof(osd->top_left), "\xE2\x96\xB6 %s", words->slow_motion);
        break;
    }
}

// Text with the recorder's shadow, one retro pixel down and right.
static void shadowed_text(float x, float y, const char* text, float block, float alpha)
{
    float left = std::floor(x);
    float top = std::floor(y);
    retro_ui_layer_text(left + block, top + block, text, retro_ui_color_with_alpha(BLACK, alpha));
    retro_ui_layer_text(left, top, text, retro_ui_color_with_alpha(WHITE, alpha));
}

// The widest whole text size that leaves room for the bar beside the text.
static int32_t text_scale(const VhsOsd* osd, RetroUiFont* pixel_font, float inner)
{
    float across = osd->height * 4.0f / 3.0f < osd->width ? osd->height * 4.0f / 3.0f : osd->width;
    int32_t scale = static_cast<int32_t>(across / TEXT_SIZES);
    scale = scale < 1 ? 1 : scale;
    while (scale > 1)
    {
        retro_ui_internal_push_true_pixel_font(pixel_font, static_cast<float>(scale));
        float bar = osd->bar_width > 0.0f ? BAR_LEAST * osd->width + GAP * static_cast<float>(scale) : 0.0f;
        float bottom = retro_ui_layer_text_width(osd->bottom_left) + bar;
        float right = retro_ui_layer_text_width(osd->top_right[0]);
        float second = retro_ui_layer_text_width(osd->top_right[1]);
        right = second > right ? second : right;
        float top = retro_ui_layer_text_width(osd->top_left) + right + (right > 0.0f ? GAP * static_cast<float>(scale) : 0.0f);
        ImGui::PopFont();
        if (bottom <= inner && top <= inner)
        {
            break;
        }
        scale--;
    }
    return scale;
}

static void draw_bar(const VhsOsd* osd, float right, float bottom, float room, float block)
{
    float width = osd->bar_width * osd->width;
    width = std::floor(width < room ? width : room);
    float height = LINE * block;
    if (width < 6.0f * block)
    {
        return;
    }
    float x = std::floor(right - width);
    float y = std::floor(bottom - height);
    retro_ui_layer_outline(x + block, y + block, width, height, block, retro_ui_color_with_alpha(BLACK, osd->alpha));
    retro_ui_layer_rect(x, y, width, height, retro_ui_color_with_alpha(BAR_FACE, osd->alpha));
    retro_ui_layer_outline(x, y, width, height, block, retro_ui_color_with_alpha(WHITE, osd->alpha));
    float marker = osd->marker < 0.0f ? 0.0f : osd->marker > 1.0f ? 1.0f : osd->marker;
    float mark_width = 2.0f * block;
    float travel = width - 4.0f * block - mark_width;
    retro_ui_layer_rect(std::floor(x + 2.0f * block + marker * travel), y + 2.0f * block, mark_width, height - 4.0f * block,
                        retro_ui_color_with_alpha(WHITE, osd->alpha));
}

void vhs_osd_draw(const VhsOsd* osd, RetroUiFont* pixel_font)
{
    if (osd->alpha <= 0.0f || osd->width < 16.0f || osd->height < 16.0f)
    {
        return;
    }
    float left = osd->x + MARGIN_X * osd->width;
    float right = osd->x + (1.0f - MARGIN_X) * osd->width;
    float top = osd->y + MARGIN_Y * osd->height;
    float bottom = osd->y + (1.0f - MARGIN_Y) * osd->height;
    int32_t scale = text_scale(osd, pixel_font, right - left);
    float block = static_cast<float>(scale);
    retro_ui_internal_push_true_pixel_font(pixel_font, block);
    retro_ui_internal_true_pixel_sampler();
    retro_ui_layer_clip(osd->x, osd->y, osd->width, osd->height);

    shadowed_text(left, top, osd->top_left, block, osd->alpha);
    for (uint32_t i = 0; i < 2; i++)
    {
        const char* text = osd->top_right[i];
        shadowed_text(right - retro_ui_layer_text_width(text), top + static_cast<float>(i) * LINE_STEP * block, text, block, osd->alpha);
    }
    shadowed_text(left, bottom - LINE * block, osd->bottom_left, block, osd->alpha);
    if (osd->bar_width > 0.0f)
    {
        draw_bar(osd, right, bottom, right - left - retro_ui_layer_text_width(osd->bottom_left) - GAP * block, block);
    }

    retro_ui_layer_unclip();
    retro_ui_internal_use_linear_sampler();
    ImGui::PopFont();
}
