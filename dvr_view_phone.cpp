// The DVR on a phone (dvr_view.h, "The phone"): touch_ui's look at touch
// size. Draw only, like the desktop's strip: the frontend moves through its
// history and fills the view in.

#include "dvr_view.h"

#include <cmath>
#include <cstdio>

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
constexpr float SIDE       = 168.0f;  // sideways: the column with the words and the LEGEND
constexpr float LEGEND     = 13.0f;   // its label and the rule under it
constexpr float MOVE       = 13.0f;   // a line that moves, with its key
constexpr float KEY_CHIP   = 11.0f;   // a key's chip (the button guide's)
constexpr float KEY_LIP    = 1.0f;    // its darker bottom row
constexpr float KEY_PAD    = 3.0f;    // the chip's side padding
constexpr float MOVES      = 48.0f;   // the room of the moves, by keys or by touch
constexpr float STEPS      = 22.0f;   // by touch: the line of arrows and steps
constexpr float SWITCH     = 20.0f;   // by touch: SWITCH TO PREVIOUS
constexpr float HOLD       = 24.0f;   // one of the three holds
constexpr float INSET      = 3.0f;    // a hold's words from its left edge
constexpr float KEY_GAP    = 5.0f;    // between a key and what it does
constexpr float TAP_SLOP   = 0.3f;    // a finger that moved less than this (in pictures) tapped
// Picture heights (their widths follow the pictures' aspect).
constexpr float UP_THUMB   = 30.0f;
constexpr float UP_BIG     = 40.0f;
constexpr float SIDE_THUMB = 34.0f;
constexpr float SIDE_BIG   = 44.0f;

constexpr uint32_t PANEL       = 0xFF000000u;   // behind the panel: black, like the sides of a game
constexpr uint32_t AFTER_SHADE = 0x99000000u;   // a picture after the cursor, darker

// The panel is black in every theme (PANEL), and a white theme's dark words
// would not read on it. Then the words take the light text that reads
// there: the highlight's as it is, halfway to black for the dim ones and
// between the two for the plain ones. Dark themes keep their own.
static void panel_palette(RetroUiPalette* palette)
{
    if (retro_ui_color_reads_on(palette->text, PANEL))
    {
        return;
    }
    uint32_t light = retro_ui_text_on_palette(palette, PANEL);
    uint32_t dim = retro_ui_color_between(light, PANEL);
    palette->text_highlight = light;
    palette->text = retro_ui_color_between(light, dim);
    palette->text_disabled = dim;
}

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

// The header: the title's line, the mode's, the recorded length's.
constexpr float HEADER_HEIGHT = HEADER + 2.0f + WORDS + WORDS;
constexpr float LEGEND_HEIGHT = LEGEND + MOVES + HOLD * static_cast<float>(DVR_VIEW_HOLDS);

static float side_column_x(float width)
{
    return width - MARGIN - SIDE;
}

// Upright: what the panel takes under the game.
static float panel_height(const DvrView* view)
{
    return GAP + HEADER_HEIGHT + GAP + strip_height(view, true) + GAP + LEGEND_HEIGHT + MARGIN;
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

// The title chip and what it does, the cursor's time at the right; the mode;
// the recorded length. CURRENT / PREVIOUS is at the right of the mode, or of
// the length when the mode is too long for that.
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
    uint32_t lane_color = retro_ui_color_between(palette->highlight, palette->text);
    float mode_width = touch_ui_text_width(ui, text->mode, TouchText::normal);
    float lane_width = touch_ui_text_width(ui, text->timeline, TouchText::normal);
    bool beside_mode = mode_width + WORD_GAP + lane_width <= width;
    draw_right(ui, x + width, beside_mode ? y : y + WORDS, text->timeline, lane_color);
    y += WORDS;
    touch_ui_text(ui, x, y, text->recorded, palette->text_disabled, TouchText::normal);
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

// How far picture `index`'s middle is from the strip's.
static float picture_offset(const DvrView* view, const StripSize* size, uint32_t index)
{
    return track_offset(size, static_cast<float>(static_cast<int32_t>(index) - static_cast<int32_t>(view->selected)));
}

// The picture `at` from the strip's middle is on, or the nearest one.
static uint32_t picture_at(const DvrView* view, const StripSize* size, float at)
{
    uint32_t nearest = view->selected;
    float least = 0.0f;
    for (uint32_t i = 0; i < view->count; i++)
    {
        float width = i == view->selected ? size->big_width : size->width;
        float outside = std::fabs(at - picture_offset(view, size, i)) - width * 0.5f;   // 0 or less: on it
        if (i == 0 || outside < least)
        {
            nearest = i;
            least = outside;
        }
    }
    return nearest;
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
        bool selected = i == view->selected;
        float w = selected ? size.big_width : size.width;
        float h = selected ? size.big_height : size.height;
        // Beside the selected one, each a step further (the bigger one pushes them out).
        float center = middle + picture_offset(view, &size, i);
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
        uint32_t index = picture_at(view, &size, io.MouseClickedPos[0].x / block - middle);
        if (index != view->selected)
        {
            input->clicked = static_cast<int32_t>(index);
        }
    }
}

