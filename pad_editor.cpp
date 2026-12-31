#include "pad_editor.h"

#include <cmath>
#include <cstdio>

#include "imgui.h"

#include "pad_align.h"
#include "pixel_font_imgui.h"   // the arrows, the hold ring
#include "side_panel.h"   // SIDE_PANEL_ROW, SIDE_PANEL_GAP
#include "touch_fingers.h"

constexpr float SNAP_DP     = 8.0f;
constexpr float SIZE_STEPS  = 10.0f;           // SIZE goes by tenths
constexpr float HANDLE      = 4.0f;            // corner squares, retro pixels
constexpr float DRAG_FROM   = 4.0f;            // window pixels a finger moves before it's a drag: a tap only picks
constexpr float RESET_HOLD  = 0.7f;            // seconds

// The menu, in retro pixels: the menus' rows (Andrés, 2026-12-26: it was much bigger than them).
constexpr float MENU_WIDTH          = 184.0f;  // (less on a screen that hasn't it)
constexpr float MENU_WIDTH_SIDEWAYS = 206.0f;  // between the d-pad and the face buttons
constexpr float MENU_MARGIN         = 6.0f;    // from the screen's edges
constexpr float MENU_PADDING        = 6.0f;
constexpr float ROW                 = SIDE_PANEL_ROW;
constexpr float ROW_LOW             = 16.0f;   // a slider's, and a choice's
constexpr float ROW_HEADING         = 9.0f;
constexpr float GAP                 = SIDE_PANEL_GAP;
constexpr float SWITCH_WIDTH        = 32.0f;
constexpr float GRIP_WIDTH          = 6.0f;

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

// The loose button picked; nullptr: none.
static PadExtra* picked_extra(PadEditor* editor)
{
    if (editor->extras == nullptr || editor->picked < 0 || static_cast<size_t>(editor->picked) >= editor->extras->extras.size())
    {
        return nullptr;
    }
    return &editor->extras->extras[static_cast<size_t>(editor->picked)];
}

enum class Picked
{
    nothing,
    group,    // of the gamepad
    button,   // a loose button or a menu, or the frontend's block
    area,     // a mouse area
};

static Picked picked_kind(PadEditor* editor, const PadLayout* layout)
{
    const PadExtra* extra = picked_extra(editor);
    if (extra != nullptr)
    {
        return extra->shape == PadExtraShape::mouse_area ? Picked::area : Picked::button;
    }
    if (editor->block_picked && editor->block != nullptr)
    {
        return Picked::button;
    }
    return editor->group_picked && pad_layout_has_group(layout, editor->selected) ? Picked::group : Picked::nothing;
}

void pad_editor_unpick(PadEditor* editor)
{
    editor->group_picked = false;
    editor->picked = -1;
    editor->block_picked = false;
    editor->page = PadEditorPage::main;
}

void pad_editor_open(PadEditor* editor)
{
    pad_editor_unpick(editor);
    editor->active = true;
    editor->collapsed = false;
    editor->reset_held = 0.0f;
    editor->pinching = false;
    editor->dragging = false;
    editor->moved_press = false;
    editor->menu_side = -1;
}

static void pick_group(PadEditor* editor, PadGroup group)
{
    pad_editor_unpick(editor);
    editor->group_picked = true;
    editor->selected = group;
}

// The picked one's size (the added buttons and the block have one for all); nullptr: nothing is picked.
static float* picked_size(PadEditor* editor, PadLayout* layout, Picked kind)
{
    switch (kind)
    {
        case Picked::nothing: break;
        case Picked::group:   return &layout->groups[static_cast<int32_t>(editor->selected)].scale;
        case Picked::button:  return &editor->buttons->size;
        case Picked::area:    return &picked_extra(editor)->size;
    }
    return nullptr;
}

