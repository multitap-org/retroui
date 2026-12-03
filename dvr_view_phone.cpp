// The DVR on a phone (dvr_view.h, "The phone"): touch_ui's look at touch
// size. Draw only, like the desktop's strip: the frontend moves through its
// history and fills the view in.

#include "dvr_view.h"

#include <cmath>
#include <cstdio>
#include <cstring>

#include "imgui.h"
#include "pixel_font_imgui.h"
#include "retro_ui.h"
#include "touch_ui.h"

// Retro pixels (times `scale` window pixels).
constexpr float MARGIN     = 8.0f;    // from the screen's sides
constexpr float GAP        = 6.0f;    // between the panel's rows
constexpr float HEADER     = 13.0f;   // the title chip's line
constexpr float WORDS      = 10.0f;   // a line of words under it
constexpr float CHIP_PAD   = 5.0f;
constexpr float WORD_GAP   = 6.0f;
constexpr float THUMB_GAP  = 4.0f;
constexpr float BORDER     = 1.0f;
constexpr float LABEL      = 10.0f;   // a picture's time under it
constexpr float STUB       = 10.0f;   // another timeline's stub above the track
constexpr float TRACK      = 8.0f;
constexpr float SWITCH     = 18.0f;   // SWITCH TIMELINE
constexpr float STEP       = 24.0f;   // the row that moves
constexpr float MAIN       = 42.0f;   // the row that acts (its words may take four lines)
constexpr float EXIT       = 24.0f;   // RESUME GAME
constexpr float SIDE       = 150.0f;  // sideways: the buttons' column
constexpr float TAP_SLOP   = 0.3f;    // a finger that moved less than this (in pictures) tapped
// Picture heights (their widths follow the pictures' aspect).
constexpr float UP_THUMB   = 30.0f;
constexpr float UP_BIG     = 40.0f;
constexpr float SIDE_THUMB = 34.0f;
constexpr float SIDE_BIG   = 44.0f;
constexpr float LINE_GAP   = 2.0f;    // between the lines of a button's words
constexpr float LIP        = 2.0f;    // a button's bottom rows, darker

constexpr uint32_t PANEL       = 0xFF000000u;   // behind the panel: black, like the sides of a game
constexpr uint32_t AFTER_SHADE = 0x99000000u;   // a picture after the cursor, darker

constexpr uint32_t MAX_LINES = 4;     // of a button's words
constexpr size_t   LINE_MAX_BYTES = 48;

// The pictures' sizes.
struct StripSize
{
    float width = 0.0f;       // a picture
    float height = 0.0f;
    float big_width = 0.0f;   // the selected one
    float big_height = 0.0f;
    float step = 0.0f;        // from one picture's middle to the next's
};

static StripSize strip_size(const DvrView* view, bool upright)
{
    StripSize size;
    float aspect = view->aspect > 0.1f ? view->aspect : 8.0f / 7.0f;
    size.height = upright ? UP_THUMB : SIDE_THUMB;
    size.big_height = upright ? UP_BIG : SIDE_BIG;
    size.width = std::floor(size.height * aspect);
    size.big_width = std::floor(size.big_height * aspect);
    size.step = size.width + THUMB_GAP;
    return size;
}

// With room above the pictures for the selected one's edge (it would be
// cut off by the strip's clip otherwise).
static float strip_height(const DvrView* view, bool upright)
{
    StripSize size = strip_size(view, upright);
    return BORDER + size.big_height + BORDER + LABEL + (view->timelines ? STUB : 0.0f) + TRACK;
}

// The header: the title's line, the mode's, the recorded length's, the
// timeline's (with two of them).
static float header_height(const DvrView* view)
{
    return HEADER + 2.0f + WORDS + WORDS + (view->timelines ? WORDS : 0.0f);
}

static float side_column_x(float width)
{
    return width - MARGIN - SIDE;
}

// Upright: what the panel takes under the game.
static float panel_height(const DvrView* view)
{
    float height = GAP + header_height(view) + GAP + strip_height(view, true) + GAP + STEP + TOUCH_UI_GAP + MAIN + GAP + EXIT + MARGIN;
    if (view->timelines)
    {
        height += SWITCH + TOUCH_UI_GAP;
    }
    return height;
}

