// Color helpers (ARGB in ImGui's forms, alpha, darker) and the ease-out curve.
// The other parts of the UI are listed in retro_ui.h.

#include "retro_ui.h"

#include <cmath>

#include "imgui.h"

ImVec4 retro_ui_color_vec4(uint32_t argb)
{
    return ImVec4(static_cast<float>((argb >> 16) & 0xFFu) / 255.0f, static_cast<float>((argb >> 8) & 0xFFu) / 255.0f,
                  static_cast<float>(argb & 0xFFu) / 255.0f, static_cast<float>(argb >> 24) / 255.0f);
}

uint32_t retro_ui_color_imgui(uint32_t argb)
{
    return IM_COL32((argb >> 16) & 0xFFu, (argb >> 8) & 0xFFu, argb & 0xFFu, (argb >> 24) & 0xFFu);
}

uint32_t retro_ui_color_with_alpha(uint32_t argb, float alpha)
{
    float a = static_cast<float>(argb >> 24) * alpha;
    uint32_t faded = static_cast<uint32_t>(a < 0.0f ? 0.0f : (a > 255.0f ? 255.0f : a));
    return (argb & 0x00FFFFFFu) | (faded << 24);
}

uint32_t retro_ui_color_set_alpha(uint32_t argb, uint32_t alpha)
{
    return (argb & 0x00FFFFFFu) | (alpha & 0xFF000000u);
}

uint32_t retro_ui_color_darker(uint32_t argb)
{
    uint32_t out = argb & 0xFF000000u;
    for (int shift = 0; shift <= 16; shift += 8)
    {
        uint32_t channel = ((argb >> shift) & 0xFFu) * 7u / 10u;
        out |= channel << shift;
    }
    return out;
}

uint32_t retro_ui_color_between(uint32_t a, uint32_t b)
{
    uint32_t mixed = 0xFF000000u;
    for (uint32_t shift = 0; shift < 24; shift += 8)
    {
        uint32_t channel = (((a >> shift) & 0xFFu) + ((b >> shift) & 0xFFu)) / 2u;
        mixed |= channel << shift;
    }
    return mixed;
}

uint32_t retro_ui_menu_disabled_on_palette(const RetroUiPalette* palette)
{
    return retro_ui_color_between(palette->text, palette->menu_face);
}

float retro_ui_ease_out(uint64_t now_ms, uint64_t started_ms, uint64_t duration_ms)
{
    if (duration_ms == 0 || now_ms < started_ms || now_ms - started_ms >= duration_ms)
    {
        return 1.0f;
    }
    float t = static_cast<float>(now_ms - started_ms) / static_cast<float>(duration_ms);
    return 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
}

// Relative luminance (sRGB, as WCAG's), 0..1.
static float luminance(uint32_t argb)
{
    float channels[3] = {static_cast<float>((argb >> 16) & 0xFFu) / 255.0f, static_cast<float>((argb >> 8) & 0xFFu) / 255.0f,
                         static_cast<float>(argb & 0xFFu) / 255.0f};
    for (uint32_t i = 0; i < 3; i++)
    {
        float c = channels[i];
        channels[i] = c <= 0.03928f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f);
    }
    return 0.2126f * channels[0] + 0.7152f * channels[1] + 0.0722f * channels[2];
}

static float contrast(uint32_t a, uint32_t b)
{
    float la = luminance(a);
    float lb = luminance(b);
    return la > lb ? (la + 0.05f) / (lb + 0.05f) : (lb + 0.05f) / (la + 0.05f);
}

uint32_t retro_ui_face_color(RetroUiFace face)
{
    const RetroUiPalette* palette = retro_ui_palette();
    switch (face)
    {
    case RetroUiFace::none: return palette->button_face;
    case RetroUiFace::a:    return palette->face_a;
    case RetroUiFace::b:    return palette->face_b;
    case RetroUiFace::x:    return palette->face_x;
    case RetroUiFace::y:    return palette->face_y;
    }
    return palette->button_face;
}

uint32_t retro_ui_player_color(uint32_t player)
{
    const RetroUiPalette* palette = retro_ui_palette();
    const uint32_t colors[4] = {palette->player_1, palette->player_2, palette->player_3, palette->player_4};
    uint32_t color = colors[player % 4];
    return player < 4 ? color : retro_ui_color_between(color, 0xFFFFFFFFu);
}

uint32_t retro_ui_color_on(uint32_t face)
{
    const RetroUiPalette* palette = retro_ui_palette();
    return contrast(palette->text_highlight, face) >= contrast(palette->panel_dark, face) ? palette->text_highlight : palette->panel_dark;
}

uint32_t retro_ui_chosen_tab_color(const RetroUiPalette* palette)
{
    constexpr float TAB_CONTRAST_LEAST = 1.2f;   // under it two tabs side by side look the same
    if (contrast(palette->bar_face, palette->bar_dark) >= TAB_CONTRAST_LEAST)
    {
        return palette->bar_face;
    }
    return retro_ui_color_between(palette->highlight, palette->panel_face);
}

uint32_t retro_ui_widget_backdrop()
{
    return (retro_ui_palette()->bar_face & 0x00FFFFFFu) | 0xCC000000u;
}

uint32_t retro_ui_panel_backdrop()
{
    return retro_ui_palette()->bar_face | 0xFF000000u;
}

bool retro_ui_color_reads_on(uint32_t text, uint32_t surface)
{
    return contrast(text, surface) >= 4.5f;
}

uint32_t retro_ui_text_on_palette(const RetroUiPalette* palette, uint32_t surface)
{
    const uint32_t choices[3] = {palette->text_highlight, palette->text, palette->panel_dark};
    uint32_t best = choices[0];
    for (uint32_t i = 0; i < 3; i++)
    {
        if (retro_ui_color_reads_on(choices[i], surface))
        {
            return choices[i];
        }
        best = contrast(choices[i], surface) > contrast(best, surface) ? choices[i] : best;
    }
    return best;
}

uint32_t retro_ui_text_on(uint32_t surface)
{
    return retro_ui_text_on_palette(retro_ui_palette(), surface);
}

// `mark` when it shows on `surface`, else what reads there.
static uint32_t mark_on(const RetroUiPalette* palette, uint32_t mark, uint32_t surface)
{
    constexpr float MARK_CONTRAST_LEAST = 1.5f;
    return contrast(mark, surface) >= MARK_CONTRAST_LEAST ? mark : retro_ui_text_on_palette(palette, surface);
}

uint32_t retro_ui_check_on_palette(const RetroUiPalette* palette, uint32_t box)
{
    return mark_on(palette, palette->control, box);
}

uint32_t retro_ui_ring_on_palette(const RetroUiPalette* palette, uint32_t face)
{
    return mark_on(palette, palette->check, face);
}

uint32_t retro_ui_ring_on(uint32_t face)
{
    return retro_ui_ring_on_palette(retro_ui_palette(), face);
}

uint32_t retro_ui_rest_text(const RetroUiPalette* palette, bool pressed)
{
    return !pressed && palette->button_idle != palette->button_face ? palette->button_idle_text : palette->button_text;
}

uint32_t retro_ui_check_on(uint32_t box)
{
    return retro_ui_check_on_palette(retro_ui_palette(), box);
}