// A key and what it does, on one line of `height` starting at `top`. The key
// is a chip like the button guide's: a face button in its color, any other
// key in the buttons' plain face; then the words. A held one's ring comes
// first, in the accent color.
static void draw_line(const TouchUi* ui, const DvrViewHint* hint, float x, float top, float height, bool lit)
{
    const RetroUiPalette* palette = &ui->palette;
    float text_y = touch_ui_centered_text_y(ui, top, height, TouchText::normal);
    char ring[4] = {};
    if (dvr_view_hint_ring(hint, ring))
    {
        touch_ui_text(ui, x, text_y, ring, palette->check, TouchText::normal);
        x += touch_ui_text_width(ui, ring, TouchText::normal) + KEY_GAP;
    }
    if (hint->key[0] != '\0')
    {
        bool face_button = hint->face != RetroUiFace::none;
        uint32_t color = retro_ui_face_color(hint->face);
        uint32_t label = face_button ? retro_ui_color_on(color) : palette->button_text;
        // The key's ink (less the last letter's gap) and the padding: centred exactly.
        float width = touch_ui_text_width(ui, hint->key, TouchText::normal) - 1.0f + 2.0f * KEY_PAD;
        float chip_y = std::floor(top + (height - KEY_CHIP) * 0.5f);
        touch_ui_rect(ui, x, chip_y, width, KEY_CHIP, color);
        touch_ui_rect(ui, x, chip_y + KEY_CHIP - KEY_LIP, width, KEY_LIP, retro_ui_color_darker(color));
        touch_ui_text(ui, x + KEY_PAD, text_y, hint->key, label, TouchText::normal);
        x += width + KEY_GAP;
    }
    touch_ui_text(ui, x, text_y, hint->label, lit ? palette->text_highlight : palette->text, TouchText::normal);
}

static void draw_rule(const TouchUi* ui, float x, float y, float width)
{
    touch_ui_rect(ui, x, y, width, 1.0f, ui->palette.panel_dark);
}

// The moves by touch: arrows and steps share a line, SWITCH has its own.
static void draw_touch_moves(const TouchUi* ui, const DvrView* view, float x, float y, float width, DvrViewInput* input)
{
    uint32_t steps = 0;
    for (uint32_t i = 0; i < view->legend_move_count; i++)
    {
        steps += view->legend_moves[i].action == DvrViewAction::switch_timeline ? 0 : 1;
    }
    float each = steps > 0 ? std::floor(width / static_cast<float>(steps)) : width;
    float step_x = x;
    for (uint32_t i = 0; i < view->legend_move_count; i++)
    {
        const DvrViewHint* hint = &view->legend_moves[i];
        bool switches = hint->action == DvrViewAction::switch_timeline;
        float line_x = switches ? x : step_x;
        float line_y = switches ? y + STEPS : y;
        float line_width = switches ? width : each;
        float line_height = switches ? SWITCH : STEPS;
        char id[32] = {};
        std::snprintf(id, sizeof(id), "##dvr_move%u", i);
        bool held = false;
        if (touch_ui_area(ui, id, line_x, line_y, line_width, line_height, &held, TouchNav::taps_only))
        {
            input->action = hint->action;
        }
        if (switches)
        {
            draw_rule(ui, x, line_y, width);
        }
        float wide = touch_ui_text_width(ui, hint->label, TouchText::normal);
        touch_ui_text(ui, std::floor(line_x + (line_width - wide) * 0.5f),
                      touch_ui_centered_text_y(ui, line_y, line_height, TouchText::normal), hint->label,
                      held ? ui->palette.text_highlight : ui->palette.text, TouchText::normal);
        step_x += switches ? 0.0f : each;
    }
}