static void outline_picked(const TouchUi* ui, float x, float y, float width, float height)
{
    touch_ui_outline(ui, x, y, width, height, 1.0f, PAD_PART_LIT);
    float half = HANDLE * 0.5f;
    touch_ui_rect(ui, x - half, y - half, HANDLE, HANDLE, PAD_PART_LIT);
    touch_ui_rect(ui, x + width - half, y - half, HANDLE, HANDLE, PAD_PART_LIT);
    touch_ui_rect(ui, x - half, y + height - half, HANDLE, HANDLE, PAD_PART_LIT);
    touch_ui_rect(ui, x + width - half, y + height - half, HANDLE, HANDLE, PAD_PART_LIT);
}

// The outline of one thing that is edited: the picked one's, one that changes with
// it (it shares its look) or any other.
static void outline_thing(const TouchUi* ui, float x, float y, float width, float height, bool picked, bool shares)
{
    x -= 2.0f;
    y -= 2.0f;
    width += 4.0f;
    height += 4.0f;
    if (picked)
    {
        outline_picked(ui, x, y, width, height);
        return;
    }
    touch_ui_outline(ui, x, y, width, height, 1.0f,
                     shares ? ui->palette.control : retro_ui_color_with_alpha(ui->palette.text_highlight, 0.5f));
}