void dvr_view_phone_areas(const DvrView* view, float width, float height, float game_aspect, DvrPhoneAreas* areas)
{
    *areas = DvrPhoneAreas{};
    areas->upright = height > width;
    float aspect = game_aspect > 0.1f ? game_aspect : 4.0f / 3.0f;
    if (areas->upright)
    {
        // The game keeps its full width at the top (Andrés: full size); the
        // panel under it.
        float room = height - panel_height(view);
        float game = std::floor(width / aspect);
        areas->game_width = width;
        areas->game_height = game < room ? game : room;
        return;
    }
    // Sideways: the game at the left, the strip under it.
    areas->game_width = side_column_x(width) - MARGIN;
    areas->game_height = height - MARGIN - strip_height(view, false) - GAP;
}

// Text ending at `right`.
static void draw_right(const TouchUi* ui, float right, float y, const char* text, uint32_t color)
{
    float width = touch_ui_text_width(ui, text, TouchText::normal);
    touch_ui_text(ui, std::floor(right - width), y, text, color, TouchText::normal);
}

// The title chip and what it does, the cursor's time at the right; then a
// line each: the mode, the recorded length, the timeline.
static void draw_header(const TouchUi* ui, const DvrView* view, const DvrViewText* text, float x, float y, float width)
{
    const RetroUiPalette* palette = &ui->palette;
    float chip = touch_ui_text_width(ui, text->title, TouchText::normal) + 2.0f * CHIP_PAD;
    touch_ui_rect(ui, x, y, chip, HEADER, palette->highlight);
    float text_y = touch_ui_centered_text_y(ui, y, HEADER, TouchText::normal);
    touch_ui_text(ui, x + CHIP_PAD, text_y, text->title, palette->text_highlight, TouchText::normal);
    touch_ui_text(ui, x + chip + WORD_GAP, text_y, text->state, view->playing ? palette->text : palette->text_disabled,
                  TouchText::normal);
    draw_right(ui, x + width, text_y, text->readout, palette->text_highlight);
    y += HEADER + 2.0f;
    touch_ui_text(ui, x, y, text->mode, palette->text, TouchText::normal);
    y += WORDS;
    touch_ui_text(ui, x, y, text->recorded, palette->text_disabled, TouchText::normal);
    y += WORDS;
    touch_ui_text(ui, x, y, text->timeline, retro_ui_color_between(palette->highlight, palette->text), TouchText::normal);
}

// Where the other timeline leaves the track (`fork`): a stub and its tag;
// off the strip, the tag at the edge, pointing out.
static void draw_fork(const TouchUi* ui, const DvrViewText* text, float fork, float x, float width, float track_y)
{
    uint32_t color = retro_ui_color_between(ui->palette.highlight, ui->palette.text);
    bool off_left = fork < x;
    bool off_right = fork > x + width - 1.0f;
    float stub = off_left ? x : (off_right ? x + width - 1.0f : std::floor(fork));
    touch_ui_rect(ui, stub, track_y - STUB, 1.0f, STUB, color);
    char tag[64] = {};
    std::snprintf(tag, sizeof(tag), "%s%s%s", off_left ? "\xE2\x97\x80 " : "", text->fork_tag,
                  off_right ? " \xE2\x96\xB6" : "");   // ◀ / ▶
    float tag_width = touch_ui_text_width(ui, tag, TouchText::normal);
    bool before = stub + 4.0f + tag_width > x + width;
    touch_ui_text(ui, before ? stub - 4.0f - tag_width : stub + 4.0f, track_y - STUB - 1.0f, tag, color, TouchText::normal);
}

// How far from the selected picture's middle a place `away` pictures from it
// is (the bigger selected one pushes the others out).
static float track_offset(const StripSize* size, float away)
{
    float beside = away > 1.0f ? 1.0f : (away < -1.0f ? -1.0f : away);
    return away * size->step + beside * (size->big_width - size->width) * 0.5f;
}

