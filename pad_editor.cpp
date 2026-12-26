#include "pad_editor.h"

#include <cmath>
#include <cstdio>

#include "imgui.h"

#include "touch_fingers.h"

constexpr float SNAP_DP       = 8.0f;
constexpr float SIZE_STEP     = 0.1f;
constexpr float OPACITY_STEP  = 0.1f;
constexpr float HANDLE        = 4.0f;          // corner squares, retro pixels

// Toolbar, in retro pixels.
constexpr float BAR_WIDTH   = 190.0f;
constexpr float BAR_PADDING = 8.0f;
constexpr float BAR_ROW     = 24.0f;
constexpr float BAR_GAP     = 4.0f;
constexpr float BAR_TITLE   = 12.0f;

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
    constexpr float VALUE_WIDTH = 40.0f;
    float stepper_width = 2.0f * (BAR_ROW + TOUCH_UI_GAP) + VALUE_WIDTH;
    return touch_ui_stepper(ui, id, value, x + width - stepper_width, y, stepper_width, BAR_ROW);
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

static void drag_block(PadEditor* editor, const TouchUi* ui, bool pinching)
{
    if (editor->block == nullptr)
    {
        return;
    }
    const PadExtraRect* rect = &editor->block->rect;
    bool held = false;
    touch_ui_area(ui, "##edit_block", rect->x, rect->y, rect->width, rect->height, &held, TouchNav::taps_only);
    if (held && !pinching)
    {
        ImVec2 delta = ImGui::GetIO().MouseDelta;
        editor->block->dx = delta.x;
        editor->block->dy = delta.y;
    }
}

// Dragging the loose buttons (over the pad's groups: the last added is on top).
static void drag_extras(PadEditor* editor, const TouchUi* ui, bool pinching)
{
    if (editor->extras == nullptr)
    {
        return;
    }
    float width = touch_ui_width(ui);
    float height = touch_ui_height(ui);
    int32_t side = width > height ? 1 : 0;
    for (size_t i = editor->extras->extras.size(); i > 0; i--)
    {
        PadExtra* extra = &editor->extras->extras[i - 1];
        PadExtraRect rect = pad_extra_rect(extra, width, height);
        char id[32];
        std::snprintf(id, sizeof(id), "##edit_extra%d", static_cast<int>(i));
        bool held = false;
        touch_ui_area(ui, id, rect.x, rect.y, rect.width, rect.height, &held, TouchNav::taps_only);
        if (held && !pinching)
        {
            editor->picked = static_cast<int32_t>(i - 1);
            ImVec2 delta = ImGui::GetIO().MouseDelta;
            float scale = static_cast<float>(ui->scale);
            extra->x[side] = clampf(extra->x[side] + delta.x / (width * scale), 0.0f, 1.0f);
            extra->y[side] = clampf(extra->y[side] + delta.y / (height * scale), 0.0f, 1.0f);
        }
    }
}

