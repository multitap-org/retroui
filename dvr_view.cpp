#include "dvr_view.h"

#include <cmath>
#include <cstdio>

#include "imgui.h"
#include "pixel_font_imgui.h"
#include "retro_ui.h"
#include "retro_ui_internal.h"

// Sizes in retro pixels (times `scale` window pixels).
constexpr float MARGIN      = 4.0f;    // from the screen's sides
constexpr float GAP         = 2.0f;    // between the strip's rows
constexpr float HEADER      = 13.0f;
constexpr float CHIP        = 11.0f;   // a key chip (gamepad hints, the title)
constexpr float CHIP_LIP    = 2.0f;
constexpr float CHIP_PAD    = 4.0f;
constexpr float BUTTON      = 17.0f;   // a touch button
constexpr float BUTTON_PAD  = 8.0f;
constexpr float ROW_GAP     = 2.0f;    // between the two rows of hints, and around them in their card
constexpr float SPLIT       = 10.0f;   // between the header's words
constexpr float LINE        = 7.0f;    // a line of the pixel font
constexpr float LABEL       = 9.0f;    // a thumbnail's time under it
constexpr float TRACK       = 6.0f;
constexpr float STUB        = 8.0f;    // another timeline's stub above the track
constexpr float THUMB_GAP   = 6.0f;
// Thumbnail heights (their widths follow the pictures' aspect).
constexpr float THUMB       = 48.0f;
constexpr float THUMB_BIG   = 60.0f;
constexpr float TOUCH_THUMB = 42.0f;
constexpr float TOUCH_BIG   = 49.0f;

// Over the game: cards it shows through (ports_view's).
constexpr uint32_t CARD_ALPHA = 0xB0000000u;
constexpr uint32_t DIM_ALPHA  = 0x9E000000u;   // a thumbnail that isn't selected (62%)
constexpr uint32_t AFTER_ALPHA = 0x66000000u;  // one after the cursor (40%)

// The bounce at an end of the history: five steps, each with its border
// colour and how far the thumbnail is pushed toward that end (retro pixels).
constexpr uint32_t BUMP_STEPS = 5;
constexpr uint32_t BUMP_WHITE = 0xFFFFFFFFu;
constexpr float    BUMP_PUSH[BUMP_STEPS] = {3.0f, 2.0f, -1.0f, 0.0f, 0.0f};

uint32_t dvr_view_face_color(DvrViewFace face)
{
    const RetroUiPalette* palette = retro_ui_palette();
    return face == DvrViewFace::a   ? palette->face_a
           : face == DvrViewFace::b ? palette->face_b
           : face == DvrViewFace::x ? palette->face_x
           : face == DvrViewFace::y ? palette->face_y
                                    : palette->button_face;
}

// A chip: its face, its bottom rows darker, `fill` (0..1) of it lit from the
// left, the text centred in what's above the lip. Returns its width (window
// pixels).
static float draw_chip_filled(float x, float y, float height, float pad, const char* label, uint32_t face, uint32_t color,
                              float block, float fill)
{
    const RetroUiPalette* palette = retro_ui_palette();
    float width = std::floor(retro_ui_layer_text_width(label)) + 2.0f * pad * block;
    float lip = CHIP_LIP * block;
    float lit = std::floor(width * (fill < 0.0f ? 0.0f : (fill > 1.0f ? 1.0f : fill)) / block) * block;
    retro_ui_layer_rect(x, y, width, height - lip, face);
    retro_ui_layer_rect(x, y + height - lip, width, lip, retro_ui_color_darker(face));
    if (lit > 0.0f)
    {
        retro_ui_layer_rect(x, y, lit, height - lip, palette->highlight);
        retro_ui_layer_rect(x, y + height - lip, lit, lip, retro_ui_color_darker(palette->highlight));
    }
    float text_y = y + std::floor((height / block - CHIP_LIP - LINE) * 0.5f) * block;
    retro_ui_layer_text(x + pad * block, text_y, label, fill > 0.0f ? palette->text_highlight : color);
    return width;
}

