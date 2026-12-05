// The CONTINUE card on a phone: the card (upright) and the cover (sideways). The
// panel's geometry and the desktop panel are in continue_view.cpp.

#include "continue_view.h"

#include <cmath>

#include "retro_ui.h"
#include "touch_ui.h"

// The phone's card, in retro pixels of the touch UI.
constexpr float CARD_PADDING        = 6.0f;
constexpr float CARD_GAP            = 3.0f;
constexpr float CARD_BUTTON         = CONTINUE_VIEW_PHONE_BUTTON;
// The sideways card: the band over the picture's bottom.
constexpr float COVER_PADDING       = 5.0f;
constexpr float COVER_GAP           = 2.0f;
constexpr float COVER_SIDE_MIN      = 190.0f;  // a band this wide has its buttons at its right
constexpr float COVER_BUTTON_WIDTH  = 76.0f;
constexpr uint32_t COVER_BAND_ALPHA = 0xF2000000u;   // the cover's band: the theme's title-bar color, nearly opaque (r2a066)

static double card_aspect(const ContinueViewCard* card)
{
    if (card->aspect_width > 0 && card->aspect_height > 0)
    {
        return static_cast<double>(card->aspect_width) / static_cast<double>(card->aspect_height);
    }
    return 4.0 / 3.0;
}

// The card's main button: whether it was pressed (held, if it must be).
static bool first_button(const TouchUi* ui, const ContinueViewCard* card, float x, float y, float width)
{
    char held[64] = {};
    const char* label = continue_view_first_label(card, held, sizeof(held));
    bool tapped = touch_ui_button(ui, "##continue_first", x, y, width, CARD_BUTTON, label, TouchButton::primary,
                                  TouchText::normal);
    return continue_view_first_pressed(card, tapped);
}

// --- The phone's card -------------------------------------------------------

void continue_view_card_picture_size(const ContinueViewCard* card, float width, float* picture_width,
                                     float* picture_height)
{
    // The card's whole width, any size (sharp bilinear takes the fraction),
    // but never taller than the card is wide (a DS's two screens): narrower
    // then, centered on black. Shorter again when a height is imposed.
    double aspect = card_aspect(card);
    double fit_width = static_cast<double>(width);
    double fit_height = fit_width / aspect;
    double max_height = static_cast<double>(width);
    if (card->picture_max_height > 0.0f && static_cast<double>(card->picture_max_height) < max_height)
    {
        max_height = static_cast<double>(card->picture_max_height);
    }
    if (fit_height > max_height)
    {
        fit_height = max_height;
        fit_width = fit_height * aspect;
    }
    *picture_width = static_cast<float>(fit_width > 1.0 ? fit_width : 1.0);
    *picture_height = static_cast<float>(fit_height > 1.0 ? fit_height : 1.0);
}

float continue_view_card_height(const TouchUi* ui, const ContinueViewCard* card, float width)
{
    float inner = width - 2.0f * CARD_PADDING;
    float picture_width = 0.0f;
    float picture_height = 0.0f;
    continue_view_card_picture_size(card, width, &picture_width, &picture_height);
    float line = touch_ui_text_height(ui, TouchText::normal);
    float content = picture_height + CARD_PADDING + touch_ui_text_wrapped_height(ui, inner, card->game, TouchText::normal) +
                    CARD_GAP + line + CARD_GAP + line;
    if (card->reason[0] != '\0')
    {
        content += CARD_GAP + touch_ui_text_wrapped_height(ui, inner, card->reason, TouchText::normal);
    }
    content += CARD_GAP + CARD_BUTTON;
    return content + CARD_PADDING;   // the picture at the top edge, no padding above
}

ContinueViewButton continue_view_draw_card(const TouchUi* ui, const ContinueViewCard* card, float x, float y,
                                           float width, float* height)
{
    ContinueViewButton pressed = ContinueViewButton::none;
    const RetroUiPalette* palette = &ui->palette;
    float inner = width - 2.0f * CARD_PADDING;
    float picture_width = 0.0f;
    float picture_height = 0.0f;
    continue_view_card_picture_size(card, width, &picture_width, &picture_height);
    float line = touch_ui_text_height(ui, TouchText::normal);
    float card_height = continue_view_card_height(ui, card, width);
    *height = card_height;

    touch_ui_rect(ui, x, y, width, card_height, palette->field_face);
    float picture_x = x + (width - picture_width) * 0.5f;
    float top = y;
    touch_ui_rect(ui, x, top, width, picture_height, 0xFF000000u);   // bars beside a narrower picture
    if (card->texture != 0)
    {
        touch_ui_image_smooth(ui, card->texture, picture_x, top, picture_width, picture_height, card->u_max,
                              card->v_max);
    }
    top += picture_height + CARD_PADDING;
    float text_x = x + CARD_PADDING;
    top += touch_ui_text_wrapped(ui, text_x, top, inner, card->game, retro_ui_text_on(palette->field_face), TouchText::normal) +
           CARD_GAP;
    touch_ui_text(ui, text_x, top, card->core, palette->text_disabled, TouchText::normal);
    top += line;
    top += CARD_GAP;
    touch_ui_text(ui, text_x, top, card->when, palette->text_disabled, TouchText::normal);
    top += line;
    if (card->reason[0] != '\0')
    {
        top += CARD_GAP;
        top += touch_ui_text_wrapped(ui, text_x, top, inner, card->reason, palette->text, TouchText::normal);
    }
    top += CARD_GAP;
    if (card->second_label[0] == '\0')
    {
        if (first_button(ui, card, text_x, top, inner))
        {
            pressed = card->first;
        }
    }
    else
    {
        float half = std::floor((inner - CARD_GAP) * 0.5f);
        if (first_button(ui, card, text_x, top, half))
        {
            pressed = card->first;
        }
        if (touch_ui_button(ui, "##continue_second", text_x + inner - half, top, half, CARD_BUTTON,
                            card->second_label, TouchButton::normal, TouchText::normal))
        {
            pressed = card->second;
        }
    }
    return pressed;
}

