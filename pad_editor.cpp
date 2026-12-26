#include "pad_editor.h"

#include <cmath>
#include <cstdio>

#include "imgui.h"

#include "pad_align.h"
#include "pixel_font_imgui.h"   // the arrows
#include "side_panel.h"   // SIDE_PANEL_ROW, SIDE_PANEL_GAP
#include "touch_fingers.h"

constexpr float SNAP_DP       = 8.0f;
constexpr float SIZE_STEP     = 0.1f;
constexpr float OPACITY_STEP  = 0.1f;
constexpr float HANDLE        = 4.0f;          // corner squares, retro pixels

// Toolbar, in retro pixels: the menus' rows (Andrés, 2026-12-26: it was much bigger than them).
constexpr float BAR_WIDTH_MIN = 184.0f;   // (less on a screen that hasn't it)
constexpr float BAR_WIDTH_MAX = 200.0f;
constexpr float BAR_SHARE     = 0.44f;    // of the screen's width
constexpr float BAR_MARGIN    = 6.0f;     // from the screen's edges
constexpr float BAR_PADDING   = 6.0f;
constexpr float BAR_ROW       = SIDE_PANEL_ROW;
constexpr float BAR_GAP       = SIDE_PANEL_GAP;
constexpr float BAR_SLIDER    = 16.0f;    // an opacity's row
constexpr float STEPPER_VALUE = 34.0f;    // "100%" between - and +
constexpr float STEPPER_WIDTH = 2.0f * (BAR_ROW + TOUCH_UI_GAP) + STEPPER_VALUE;

constexpr float DRAG_FROM = 4.0f;         // window pixels a finger moves before it's a drag: a tap only picks

static float clampf(float value, float minimum, float maximum)
{
    return value < minimum ? minimum : (value > maximum ? maximum : value);
}

static float snapped(float value)
{
    return std::round(value / SNAP_DP) * SNAP_DP;
}

// A group's box on the screen, in retro pixels.
static void group_box(const PadFrame* frame, const PadLayout* layout, PadGroup group, float* x, float* y, float* width,
                      float* height)
{
    float dx = 0.0f;
    float dy = 0.0f;
    float dw = 0.0f;
    float dh = 0.0f;
    pad_layout_group_rect(layout, group, &dx, &dy, &dw, &dh);
    *x = pad_x(frame, dx);
    *y = pad_y(frame, dy);
    *width = pad_size(frame, dw);
    *height = pad_size(frame, dh);
}

// One "NAME   [-] value [+]" row. Returns -1, +1 or 0.
static int32_t stepper(const TouchUi* ui, const char* id, const char* name, const char* value, float x, float y, float width)
{
    touch_ui_text(ui, x, touch_ui_centered_text_y(ui, y, BAR_ROW, TouchText::normal), name, ui->palette.text, TouchText::normal);
    return touch_ui_stepper(ui, id, value, x + width - STEPPER_WIDTH, y, STEPPER_WIDTH, BAR_ROW);
}

// The loose button picked; nullptr: none.
static PadExtra* picked_extra(PadEditor* editor)
{
    if (editor->extras == nullptr || editor->picked < 0 || static_cast<size_t>(editor->picked) >= editor->extras->extras.size())
    {
        return nullptr;
    }
    return &editor->extras->extras[static_cast<size_t>(editor->picked)];
}

static bool on_block(PadEditor* editor)
{
    return editor->block != nullptr && editor->block_picked && picked_extra(editor) == nullptr;
}

// What is picked's corners; nullptr: it has none.
static float* picked_rounding(PadEditor* editor, const PadLayout* layout)
{
    PadExtra* extra = picked_extra(editor);
    if (extra != nullptr)
    {
        return &extra->rounding;
    }
    if (on_block(editor))
    {
        return editor->block->rounding;
    }
    return editor->rounding != nullptr && pad_layout_has_group(layout, editor->selected)
               ? &editor->rounding[static_cast<int32_t>(editor->selected)]
               : nullptr;
}