static void draw_extras(PadEditor* editor, const TouchUi* ui, Picked kind)
{
    if (editor->extras == nullptr || editor->faces == nullptr || editor->glyphs == nullptr)
    {
        return;
    }
    PadLook look = pad_buttons_look(editor->buttons, editor->look->smooth);
    pad_extras_draw(ui, editor->extras, editor->faces, editor->glyphs, nullptr, &look);
    for (size_t i = 0; i < editor->extras->extras.size(); i++)
    {
        const PadExtra* extra = &editor->extras->extras[i];
        PadExtraRect rect = pad_extra_rect(extra, touch_ui_width(ui), touch_ui_height(ui));
        outline_thing(ui, rect.x, rect.y, rect.width, rect.height, static_cast<int32_t>(i) == editor->picked,
                      kind == Picked::button && extra->shape != PadExtraShape::mouse_area);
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
    Picked kind = picked_kind(editor, layout);
    for (int32_t g = 0; g < PAD_GROUP_COUNT; g++)
    {
        PadGroup group = static_cast<PadGroup>(g);
        if (!pad_layout_has_group(layout, group))
        {
            continue;
        }
        PadExtraRect* box = &things->rects[things->count];
        group_box(frame, layout, group, &box->x, &box->y, &box->width, &box->height);
        things->picked = kind == Picked::group && group == editor->selected ? things->count : things->picked;
        things->count++;
    }
    for (size_t i = 0; i < extras && i < PAD_EXTRAS_MAX; i++)
    {
        const PadExtra* extra = &editor->extras->extras[i];
        bool picked = static_cast<int32_t>(i) == editor->picked;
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
        things->picked = editor->block_picked ? things->count : things->picked;
        things->count++;
    }
}

// What a finger that holds something moved this frame, window pixels: nothing until it is a drag.
static ImVec2 drag_delta()
{
    return ImGui::IsMouseDragging(ImGuiMouseButton_Left, DRAG_FROM) ? ImGui::GetIO().MouseDelta : ImVec2(0.0f, 0.0f);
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
        pad_editor_unpick(editor);
        editor->block_picked = true;
        ImVec2 delta = drag_delta();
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
            pad_editor_unpick(editor);
            editor->picked = static_cast<int32_t>(i - 1);
            ImVec2 delta = drag_delta();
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

// Any finger down (or the mouse, whose release can come a frame after its finger's).
static bool any_finger_down(const TouchFingers* fingers)
{
    bool down = ImGui::IsMouseDown(ImGuiMouseButton_Left);
    for (int32_t i = 0; fingers != nullptr && i < fingers->count; i++)
    {
        down = down || !fingers->fingers[i].lifted;
    }
    return down;
}

// Two fingers down: the picked one's size follows the distance between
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
    Picked kind = picked_kind(editor, layout);
    float* size = picked_size(editor, layout, kind);
    if (count != 2 || size == nullptr)
    {
        editor->pinching = false;
        return false;
    }
    float dx = down[1]->x - down[0]->x;
    float dy = down[1]->y - down[0]->y;
    float distance = std::sqrt(dx * dx + dy * dy);
    if (!editor->pinching)
    {
        editor->pinching = distance > 1.0f;
        editor->pinch_distance = distance;
        editor->pinch_scale = *size;
        return editor->pinching;
    }
    *size = clampf(editor->pinch_scale * distance / editor->pinch_distance, PAD_SCALE_MIN, PAD_SCALE_MAX);
    editor->buttons_changed = editor->buttons_changed || kind == Picked::button;
    return true;
}

// --- The menu's rows --------------------------------------------------------

// Where the next row goes. Every page is walked twice: first only measured
// (`drawn` false: nothing is drawn or pressed), then drawn in its place.
struct Rows
{
    const TouchUi* ui;
    float          x;
    float          y;
    float          width;
    bool           drawn;
};

static void next_row(Rows* rows, float height)
{
    rows->y += height + GAP;
}

static void heading(Rows* rows, const char* text)
{
    if (rows->drawn)
    {
        touch_ui_text_fit(rows->ui, rows->x, touch_ui_centered_text_y(rows->ui, rows->y, ROW_HEADING, TouchText::normal), rows->width, text,
                          rows->ui->palette.text_disabled, TouchText::normal);
    }
    next_row(rows, ROW_HEADING);
}

// Column `index` of `count` in the row, `height` tall; true when tapped. The row stays.
static bool column_button(const Rows* rows, const char* id, const char* label, uint32_t index, uint32_t count, float height, TouchButton style)
{
    float each = (rows->width - static_cast<float>(count - 1) * GAP) / static_cast<float>(count);
    return rows->drawn && touch_ui_button(rows->ui, id, rows->x + static_cast<float>(index) * (each + GAP), rows->y, each, height, label,
                                          style, TouchText::normal);
}

static TouchButton choice_style(bool on)
{
    return on ? TouchButton::primary : TouchButton::normal;
}

// "[NAME          50%]", `*value` in minimum..maximum by `steps` to the unit; true when it moved.
static bool slider_row(Rows* rows, const char* id, const char* name, float* value, float minimum, float maximum, float steps)
{
    bool moved = false;
    if (rows->drawn)
    {
        char text[16];
        std::snprintf(text, sizeof(text), "%d%%", static_cast<int>(std::lround(*value * 100.0f)));
        float share = (clampf(*value, minimum, maximum) - minimum) / (maximum - minimum);
        if (touch_ui_slider(rows->ui, id, &share, text, rows->x, rows->y, rows->width, ROW_LOW, name))
        {
            float wanted = std::round((minimum + share * (maximum - minimum)) * steps) / steps;
            moved = wanted != *value;
            *value = wanted;
        }
    }
    next_row(rows, ROW_LOW);
    return moved;
}

// An opacity or a corner: 0..100% by 5.
static bool share_row(Rows* rows, const char* id, const char* name, float* value)
{
    return slider_row(rows, id, name, value, 0.0f, 1.0f, 20.0f);
}

// "NAME          [ #]"; true when tapped.
static bool switch_row(Rows* rows, const char* id, const char* name, bool on)
{
    bool tapped = false;
    if (rows->drawn)
    {
        const TouchUi* ui = rows->ui;
        const RetroUiPalette* palette = &ui->palette;
        bool held = false;
        tapped = touch_ui_area(ui, id, rows->x, rows->y, rows->width, ROW_LOW, &held, TouchNav::reachable);
        touch_ui_text(ui, rows->x, touch_ui_centered_text_y(ui, rows->y, ROW_LOW, TouchText::normal), name, palette->text, TouchText::normal);
        float x = rows->x + rows->width - SWITCH_WIDTH;
        constexpr float EDGE = 3.0f;
        constexpr float KNOB = ROW_LOW - 2.0f * EDGE;
        touch_ui_rect(ui, x, rows->y, SWITCH_WIDTH, ROW_LOW, palette->field_face);
        touch_ui_outline(ui, x, rows->y, SWITCH_WIDTH, ROW_LOW, 1.0f, on ? palette->control : palette->button_light);
        touch_ui_rect(ui, on ? x + SWITCH_WIDTH - EDGE - KNOB : x + EDGE, rows->y + EDGE, KNOB, KNOB,
                      on ? palette->control : palette->text_disabled);
    }
    next_row(rows, ROW_LOW);
    return tapped;
}

// --- Its pages --------------------------------------------------------------

// SCOPE: whose layout is edited; the one that has its own is underlined in its color.
static void scope_row(PadEditor* editor, Rows* rows)
{
    if (editor->scope_count == 0)
    {
        return;
    }
    constexpr float LINE = 2.0f;
    float each = rows->width / static_cast<float>(editor->scope_count);
    for (uint32_t i = 0; rows->drawn && i < editor->scope_count; i++)
    {
        const PadEditorScope* scope = &editor->scopes[i];
        float x = rows->x + static_cast<float>(i) * each;
        char id[24];
        std::snprintf(id, sizeof(id), "##edit_scope%u", static_cast<unsigned>(i));
        if (touch_ui_button(rows->ui, id, x, rows->y, each - 1.0f, ROW_LOW, scope->name, choice_style(i == editor->scope), TouchText::normal))
        {
            editor->scope_picked = static_cast<int32_t>(i);
        }
        if (scope->own && scope->color != 0)
        {
            touch_ui_rect(rows->ui, x, rows->y + ROW_LOW - LINE, each - 1.0f, LINE, scope->color);
        }
    }
    next_row(rows, ROW_LOW);
}

// RESET acts held, its ring filling (Andrés, 2026-12-17: a RESET ALL has it).
static void reset_button(PadEditor* editor, const Rows* rows, uint32_t index, uint32_t count)
{
    char ring[4] = {};
    pixel_font_imgui_hold_ring(editor->reset_held / RESET_HOLD, ring);
    char label[64];
    std::snprintf(label, sizeof(label), "%s %s", ring, editor->text.reset);
    column_button(rows, "##reset", label, index, count, ROW, TouchButton::normal);
    if (!rows->drawn)
    {
        return;
    }
    if (!ImGui::IsItemActive())
    {
        editor->reset_held = 0.0f;
        return;
    }
    float before = editor->reset_held;
    editor->reset_held += ImGui::GetIO().DeltaTime;
    if (before < RESET_HOLD && editor->reset_held >= RESET_HOLD)
    {
        editor->request = PadEditorRequest::reset;   // (once: it stays full until it is let go)
    }
}

// True when DONE was tapped.
static bool main_page(PadEditor* editor, Rows* rows)
{
    scope_row(editor, rows);
    if (column_button(rows, "##elements", editor->text.elements, 0, 3, ROW, TouchButton::normal))
    {
        editor->page = PadEditorPage::elements;
    }
    reset_button(editor, rows, 1, 3);
    bool done = column_button(rows, "##done", editor->text.done, 2, 3, ROW, TouchButton::primary);
    next_row(rows, ROW);
    bool pixel = column_button(rows, "##pixel", editor->text.pixel, 0, 2, ROW_LOW, choice_style(!editor->look->smooth));
    bool smooth = column_button(rows, "##smooth", editor->text.smooth, 1, 2, ROW_LOW, choice_style(editor->look->smooth));
    if (pixel || smooth)
    {
        editor->look->smooth = smooth;
        editor->look_changed = true;
    }
    next_row(rows, ROW_LOW);
    editor->look_changed = share_row(rows, "##background", editor->text.background, &editor->look->background) || editor->look_changed;
    editor->snap = switch_row(rows, "##snap", editor->text.snap, editor->snap) ? !editor->snap : editor->snap;
    return done;
}

static void elements_page(PadEditor* editor, PadLayout* layout, Rows* rows)
{
    if (editor->extras != nullptr)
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
        constexpr uint32_t COUNT = sizeof(adds) / sizeof(adds[0]);
        heading(rows, editor->text.add);
        for (uint32_t i = 0; i < COUNT; i++)
        {
            if (column_button(rows, adds[i].id, adds[i].label, i, COUNT, ROW, TouchButton::normal) &&
                editor->extras->extras.size() < PAD_EXTRAS_MAX)
            {
                editor->request = adds[i].request;
            }
        }
        next_row(rows, ROW);
        if (column_button(rows, "##add_kept", editor->text.kept, 0, 1, ROW_LOW, TouchButton::normal))
        {
            editor->request = PadEditorRequest::add_kept;
        }
        next_row(rows, ROW_LOW);
    }
    // The groups this pad has, lit while they show, two to a row; one left over
    // has the whole row: SELECT / START goes last, it has the longest name.
    heading(rows, editor->text.show);
    PadGroup groups[PAD_GROUP_COUNT] = {};
    uint32_t count = 0;
    for (int32_t g = 0; g < PAD_GROUP_COUNT; g++)
    {
        PadGroup group = static_cast<PadGroup>(g);
        if (group != PadGroup::center && pad_layout_offers_group(layout, group))
        {
            groups[count++] = group;
        }
    }
    if (pad_layout_offers_group(layout, PadGroup::center))
    {
        groups[count++] = PadGroup::center;
    }
    for (uint32_t i = 0; i < count; i++)
    {
        PadGroupEdit* edit = &layout->groups[static_cast<int32_t>(groups[i])];
        char id[24];
        std::snprintf(id, sizeof(id), "##edit_show%u", static_cast<unsigned>(i));
        bool alone = i % 2 == 0 && i + 1 == count;
        if (column_button(rows, id, editor->text.groups[static_cast<int32_t>(groups[i])], i % 2, alone ? 1u : 2u, ROW_LOW, choice_style(!edit->hidden)))
        {
            edit->hidden = !edit->hidden;
        }
        if (i % 2 == 1 || alone)
        {
            next_row(rows, ROW_LOW);
        }
    }
}