// --- The phone on its side: the picture is the card, the words on a band ----

void continue_view_cover_picture_size(const ContinueViewCard* card, float max_width, float max_height,
                                      float* picture_width, float* picture_height)
{
    double aspect = card_aspect(card);
    double fit_height = static_cast<double>(max_height);
    double fit_width = fit_height * aspect;
    if (fit_width > static_cast<double>(max_width))
    {
        fit_width = static_cast<double>(max_width);
        fit_height = fit_width / aspect;
    }
    *picture_width = static_cast<float>(fit_width > 1.0 ? fit_width : 1.0);
    *picture_height = static_cast<float>(fit_height > 1.0 ? fit_height : 1.0);
}

// The band's words, top down, `width` wide: the name (two lines at most, one
// when the first button is held),
// the core, when, the line (the band stays short);
// their height. Nothing drawn when `draw` is false.
static float cover_words(const TouchUi* ui, const ContinueViewCard* card, float x, float y, float width, bool draw)
{
    const RetroUiPalette* palette = &ui->palette;
    float line = touch_ui_text_height(ui, TouchText::normal);
    float name = touch_ui_text_wrapped_height(ui, width, card->game, TouchText::normal);
    bool one_line = card->first_hold_seconds > 0.0f;   // the warning needs the room
    float name_max = one_line ? line : 2.0f * line;
    name = name < name_max ? name : name_max;
    if (draw && one_line)
    {
        touch_ui_text_fit(ui, x, y, width, card->game, retro_ui_text_on(palette->bar_face), TouchText::normal);
    }
    else if (draw)
    {
        touch_ui_push_clip(ui, x, y, width, name);
        touch_ui_text_wrapped(ui, x, y, width, card->game, retro_ui_text_on(palette->bar_face), TouchText::normal);
        touch_ui_pop_clip();
    }
    float top = y + name;
    const char* lines[3] = {card->core, card->when, card->reason};
    uint32_t colors[3] = {palette->text_disabled, palette->text_disabled, palette->text};
    for (int32_t i = 0; i < 3; i++)
    {
        if (lines[i][0] == '\0')
        {
            continue;
        }
        top += COVER_GAP;
        if (draw)
        {
            top += touch_ui_text_wrapped(ui, x, top, width, lines[i], colors[i], TouchText::normal);
        }
        else
        {
            top += touch_ui_text_wrapped_height(ui, width, lines[i], TouchText::normal);
        }
    }
    return top - y;
}

ContinueViewButton continue_view_draw_cover(const TouchUi* ui, const ContinueViewCard* card, float x, float y,
                                            float max_width, float max_height, float* width)
{
    ContinueViewButton pressed = ContinueViewButton::none;
    float picture_width = 0.0f;
    float picture_height = 0.0f;
    continue_view_cover_picture_size(card, max_width, max_height, &picture_width, &picture_height);
    *width = picture_width;
    touch_ui_rect(ui, x, y, picture_width, picture_height, 0xFF000000u);
    if (card->texture != 0)
    {
        touch_ui_image_smooth(ui, card->texture, x, y, picture_width, picture_height, card->u_max, card->v_max);
    }

    // Wide enough: the buttons at the band's right, the words at its left.
    // Narrow (a DS): the words, then the buttons across.
    bool two = card->second_label[0] != '\0';
    float inner = picture_width - 2.0f * COVER_PADDING;
    bool side = inner >= COVER_SIDE_MIN;
    float words_width = side ? inner - COVER_BUTTON_WIDTH - COVER_PADDING : inner;
    float words = cover_words(ui, card, 0.0f, 0.0f, words_width, false);
    float buttons = side && two ? 2.0f * CARD_BUTTON + COVER_GAP : CARD_BUTTON;
    float band = side ? (words > buttons ? words : buttons) : words + COVER_PADDING + CARD_BUTTON;
    band += 2.0f * COVER_PADDING;
    band = band < picture_height ? band : picture_height;
    float band_y = y + picture_height - band;
    touch_ui_rect(ui, x, band_y, picture_width, band, retro_ui_color_set_alpha(ui->palette.bar_face, COVER_BAND_ALPHA));

    float text_x = x + COVER_PADDING;
    cover_words(ui, card, text_x, band_y + COVER_PADDING, words_width, true);
    float button_x = side ? x + picture_width - COVER_PADDING - COVER_BUTTON_WIDTH : text_x;
    float button_width = side ? COVER_BUTTON_WIDTH : inner;
    float button_y = y + picture_height - COVER_PADDING - CARD_BUTTON;
    float first_x = button_x;
    float first_y = button_y;
    float first_width = button_width;
    float second_x = button_x;
    float second_y = button_y;
    float second_width = button_width;
    if (two && side)
    {
        first_y = button_y - CARD_BUTTON - COVER_GAP;   // the first above the second
    }
    else if (two)
    {
        first_width = std::floor((inner - COVER_GAP) * 0.5f);
        second_width = first_width;
        second_x = text_x + inner - second_width;
    }
    if (first_button(ui, card, first_x, first_y, first_width))
    {
        pressed = card->first;
    }
    if (two && touch_ui_button(ui, "##continue_second", second_x, second_y, second_width, CARD_BUTTON,
                               card->second_label, TouchButton::normal, TouchText::normal))
    {
        pressed = card->second;
    }
    return pressed;
}