static void picked_outline(const TouchUi* ui, float x, float y, float width, float height)
{
    touch_ui_outline(ui, x, y, width, height, 1.0f, PAD_PART_LIT);
    float half = HANDLE * 0.5f;
    touch_ui_rect(ui, x - half, y - half, HANDLE, HANDLE, PAD_PART_LIT);
    touch_ui_rect(ui, x + width - half, y - half, HANDLE, HANDLE, PAD_PART_LIT);
    touch_ui_rect(ui, x - half, y + height - half, HANDLE, HANDLE, PAD_PART_LIT);
    touch_ui_rect(ui, x + width - half, y + height - half, HANDLE, HANDLE, PAD_PART_LIT);
}

static void draw_extras(const PadEditor* editor, const TouchUi* ui)
{
    if (editor->extras == nullptr || editor->faces == nullptr || editor->glyphs == nullptr)
    {
        return;
    }
    pad_extras_draw(ui, editor->extras, editor->faces, editor->glyphs, nullptr, editor->look);
    for (size_t i = 0; i < editor->extras->extras.size(); i++)
    {
        PadExtraRect rect = pad_extra_rect(&editor->extras->extras[i], touch_ui_width(ui), touch_ui_height(ui));
        if (static_cast<int32_t>(i) == editor->picked)
        {
            picked_outline(ui, rect.x - 2.0f, rect.y - 2.0f, rect.width + 4.0f, rect.height + 4.0f);
        }
        else
        {
            touch_ui_outline(ui, rect.x - 2.0f, rect.y - 2.0f, rect.width + 4.0f, rect.height + 4.0f, 1.0f,
                             retro_ui_color_with_alpha(ui->palette.text_highlight, 0.5f));
        }
    }
}

// --- What is edited, one after the other ------------------------------------

constexpr uint32_t THINGS_MAX = static_cast<uint32_t>(PAD_GROUP_COUNT) + static_cast<uint32_t>(PAD_EXTRAS_MAX) + 1u;

// The groups there are, then the loose buttons and the frontend's block.
struct EditedThings
{
    PadExtraRect rects[THINGS_MAX];
    uint32_t     count = 0;
    uint32_t     picked = THINGS_MAX;   // the picked one's, and the block's; THINGS_MAX: none
    uint32_t     block = THINGS_MAX;
};

// `areas`: the mouse areas too (a button may well be on one).
static void edited_things(PadEditor* editor, const TouchUi* ui, const PadFrame* frame, const PadLayout* layout, bool areas,
                          EditedThings* things)
{
    size_t extras = editor->extras != nullptr ? editor->extras->extras.size() : 0;
    bool extra_picked = editor->picked >= 0 && static_cast<size_t>(editor->picked) < extras;
    for (int32_t g = 0; g < PAD_GROUP_COUNT; g++)
    {
        PadGroup group = static_cast<PadGroup>(g);
        if (!pad_layout_has_group(layout, group))
        {
            continue;
        }
        PadExtraRect* box = &things->rects[things->count];
        group_box(frame, layout, group, &box->x, &box->y, &box->width, &box->height);
        things->picked = !extra_picked && !on_block(editor) && group == editor->selected ? things->count : things->picked;
        things->count++;
    }
    for (size_t i = 0; i < extras && i < PAD_EXTRAS_MAX; i++)
    {
        const PadExtra* extra = &editor->extras->extras[i];
        bool picked = extra_picked && static_cast<size_t>(editor->picked) == i;
        if (!areas && !picked && extra->shape == PadExtraShape::mouse_area)
        {
            continue;
        }
        things->rects[things->count] = pad_extra_rect(extra, touch_ui_width(ui), touch_ui_height(ui));
        things->picked = picked ? things->count : things->picked;
        things->count++;
    }
    if (editor->block != nullptr)
    {
        things->rects[things->count] = editor->block->rect;
        things->block = things->count;
        things->picked = on_block(editor) ? things->count : things->picked;
        things->count++;
    }
}