// EDIT (the frontend's window, for a button or a menu) and DELETE, for what can go: not the block.
static void picked_actions(PadEditor* editor, PadLayout* layout, Picked kind, Rows* rows)
{
    if (editor->block_picked)
    {
        return;
    }
    bool change = kind == Picked::button;
    if (change && column_button(rows, "##change", editor->text.change, 0, 2, ROW, TouchButton::normal))
    {
        editor->request = PadEditorRequest::change;
    }
    if (column_button(rows, "##remove", editor->text.remove, change ? 1u : 0u, change ? 2u : 1u, ROW, TouchButton::normal))
    {
        if (kind == Picked::group)
        {
            layout->groups[static_cast<int32_t>(editor->selected)].hidden = true;
        }
        else
        {
            editor->extras->extras.erase(editor->extras->extras.begin() + editor->picked);
        }
        pad_editor_unpick(editor);
    }
    next_row(rows, ROW);
}

// The picked one's: what is its own, then what it shares; sideways in two columns.
static void picked_page(PadEditor* editor, PadLayout* layout, Picked kind, bool sideways, Rows* rows)
{
    bool button = kind == Picked::button;
    if (button)
    {
        heading(rows, editor->text.common);
    }
    bool two = sideways && kind != Picked::area;
    Rows left = *rows;
    left.width = two ? (rows->width - GAP) * 0.5f : rows->width;
    Rows right = left;
    right.x += left.width + GAP;
    Rows* shared = two ? &right : &left;
    if (kind == Picked::group)
    {
        heading(&left, editor->text.current);
    }
    bool sized = slider_row(&left, "##size", editor->text.size, picked_size(editor, layout, kind), PAD_SCALE_MIN, PAD_SCALE_MAX, SIZE_STEPS);
    bool changed = button && sized;
    if (kind != Picked::area)
    {
        float* rounding = button ? &editor->buttons->rounding : &editor->rounding[static_cast<int32_t>(editor->selected)];
        bool rounded = share_row(&left, "##rounding", editor->text.rounding, rounding);
        changed = changed || (button && rounded);
        if (kind == Picked::group)
        {
            heading(shared, editor->text.common);
        }
        bool fill = share_row(shared, "##fill", editor->text.fill, button ? &editor->buttons->fill : &editor->look->fill);
        bool border = share_row(shared, "##border", editor->text.border, button ? &editor->buttons->border : &editor->look->border);
        bool labels = share_row(shared, "##labels", editor->text.labels, button ? &editor->buttons->labels : &editor->look->labels);
        editor->look_changed = editor->look_changed || (!button && (fill || border || labels));
        changed = changed || (button && (fill || border || labels));
    }
    editor->buttons_changed = editor->buttons_changed || changed;
    picked_actions(editor, layout, kind, &left);   // (last: what is picked may be gone after it)
    rows->y = two && right.y > left.y ? right.y : left.y;
}