// The toolbar's rows for them: CHANGE and DELETE for the picked one, then what can be added.
static float extra_rows(PadEditor* editor, const TouchUi* ui, float x, float y, float width)
{
    if (picked_extra(editor) != nullptr)
    {
        float half = (width - BAR_GAP) / 2.0f;
        if (touch_ui_button(ui, "##change", x, y, half, BAR_ROW, editor->text.change, TouchButton::normal, TouchText::normal))
        {
            editor->request = PadEditorRequest::change;
        }
        if (touch_ui_button(ui, "##remove", x + half + BAR_GAP, y, half, BAR_ROW, editor->text.remove, TouchButton::normal,
                            TouchText::normal))
        {
            editor->extras->extras.erase(editor->extras->extras.begin() + editor->picked);
            editor->picked = -1;
        }
        y += BAR_ROW + BAR_GAP;
    }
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
    if (count != 2)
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

bool pad_editor_draw(PadEditor* editor, const TouchUi* ui, const PadFrame* frame, PadLayout* layout)
{
    editor->request = PadEditorRequest::none;
    bool pinching = pinch(editor, ui, layout);
    const RetroUiPalette* palette = &ui->palette;
    float screen_width = touch_ui_width(ui);
    float screen_height = touch_ui_height(ui);
    if (!pad_layout_has_group(layout, editor->selected))
    {
        editor->selected = PadGroup::dpad;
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
        if (group == editor->selected && picked_extra(editor) == nullptr)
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
        touch_ui_outline(ui, rect->x - 2.0f, rect->y - 2.0f, rect->width + 4.0f, rect->height + 4.0f, 1.0f,
                         retro_ui_color_with_alpha(ui->palette.text_highlight, 0.5f));
    }

    // The toolbar, away from the picked group: at the bottom when the group
    // is in the top half, else at the top.
    float picked_x = 0.0f;
    float picked_y = 0.0f;
    float picked_width = 0.0f;
    float picked_height = 0.0f;
    group_box(frame, layout, editor->selected, &picked_x, &picked_y, &picked_width, &picked_height);
    if (picked_extra(editor) != nullptr)
    {
        PadExtraRect rect = pad_extra_rect(picked_extra(editor), screen_width, screen_height);
        picked_y = rect.y;
        picked_height = rect.height;
    }
    float bar_width = BAR_WIDTH < screen_width - 16.0f ? BAR_WIDTH : screen_width - 16.0f;
    float rows = editor->look != nullptr ? 6.0f : 3.0f;   // SIZE, OPACITY or FILL / BORDER / LABELS / BACKGROUND, the buttons
    if (editor->extras != nullptr)
    {
        rows += picked_extra(editor) != nullptr ? 2.0f : 1.0f;
    }
    float bar_height = 2.0f * BAR_PADDING + BAR_TITLE + rows * BAR_ROW + rows * BAR_GAP;
    float bar_x = std::floor((screen_width - bar_width) * 0.5f);
    bool group_on_top = picked_y + picked_height * 0.5f < screen_height * 0.5f;
    float bar_y = group_on_top ? screen_height - 8.0f - bar_height : 8.0f;
    touch_ui_rect(ui, bar_x, bar_y, bar_width, bar_height, palette->panel_face);

    float x = bar_x + BAR_PADDING;
    float inner = bar_width - 2.0f * BAR_PADDING;
    float y = bar_y + BAR_PADDING;
    touch_ui_text(ui, x, y, editor->text.title, palette->text_highlight, TouchText::normal);
    const char* group_name = editor->text.groups[static_cast<int32_t>(editor->selected)];
    if (picked_extra(editor) != nullptr)
    {
        size_t picked = static_cast<size_t>(editor->picked);
        group_name = editor->faces != nullptr && picked < editor->faces->size() ? (*editor->faces)[picked].button.label.c_str() : "";
    }
    touch_ui_text(ui, x + inner - touch_ui_text_width(ui, group_name, TouchText::normal), y, group_name, PAD_PART_LIT,
                  TouchText::normal);
    y += BAR_TITLE + BAR_GAP;

    float* size = &layout->groups[static_cast<int32_t>(editor->selected)].scale;
    float size_max = PAD_SCALE_MAX;
    if (picked_extra(editor) != nullptr)
    {
        size = &picked_extra(editor)->size;
        size_max = PAD_EXTRA_SIZE_MAX;
    }
    char value[16];
    std::snprintf(value, sizeof(value), "%d%%", static_cast<int>(std::lround(*size * 100.0f)));
    int32_t step = stepper(ui, "##size", editor->text.size, value, x, y, inner);
    *size = clampf(*size + static_cast<float>(step) * SIZE_STEP, PAD_SCALE_MIN, size_max);
    y += BAR_ROW + BAR_GAP;

    if (editor->look != nullptr)
    {
        // FILL / BORDER / LABELS / BACKGROUND: the look's opacities, every layout's.
        struct Row
        {
            const char* id;
            const char* name;
            float*      value;
        };
        Row looks[] = {{"##fill", editor->text.fill, &editor->look->fill},
                       {"##border", editor->text.border, &editor->look->border},
                       {"##labels", editor->text.labels, &editor->look->labels},
                       {"##background", editor->text.background, &editor->look->background}};
        // The sliders start after the widest name (in its language), and a gap.
        float name_width = 0.0f;
        constexpr size_t LOOK_ROWS = sizeof(looks) / sizeof(looks[0]);
        for (size_t i = 0; i < LOOK_ROWS; i++)
        {
            float wide = touch_ui_text_width(ui, looks[i].name, TouchText::normal) + BAR_GAP;
            name_width = wide > name_width ? wide : name_width;
        }
        for (size_t i = 0; i < LOOK_ROWS; i++)
        {
            const Row* row = &looks[i];
            touch_ui_text(ui, x, touch_ui_centered_text_y(ui, y, BAR_ROW, TouchText::normal), row->name, palette->text,
                          TouchText::normal);
            std::snprintf(value, sizeof(value), "%d%%", static_cast<int>(std::lround(*row->value * 100.0f)));
            if (touch_ui_slider(ui, row->id, row->value, value, x + name_width, y, inner - name_width, BAR_ROW))
            {
                editor->look_changed = true;
            }
            y += BAR_ROW + BAR_GAP;
        }
    }
    else
    {
        std::snprintf(value, sizeof(value), "%d%%", static_cast<int>(std::lround(layout->alpha * 100.0f)));
        step = stepper(ui, "##opacity", editor->text.opacity, value, x, y, inner);
        if (step != 0)
        {
            layout->alpha = clampf(layout->alpha + static_cast<float>(step) * OPACITY_STEP, PAD_ALPHA_MIN, 1.0f);
            layout->alpha_set = true;
        }
        y += BAR_ROW + BAR_GAP;
    }

    if (editor->extras != nullptr)
    {
        y = extra_rows(editor, ui, x, y, inner);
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

    // Taps go to the first item under them: the toolbar's buttons above, then
    // the toolbar itself (so they don't reach a group under it), then the groups.
    bool held = false;
    touch_ui_area(ui, "##edit_bar", bar_x, bar_y, bar_width, bar_height, &held, TouchNav::taps_only);
    drag_block(editor, ui, pinching);
    drag_extras(editor, ui, pinching);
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
        PadGroupEdit* group_edit = &layout->groups[g];
        if (held && !pinching)
        {
            // Dragging: the finger's movement this frame, in dp.
            editor->selected = group;
            editor->picked = -1;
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
    return done;
}