// The frontend's block; true while a finger is on it.
static bool drag_block(PadEditor* editor, const TouchUi* ui, const PadFrame* frame, const PadLayout* layout, bool pinching)
{
    if (editor->block == nullptr)
    {
        return false;
    }
    const PadExtraRect* rect = &editor->block->rect;
    bool held = false;
    touch_ui_area(ui, "##edit_block", rect->x, rect->y, rect->width, rect->height, &held, TouchNav::taps_only);
    if (held && !pinching)
    {
        editor->block_picked = true;
        editor->picked = -1;
        ImVec2 delta = ImGui::GetIO().MouseDelta;
        editor->block->dx = delta.x;
        editor->block->dy = delta.y;
    }
    if (ImGui::IsItemDeactivated() && editor->dragging && editor->snap && !pinching)
    {
        EditedThings things;
        edited_things(editor, ui, frame, layout, false, &things);
        float dx = 0.0f;
        float dy = 0.0f;
        if (pad_align(things.rects, things.count, things.block, touch_ui_width(ui), touch_ui_height(ui), &dx, &dy))
        {
            editor->block->dx = dx * static_cast<float>(ui->scale);
            editor->block->dy = dy * static_cast<float>(ui->scale);
        }
    }
    return held;
}

// A loose button let go: in line with what is near it.
static void align_extra(PadEditor* editor, const TouchUi* ui, const PadFrame* frame, const PadLayout* layout, PadExtra* extra)
{
    float width = touch_ui_width(ui);
    float height = touch_ui_height(ui);
    int32_t side = width > height ? 1 : 0;
    EditedThings things;
    edited_things(editor, ui, frame, layout, false, &things);
    float dx = 0.0f;
    float dy = 0.0f;
    if (things.picked < things.count && pad_align(things.rects, things.count, things.picked, width, height, &dx, &dy))
    {
        // (A quarter of a pixel more: pad_extra_rect's floor lands on the pixel.)
        const PadExtraRect* rect = &things.rects[things.picked];
        extra->x[side] = clampf((std::round(rect->x + dx) + rect->width * 0.5f + 0.25f) / width, 0.0f, 1.0f);
        extra->y[side] = clampf((std::round(rect->y + dy) + rect->height * 0.5f + 0.25f) / height, 0.0f, 1.0f);
    }
}

// Dragging the loose buttons (over the pad's groups: the last added is on
// top); true while a finger is on one.
static bool drag_extras(PadEditor* editor, const TouchUi* ui, const PadFrame* frame, const PadLayout* layout, bool pinching)
{
    if (editor->extras == nullptr)
    {
        return false;
    }
    float width = touch_ui_width(ui);
    float height = touch_ui_height(ui);
    int32_t side = width > height ? 1 : 0;
    bool any = false;
    for (size_t i = editor->extras->extras.size(); i > 0; i--)
    {
        PadExtra* extra = &editor->extras->extras[i - 1];
        PadExtraRect rect = pad_extra_rect(extra, width, height);
        char id[32];
        std::snprintf(id, sizeof(id), "##edit_extra%d", static_cast<int>(i));
        bool held = false;
        touch_ui_area(ui, id, rect.x, rect.y, rect.width, rect.height, &held, TouchNav::taps_only);
        any = any || held;
        if (held && !pinching)
        {
            editor->picked = static_cast<int32_t>(i - 1);
            editor->block_picked = false;
            ImVec2 delta = ImGui::GetIO().MouseDelta;
            float scale = static_cast<float>(ui->scale);
            extra->x[side] = clampf(extra->x[side] + delta.x / (width * scale), 0.0f, 1.0f);
            extra->y[side] = clampf(extra->y[side] + delta.y / (height * scale), 0.0f, 1.0f);
        }
        if (ImGui::IsItemDeactivated() && editor->dragging && editor->snap && !pinching && editor->picked == static_cast<int32_t>(i - 1))
        {
            align_extra(editor, ui, frame, layout, extra);
        }
    }
    return any;
}