// The pictures along `width`, the selected one bigger in the middle, the
// track under them with the cursor; dragging it moves, a tap on a picture
// goes there.
static void draw_strip(const TouchUi* ui, const DvrView* view, const DvrViewText* text, bool upright, float x, float y,
                       float width, DvrViewInput* input)
{
    const RetroUiPalette* palette = &ui->palette;
    StripSize size = strip_size(view, upright);
    float tall = strip_height(view, upright);
    float block = static_cast<float>(ui->scale);
    float middle = std::floor(x + width * 0.5f);
    float bottom = y + BORDER + size.big_height;   // the pictures stand on one line, the selected edge inside
    touch_ui_push_clip(ui, x, y, width, tall);
    for (uint32_t i = 0; i < view->count; i++)
    {
        float away = static_cast<float>(static_cast<int32_t>(i) - static_cast<int32_t>(view->selected));
        bool selected = i == view->selected;
        float w = selected ? size.big_width : size.width;
        float h = selected ? size.big_height : size.height;
        // Beside the selected one, each a step further (the bigger one pushes them out).
        float center = middle + track_offset(&size, away);
        float left = std::floor(center - w * 0.5f);
        if (left + w < x || left > x + width)
        {
            continue;
        }
        float top = bottom - h;
        uint32_t edge = selected ? 0xFFFFFFFFu : palette->panel_dark;
        if (selected && view->bump_direction != 0)
        {
            edge = DVR_VIEW_BUMP_RED;
        }
        touch_ui_rect(ui, left - BORDER, top - BORDER, w + 2.0f * BORDER, h + 2.0f * BORDER, edge);
        const DvrViewThumb* thumb = &view->thumbs[i];
        if (thumb->texture != 0)
        {
            retro_ui_layer_image(thumb->texture, std::floor(left * block), std::floor(top * block), std::floor(w * block),
                                 std::floor(h * block), thumb->u_max, thumb->v_max, 0xFFFFFFFFu);
        }
        else
        {
            touch_ui_rect(ui, left, top, w, h, palette->panel_face);
        }
        if (thumb->after)
        {
            touch_ui_rect(ui, left, top, w, h, AFTER_SHADE);
        }
        float label_width = touch_ui_text_width(ui, thumb->label, TouchText::normal);
        touch_ui_text(ui, std::floor(center - label_width * 0.5f), bottom + 3.0f, thumb->label,
                      selected ? palette->text_highlight : palette->text_disabled, TouchText::normal);
    }

    // The track, where the other timeline leaves it, and the cursor between
    // two pictures.
    float track_y = bottom + BORDER + LABEL + (view->timelines ? STUB : 0.0f) + 3.0f;
    touch_ui_rect(ui, x, track_y, width, 1.0f, palette->panel_light);
    if (view->timelines)
    {
        float from = view->fork_at - static_cast<float>(view->selected);
        draw_fork(ui, text, middle + track_offset(&size, from), x, width, track_y);
    }
    float cursor_x = std::floor(middle + track_offset(&size, view->between));
    touch_ui_rect(ui, cursor_x - 1.0f, track_y - 3.0f, 2.0f, 7.0f, 0xFFFFFFFFu);
    touch_ui_pop_clip();

    // Fingers: the whole strip is one area (a picture under a finger isn't
    // a button: the finger may drag across them).
    bool held = false;
    bool tapped = touch_ui_area(ui, "##dvr_strip", x, y, width, tall, &held, TouchNav::taps_only);
    const ImGuiIO& io = ImGui::GetIO();
    float step_pixels = size.step * block;
    float from = (io.MousePos.x - io.MouseClickedPos[0].x) / step_pixels;
    if (held)
    {
        input->dragging = true;
        input->drag_from = from;
        input->drag_moved = io.MouseDelta.x / step_pixels;
    }
    if (tapped && std::fabs(from) < TAP_SLOP)
    {
        float down = (io.MouseClickedPos[0].x / block - middle) / size.step;
        int32_t index = static_cast<int32_t>(view->selected) + static_cast<int32_t>(std::lround(down));
        if (index >= 0 && index < static_cast<int32_t>(view->count) && index != static_cast<int32_t>(view->selected))
        {
            input->clicked = index;
        }
    }
}