// A held hint's ring goes inside the chip that names the button (Andrés,
// 2026-12-16: "el ring puede ir dentro del chip"): its key chip, after the
// key ("[B o] RESUME"), or, with no key chip shown (a touch button), inside the
// button after its words.
const char* dvr_view_hint_key(const DvrViewHint* hint, char* out, size_t out_size)
{
    if (!hint->hold || hint->key[0] == '\0')
    {
        return hint->key;
    }
    char ring[4] = {};
    pixel_font_imgui_hold_ring(hint->fill, ring);
    std::snprintf(out, out_size, "%s%s", hint->key, ring);
    return out;
}

const char* dvr_view_hint_words(const DvrViewHint* hint, bool key_shown, char* out, size_t out_size)
{
    if (!hint->hold || (key_shown && hint->key[0] != '\0'))
    {
        return hint->label;
    }
    char ring[4] = {};
    pixel_font_imgui_hold_ring(hint->fill, ring);
    std::snprintf(out, out_size, "%s %s", hint->label, ring);
    return out;
}

// How much of a chip is lit: a held action's all of it while held (its ring
// shows how far), anything else's as far as it has filled.
float dvr_view_chip_fill(bool hold, float fill)
{
    return hold ? (fill > 0.0f ? 1.0f : 0.0f) : fill;
}

static float draw_chip(float x, float y, float height, float pad, const char* label, uint32_t face, uint32_t color,
                       float block)
{
    return draw_chip_filled(x, y, height, pad, label, face, color, block, 0.0f);
}

// The timelines' color (the stub, its tag, CURRENT / PREVIOUS).
static uint32_t timeline_color()
{
    const RetroUiPalette* palette = retro_ui_palette();
    return retro_ui_color_between(palette->highlight, palette->text);
}

// The mouse (or a finger) went down here and is still on it.
static bool held_in(float x, float y, float width, float height)
{
    const ImGuiIO& io = ImGui::GetIO();
    ImVec2 down = io.MouseClickedPos[0];
    return io.MouseDown[0] && io.MousePos.x >= x && io.MousePos.x < x + width && io.MousePos.y >= y &&
           io.MousePos.y < y + height && down.x >= x && down.x < x + width && down.y >= y && down.y < y + height;
}

static float text_width(const char* text)
{
    return std::floor(retro_ui_layer_text_width(text));
}

// The hints' room: two rows of key chips in a card, or of big touch buttons.
static float hints_height(const DvrView* view)
{
    float row = view->touch ? BUTTON : CHIP;
    return row * static_cast<float>(DVR_VIEW_ROWS) + ROW_GAP * static_cast<float>(DVR_VIEW_ROWS + 1);
}

static float thumb_height(const DvrView* view, bool big)
{
    if (view->touch)
    {
        return big ? TOUCH_BIG : TOUCH_THUMB;
    }
    return big ? THUMB_BIG : THUMB;
}

float dvr_view_height(const DvrView* view, int32_t scale)
{
    float rows = GAP + HEADER + GAP + thumb_height(view, true) + GAP + LABEL + TRACK + GAP + hints_height(view) + GAP;
    if (view->timelines)
    {
        rows += STUB;
    }
    return rows * static_cast<float>(scale > 0 ? scale : 1);
}