// EDIT (a loose button's window) and DELETE, for what is picked: a loose
// button, or a group of the pad, which RESET brings back. Returns the y under them.
static float picked_row(PadEditor* editor, const TouchUi* ui, PadLayout* layout, float x, float y, float width)
{
    PadExtra* extra = picked_extra(editor);
    float left = x;
    if (extra != nullptr && extra->shape != PadExtraShape::mouse_area)   // (an area has nothing to set)
    {
        float half = (width - BAR_GAP) / 2.0f;
        if (touch_ui_button(ui, "##change", x, y, half, BAR_ROW, editor->text.change, TouchButton::normal, TouchText::normal))
        {
            editor->request = PadEditorRequest::change;
        }
        left += half + BAR_GAP;
    }
    if (touch_ui_button(ui, "##remove", left, y, x + width - left, BAR_ROW, editor->text.remove, TouchButton::normal,
                        TouchText::normal))
    {
        if (extra != nullptr)
        {
            editor->extras->extras.erase(editor->extras->extras.begin() + editor->picked);
            editor->picked = -1;
        }
        else
        {
            layout->groups[static_cast<int32_t>(editor->selected)].hidden = true;
        }
    }
    return y + BAR_ROW + BAR_GAP;
}

// What can be added: a button, a menu, a mouse area. Returns the y under them.
static float add_row(PadEditor* editor, const TouchUi* ui, float x, float y, float width)
{
    struct Add
    {
        const char*      id;
        const char*      label;
        PadEditorRequest request;
    };
    const Add adds[] = {{"##add_button", editor->text.add_button, PadEditorRequest::add_button},
                        {"##add_menu", editor->text.add_menu, PadEditorRequest::add_menu},
                        {"##add_area", editor->text.add_area, PadEditorRequest::add_area}};
    float third = (width - 2.0f * BAR_GAP) / 3.0f;
    for (size_t i = 0; i < sizeof(adds) / sizeof(adds[0]); i++)
    {
        bool tapped = touch_ui_button(ui, adds[i].id, x + static_cast<float>(i) * (third + BAR_GAP), y, third, BAR_ROW,
                                      adds[i].label, TouchButton::normal, TouchText::normal);
        if (tapped && editor->extras->extras.size() < PAD_EXTRAS_MAX)
        {
            editor->request = adds[i].request;
        }
    }
    return y + BAR_ROW + BAR_GAP;
}

// Two fingers down: the picked group's size follows the distance between
// them (relative to where the pinch began). True while pinching.
static bool pinch(PadEditor* editor, const TouchUi* ui, PadLayout* layout)
{
    const TouchFingers* fingers = ui->fingers;
    const TouchFinger* down[2] = {nullptr, nullptr};
    int32_t count = 0;
    for (int32_t i = 0; fingers != nullptr && i < fingers->count; i++)
    {
        if (!fingers->fingers[i].lifted)
        {
            if (count < 2)
            {
                down[count] = &fingers->fingers[i];
            }
            count++;
        }
    }
    if (count != 2 || on_block(editor))   // (the block has one size)
    {
        editor->pinching = false;
        return false;
    }
    float dx = down[1]->x - down[0]->x;
    float dy = down[1]->y - down[0]->y;
    float distance = std::sqrt(dx * dx + dy * dy);
    PadExtra* extra = picked_extra(editor);
    float* size = extra != nullptr ? &extra->size : &layout->groups[static_cast<int32_t>(editor->selected)].scale;
    if (!editor->pinching)
    {
        editor->pinching = distance > 1.0f;
        editor->pinch_distance = distance;
        editor->pinch_scale = *size;
        return editor->pinching;
    }
    *size = clampf(editor->pinch_scale * distance / editor->pinch_distance, PAD_SCALE_MIN,
                   extra != nullptr ? PAD_EXTRA_SIZE_MAX : PAD_SCALE_MAX);
    return true;
}

// --- The toolbar ------------------------------------------------------------