// The page that shows now, under the title. True when DONE was tapped.
static bool page_rows(PadEditor* editor, PadLayout* layout, Picked kind, bool sideways, Rows* rows)
{
    if (kind != Picked::nothing)
    {
        picked_page(editor, layout, kind, sideways, rows);
        return false;
    }
    if (editor->page == PadEditorPage::elements)
    {
        elements_page(editor, layout, rows);
        return false;
    }
    return main_page(editor, rows);
}

// --- The menu ---------------------------------------------------------------

// How much of what is edited the menu covers: one for each thing, and the
// picked one more than all the others together.
static uint32_t covered(const EditedThings* things, const PadExtraRect* menu)
{
    constexpr uint32_t PICKED = 1000;
    uint32_t count = 0;
    for (uint32_t i = 0; i < things->count; i++)
    {
        if (pad_rects_overlap(menu, &things->rects[i]))
        {
            count += i == things->picked ? PICKED : 1;
        }
    }
    return count;
}

// Where the menu goes, `menu`'s size known: where it was dragged, or at the top,
// or at the bottom when that covers less. The whole of it on the screen. The end
// is kept: what is picked grows under a finger on SIZE, and the menu can't jump
// away from that finger.
static void place_menu(PadEditor* editor, const TouchUi* ui, const PadFrame* frame, const PadLayout* layout, PadExtraRect* menu)
{
    float width = touch_ui_width(ui);
    float height = touch_ui_height(ui);
    int32_t side = width > height ? 1 : 0;
    float room_x = std::fmax(0.0f, width - menu->width);
    float room_y = std::fmax(0.0f, height - menu->height);
    if (editor->moved[side])
    {
        menu->x = std::floor(clampf(editor->menu_x[side], 0.0f, room_x));
        menu->y = std::floor(clampf(editor->menu_y[side], 0.0f, room_y));
        return;
    }
    menu->x = std::floor(room_x * 0.5f);
    menu->y = std::fmin(MENU_MARGIN, room_y);
    PadExtraRect low = *menu;
    low.y = std::fmax(0.0f, room_y - MENU_MARGIN);
    EditedThings things;
    edited_things(editor, ui, frame, layout, true, &things);
    if (editor->menu_side != side || editor->menu_picked != things.picked || editor->menu_page != editor->page)
    {
        editor->menu_side = side;
        editor->menu_picked = things.picked;
        editor->menu_page = editor->page;
        editor->menu_low = covered(&things, &low) < covered(&things, menu);
    }
    *menu = editor->menu_low ? low : *menu;
}

