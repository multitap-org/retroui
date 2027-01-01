#include "hud_chip.h"

#include <cmath>

#include "retro_ui.h"

void hud_chip_show(HudChip* chip, uint64_t now_ms, uint64_t for_ms)
{
    chip->shown = true;
    chip->since_ms = now_ms;
    chip->for_ms = for_ms;
}

void hud_chip_hide(HudChip* chip)
{
    chip->shown = false;
}

bool hud_chip_update(HudChip* chip, uint64_t now_ms)
{
    if (!chip->shown || chip->for_ms == 0)
    {
        return chip->shown;
    }
    if (now_ms < chip->since_ms || now_ms - chip->since_ms >= chip->for_ms)
    {
        chip->shown = false;
    }
    return chip->shown;
}

float hud_chip_alpha(const HudChip* chip, uint64_t now_ms)
{
    if (!chip->shown || chip->for_ms == 0 || now_ms < chip->since_ms)
    {
        return 1.0f;
    }
    uint64_t age = now_ms - chip->since_ms;
    uint64_t fade = chip->for_ms < HUD_CHIP_FADE_MS ? chip->for_ms : HUD_CHIP_FADE_MS;
    uint64_t fade_from = chip->for_ms - fade;
    if (age <= fade_from)
    {
        return 1.0f;
    }
    float left = 1.0f - static_cast<float>(age - fade_from) / static_cast<float>(fade);
    return left < 0.0f ? 0.0f : left;
}

float hud_chip_width(const TouchUi* ui, const char* text)
{
    float width = std::ceil(touch_ui_text_width(ui, text, TouchText::big)) + 2.0f * HUD_CHIP_PADDING;
    return width > HUD_CHIP_SIZE ? width : HUD_CHIP_SIZE;
}

bool hud_chip_draw(HudChip* chip, const TouchUi* ui, const char* id, const char* text, float x, float y,
                   uint64_t now_ms)
{
    if (!hud_chip_update(chip, now_ms))
    {
        return false;
    }
    float alpha = hud_chip_alpha(chip, now_ms);
    float width = hud_chip_width(ui, text);
    float height = HUD_CHIP_SIZE;
    bool held = false;
    bool tapped = touch_ui_area(ui, id, x, y, width, height, &held, TouchNav::reachable);
    // The HUD state icons' colors (hud_view): highlight face, darker lip.
    uint32_t face = retro_ui_color_with_alpha(ui->palette.highlight, alpha);
    uint32_t lip = retro_ui_color_with_alpha(retro_ui_color_darker(ui->palette.highlight), alpha);
    uint32_t ink = retro_ui_color_with_alpha(ui->palette.text_highlight, alpha);
    float top = held ? y + HUD_CHIP_LIP : y;
    if (held)
    {
        touch_ui_face(ui, x, top, width, height - HUD_CHIP_LIP, face);
    }
    else
    {
        touch_ui_lipped_face(ui, x, y, width, height, HUD_CHIP_LIP, face, lip);
    }
    float text_width = touch_ui_text_width(ui, text, TouchText::big);
    touch_ui_text(ui, x + (width - text_width) * 0.5f,
                  touch_ui_centered_text_y(ui, top, height - HUD_CHIP_LIP, TouchText::big), text, ink, TouchText::big);
    if (tapped)
    {
        hud_chip_hide(chip);
    }
    return tapped;
}