// How much of what is edited the toolbar covers: one for each thing, and the
// picked one more than all the others together.
static uint32_t covered(const EditedThings* things, const PadExtraRect* bar)
{
    constexpr uint32_t PICKED = 1000;
    uint32_t count = 0;
    for (uint32_t i = 0; i < things->count; i++)
    {
        if (pad_rects_overlap(bar, &things->rects[i]))
        {
            count += i == things->picked ? PICKED : 1;
        }
    }
    return count;
}

// "NAME  [====    ] 50%", the slider `name_width` from the left; true when it moved.
static bool slider_row(const TouchUi* ui, const char* id, const char* name, float* share, float x, float y, float inner, float name_width)
{
    touch_ui_text(ui, x, touch_ui_centered_text_y(ui, y, BAR_SLIDER, TouchText::normal), name, ui->palette.text, TouchText::normal);
    char value[16];
    std::snprintf(value, sizeof(value), "%d%%", static_cast<int>(std::lround(*share * 100.0f)));
    return touch_ui_slider(ui, id, share, value, x + name_width, y, inner - name_width, BAR_SLIDER);
}

// LOOK's rows, every layout's (instead of the others: they need the room).
struct LookRow
{
    const char* id;
    const char* name;
    float*      value;
};
constexpr size_t LOOK_ROWS = 4;

static void look_rows(PadEditor* editor, const TouchUi* ui, float x, float y, float inner)
{
    const LookRow looks[LOOK_ROWS] = {{"##fill", editor->text.fill, &editor->look->fill},
                                      {"##border", editor->text.border, &editor->look->border},
                                      {"##labels", editor->text.labels, &editor->look->labels},
                                      {"##background", editor->text.background, &editor->look->background}};
    // The sliders start after the widest name (in its language), and a gap.
    float name_width = 0.0f;
    for (size_t i = 0; i < LOOK_ROWS; i++)
    {
        float wide = touch_ui_text_width(ui, looks[i].name, TouchText::normal) + BAR_GAP;
        name_width = wide > name_width ? wide : name_width;
    }
    for (size_t i = 0; i < LOOK_ROWS; i++)
    {
        const LookRow* row = &looks[i];
        editor->look_changed = slider_row(ui, row->id, row->name, row->value, x, y, inner, name_width) || editor->look_changed;
        y += BAR_SLIDER + BAR_GAP;
    }
}

// Without a look, the layout's own opacity.
static void opacity_row(PadEditor* editor, const TouchUi* ui, PadLayout* layout, float x, float y, float inner)
{
    char value[16];
    std::snprintf(value, sizeof(value), "%d%%", static_cast<int>(std::lround(layout->alpha * 100.0f)));
    int32_t step = stepper(ui, "##opacity", editor->text.opacity, value, x, y, inner);
    if (step != 0)
    {
        layout->alpha = clampf(layout->alpha + static_cast<float>(step) * OPACITY_STEP, PAD_ALPHA_MIN, 1.0f);
        layout->alpha_set = true;
    }
}