// RESUME GAME at the right end of the header, held: its key in a chip that
// fills, its words after. Returns its left edge.
static float draw_resume(const DvrView* view, const DvrViewText* text, float right, float y, float block, DvrViewInput* input)
{
    const RetroUiPalette* palette = retro_ui_palette();
    bool has_key = text->resume_key[0] != '\0';
    // Held: its ring after the words, as every held action's.
    char words[160] = {};
    const char* resume = text->resume;
    char key_label[48] = {};
    std::snprintf(key_label, sizeof(key_label), "%s", text->resume_key);
    if (text->resume_held)
    {
        // Inside its key's chip, or, with no key, inside the button after its words.
        char ring[4] = {};
        pixel_font_imgui_hold_ring(view->resume_fill, ring);
        if (has_key)
        {
            std::snprintf(key_label, sizeof(key_label), "%s%s", text->resume_key, ring);
        }
        else
        {
            std::snprintf(words, sizeof(words), "%s %s", text->resume, ring);
            resume = words;
        }
    }
    float resume_fill = dvr_view_chip_fill(text->resume_held, view->resume_fill);
    float key = has_key ? text_width(key_label) + 2.0f * CHIP_PAD * block : 0.0f;
    float width = key + text_width(resume) + 2.0f * CHIP_PAD * block;
    float x = right - width;
    float lip = CHIP_LIP * block;
    uint32_t face = has_key ? palette->panel_face : palette->button_face;   // apart from its key's chip
    retro_ui_layer_rect(x, y, width, CHIP * block - lip, face);
    retro_ui_layer_rect(x, y + CHIP * block - lip, width, lip, retro_ui_color_darker(face));
    if (has_key)
    {
        uint32_t key_face = dvr_view_face_color(text->resume_face);
        draw_chip_filled(x, y, CHIP * block, CHIP_PAD, key_label, key_face,
                         text->resume_face == DvrViewFace::none ? palette->text_highlight : retro_ui_color_on(key_face), block,
                         resume_fill);
    }
    else if (resume_fill > 0.0f)
    {
        float lit = std::floor(width * (resume_fill > 1.0f ? 1.0f : resume_fill) / block) * block;
        retro_ui_layer_rect(x, y, lit, CHIP * block - lip, palette->highlight);
        retro_ui_layer_rect(x, y + CHIP * block - lip, lit, lip, retro_ui_color_darker(palette->highlight));
    }
    retro_ui_layer_text(x + key + CHIP_PAD * block, y + block, resume, has_key ? palette->text : palette->button_text);
    if (held_in(x, y, width, CHIP * block))
    {
        input->held = DvrViewAction::resume_game;
    }
    return x;
}

static void draw_header(const DvrView* view, const DvrViewText* text, float top, float width, float block, DvrViewInput* input)
{
    const RetroUiPalette* palette = retro_ui_palette();
    float y = top + GAP * block;
    float split = SPLIT * block;
    retro_ui_layer_rect(MARGIN * block, y, width - 2.0f * MARGIN * block, HEADER * block,
                        retro_ui_color_set_alpha(palette->panel_dark, CARD_ALPHA));
    float text_y = y + 2.0f * block;

    // From the right: RESUME GAME, where the cursor is.
    float right = draw_resume(view, text, width - (MARGIN + 2.0f) * block, y + block, block, input) - split;
    right -= text_width(text->readout);
    retro_ui_layer_text(right, text_y, text->readout, palette->section);
    right -= split;

    // From the left: the title, what it does, the mode, the timeline.
    float x = (MARGIN + 2.0f) * block;
    x += draw_chip(x, y + block, CHIP * block, CHIP_PAD, text->title, palette->highlight, palette->text_highlight, block);
    x += 6.0f * block;
    retro_ui_layer_text(x, text_y, text->state, view->playing ? palette->text : palette->text_disabled);
    // The state's column is as wide as its widest word, so nothing shifts;
    // with everything shown on a narrow screen, as wide as the word.
    float mode = text_width(text->mode) + split;
    float timeline = text->timeline[0] != '\0' ? text_width(text->timeline) + split : 0.0f;
    float recorded = text_width(text->recorded);
    float column = text_width(text->widest_state);
    if (x + column + split + mode + timeline + recorded > right)
    {
        column = text_width(text->state);
    }
    x += column + split;
    retro_ui_layer_text(x, text_y, text->mode, palette->text);
    x += mode;
    if (timeline > 0.0f)
    {
        retro_ui_layer_text(x, text_y, text->timeline, timeline_color());
        x += timeline;
    }
    if (right - recorded >= x)
    {
        retro_ui_layer_text(right - recorded, text_y, text->recorded, palette->text_disabled);
    }
}