// `label` broken at spaces into at most MAX_LINES lines no wider than
// `width` (a longer word is its own line).
static uint32_t wrap_label(const TouchUi* ui, const char* label, float width, char lines[MAX_LINES][LINE_MAX_BYTES])
{
    for (uint32_t i = 0; i < MAX_LINES; i++)
    {
        lines[i][0] = '\0';
    }
    uint32_t count = 0;
    const char* word = label;
    while (*word != '\0')
    {
        size_t length = std::strcspn(word, " ");
        char joined[LINE_MAX_BYTES] = {};
        std::snprintf(joined, sizeof(joined), "%s%s%.*s", lines[count], lines[count][0] != '\0' ? " " : "",
                      static_cast<int>(length), word);
        if (lines[count][0] != '\0' && touch_ui_text_width(ui, joined, TouchText::normal) > width && count + 1 < MAX_LINES)
        {
            count++;
            std::snprintf(lines[count], LINE_MAX_BYTES, "%.*s", static_cast<int>(length), word);
        }
        else
        {
            std::snprintf(lines[count], LINE_MAX_BYTES, "%s", joined);
        }
        word += length;
        word += std::strspn(word, " ");
    }
    return count + 1;
}

// A button of the panel: its words over as many lines as they need. One that
// is held fills from the left meanwhile (`fill` 0..1). True when tapped;
// *held while a finger is on it.
static bool panel_button(const TouchUi* ui, const char* id, float x, float y, float width, float height, const char* label,
                         bool lit, float fill, bool* held)
{
    const RetroUiPalette* palette = &ui->palette;
    bool tapped = touch_ui_area(ui, id, x, y, width, height, held, TouchNav::taps_only);   // keys and pads: the frontend's
    uint32_t face = lit ? palette->highlight : palette->button_face;
    float shift = *held ? LIP : 0.0f;   // pushed in: the face down over the lip
    touch_ui_rect(ui, x, y + shift, width, height - shift, retro_ui_color_darker(face));
    touch_ui_rect(ui, x, y + shift, width, height - LIP, face);
    if (fill > 0.0f)
    {
        float part = std::floor(width * (fill > 1.0f ? 1.0f : fill));
        touch_ui_rect(ui, x, y + shift, part, height - LIP, palette->highlight);
    }
    char lines[MAX_LINES][LINE_MAX_BYTES] = {};
    uint32_t count = wrap_label(ui, label, width - 8.0f, lines);
    float widest = 0.0f;
    for (uint32_t i = 0; i < count; i++)
    {
        float wide = touch_ui_text_width(ui, lines[i], TouchText::normal);
        widest = wide > widest ? wide : widest;
    }
    float line = touch_ui_text_height(ui, TouchText::normal) + LINE_GAP;
    if (widest > width - 8.0f || line * static_cast<float>(count) > height - LIP)
    {
        count = wrap_label(ui, label, width - 2.0f, lines);   // a key's name and the words: closer to the edges
    }
    float text_y = std::floor(y + shift + (height - LIP - line * static_cast<float>(count) + LINE_GAP) * 0.5f);
    uint32_t color = lit || fill > 0.0f ? palette->text_highlight : palette->button_text;
    for (uint32_t i = 0; i < count; i++)
    {
        float wide = touch_ui_text_width(ui, lines[i], TouchText::normal);
        touch_ui_text(ui, std::floor(x + (width - wide) * 0.5f), text_y + line * static_cast<float>(i), lines[i], color,
                      TouchText::normal);
    }
    return tapped;
}

// A way out: held, not tapped.
static void hold_button(const TouchUi* ui, const char* id, float x, float y, float width, float height, const char* label,
                        float fill, DvrViewAction action, DvrViewInput* input)
{
    bool held = false;
    panel_button(ui, id, x, y, width, height, label, false, fill, &held);
    if (held)
    {
        input->held = action;
    }
}