// The rows under the title, from (x, y); `picked`: the loose button picked.
// True when DONE was tapped.
static bool toolbar_rows(PadEditor* editor, const TouchUi* ui, PadLayout* layout, PadExtra* picked, float x, float y, float inner)
{
    float* size = picked != nullptr ? &picked->size : &layout->groups[static_cast<int32_t>(editor->selected)].scale;
    float size_max = picked != nullptr ? PAD_EXTRA_SIZE_MAX : PAD_SCALE_MAX;
    // LOOK or OPACITY (its rows) and the picked thing's size; on LOOK, SMOOTH there.
    bool rows_shown = editor->opacities;   // (as the toolbar counted them: the button changes it for the next frame)
    char value[16];
    std::snprintf(value, sizeof(value), "%d%%", static_cast<int>(std::lround(*size * 100.0f)));
    bool sized = !on_block(editor);
    float look_width = sized || rows_shown ? inner - STEPPER_WIDTH - BAR_GAP : inner;
    if (touch_ui_button(ui, "##opacities", x, y, look_width, BAR_ROW,
                        editor->look != nullptr ? editor->text.look : editor->text.opacity,
                        editor->opacities ? TouchButton::primary : TouchButton::normal, TouchText::normal))
    {
        editor->opacities = !editor->opacities;
    }
    if (rows_shown && editor->look != nullptr)
    {
        if (touch_ui_button(ui, "##smooth", x + inner - STEPPER_WIDTH, y, STEPPER_WIDTH, BAR_ROW, editor->text.smooth,
                            editor->look->smooth ? TouchButton::primary : TouchButton::normal, TouchText::normal))
        {
            editor->look->smooth = !editor->look->smooth;
            editor->look_changed = true;
        }
        look_rows(editor, ui, x, y + BAR_ROW + BAR_GAP, inner);
        return false;
    }
    if (sized)
    {
        int32_t step = touch_ui_stepper(ui, "##size", value, x + inner - STEPPER_WIDTH, y, STEPPER_WIDTH, BAR_ROW);
        *size = clampf(*size + static_cast<float>(step) * SIZE_STEP, PAD_SCALE_MIN, size_max);
    }
    y += BAR_ROW + BAR_GAP;
    if (rows_shown)
    {
        opacity_row(editor, ui, layout, x, y, inner);
        y += BAR_ROW + BAR_GAP;
    }
    float* rounding = picked_rounding(editor, layout);
    if (rounding != nullptr)
    {
        slider_row(ui, "##rounding", editor->text.rounding, rounding, x, y, inner,
                   touch_ui_text_width(ui, editor->text.rounding, TouchText::normal) + BAR_GAP);
        y += BAR_SLIDER + BAR_GAP;
    }
    if (sized && (picked != nullptr || pad_layout_has_group(layout, editor->selected)))
    {
        y = picked_row(editor, ui, layout, x, y, inner);
    }
    if (editor->extras != nullptr)
    {
        y = add_row(editor, ui, x, y, inner);
    }

    float third = (inner - 2.0f * BAR_GAP) / 3.0f;
    bool done = false;
    if (touch_ui_button(ui, "##snap", x, y, third, BAR_ROW, editor->text.snap, editor->snap ? TouchButton::primary : TouchButton::normal,
                        TouchText::normal))
    {
        editor->snap = !editor->snap;
    }
    if (touch_ui_button(ui, "##reset", x + third + BAR_GAP, y, third, BAR_ROW, editor->text.reset, TouchButton::normal, TouchText::normal))
    {
        pad_layout_reset(layout);
        if (editor->block != nullptr)
        {
            editor->block->reset = true;
        }
    }
    if (touch_ui_button(ui, "##done", x + 2.0f * (third + BAR_GAP), y, third, BAR_ROW, editor->text.done, TouchButton::primary,
                        TouchText::normal))
    {
        done = true;
    }
    return done;
}