static const char* title_text(PadEditor* editor, Picked kind)
{
    switch (kind)
    {
        case Picked::nothing:
            return editor->page == PadEditorPage::elements ? editor->text.elements : editor->text.title;
        case Picked::group:
            return editor->text.groups[static_cast<int32_t>(editor->selected)];
        case Picked::area:
            return editor->text.area;
        case Picked::button:
            break;
    }
    size_t index = static_cast<size_t>(editor->picked);
    bool named = editor->picked >= 0 && editor->faces != nullptr && index < editor->faces->size();
    return named ? (*editor->faces)[index].button.label.c_str() : editor->text.block;
}

// [<], the grip with the title (dragged, it moves the menu) and the arrow that collapses it.
static void title_row(PadEditor* editor, const TouchUi* ui, const PadExtraRect* menu, Picked kind, float x, float y, float inner)
{
    const RetroUiPalette* palette = &ui->palette;
    const char* title = title_text(editor, kind);
    bool first = kind == Picked::nothing && editor->page == PadEditorPage::main;
    float left = x;
    if (!first)
    {
        if (touch_ui_button(ui, "##edit_back", x, y, ROW, ROW, PIXEL_FONT_UTF8_ARROW_LEFT, TouchButton::normal, TouchText::normal))
        {
            pad_editor_unpick(editor);
        }
        left += ROW + GAP;
    }
    float width = x + inner - ROW - GAP - left;
    bool held = false;
    touch_ui_area(ui, "##edit_grip", left, y, width, ROW, &held, TouchNav::taps_only);
    if (held && ImGui::IsMouseDragging(ImGuiMouseButton_Left, DRAG_FROM))
    {
        int32_t side = touch_ui_width(ui) > touch_ui_height(ui) ? 1 : 0;
        ImVec2 delta = ImGui::GetIO().MouseDelta;
        float scale = static_cast<float>(ui->scale);
        // (Kept unrounded: whole pixels would lose a slow finger.)
        float from_x = editor->moved[side] ? editor->menu_x[side] : menu->x;
        float from_y = editor->moved[side] ? editor->menu_y[side] : menu->y;
        editor->menu_x[side] = clampf(from_x + delta.x / scale, 0.0f, std::fmax(0.0f, touch_ui_width(ui) - menu->width));
        editor->menu_y[side] = clampf(from_y + delta.y / scale, 0.0f, std::fmax(0.0f, touch_ui_height(ui) - menu->height));
        editor->moved[side] = true;
    }
    constexpr float LINE = 2.0f;
    for (int32_t i = 0; i < 3; i++)
    {
        touch_ui_rect(ui, left, y + 5.0f + static_cast<float>(i) * 2.0f * LINE, GRIP_WIDTH, LINE, palette->control);
    }
    touch_ui_text_fit(ui, left + GRIP_WIDTH + GAP, touch_ui_centered_text_y(ui, y, ROW, TouchText::normal), width - GRIP_WIDTH - GAP, title,
                      kind == Picked::nothing ? palette->text_highlight : PAD_PART_LIT, TouchText::normal);
    if (touch_ui_button(ui, "##collapse", x + inner - ROW, y, ROW, ROW,
                        editor->collapsed ? PIXEL_FONT_UTF8_ARROW_DOWN : PIXEL_FONT_UTF8_ARROW_UP, TouchButton::normal, TouchText::normal))
    {
        editor->collapsed = !editor->collapsed;
    }
}