// The buttons from `y` down, RESUME GAME ending at `bottom`.
static void draw_buttons(const TouchUi* ui, const DvrView* view, const DvrViewText* text, float x, float y, float width,
                         float bottom, DvrViewInput* input)
{
    bool held = false;
    if (view->timelines)
    {
        if (panel_button(ui, "##dvr_switch", x, y, width, SWITCH, text->switch_timeline, false, 0.0f, &held))
        {
            input->action = DvrViewAction::switch_timeline;
        }
        y += SWITCH + TOUCH_UI_GAP;
    }
    // Moving: the thumbs reach the ends.
    const char* labels[4] = {PIXEL_FONT_UTF8_ARROW_LEFT, text->jump_back, text->jump_forward, PIXEL_FONT_UTF8_ARROW_RIGHT};
    const char* ids[4] = {"##dvr_back", "##dvr_jump_back", "##dvr_jump_forward", "##dvr_forward"};
    const DvrViewAction actions[4] = {DvrViewAction::back, DvrViewAction::jump_back, DvrViewAction::jump_forward,
                                      DvrViewAction::forward};
    float each = std::floor((width - 3.0f * TOUCH_UI_GAP) / 4.0f);
    for (uint32_t i = 0; i < 4; i++)
    {
        float left = x + static_cast<float>(i) * (each + TOUCH_UI_GAP);
        float wide = i == 3 ? x + width - left : each;
        if (panel_button(ui, ids[i], left, y, wide, STEP, labels[i], false, 0.0f, &held))
        {
            input->action = actions[i];
        }
    }
    y += STEP + TOUCH_UI_GAP;
    // Acting.
    float half = std::floor((width - TOUCH_UI_GAP) / 2.0f);
    hold_button(ui, "##dvr_fork", x, y, half, MAIN, text->hold_fork, view->fork_fill, DvrViewAction::fork_here, input);
    if (panel_button(ui, "##dvr_watch", x + half + TOUCH_UI_GAP, y, width - half - TOUCH_UI_GAP, MAIN, text->watch, view->playing,
                     0.0f, &held))
    {
        input->action = DvrViewAction::watch;
    }
    hold_button(ui, "##dvr_resume", x, bottom - EXIT, width, EXIT, text->hold_resume, view->resume_fill,
                DvrViewAction::resume_game, input);
}

void dvr_view_draw_phone(const DvrView* view, RetroUiFont* pixel_font, int32_t scale, const DvrViewText* text,
                         const DvrPhoneAreas* areas, DvrViewInput* input)
{
    *input = DvrViewInput{};
    TouchUi ui;
    ui.font = pixel_font;
    ui.scale = scale;
    ui.palette = *retro_ui_palette();
    float width = touch_ui_width(&ui);
    float height = touch_ui_height(&ui);

    if (view->covered)
    {
        touch_ui_begin_overlay_covered(&ui, "##dvr_phone");
    }
    else
    {
        touch_ui_begin_overlay(&ui, "##dvr_phone");
    }
    if (areas->upright)
    {
        float top = areas->game_height;
        touch_ui_rect(&ui, 0.0f, top, width, height - top, PANEL);
        float x = MARGIN;
        float inner = width - 2.0f * MARGIN;
        float y = top + GAP;
        draw_header(&ui, view, text, x, y, inner);
        y += header_height(view) + GAP;
        draw_strip(&ui, view, text, true, x, y, inner, input);
        y += strip_height(view, true) + GAP;
        draw_buttons(&ui, view, text, x, y, inner, height - MARGIN, input);
    }
    else
    {
        // The strip under the game, the buttons' column at the right.
        float left = areas->game_width;
        touch_ui_rect(&ui, 0.0f, areas->game_height, left, height - areas->game_height, PANEL);
        draw_strip(&ui, view, text, false, MARGIN, areas->game_height + GAP, left - 2.0f * MARGIN, input);
        float column = side_column_x(width);
        touch_ui_rect(&ui, left, 0.0f, width - left, height, PANEL);
        draw_header(&ui, view, text, column, MARGIN, SIDE);
        draw_buttons(&ui, view, text, column, MARGIN + header_height(view) + GAP, SIDE, height - MARGIN, input);
    }
    touch_ui_end_screen();
}