// The toolbar and what its buttons do. True when DONE was tapped.
static bool toolbar(PadEditor* editor, const TouchUi* ui, const PadFrame* frame, PadLayout* layout)
{
    const RetroUiPalette* palette = &ui->palette;
    float screen_width = touch_ui_width(ui);
    float screen_height = touch_ui_height(ui);
    PadExtra* picked = picked_extra(editor);
    bool block = on_block(editor);
    bool any_picked = picked != nullptr || (!block && pad_layout_has_group(layout, editor->selected));   // (else every group is gone)
    float rows = 1.0f;       // LOOK and SMOOTH
    float sliders = static_cast<float>(LOOK_ROWS);
    if (!editor->opacities || editor->look == nullptr)
    {
        rows = 2.0f;         // OPACITY and the size, SNAP / RESET / DONE
        rows += editor->opacities ? 1.0f : 0.0f;   // the layout's own
        rows += any_picked ? 1.0f : 0.0f;
        rows += editor->extras != nullptr ? 1.0f : 0.0f;
        sliders = picked_rounding(editor, layout) != nullptr ? 1.0f : 0.0f;
    }
    PadExtraRect bar;
    bar.width = clampf(std::floor(screen_width * BAR_SHARE), BAR_WIDTH_MIN, BAR_WIDTH_MAX);
    bar.width = bar.width < screen_width - 2.0f * BAR_MARGIN ? bar.width : screen_width - 2.0f * BAR_MARGIN;
    bool collapsed = editor->collapsed;   // (its button changes it for the next frame)
    bar.height = 2.0f * BAR_PADDING + BAR_ROW + (collapsed ? 0.0f : rows * (BAR_ROW + BAR_GAP) + sliders * (BAR_SLIDER + BAR_GAP));
    bar.x = std::floor((screen_width - bar.width) * 0.5f);
    bar.y = BAR_MARGIN;
    PadExtraRect low = bar;
    low.y = screen_height - BAR_MARGIN - bar.height;
    EditedThings things;
    edited_things(editor, ui, frame, layout, true, &things);
    if (covered(&things, &low) < covered(&things, &bar))
    {
        bar = low;
    }
    touch_ui_rect(ui, bar.x, bar.y, bar.width, bar.height, palette->panel_face);

    float x = bar.x + BAR_PADDING;
    float inner = bar.width - 2.0f * BAR_PADDING;
    float y = bar.y + BAR_PADDING;
    const char* name = any_picked ? editor->text.groups[static_cast<int32_t>(editor->selected)] : block ? editor->text.block : "";
    if (picked != nullptr)
    {
        size_t index = static_cast<size_t>(editor->picked);
        name = editor->faces != nullptr && index < editor->faces->size() ? (*editor->faces)[index].button.label.c_str() : "";
    }
    // The title, what is picked (without room for both, only that) and the arrow.
    float text_y = touch_ui_centered_text_y(ui, y, BAR_ROW, TouchText::normal);
    float room = inner - BAR_ROW - BAR_GAP;
    float title_width = touch_ui_text_width(ui, editor->text.title, TouchText::normal) + BAR_GAP;
    float name_width = touch_ui_text_width(ui, name, TouchText::normal);
    bool both = title_width + name_width <= room;
    if (both || name[0] == '\0')
    {
        touch_ui_text(ui, x, text_y, editor->text.title, palette->text_highlight, TouchText::normal);
    }
    touch_ui_text_fit(ui, both ? x + room - name_width : x, text_y, room, name, PAD_PART_LIT, TouchText::normal);
    if (touch_ui_button(ui, "##collapse", x + inner - BAR_ROW, y, BAR_ROW, BAR_ROW,
                        collapsed ? PIXEL_FONT_UTF8_ARROW_DOWN : PIXEL_FONT_UTF8_ARROW_UP, TouchButton::normal, TouchText::normal))
    {
        editor->collapsed = !editor->collapsed;
    }
    bool done = !collapsed && toolbar_rows(editor, ui, layout, picked, x, y + BAR_ROW + BAR_GAP, inner);

    // Taps go to the first item under them: the toolbar's buttons above, then
    // the toolbar itself (so they don't reach what is under it).
    bool held = false;
    touch_ui_area(ui, "##edit_bar", bar.x, bar.y, bar.width, bar.height, &held, TouchNav::taps_only);
    return done;
}