// The LEGEND, its last line ending at `bottom`: the label, the moves, the
// three holds. A finger works on the same lines; keys and pads are the
// frontend's.
static void draw_legend(const TouchUi* ui, const DvrView* view, const DvrViewText* text, float x, float width, float bottom,
                        DvrViewInput* input)
{
    const RetroUiPalette* palette = &ui->palette;
    float holds_y = bottom - HOLD * static_cast<float>(DVR_VIEW_HOLDS);
    float moves = view->legend_touch ? MOVES : MOVE * static_cast<float>(view->legend_move_count) + 4.0f;
    if (view->legend_touch && view->legend_move_count > 0 &&
        view->legend_moves[view->legend_move_count - 1].action != DvrViewAction::switch_timeline)
    {
        moves = STEPS;   // no PREVIOUS to switch to
    }
    float y = holds_y - moves - LEGEND;
    touch_ui_text(ui, x, y, text->legend, palette->text_disabled, TouchText::normal);
    touch_ui_rect(ui, x, y + LEGEND - 2.0f, width, 1.0f, palette->panel_light);
    y += LEGEND;
    if (view->legend_touch)
    {
        draw_touch_moves(ui, view, x, y, width, input);
    }
    else
    {
        for (uint32_t i = 0; i < view->legend_move_count; i++)
        {
            draw_line(ui, &view->legend_moves[i], x, y + 2.0f + MOVE * static_cast<float>(i), MOVE, false);
        }
    }
    static const char* const IDS[DVR_VIEW_HOLDS] = {"##dvr_hold_watch", "##dvr_hold_fork", "##dvr_hold_resume"};
    for (uint32_t i = 0; i < DVR_VIEW_HOLDS; i++)
    {
        const DvrViewHint* hint = &view->legend_holds[i];
        float line_y = holds_y + HOLD * static_cast<float>(i);
        // PAUSE is pressed, so it's another area: letting go of the finger
        // that held WATCH REPLAY isn't a press of PAUSE.
        bool held = false;
        bool tapped = touch_ui_area(ui, hint->hold ? IDS[i] : "##dvr_pause", x, line_y, width, HOLD, &held, TouchNav::taps_only);
        if (hint->hold && held)
        {
            input->held = hint->action;
        }
        else if (!hint->hold && tapped)
        {
            input->action = hint->action;
        }
        draw_rule(ui, x, line_y, width);
        float fill = hint->fill > 1.0f ? 1.0f : hint->fill;
        if (fill > 0.0f)
        {
            touch_ui_rect(ui, x, line_y, std::floor(width * fill), HOLD, palette->highlight);
        }
        draw_line(ui, hint, x + INSET, line_y, HOLD, fill > 0.0f);
    }
}

void dvr_view_draw_phone(const DvrView* view, RetroUiFont* pixel_font, int32_t scale, const DvrViewText* text,
                         const DvrPhoneAreas* areas, DvrViewInput* input)
{
    *input = DvrViewInput{};
    TouchUi ui;
    ui.font = pixel_font;
    ui.scale = scale;
    ui.palette = *retro_ui_palette();
    panel_palette(&ui.palette);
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
        y += HEADER_HEIGHT + GAP;
        draw_strip(&ui, view, text, true, x, y, inner, input);
        draw_legend(&ui, view, text, x, inner, height - MARGIN, input);
    }
    else
    {
        // The strip under the game, the words and the LEGEND at the right.
        float left = areas->game_width;
        touch_ui_rect(&ui, 0.0f, areas->game_height, left, height - areas->game_height, PANEL);
        draw_strip(&ui, view, text, false, MARGIN, areas->game_height + GAP, left - 2.0f * MARGIN, input);
        float column = side_column_x(width);
        touch_ui_rect(&ui, left, 0.0f, width - left, height, PANEL);
        draw_header(&ui, view, text, column, MARGIN, SIDE);
        draw_legend(&ui, view, text, column, SIDE, height - MARGIN, input);
    }
    touch_ui_end_screen();
}
