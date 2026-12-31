#include "shader_check_view.h"

#include <cmath>
#include <cstdio>

#include "imgui.h"

#include "retro_ui.h"
#include "retro_ui_controls.h"
#include "touch_ui.h"

constexpr size_t WORDS_MAX = 512;   // the preset's name and what is said of it, in bytes

// The answer time is up: REVERT happens by itself (a clock that went back
// does not count).
static bool timed_out(uint64_t asked_ms, uint64_t now_ms)
{
    return now_ms >= asked_ms && now_ms - asked_ms >= SHADER_CHECK_ANSWER_MS;
}

// ---------------------------------------------------------------------------
// The window
// ---------------------------------------------------------------------------

constexpr float WINDOW_WIDTH  = 300.0f;   // retro pixels, never wider than the screen
constexpr float WINDOW_MARGIN = 4.0f;     // left free at each side then

// KEEP and REVERT, which counts down: big ones low on a page's screen (REVERT
// comes by itself: lighter), at the right of a window.
static ShaderCheckChoice draw_answers(const ShaderCheckText* text, uint64_t asked_ms, uint64_t now_ms)
{
    char revert[128] = {};
    std::snprintf(revert, sizeof(revert), text->revert, retro_ui_seconds_left(now_ms, asked_ms, SHADER_CHECK_ANSWER_MS));
    int32_t pressed = -1;
    if (retro_ui_page_mode())
    {
        RetroUiModalButton buttons[2] = {};
        buttons[0].id = "keep";
        buttons[0].label = text->keep;
        buttons[1].id = "revert";
        buttons[1].label = revert;
        buttons[1].primary = true;
        pressed = retro_ui_modal_buttons(buttons, 2);
    }
    else
    {
        RetroUiEndButton buttons[2] = {};
        buttons[0].id = "keep";
        buttons[0].label = text->keep;
        buttons[1].id = "revert";
        buttons[1].label = revert;
        pressed = retro_ui_end_buttons(buttons, 2, false);
    }
    return pressed == 0 ? ShaderCheckChoice::keep : pressed == 1 ? ShaderCheckChoice::revert : ShaderCheckChoice::none;
}

ShaderCheckChoice shader_check_view_draw_window(ImFont* pixel_font, int32_t scale, const ShaderCheckText* text,
                                                const char* preset, double measured_fps, double target_fps,
                                                uint64_t asked_ms, uint64_t now_ms)
{
    ShaderCheckChoice choice = ShaderCheckChoice::none;
    float block = static_cast<float>(scale);
    retro_ui_push_theme(pixel_font, scale);
    // As tall as its text; on a page, a modal over the whole screen.
    RetroUiWindow window = {};
    window.id = "shader_check";
    window.title = text->title;
    window.width = std::fmin(WINDOW_WIDTH * block, ImGui::GetIO().DisplaySize.x - 2.0f * WINDOW_MARGIN * block);
    window.centered = true;
    window.modal = true;
    window.focus = true;
    bool closed = false;
    if (retro_ui_window_begin(&window, scale, &closed))
    {
        char speed[200] = {};
        std::snprintf(speed, sizeof(speed), text->speed, measured_fps, target_fps);
        char words[WORDS_MAX] = {};
        std::snprintf(words, sizeof(words), "%s %s", preset, speed);
        retro_ui_spacing();
        retro_ui_text_wrapped(words);
        retro_ui_spacing();
        retro_ui_text_wrapped(text->question);
        retro_ui_spacing();
        choice = draw_answers(text, asked_ms, now_ms);
    }
    retro_ui_window_end();
    retro_ui_pop_theme();
    return closed || timed_out(asked_ms, now_ms) ? ShaderCheckChoice::revert : choice;
}

// ---------------------------------------------------------------------------
// The touch sheet (retro pixels)
// ---------------------------------------------------------------------------

constexpr float    SHEET_MARGIN  = 8.0f;
constexpr float    SHEET_PADDING = 8.0f;
constexpr float    SHEET_MAX     = 300.0f;   // a phone on its side gets a card, not a strip
constexpr float    SHEET_BUTTON  = 24.0f;    // 48 dp
constexpr float    SHEET_GAP     = 4.0f;
constexpr uint32_t SHEET_DIM     = 0x59000000u;   // over the screen behind (35%, as the quick menu)

ShaderCheckChoice shader_check_view_draw_sheet(const TouchUi* ui, const ShaderCheckText* text, const char* preset,
                                               double measured_fps, double target_fps, uint64_t asked_ms,
                                               uint64_t now_ms)
{
    ShaderCheckChoice choice = ShaderCheckChoice::none;
    const RetroUiPalette* palette = &ui->palette;
    float screen_width = touch_ui_width(ui);
    float screen_height = touch_ui_height(ui);
    float width = screen_width - 2.0f * SHEET_MARGIN;
    width = std::floor(width < SHEET_MAX ? width : SHEET_MAX);
    float inner = width - 2.0f * SHEET_PADDING;

    char speed[200] = {};
    std::snprintf(speed, sizeof(speed), text->speed, measured_fps, target_fps);
    char words[WORDS_MAX] = {};
    std::snprintf(words, sizeof(words), "%s %s %s", preset, speed, text->question);
    float words_height = touch_ui_text_wrapped_height(ui, inner, words, TouchText::normal);
    float title_height = touch_ui_text_height(ui, TouchText::normal) + SHEET_GAP;
    float height = 2.0f * SHEET_PADDING + title_height + words_height + SHEET_GAP + SHEET_BUTTON;
    float x = std::floor((screen_width - width) * 0.5f);
    float y = std::floor(screen_height - SHEET_MARGIN - height);

    touch_ui_begin_overlay(ui, "##shader_check_sheet");
    touch_ui_rect(ui, 0.0f, 0.0f, screen_width, screen_height, SHEET_DIM);
    touch_ui_rect(ui, x, y, width, height, palette->panel_face);
    float text_x = x + SHEET_PADDING;
    float text_y = y + SHEET_PADDING;
    touch_ui_text(ui, text_x, text_y, text->title, palette->text_highlight, TouchText::normal);
    text_y += title_height;
    text_y += touch_ui_text_wrapped(ui, text_x, text_y, inner, words, palette->text, TouchText::normal) + SHEET_GAP;

    // KEEP, and REVERT (the default: it happens by itself) counting down.
    float half = std::floor((inner - SHEET_GAP) * 0.5f);
    if (touch_ui_button(ui, "##shader_check_keep", text_x, text_y, half, SHEET_BUTTON, text->keep, TouchButton::normal,
                        TouchText::normal))
    {
        choice = ShaderCheckChoice::keep;
    }
    int seconds = retro_ui_seconds_left(now_ms, asked_ms, SHADER_CHECK_ANSWER_MS);
    char revert[128] = {};
    std::snprintf(revert, sizeof(revert), text->revert, seconds);
    if (touch_ui_button(ui, "##shader_check_revert", text_x + inner - half, text_y, half, SHEET_BUTTON, revert,
                        TouchButton::primary, TouchText::normal) ||
        timed_out(asked_ms, now_ms))
    {
        choice = ShaderCheckChoice::revert;
    }
    touch_ui_end_screen();
    return choice;
}