bool pad_editor_draw(PadEditor* editor, const TouchUi* ui, const PadFrame* frame, PadLayout* layout)
{
    editor->request = PadEditorRequest::none;
    bool pinching = pinch(editor, ui, layout);
    const RetroUiPalette* palette = &ui->palette;
    // (Its style hasn't it, or it was deleted: the first one there is.)
    for (int32_t g = 0; g < PAD_GROUP_COUNT && !pad_layout_has_group(layout, editor->selected); g++)
    {
        editor->selected = static_cast<PadGroup>(g);
    }

    // The parts (not playable while editing), each group outlined, the
    // picked one in yellow with corner handles.
    for (int32_t i = 0; i < layout->count; i++)
    {
        float x = 0.0f;
        float y = 0.0f;
        float width = 0.0f;
        float height = 0.0f;
        PadPart part;
        if (!pad_layout_shown_part(layout, i, &part))
        {
            continue;   // (not shown in play either)
        }
        part.label_pixel = pad_layout_label_pixel(ui, frame, layout, &part);
        PadSide open = PadSide::none;   // drawn where play draws it
        pad_layout_part_screen_rect(ui, frame, layout, i, &part, &x, &y, &width, &height, &open);
        part.group = pad_layout_color_group(layout, &part);   // (a six-face style's L / R: the face colors)
        pad_part_draw_open(ui, &part, x, y, width, height, layout->alpha, false, layout->overlay, 0.0f, 0.0f, editor->look,
                           open);
    }
    for (int32_t g = 0; g < PAD_GROUP_COUNT; g++)
    {
        PadGroup group = static_cast<PadGroup>(g);
        if (!pad_layout_has_group(layout, group))
        {
            continue;
        }
        float x = 0.0f;
        float y = 0.0f;
        float width = 0.0f;
        float height = 0.0f;
        group_box(frame, layout, group, &x, &y, &width, &height);
        x -= 2.0f;
        y -= 2.0f;
        width += 4.0f;
        height += 4.0f;
        if (group == editor->selected && picked_extra(editor) == nullptr && !on_block(editor))
        {
            picked_outline(ui, x, y, width, height);
        }
        else
        {
            touch_ui_outline(ui, x, y, width, height, 1.0f, retro_ui_color_with_alpha(palette->text_highlight, 0.5f));
        }
    }

    draw_extras(editor, ui);
    if (editor->block != nullptr)
    {
        const PadExtraRect* rect = &editor->block->rect;
        if (on_block(editor))
        {
            picked_outline(ui, rect->x - 2.0f, rect->y - 2.0f, rect->width + 4.0f, rect->height + 4.0f);
        }
        else
        {
            touch_ui_outline(ui, rect->x - 2.0f, rect->y - 2.0f, rect->width + 4.0f, rect->height + 4.0f, 1.0f,
                             retro_ui_color_with_alpha(ui->palette.text_highlight, 0.5f));
        }
    }

    // The toolbar's buttons take the taps before what is under it.
    bool done = !editor->dragging && toolbar(editor, ui, frame, layout);
    bool held = false;
    bool any = drag_block(editor, ui, frame, layout, pinching);
    any = drag_extras(editor, ui, frame, layout, pinching) || any;
    float pixels_per_dp = static_cast<float>(ui->scale) * frame->dp_scale;
    for (int32_t g = 0; g < PAD_GROUP_COUNT; g++)
    {
        PadGroup group = static_cast<PadGroup>(g);
        if (!pad_layout_has_group(layout, group))
        {
            continue;
        }
        float gx = 0.0f;
        float gy = 0.0f;
        float gw = 0.0f;
        float gh = 0.0f;
        group_box(frame, layout, group, &gx, &gy, &gw, &gh);
        char id[32];
        std::snprintf(id, sizeof(id), "##edit_group%d", static_cast<int>(g));
        bool released = touch_ui_area(ui, id, gx, gy, gw, gh, &held, TouchNav::taps_only);
        any = any || held;
        PadGroupEdit* group_edit = &layout->groups[g];
        if (held && !pinching)
        {
            // Dragging: the finger's movement this frame, in dp.
            editor->selected = group;
            editor->picked = -1;
            editor->block_picked = false;
            ImVec2 delta = ImGui::GetIO().MouseDelta;
            group_edit->dx += delta.x / pixels_per_dp;
            group_edit->dy += delta.y / pixels_per_dp;
        }
        if (released && editor->snap)
        {
            group_edit->dx = snapped(group_edit->dx);
            group_edit->dy = snapped(group_edit->dy);
        }
    }
    editor->dragging = pinching || (any && (editor->dragging || ImGui::IsMouseDragging(ImGuiMouseButton_Left, DRAG_FROM)));
    return done;
}
