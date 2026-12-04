#include "loading_view.h"

void loading_view_bar_fill(float progress, uint64_t now_ms, float width, float* x, float* lit)
{
    if (progress >= 0.0f)
    {
        float done = progress > 1.0f ? 1.0f : progress;
        *x = 0.0f;
        *lit = static_cast<float>(static_cast<int32_t>(width * done));   // whole retro pixels
        return;
    }
    // Unknown: a block goes across and back, at an even speed.
    float block = LOADING_VIEW_BLOCK < width ? LOADING_VIEW_BLOCK : width;
    float room = width - block;
    uint64_t half = LOADING_VIEW_SLIDE_MS / 2;
    uint64_t at = now_ms % LOADING_VIEW_SLIDE_MS;
    float part = at < half ? static_cast<float>(at) / static_cast<float>(half)
                           : static_cast<float>(LOADING_VIEW_SLIDE_MS - at) / static_cast<float>(half);
    *x = static_cast<float>(static_cast<int32_t>(room * part));
    *lit = block;
}

void loading_view_draw(const TouchUi* ui, const LoadingViewState* state)
{
    touch_ui_begin_screen(ui, "##loading_view");
    float width = touch_ui_width(ui);
    float height = touch_ui_height(ui);
    const char* title = state->title != nullptr ? state->title : "";
    float title_height = touch_ui_text_height(ui, TouchText::big);
    float text_height = state->text != nullptr ? touch_ui_text_height(ui, TouchText::normal) : 0.0f;
    constexpr float GAP = 8.0f;
    float block_height = title_height + GAP + text_height + GAP + LOADING_VIEW_BAR_HEIGHT;
    float y = static_cast<float>(static_cast<int32_t>((height - block_height) * 0.5f));

    float title_width = touch_ui_text_width(ui, title, TouchText::big);
    touch_ui_text(ui, static_cast<float>(static_cast<int32_t>((width - title_width) * 0.5f)), y, title,
                  ui->palette.text, TouchText::big);
    y += title_height + GAP;
    if (state->text != nullptr)
    {
        float text_width = touch_ui_text_width(ui, state->text, TouchText::normal);
        touch_ui_text(ui, static_cast<float>(static_cast<int32_t>((width - text_width) * 0.5f)), y, state->text,
                      ui->palette.text_disabled, TouchText::normal);
        y += text_height + GAP;
    }

    // The bar: an edge in the text's color, lit inside in the highlight's.
    float bar_width = LOADING_VIEW_BAR_WIDTH < width - 16.0f ? LOADING_VIEW_BAR_WIDTH : width - 16.0f;
    float bar_x = static_cast<float>(static_cast<int32_t>((width - bar_width) * 0.5f));
    touch_ui_outline(ui, bar_x, y, bar_width, LOADING_VIEW_BAR_HEIGHT, 1.0f, ui->palette.text);
    float inside = bar_width - 4.0f;   // a retro pixel of edge and one of space each side
    float lit_x = 0.0f;
    float lit = 0.0f;
    loading_view_bar_fill(state->progress, state->now_ms, inside, &lit_x, &lit);
    if (lit > 0.0f)
    {
        touch_ui_rect(ui, bar_x + 2.0f + lit_x, y + 2.0f, lit, LOADING_VIEW_BAR_HEIGHT - 4.0f, ui->palette.highlight);
    }
    touch_ui_end_screen();
}