// The thumbnails, the selected one centred; returns each one's centre (for
// the track) through `centres`.
static void draw_thumbs(const DvrView* view, float top, float width, float block, float* centres, float* label_y,
                        float* spacing, DvrViewInput* input)
{
    const RetroUiPalette* palette = retro_ui_palette();
    float small_h = thumb_height(view, false) * block;
    float big_h = thumb_height(view, true) * block;
    float small_w = std::floor(thumb_height(view, false) * view->aspect) * block;
    float big_w = std::floor(thumb_height(view, true) * view->aspect) * block;
    float gap = THUMB_GAP * block;
    *spacing = small_w + gap;
    float big_x = std::floor((width - big_w) * 0.5f / block) * block;
    float big_y = top;
    float small_y = top + std::floor((big_h - small_h) * 0.5f / block) * block;
    *label_y = top + big_h + GAP * block;

    for (uint32_t i = 0; i < view->count && i < DVR_VIEW_MAX_THUMBS; i++)
    {
        const DvrViewThumb* thumb = &view->thumbs[i];
        bool big = i == view->selected;
        float x = big_x;
        if (i < view->selected)
        {
            x = big_x - static_cast<float>(view->selected - i) * (small_w + gap);
        }
        else if (i > view->selected)
        {
            x = big_x + big_w + gap + static_cast<float>(i - view->selected - 1) * (small_w + gap);
        }
        float w = big ? big_w : small_w;
        float h = big ? big_h : small_h;
        float y = big ? big_y : small_y;
        centres[i] = x + std::floor(w * 0.5f);
        uint32_t frame_color = palette->text_highlight;
        if (big && view->bump_direction != 0 && view->bump_seconds >= 0.0f && view->bump_seconds < DVR_VIEW_BUMP_SECONDS)
        {
            uint32_t step = static_cast<uint32_t>(view->bump_seconds / DVR_VIEW_BUMP_SECONDS * static_cast<float>(BUMP_STEPS));
            step = step < BUMP_STEPS ? step : BUMP_STEPS - 1;
            x += BUMP_PUSH[step] * static_cast<float>(view->bump_direction) * block;
            frame_color = step == 4 ? palette->text_highlight : step % 2 == 0 ? DVR_VIEW_BUMP_RED : BUMP_WHITE;
        }
        if (x + w < 0.0f || x > width)
        {
            continue;
        }
        if (big)
        {
            retro_ui_layer_rect(x - 2.0f * block, y - 2.0f * block, w + 4.0f * block, h + 4.0f * block, frame_color);
        }
        else
        {
            retro_ui_layer_rect(x - block, y - block, w + 2.0f * block, h + 2.0f * block,
                                retro_ui_color_set_alpha(palette->panel_face, CARD_ALPHA));
        }
        if (thumb->texture != 0)
        {
            uint32_t tint = big ? 0xFFFFFFFFu : retro_ui_color_set_alpha(0xFFFFFFu, thumb->after ? AFTER_ALPHA : DIM_ALPHA);
            if (!big)
            {
                retro_ui_layer_rect(x, y, w, h, 0xFF000000u);   // dimmed toward black, not the card
            }
            retro_ui_layer_image(thumb->texture, x, y, w, h, thumb->u_max, thumb->v_max, tint);
        }
        if (thumb->after && !big)
        {
            for (float k = 0.0f; k < w; k += 4.0f * block)   // a dotted edge: kept until FORK FROM HERE
            {
                retro_ui_layer_rect(x + k, y + h - 3.0f * block, 2.0f * block, 2.0f * block, palette->text_disabled);
            }
        }
        float label_w = text_width(thumb->label);
        retro_ui_layer_text(x + std::floor((w - label_w) * 0.5f / block) * block, *label_y, thumb->label,
                            big ? palette->text_highlight : palette->text_disabled);
        if (retro_ui_internal_clicked_in(x, y, w, h))
        {
            input->clicked = static_cast<int32_t>(i);
        }
    }
}

// A place along the track (in thumbnails, DvrView's fork) to a window x:
// between two centres, or past the ends at the thumbnails' spacing.
static float track_x(const float* centres, uint32_t count, float spacing, float at)
{
    if (count == 0)
    {
        return 0.0f;
    }
    if (at <= 0.0f || count == 1)
    {
        return centres[0] + at * spacing;
    }
    float last = static_cast<float>(count - 1);
    if (at >= last)
    {
        return centres[count - 1] + (at - last) * spacing;
    }
    uint32_t i = static_cast<uint32_t>(at);
    return centres[i] + (centres[i + 1] - centres[i]) * (at - static_cast<float>(i));
}