// The menu and what its buttons do. True when DONE was tapped.
static bool draw_menu(PadEditor* editor, const TouchUi* ui, const PadFrame* frame, PadLayout* layout)
{
    bool sideways = touch_ui_width(ui) > touch_ui_height(ui);
    Picked kind = picked_kind(editor, layout);
    bool collapsed = editor->collapsed;   // (its button changes it for the next frame)
    PadExtraRect menu;
    menu.width = std::fmin(sideways ? MENU_WIDTH_SIDEWAYS : MENU_WIDTH, touch_ui_width(ui) - 2.0f * MENU_MARGIN);
    Rows rows = {ui, MENU_PADDING, MENU_PADDING, menu.width - 2.0f * MENU_PADDING, false};
    next_row(&rows, ROW);   // the title
    if (!collapsed)
    {
        page_rows(editor, layout, kind, sideways, &rows);
    }
    menu.height = rows.y - GAP + MENU_PADDING;
    place_menu(editor, ui, frame, layout, &menu);
    touch_ui_rect(ui, menu.x, menu.y, menu.width, menu.height, ui->palette.panel_face);

    rows = {ui, menu.x + MENU_PADDING, menu.y + MENU_PADDING, rows.width, true};
    float title_y = rows.y;
    next_row(&rows, ROW);
    bool done = !collapsed && page_rows(editor, layout, kind, sideways, &rows);
    // (After the page: [<] unpicks what the page was about.)
    title_row(editor, ui, &menu, kind, rows.x, title_y, rows.width);

    // Taps go to the first item under them: the menu's buttons above, then
    // the menu itself (so they don't reach what is under it).
    bool held = false;
    touch_ui_area(ui, "##edit_menu", menu.x, menu.y, menu.width, menu.height, &held, TouchNav::taps_only);
    return done;
}