// Where the other timeline leaves the track: a stub and its tag; off the
// screen, the tag at the edge, pointing out.
static void draw_fork(const DvrViewText* text, float x, float y, float width, float block)
{
    uint32_t color = timeline_color();
    bool off_left = x < 0.0f;
    bool off_right = x > width - block;
    float edge = MARGIN * block;
    float stub_x = off_left ? edge : (off_right ? width - edge : std::floor(x / block) * block);
    float top = y - STUB * block;
    retro_ui_layer_rect(stub_x, top, block, STUB * block, color);
    retro_ui_layer_rect(stub_x - block, top - block, 3.0f * block, 3.0f * block, color);
    float tag = text_width(text->fork_tag);
    float gap = 4.0f * block;
    float arrow = text_width(PIXEL_FONT_UTF8_ARROW_LEFT) + gap;
    float tag_y = top - 2.0f * block;   // clear of the times above
    if (off_left)
    {
        retro_ui_layer_text(stub_x + gap, tag_y, PIXEL_FONT_UTF8_ARROW_LEFT, color);
        retro_ui_layer_text(stub_x + gap + arrow, tag_y, text->fork_tag, color);
    }
    else if (off_right)
    {
        retro_ui_layer_text(stub_x - arrow - tag, tag_y, text->fork_tag, color);
        retro_ui_layer_text(stub_x - arrow + gap, tag_y, PIXEL_FONT_UTF8_ARROW_RIGHT, color);
    }
    else if (stub_x + gap + tag > width)
    {
        retro_ui_layer_text(stub_x - gap - tag, tag_y, text->fork_tag, color);
    }
    else
    {
        retro_ui_layer_text(stub_x + gap, tag_y, text->fork_tag, color);
    }
}

// The track: the cursor's timeline, a tick under each thumbnail, the stub
// where the other timeline leaves it, the cursor.
static void draw_track(const DvrView* view, const DvrViewText* text, float y, float width, float block, const float* centres,
                       float spacing)
{
    const RetroUiPalette* palette = retro_ui_palette();
    uint32_t count = view->count < DVR_VIEW_MAX_THUMBS ? view->count : DVR_VIEW_MAX_THUMBS;
    retro_ui_layer_rect(0.0f, y, width, block, palette->panel_light);
    for (uint32_t i = 0; i < count; i++)
    {
        retro_ui_layer_rect(centres[i], y - 2.0f * block, block, 5.0f * block, palette->panel_light);
    }
    if (count == 0)
    {
        return;
    }
    if (view->timelines)
    {
        draw_fork(text, track_x(centres, count, spacing, view->fork_at), y, width, block);
    }
    // The caller's selection, kept inside the thumbnails drawn (`centres`
    // holds only those).
    uint32_t selected = view->selected < count ? view->selected : count - 1;
    float x = centres[selected];
    if (selected + 1 < count)
    {
        x += std::floor((centres[selected + 1] - x) * view->between / block) * block;
    }
    retro_ui_layer_rect(x - block, y - 4.0f * block, 3.0f * block, 9.0f * block, palette->section);
}

// One hint as a key chip and what it does, or (touch) as a button. Returns
// its width, what follows included.
static float hint_width(const DvrView* view, const DvrViewHint* hint, float block)
{
    char words[160] = {};
    char key[48] = {};
    const char* label = dvr_view_hint_words(hint, !view->touch, words, sizeof(words));
    if (view->touch)
    {
        return text_width(label) + 2.0f * BUTTON_PAD * block + 6.0f * block;
    }
    return text_width(dvr_view_hint_key(hint, key, sizeof(key))) + 2.0f * CHIP_PAD * block + 4.0f * block + text_width(label) +
           10.0f * block;
}