bool pad_editor_draw(PadEditor* editor, const TouchUi* ui, const PadFrame* frame, PadLayout* layout)
{
    editor->request = PadEditorRequest::none;
    editor->scope_picked = -1;
    bool pinching = pinch(editor, ui, layout);
    editor->moved_press = editor->moved_press || pinching || ImGui::IsMouseDragging(ImGuiMouseButton_Left, DRAG_FROM);
    Picked kind = picked_kind(editor, layout);

    // The parts (not playable while editing), each group outlined.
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
        outline_thing(ui, x, y, width, height, kind == Picked::group && group == editor->selected, kind == Picked::group);
    }
    draw_extras(editor, ui, kind);
    if (editor->block != nullptr)
    {
        const PadExtraRect* rect = &editor->block->rect;
        outline_thing(ui, rect->x, rect->y, rect->width, rect->height, editor->block_picked, kind == Picked::button);
    }

    // The menu's buttons take the taps before what is under it.
    bool done = !editor->dragging && draw_menu(editor, ui, frame, layout);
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
            pick_group(editor, group);
            ImVec2 delta = drag_delta();
            group_edit->dx += delta.x / pixels_per_dp;
            group_edit->dy += delta.y / pixels_per_dp;
        }
        if (released && editor->dragging && editor->snap && !pinching)   // (a tap only picks it)
        {
            group_edit->dx = snapped(group_edit->dx);
            group_edit->dy = snapped(group_edit->dy);
        }
    }
    // A tap where there is nothing: nothing is picked. (The finger that began a
    // pinch or a swipe there is no tap when it lifts.)
    if (touch_ui_area(ui, "##edit_empty", 0.0f, 0.0f, touch_ui_width(ui), touch_ui_height(ui), &held, TouchNav::taps_only) &&
        !editor->moved_press)
    {
        pad_editor_unpick(editor);
    }
    editor->moved_press = editor->moved_press && any_finger_down(ui->fingers);
    editor->dragging = pinching || (any && (editor->dragging || ImGui::IsMouseDragging(ImGuiMouseButton_Left, DRAG_FROM)));
    if (editor->dragging)
    {
        editor->menu_side = -1;   // the menu is away: it comes back where it covers least now
    }
    return done;
}