static void draw_hint(const DvrView* view, const DvrViewHint* hint, float x, float y, float block, DvrViewInput* input)
{
    const RetroUiPalette* palette = retro_ui_palette();
    uint32_t face = hint->lit ? palette->highlight : palette->button_face;
    float width = 0.0f;
    float height = (view->touch ? BUTTON : CHIP) * block;
    char words[160] = {};
    char key[48] = {};
    const char* label = dvr_view_hint_words(hint, !view->touch, words, sizeof(words));
    float fill = dvr_view_chip_fill(hint->hold, hint->fill);
    if (view->touch)
    {
        width = draw_chip_filled(x, y, height, BUTTON_PAD, label, face,
                                 hint->lit ? palette->text_highlight : palette->button_text, block, fill);
    }
    else
    {
        // A face button's chip in its color, its key readable on it (unless lit).
        uint32_t key_face = hint->lit || hint->face == DvrViewFace::none ? face : dvr_view_face_color(hint->face);
        uint32_t key_text = hint->lit || hint->face == DvrViewFace::none ? palette->text_highlight : retro_ui_color_on(key_face);
        float chip = draw_chip_filled(x, y, height, CHIP_PAD, dvr_view_hint_key(hint, key, sizeof(key)), key_face, key_text,
                                      block, fill);
        retro_ui_layer_text(x + chip + 4.0f * block, y + block, label, hint->lit ? palette->text_highlight : palette->text);
        width = chip + 4.0f * block + text_width(label);
    }
    if (hint->hold && held_in(x, y, width, height))
    {
        input->held = hint->action;
    }
    else if (!hint->hold && retro_ui_internal_clicked_in(x, y, width, height))
    {
        input->action = hint->action;
    }
}

// The two rows, each centred: moving, acting.
static void draw_hints(const DvrView* view, float y, float width, float block, DvrViewInput* input)
{
    const RetroUiPalette* palette = retro_ui_palette();
    retro_ui_layer_rect(MARGIN * block, y, width - 2.0f * MARGIN * block, hints_height(view) * block,
                        retro_ui_color_set_alpha(palette->panel_dark, CARD_ALPHA));
    float row_y = y + ROW_GAP * block;
    for (uint32_t row = 0; row < DVR_VIEW_ROWS; row++)
    {
        uint32_t count = view->hint_count[row] < DVR_VIEW_MAX_HINTS ? view->hint_count[row] : DVR_VIEW_MAX_HINTS;
        float after = (view->touch ? 6.0f : 10.0f) * block;   // what hint_width leaves after each
        float total = -after;
        for (uint32_t i = 0; i < count; i++)
        {
            total += hint_width(view, &view->hints[row][i], block);
        }
        float x = std::floor((width - total) * 0.5f / block) * block;
        for (uint32_t i = 0; i < count; i++)
        {
            draw_hint(view, &view->hints[row][i], x, row_y, block, input);
            x += hint_width(view, &view->hints[row][i], block);
        }
        row_y += ((view->touch ? BUTTON : CHIP) + ROW_GAP) * block;
    }
}

void dvr_view_draw(const DvrView* view, ImFont* pixel_font, int32_t scale, const DvrViewText* text,
                   DvrViewInput* input)
{
    *input = {};
    float block = static_cast<float>(scale > 0 ? scale : 1);
    const ImGuiIO& io = ImGui::GetIO();
    float width = io.DisplaySize.x;
    float height = io.DisplaySize.y;
    float top = height - dvr_view_height(view, scale);
    float centres[DVR_VIEW_MAX_THUMBS] = {};
    float spacing = 0.0f;

    retro_ui_begin_layer("##dvr_view", pixel_font, scale, true);
    draw_header(view, text, top, width, block, input);
    float label_y = 0.0f;
    draw_thumbs(view, top + (GAP + HEADER + GAP) * block, width, block, centres, &label_y, &spacing, input);
    float below = label_y + LABEL * block;
    float stub = view->timelines ? STUB : 0.0f;   // another timeline's stub takes the room above
    draw_track(view, text, below + (2.0f + stub) * block, width, block, centres, spacing);
    draw_hints(view, below + (TRACK + stub + GAP) * block, width, block, input);
    retro_ui_end_layer();
}
