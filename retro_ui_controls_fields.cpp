// A row (marker, label, end button) and the controls that fill it: check, number,
// slider, color, text and edit fields, code boxes and picker. The row's state is
// shared by every control here, which is why they stay together.
// The other parts of the controls are listed in retro_ui_controls.h.

#include "retro_ui_controls.h"

#include <cmath>
#include <cstdio>
#include <cstring>

#include "imgui.h"
#include "imgui_internal.h"   // FindRenderedTextEnd

#include "pixel_font_imgui.h"
#include "port_indicators.h"
#include "retro_ui.h"
#include "retro_ui_context.h"
#include "retro_ui_internal.h"

// --- The row ----------------------------------------------------------------

float retro_ui_internal_take_control_width()
{
    RetroUiRowState* state = &g_retro_ui.row;
    float width = ImGui::GetContentRegionAvail().x - state->reserved - state->next_reserved;
    if (state->next_width > 0.0f)
    {
        width = state->next_width;
    }
    state->next_reserved = 0.0f;
    state->next_width = 0.0f;
    return width;
}

void retro_ui_next_width(float width)
{
    g_retro_ui.row.next_width = width;
}

void retro_ui_set_rows_stacked(bool on)
{
    g_retro_ui.row.stacked = on;
}

void retro_ui_push_close_rows()
{
    float block = retro_ui_internal_block();
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(ImGui::GetStyle().ItemSpacing.x, block));
}

void retro_ui_pop_close_rows()
{
    ImGui::PopStyleVar();
}

bool retro_ui_row_focused()
{
    return g_retro_ui.row.focused;
}

// The end button's width; one with a hold has room for its ring too.
static float end_button_width(const RetroUiRow* row)
{
    if (row->end_button_hold <= 0.0f)
    {
        return retro_ui_button_width(row->end_button);
    }
    char shown[160] = {};
    retro_ui_hold_label(row->end_button, 0.0f, shown, sizeof(shown));
    return retro_ui_button_width(shown);
}

// The end button with a hold: its ring, filling while it's held. True when pressed
// (not the let-go after a hold); the row is held (end_held) when the hold went off.
static bool end_button_with_hold(const RetroUiRow* row, bool usable, float width)
{
    RetroUiRowState* state = &g_retro_ui.row;
    ImGuiID id = ImGui::GetID("###hold");   // the button's own id (the label's "###hold")
    char shown[160] = {};
    retro_ui_hold_label(row->end_button, state->end_hold_id == id ? state->end_hold_progress : 0.0f, shown, sizeof(shown));
    char label[200] = {};
    std::snprintf(label, sizeof(label), "%s###hold", shown);   // (the id stays while the ring turns)
    bool pressed = retro_ui_button_sized(label, width, 0.0f) && usable;
    if (!usable)
    {
        return false;
    }
    bool done = false;
    float progress = retro_ui_item_hold(row->end_button_hold, &done);
    if (progress > 0.0f)
    {
        state->end_hold_id = id;
        state->end_hold_progress = progress;
    }
    else if (state->end_hold_id == id)
    {
        state->end_hold_id = 0;
        state->end_hold_progress = 0.0f;
    }
    if (done)
    {
        state->end_held = true;
        state->end_hold_spent = id;
    }
    if (state->end_hold_spent == id && (pressed || !ImGui::IsItemActive()))
    {
        state->end_hold_spent = done ? id : 0;
        pressed = false;   // the let-go after the hold
    }
    return pressed;
}

bool retro_ui_row_end_held()
{
    return g_retro_ui.row.end_held;
}

constexpr float CARD_SQUARE = 6.0f;   // a layer's square, its edge included (retro pixels)
constexpr float CARD_SQUARE_EDGE = 1.0f;

int retro_ui_row_box_clicked()
{
    int box = g_retro_ui.row.box_clicked;
    g_retro_ui.row.box_clicked = -1;
    return box;
}

// One box's width and the three boxes' with their gaps.
static float marker_box_width()
{
    float text = ImGui::GetTextLineHeight();
    float pixel = std::floor(text / 8.0f) > 1.0f ? std::floor(text / 8.0f) : 1.0f;   // a retro pixel
    return ImGui::CalcTextSize("W").x + 2.0f * pixel;
}

static float marker_boxes_width()
{
    float text = ImGui::GetTextLineHeight();
    float pixel = std::floor(text / 8.0f) > 1.0f ? std::floor(text / 8.0f) : 1.0f;
    return 3.0f * marker_box_width() + 2.0f * pixel;
}

float retro_ui_marker_column_width()
{
    return marker_boxes_width() + ImGui::GetStyle().ItemSpacing.x;   // (SameLine after the boxes)
}

// The theme's color of a layer's overrides: 0 core, 1 folder, 2 game.
static uint32_t layer_color(int layer)
{
    const RetroUiPalette* palette = retro_ui_palette();
    return layer == 0 ? palette->override_core : layer == 1 ? palette->override_folder : palette->override_game;
}

// A layer's square: filled with its color while the layer holds a value, else its outline.
static void draw_layer_square(ImDrawList* draw, ImVec2 at, float side, float block, bool set, uint32_t color)
{
    ImVec2 end(at.x + side, at.y + side);
    if (set)
    {
        draw->AddRectFilled(at, end, retro_ui_color_imgui(color));
        return;
    }
    draw->AddRect(at, end, retro_ui_color_imgui(color), 0.0f, 0, CARD_SQUARE_EDGE * block);
}

// The marker column: three boxes (core, folder, game), a square in each filled
// whose layer holds a value; rows without boxes keep their room (and a single
// `marker` goes in the first). Each box's tooltip says what its layer is.
static void draw_marker_boxes(const RetroUiRow* row)
{
    g_retro_ui.row.box_clicked = -1;
    float text = ImGui::GetTextLineHeight();
    float pixel = std::floor(text / 8.0f) > 1.0f ? std::floor(text / 8.0f) : 1.0f;   // a retro pixel
    float box_width = marker_box_width();
    float box_height = text + 2.0f * pixel;
    float gap = pixel;
    float total = marker_boxes_width();
    ImVec2 corner = ImGui::GetCursorScreenPos();
    float top = corner.y + std::floor((ImGui::GetFrameHeight() - box_height) * 0.5f);
    ImDrawList* draw = ImGui::GetWindowDrawList();
    if (!row->marker_boxes && row->marker != nullptr)
    {
        ImVec2 size = ImGui::CalcTextSize(row->marker);
        ImVec2 at(corner.x + std::floor((box_width - size.x) * 0.5f), top + std::floor((box_height - size.y) * 0.5f));
        draw->AddText(at, retro_ui_color_imgui(row->marker_color), row->marker);
        if (row->marker_help != nullptr && ImGui::IsMouseHoveringRect(at, ImVec2(at.x + size.x, at.y + size.y)) &&
            ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem))
        {
            retro_ui_tooltip(row->marker_help);
        }
    }
    float square = CARD_SQUARE * pixel;   // the cards' squares, each in its box's place
    for (int i = 0; i < 3 && row->marker_boxes; i++)
    {
        ImVec2 min(corner.x + static_cast<float>(i) * (box_width + gap), top);
        ImVec2 max(min.x + box_width, min.y + box_height);
        ImVec2 at(min.x + std::floor((box_width - square) * 0.5f), min.y + std::floor((box_height - square) * 0.5f));
        draw_layer_square(draw, at, square, pixel, row->box_set[i], layer_color(i));
        if (!row->box_set[i] || !ImGui::IsMouseHoveringRect(min, max) ||
            !ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem))
        {
            continue;
        }
        if (row->box_help[i] != nullptr)
        {
            retro_ui_tooltip(row->box_help[i]);
        }
        // A click on a filled one clears that layer's value (Andrés, 2026-12-17).
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) && ImGui::GetActiveID() == 0)
        {
            g_retro_ui.row.box_clicked = i;
        }
    }
    ImGui::Dummy(ImVec2(total, ImGui::GetFrameHeight()));
}

// --- A row as a card (page mode) ---------------------------------------------
//
// On a page (a phone, a console, a TV) each row is a card, one shape for every
// setting (Andrés, 2026-12-20, one panel version 2): the button's idle face,
// its title on the first line, the control under it across the card's whole
// width, and, on a row with layers (the override boxes), a bottom row: three
// small squares at the left, one per layer (core, folder, game), each filled
// with its layer's color while that layer holds a value (an outline in that
// color otherwise), and the row's end button (its RESET) at the right as
// "↺ RESET". A tap on a filled square clears that layer, as a click on the
// desktop's box does.
//
// Two taps on a phone (the QUICK MENU's rule for a finger, side_panel.h): the
// first tap on a card picks the whole card, outlined in the focus color, and
// the help bar explains it; the next one acts inside it. Until it's picked,
// an item over the whole card (the "cover", from last frame's height) takes
// the tap, so nothing in it acts. Not on a console or a TV, where the mouse
// acts at once as in the QUICK MENU, and never for the keys or a gamepad.

constexpr float CARD_PAD = 4.0f;      // retro pixels around the card's contents
constexpr float CARD_PICKED = 2.0f;   // the picked card's outline
constexpr float CARD_SQUARE_GAP = 3.0f;

static bool row_is_card()
{
    return retro_ui_page_mode();
}

// The card picked in the window being drawn (its cover's id), kept in the window.
static ImGuiID picked_key()
{
    return ImHashStr("retro_ui_card_picked");
}

void retro_ui_internal_forget_picked_card()
{
    ImGui::GetCurrentWindow()->StateStorage.SetInt(picked_key(), 0);
}

// A finger picks a card before it acts in it: a phone (page mode, not a console).
static bool cards_take_two_taps()
{
    return retro_ui_page_mode() && !retro_ui_console();
}

// The item over the whole card while it isn't picked: drawn first, it takes
// the tap, so the controls under it don't (ImGui hovers the first item there).
// It takes no room, and the keys never reach it.
static void card_cover(ImGuiWindow* window, float right)
{
    RetroUiCardState* card = &g_retro_ui.card;
    float height = window->StateStorage.GetFloat(card->id, 0.0f);   // last frame's
    if (card->picked || height <= 0.0f || !cards_take_two_taps())
    {
        return;
    }
    ImRect box(card->corner, ImVec2(right, card->corner.y + height));
    // A greyed card is picked too: its help says why it's greyed.
    ImGuiContext* context = ImGui::GetCurrentContext();
    ImGuiItemFlags flags = context->CurrentItemFlags;
    context->CurrentItemFlags &= ~ImGuiItemFlags_Disabled;
    if (ImGui::ItemAdd(box, card->id, nullptr, ImGuiItemFlags_NoNav))
    {
        bool hovered = false;
        bool held = false;
        if (ImGui::ButtonBehavior(box, card->id, &hovered, &held))
        {
            window->StateStorage.SetInt(picked_key(), static_cast<int>(card->id));
            card->picked = true;
        }
    }
    context->CurrentItemFlags = flags;
}

// The room of a card's face: what is drawn until face_end sits inside it, `pad`
// from each side (drawn outside them, a card in a scrolling child, the strip
// windows, loses its sides).
static void face_begin(float pad)
{
    RetroUiCardState* card = &g_retro_ui.card;
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    card->corner = ImGui::GetCursorScreenPos();
    ImGui::Dummy(ImVec2(0.0f, pad - ImGui::GetStyle().ItemSpacing.y > 0.0f ? pad - ImGui::GetStyle().ItemSpacing.y : 0.0f));
    ImGui::Indent(pad);
    window->WorkRect.Max.x -= pad;
    window->ContentRegionRect.Max.x -= pad;
    card->inset = pad;
    card->splitter.Split(ImGui::GetWindowDrawList(), 2);
    card->splitter.SetCurrentChannel(ImGui::GetWindowDrawList(), 1);
}

// The face's rectangle, now that its contents' height is known. What is drawn
// next goes under them, until face_merge.
static ImRect face_end(float pad)
{
    RetroUiCardState* card = &g_retro_ui.card;
    card->splitter.SetCurrentChannel(ImGui::GetWindowDrawList(), 0);
    float bottom = ImGui::GetCursorScreenPos().y - ImGui::GetStyle().ItemSpacing.y + pad;
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    window->WorkRect.Max.x += card->inset;
    window->ContentRegionRect.Max.x += card->inset;
    ImGui::Unindent(card->inset);
    card->inset = 0.0f;
    return ImRect(card->corner, ImVec2(window->ContentRegionRect.Max.x, bottom));
}

static void face_merge(float pad)
{
    g_retro_ui.card.splitter.Merge(ImGui::GetWindowDrawList());
    ImGui::Dummy(ImVec2(0.0f, pad));
}

static void card_begin()
{
    RetroUiCardState* card = &g_retro_ui.card;
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    card->corner = ImGui::GetCursorScreenPos();
    card->id = window->GetID("##card");
    card->picked = cards_take_two_taps() && window->StateStorage.GetInt(picked_key(), 0) == static_cast<int>(card->id);
    card_cover(window, window->ContentRegionRect.Max.x);
    face_begin(CARD_PAD * retro_ui_internal_block());
    card->drawing = true;
    retro_ui_internal_card_text_begin();
}

// The bottom row of a card with layers: the three squares, then "↺ RESET" at
// the right (greyed while hidden). True when RESET was pressed; a filled
// square tapped is the next frame's retro_ui_row_box_clicked, as the desktop's box.
static bool card_bottom_row(const RetroUiRow* row)
{
    const RetroUiPalette* palette = retro_ui_palette();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    float block = retro_ui_internal_block();
    float height = ImGui::GetTextLineHeight();
    float square = CARD_SQUARE * block;
    float gap = CARD_SQUARE_GAP * block;
    ImVec2 corner = ImGui::GetCursorScreenPos();
    bool usable = row->enabled && (ImGui::GetItemFlags() & ImGuiItemFlags_Disabled) == 0;
    for (int i = 0; i < 3; i++)
    {
        // Its tap area takes the row's height and the gap after it: a square alone is too small for a finger.
        ImGui::PushID(i);
        ImGui::SetCursorScreenPos(ImVec2(corner.x + static_cast<float>(i) * (square + gap), corner.y));
        bool lit = row->box_set[i];
        bool tapped = ImGui::InvisibleButton("##square", ImVec2(square + gap, height)) && lit && usable;
        ImGui::PopID();
        if (tapped)
        {
            // The row's caller asks for it after its begin, before this is drawn: the next frame's begin hands it out.
            ImGui::GetCurrentWindow()->StateStorage.SetInt(g_retro_ui.card.id + 1u, i + 1);
        }
        if (lit && row->box_help[i] != nullptr && !retro_ui_internal_help_item(nullptr, row->box_help[i]))
        {
            retro_ui_item_tooltip(row->box_help[i]);
        }
        ImVec2 min(corner.x + static_cast<float>(i) * (square + gap), corner.y + std::floor((height - square) * 0.5f));
        draw_layer_square(draw, min, square, block, lit, usable ? layer_color(i) : palette->text_disabled);
    }
    bool pressed = false;
    if (row->end_button != nullptr)
    {
        char label[200] = {};
        std::snprintf(label, sizeof(label), "%s %s", PIXEL_FONT_UTF8_RESET, row->end_button);
        float width = ImGui::CalcTextSize(label).x;
        float right = ImGui::GetWindowPos().x + ImGui::GetContentRegionMax().x;
        ImGui::SetCursorScreenPos(ImVec2(right - width, corner.y));
        bool reset_usable = usable && !row->end_button_hidden;
        ImGui::PushID("end");
        // Not a stop for the keys: on its own line it would come between
        // every changed row and the next. A gamepad resets the row it is on
        // with its own button, as the squares are only for a finger.
        pressed = ImGui::InvisibleButton("##reset", ImVec2(width, height)) && reset_usable;
        ImGui::PopID();
        bool hovered = ImGui::IsItemHovered() && reset_usable;
        draw->AddText(ImGui::GetItemRectMin(),
                      retro_ui_color_imgui(!reset_usable ? palette->text_disabled : hovered ? palette->highlight : palette->text),
                      label);
        if (reset_usable && row->end_button_help != nullptr && !retro_ui_internal_help_item(row->end_button, row->end_button_help))
        {
            retro_ui_item_tooltip(row->end_button_help);
        }
    }
    else
    {
        ImGui::SetCursorScreenPos(corner);
        ImGui::Dummy(ImVec2(3.0f * (square + gap), height));
    }
    return pressed;
}

// The card's face under its contents, its picked outline, and its height for
// the next frame's cover. True when its bottom row's RESET was pressed.
static bool card_end(const RetroUiRow* row)
{
    RetroUiCardState* card = &g_retro_ui.card;
    if (!card->drawing)
    {
        return false;
    }
    bool pressed = false;
    if (row->marker_boxes)
    {
        pressed = card_bottom_row(row);
    }
    retro_ui_internal_card_text_end();
    card->drawing = false;
    const RetroUiPalette* palette = retro_ui_palette();
    float block = retro_ui_internal_block();
    ImRect face = face_end(CARD_PAD * block);
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(face.Min, face.Max, retro_ui_color_imgui(palette->button_idle));
    if (card->picked)
    {
        draw->AddRect(face.Min, face.Max, retro_ui_color_imgui(palette->edge), 0.0f, 0, CARD_PICKED * block);
    }
    ImGui::GetCurrentWindow()->StateStorage.SetFloat(card->id, face.GetHeight());
    face_merge(CARD_PAD * block);
    return pressed;
}

// --- A card of a list ---------------------------------------------------------

constexpr float LIST_CARD_PAD = 5.0f;   // retro pixels around its contents

void retro_ui_begin_card()
{
    face_begin(LIST_CARD_PAD * retro_ui_internal_block());
}

void retro_ui_end_card(bool focused)
{
    const RetroUiPalette* palette = retro_ui_palette();
    float block = retro_ui_internal_block();
    ImRect face = face_end(LIST_CARD_PAD * block);
    float rounding = retro_ui_internal_corner(block);
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(face.Min, face.Max, retro_ui_color_imgui(palette->panel_face), rounding);
    if (focused && ImGui::GetIO().NavVisible)
    {
        // Inside the face: a list cuts what is drawn out of it.
        float half = block * 0.5f;
        draw->AddRect(ImVec2(face.Min.x + half, face.Min.y + half), ImVec2(face.Max.x - half, face.Max.y - half),
                      retro_ui_color_imgui(palette->edge), rounding, 0, block);
        if (ImGui::GetCurrentContext()->NavJustMovedToId != 0)
        {
            // The keys arrived at one of its buttons: all of the card shows, not only that button.
            ImGui::ScrollToRect(ImGui::GetCurrentWindow(), face, ImGuiScrollFlags_KeepVisibleEdgeY);
        }
    }
    face_merge(LIST_CARD_PAD * block);
}

void retro_ui_row_begin(const RetroUiRow* row)
{
    g_retro_ui.row.focus_before = ImGui::GetCurrentContext()->NavIdIsAlive;
    // A forgotten id: one shared by such rows (ImGui flags the clash in a
    // debug build) rather than a crash in PushID on a null string.
    ImGui::PushID(row->id != nullptr ? row->id : "##row");
    bool card = row_is_card();
    if (card)
    {
        card_begin();
    }
    g_retro_ui.row.corner = ImGui::GetCursorScreenPos();
    retro_ui_internal_set_label(row->label);
    retro_ui_internal_help_row_begin();
    // On a card with layers the end button is in its bottom row: the control
    // has the line's whole width.
    bool end_on_line = row->end_button != nullptr && !(card && row->marker_boxes);
    g_retro_ui.row.reserved = end_on_line ? end_button_width(row) + retro_ui_item_spacing() : 0.0f;
    g_retro_ui.row.next_reserved = 0.0f;
    if (card)
    {
        // The boxes are its bottom row's squares: one tapped last frame.
        ImGuiStorage* storage = &ImGui::GetCurrentWindow()->StateStorage;
        g_retro_ui.row.box_clicked = storage->GetInt(g_retro_ui.card.id + 1u, 0) - 1;
        storage->SetInt(g_retro_ui.card.id + 1u, 0);
    }
    else if (row->marker_column || row->marker_boxes || row->marker != nullptr)
    {
        draw_marker_boxes(row);
        ImGui::SameLine();
    }
    // Only when it is: ImGui counts BeginDisabled(false) too, and its color
    // swatches then draw with a saved opacity that may be 0 (invisible).
    if (!row->enabled)
    {
        ImGui::BeginDisabled();
    }
    if (row->label != nullptr)
    {
        ImGui::AlignTextToFramePadding();
        float start = ImGui::GetCursorPosX();
        bool clip = row->clip_label && row->label_width > 0.0f && !card;
        if (clip)
        {
            ImVec2 corner = ImGui::GetCursorScreenPos();
            ImGui::PushClipRect(corner, ImVec2(corner.x + row->label_width - retro_ui_item_spacing(), corner.y + ImGui::GetFrameHeight()),
                                true);
        }
        if (card)
        {
            // A card's title has the card's width: a long one goes on in lines.
            ImGui::PushTextWrapPos(0.0f);
            ImGui::TextUnformatted(row->label);
            ImGui::PopTextWrapPos();
        }
        else
        {
            ImGui::TextUnformatted(row->label);
        }
        if (clip)
        {
            ImGui::PopClipRect();
        }
        if (row->help != nullptr)
        {
            retro_ui_item_tooltip(row->help);
        }
        if (row->label_note != nullptr && row->label_note[0] != '\0')
        {
            // Dim, unless the row is greyed out already: dimmed twice it can't be read.
            bool disabled = (ImGui::GetItemFlags() & ImGuiItemFlags_Disabled) != 0;
            ImGui::SameLine();
            if (disabled)
            {
                ImGui::Text("\xC2\xB7 %s", row->label_note);
            }
            else
            {
                ImGui::TextDisabled("\xC2\xB7 %s", row->label_note);
            }
            if (row->help != nullptr)
            {
                retro_ui_item_tooltip(row->help);
            }
        }
        if (card || retro_ui_page_upright() || g_retro_ui.row.stacked)
        {
            // A card, or a narrow column: the control goes under its label
            // and takes the width (the next line starts at the window's left).
        }
        else if (row->label_width > 0.0f)
        {
            ImGui::SameLine(start + row->label_width);
        }
        else
        {
            ImGui::SameLine();
        }
    }
}

bool retro_ui_row_end(const RetroUiRow* row)
{
    bool pressed = false;
    g_retro_ui.row.end_held = false;
    if (!row->enabled)
    {
        // A disabled item needs AllowWhenDisabled for its tooltip.
        if (!retro_ui_internal_help_greyed_row(g_retro_ui.row.corner, row->label, row->disabled_help) && row->disabled_help != nullptr &&
            ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        {
            retro_ui_tooltip(row->disabled_help);
        }
    }
    // The end button fills the room kept for it: greyed out while hidden or
    // while the row is disabled, so every row ends at the right edge. (A
    // card with layers has it in its bottom row: card_end.)
    bool card_with_layers = g_retro_ui.card.drawing && row->marker_boxes;
    bool picked = g_retro_ui.card.drawing && g_retro_ui.card.picked;
    if (row->end_button != nullptr && !card_with_layers)
    {
        bool usable = row->enabled && !row->end_button_hidden;
        float width = end_button_width(row);
        ImGui::SameLine(ImGui::GetContentRegionMax().x - width);
        ImGui::PushID("end");
        if (row->enabled && !usable)
        {
            ImGui::BeginDisabled();
        }
        if (row->end_button_blank && row->end_button_hidden)
        {
            ImGui::Dummy(ImVec2(width, ImGui::GetFrameHeight()));
        }
        else if (row->end_button_hold > 0.0f)
        {
            pressed = end_button_with_hold(row, usable, width);
        }
        else
        {
            pressed = retro_ui_button(row->end_button) && usable;
        }
        if (row->enabled && !usable)
        {
            ImGui::EndDisabled();
        }
        ImGui::PopID();
        if (usable && row->end_button_help != nullptr)
        {
            if (!retro_ui_internal_help_item(row->end_button, row->end_button_help))
            {
                retro_ui_item_tooltip(row->end_button_help);
            }
        }
    }
    if (card_with_layers)
    {
        // Its bottom row, greyed with the rest while the row is.
        pressed = card_end(row);
    }
    if (!row->enabled)
    {
        ImGui::EndDisabled();
    }
    retro_ui_internal_help_row_end(row->label, row->help);
    if (picked)
    {
        // The picked card's help in the help bar (a greyed one says why).
        retro_ui_internal_help_picked(row->label, row->enabled ? row->help : row->disabled_help, !row->enabled);
    }
    g_retro_ui.row.reserved = 0.0f;
    g_retro_ui.row.next_reserved = 0.0f;
    g_retro_ui.row.focused = !g_retro_ui.row.focus_before && ImGui::GetCurrentContext()->NavIdIsAlive;
    if (!card_with_layers)
    {
        card_end(row);
    }
    ImGui::PopID();
    return pressed;
}

void retro_ui_reserve_button(const char* label)
{
    g_retro_ui.row.next_reserved += retro_ui_button_width(label) + retro_ui_item_spacing();
}

bool retro_ui_row_button(const char* id, const char* label)
{
    ImGui::SameLine();
    ImGui::PushID(id);
    bool pressed = retro_ui_button(label);
    ImGui::PopID();
    return pressed;
}

// --- Check, number, slider, color and text fields ---------------------------

bool retro_ui_check(const char* id, const char* label, bool* value)
{
    ImGui::PushID(id);
    char imgui_label[512] = {};
    std::snprintf(imgui_label, sizeof(imgui_label), "%s###check", label);
    bool changed = retro_ui_checkbox(imgui_label, value);
    ImGui::PopID();
    return changed;
}

bool retro_ui_switch(const char* id, const char* label, bool* value)
{
    float block = retro_ui_internal_block();
    float height = ImGui::GetFrameHeight();
    float track_width = std::floor(height * 1.75f);
    float width = retro_ui_internal_take_control_width();
    // A label too long for the line goes on under itself; the switch stays beside it.
    float wrap = width - track_width - retro_ui_item_spacing();
    wrap = wrap > 1.0f ? wrap : 1.0f;
    ImVec2 text = ImGui::CalcTextSize(label, nullptr, false, wrap);
    float padding = ImGui::GetStyle().FramePadding.y;
    float row_height = std::fmax(height, text.y + 2.0f * padding);
    ImVec2 min = ImGui::GetCursorScreenPos();
    ImVec2 max(min.x + width, min.y + row_height);
    ImGui::PushID(id);
    bool pressed = ImGui::InvisibleButton("##switch", ImVec2(std::fmax(width, 1.0f), row_height), ImGuiButtonFlags_EnableNav);
    ImGui::PopID();
    if (pressed)
    {
        *value = !*value;
    }
    const RetroUiPalette* palette = retro_ui_palette();
    bool disabled = (ImGui::GetItemFlags() & ImGuiItemFlags_Disabled) != 0;
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    draw_list->AddText(ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(min.x, min.y + padding),
                       retro_ui_color_imgui(disabled ? palette->text_disabled : palette->text), label, nullptr, wrap);
    // The track, filled while it's on, and the knob at its end: never by the color alone.
    ImVec2 track(max.x - track_width, std::floor(min.y + (row_height - height) * 0.5f));
    ImVec2 track_end(max.x, track.y + height);
    uint32_t face = !*value ? palette->field_face : disabled ? palette->text_disabled : palette->highlight;
    draw_list->AddRectFilled(track, track_end, retro_ui_color_imgui(face));
    draw_list->AddRect(track, track_end, retro_ui_color_imgui(palette->text_disabled), 0.0f, 0, block);
    float knob = height - 4.0f * block;
    float left = *value ? track_end.x - 2.0f * block - knob : track.x + 2.0f * block;
    draw_list->AddRectFilled(ImVec2(left, track.y + 2.0f * block), ImVec2(left + knob, track.y + 2.0f * block + knob),
                             retro_ui_color_imgui(disabled ? palette->panel_face : palette->button_face));
    draw_list->AddRect(ImVec2(left, track.y + 2.0f * block), ImVec2(left + knob, track.y + 2.0f * block + knob),
                       retro_ui_color_imgui(palette->text_disabled), 0.0f, 0, block);
    ImGui::RenderNavCursor(ImRect(min, max), ImGui::GetItemID());
    return pressed;
}

// A number on a page: ◀ value ▶. The arrows move it a step (held, they go on);
// a press on the value types one.
static bool page_number(const char* id, int32_t* value, int32_t step, const char* format)
{
    float width = retro_ui_internal_take_control_width();
    width = width > 0.0f ? width : ImGui::GetContentRegionAvail().x + width;
    float arrow = ImGui::GetFrameHeight();
    int number = static_cast<int>(*value);
    int each = step > 0 ? step : 1;
    ImGui::PushID(id);
    ImGui::PushItemFlag(ImGuiItemFlags_ButtonRepeat, true);
    bool less = retro_ui_button_sized("\xE2\x97\x80##less", arrow, 0.0f);
    ImGui::PopItemFlag();
    ImGui::SameLine(0.0f, 0.0f);
    ImGui::SetNextItemWidth(std::fmax(width - 2.0f * arrow, 1.0f));
    retro_ui_push_field_text();
    bool changed = ImGui::InputScalar("##number", ImGuiDataType_S32, &number, nullptr, nullptr, format);
    retro_ui_pop_field_text();
    ImGui::SameLine(0.0f, 0.0f);
    ImGui::PushItemFlag(ImGuiItemFlags_ButtonRepeat, true);
    bool more = retro_ui_button_sized("\xE2\x96\xB6##more", arrow, 0.0f);
    ImGui::PopItemFlag();
    ImGui::PopID();
    number += (more ? each : 0) - (less ? each : 0);
    *value = static_cast<int32_t>(number);
    return changed || less || more;
}

bool retro_ui_number_field_steps(const char* id, int32_t* value, int32_t step, int32_t fast_step)
{
    if (retro_ui_page_mode())
    {
        return page_number(id, value, step, "%d");
    }
    ImGui::PushID(id);
    int number = static_cast<int>(*value);
    ImGui::SetNextItemWidth(retro_ui_internal_take_control_width());
    retro_ui_push_field_text();
    bool changed = ImGui::InputInt("##number", &number, step > 0 ? step : 1, static_cast<int>(fast_step));
    retro_ui_pop_field_text();
    ImGui::PopID();
    *value = static_cast<int32_t>(number);
    return changed;
}

bool retro_ui_number_field_unit(const char* id, int32_t* value, int32_t step, const char* format)
{
    if (retro_ui_page_mode())
    {
        return page_number(id, value, step, format);
    }
    ImGui::PushID(id);
    int number = static_cast<int>(*value);
    int each = step > 0 ? step : 1;
    ImGui::SetNextItemWidth(retro_ui_internal_take_control_width());
    retro_ui_push_field_text();
    bool changed = ImGui::InputScalar("##number", ImGuiDataType_S32, &number, &each, nullptr, format);
    retro_ui_pop_field_text();
    ImGui::PopID();
    *value = static_cast<int32_t>(number);
    return changed;
}

bool retro_ui_real_field(const char* id, float* value, float min, float max, float step, const char* format)
{
    float before = *value;
    float each = step > 0.0f ? step : (max - min) / 100.0f;
    float number = *value;
    bool changed = false;
    ImGui::PushID(id);
    if (retro_ui_page_mode())
    {
        float width = retro_ui_internal_take_control_width();
        width = width > 0.0f ? width : ImGui::GetContentRegionAvail().x + width;
        float arrow = ImGui::GetFrameHeight();
        ImGui::PushItemFlag(ImGuiItemFlags_ButtonRepeat, true);
        bool less = retro_ui_button_sized("\xE2\x97\x80##less", arrow, 0.0f);
        ImGui::PopItemFlag();
        ImGui::SameLine(0.0f, 0.0f);
        ImGui::SetNextItemWidth(std::fmax(width - 2.0f * arrow, 1.0f));
        retro_ui_push_field_text();
        changed = ImGui::InputScalar("##number", ImGuiDataType_Float, &number, nullptr, nullptr, format);
        retro_ui_pop_field_text();
        ImGui::SameLine(0.0f, 0.0f);
        ImGui::PushItemFlag(ImGuiItemFlags_ButtonRepeat, true);
        bool more = retro_ui_button_sized("\xE2\x96\xB6##more", arrow, 0.0f);
        ImGui::PopItemFlag();
        number += (more ? each : 0.0f) - (less ? each : 0.0f);
        changed = changed || less || more;
    }
    else
    {
        ImGui::SetNextItemWidth(retro_ui_internal_take_control_width());
        retro_ui_push_field_text();
        changed = ImGui::InputScalar("##number", ImGuiDataType_Float, &number, &each, nullptr, format);
        retro_ui_pop_field_text();
    }
    ImGui::PopID();
    if (!changed)
    {
        return false;
    }
    number = min + std::round((number - min) / each) * each;   // (a typed 0.37 with a 0.05 step: 0.35)
    *value = number < min ? min : number > max ? max : number;
    return *value != before;
}

bool retro_ui_number_field(const char* id, int32_t* value, int32_t step)
{
    return retro_ui_number_field_steps(id, value, step, 8);
}

float retro_ui_number_field_width(const char* widest)
{
    // The text with its padding, and the - and + buttons (a control's height
    // square each) with theirs.
    return ImGui::CalcTextSize(widest).x + ImGui::GetFrameHeight() * 2.0f + ImGui::GetStyle().FramePadding.x * 4.0f;
}

// The keyboard's LEFT and RIGHT on a slider that has the focus (not taken): -1,
// 0 or 1, repeating while held (Andrés, 2026-12-17: the arrows slide it, as the
// pad does; ENTER still types a value). The slider owns those keys while it has
// the focus, so they don't move the focus off it.
int retro_ui_internal_arrow_slide(ImGuiID slider)
{
    const ImGuiContext* context = ImGui::GetCurrentContext();
    if (context->NavId != slider || context->ActiveId == slider || context->TempInputId == slider)
    {
        return 0;
    }
    ImGui::SetKeyOwner(ImGuiKey_LeftArrow, slider);
    ImGui::SetKeyOwner(ImGuiKey_RightArrow, slider);
    int direction = 0;
    direction -= ImGui::IsKeyPressed(ImGuiKey_LeftArrow, ImGuiInputFlags_Repeat, slider) ? 1 : 0;
    direction += ImGui::IsKeyPressed(ImGuiKey_RightArrow, ImGuiInputFlags_Repeat, slider) ? 1 : 0;
    return direction;
}

// `step`: what an arrow moves it; `arrowed`: it was an arrow.
static bool slider_float(const char* id, float* value, float min, float max, const char* format, float step, bool* arrowed)
{
    ImGui::PushID(id);
    ImGui::SetNextItemWidth(retro_ui_internal_take_control_width());
    float before = *value;
    int direction = retro_ui_internal_arrow_slide(ImGui::GetID("##slider"));
    bool changed = ImGui::SliderFloat("##slider", value, min, max, format);
    if (changed && retro_ui_internal_finger_waits())
    {
        *value = before;   // a finger that may be scrolling
        changed = false;
    }
    *arrowed = false;
    if (!changed && direction != 0)
    {
        float moved = before + static_cast<float>(direction) * step;
        *value = moved < min ? min : moved > max ? max : moved;
        changed = *value != before;
        *arrowed = changed;
    }
    ImGui::PopID();
    return changed;
}

bool retro_ui_slider(const char* id, float* value, float min, float max, const char* format)
{
    bool arrowed = false;
    return slider_float(id, value, min, max, format, (max - min) / 100.0f, &arrowed);
}

bool retro_ui_slider_steps(const char* id, float* value, float min, float max, float step, const char* text)
{
    float before = *value;
    bool arrowed = false;
    if (!slider_float(id, value, min, max, text, step > 0.0f ? step : (max - min) / 100.0f, &arrowed))
    {
        return false;
    }
    if (step > 0.0f && arrowed)
    {
        *value = min + std::round((*value - min) / step) * step;
    }
    else if (step > 0.0f)
    {
        // (The keys move ImGui's slider by a part of its range.)
        ImGuiInputSource source = ImGui::GetCurrentContext()->ActiveIdSource;
        bool keys = source == ImGuiInputSource_Keyboard || source == ImGuiInputSource_Gamepad;
        bool typed = ImGui::GetCurrentContext()->TempInputId != 0;
        float moved = keys && !typed ? before + (*value > before ? step : -step) : *value;
        *value = min + std::round((moved - min) / step) * step;
    }
    *value = *value < min ? min : *value > max ? max : *value;
    return *value != before;
}

bool retro_ui_slider_int(const char* id, int32_t* value, int32_t min, int32_t max, const char* format)
{
    ImGui::PushID(id);
    ImGui::SetNextItemWidth(retro_ui_internal_take_control_width());
    int number = static_cast<int>(*value);
    int direction = retro_ui_internal_arrow_slide(ImGui::GetID("##slider"));
    bool changed = ImGui::SliderInt("##slider", &number, static_cast<int>(min), static_cast<int>(max), format);
    if (changed && retro_ui_internal_finger_waits())
    {
        changed = false;   // a finger that may be scrolling (as retro_ui_slider)
    }
    else if (!changed && direction != 0)
    {
        int32_t moved = *value + direction;   // an arrow: one
        moved = moved < min ? min : moved > max ? max : moved;
        changed = moved != *value;
        *value = moved;
    }
    else
    {
        *value = static_cast<int32_t>(number);
    }
    ImGui::PopID();
    return changed;
}

bool retro_ui_color_field(const char* id, uint32_t* argb)
{
    ImGui::PushID(id);
    ImVec4 color = retro_ui_color_vec4(*argb);
    float rgb[3] = {color.x, color.y, color.z};
    bool changed = ImGui::ColorEdit3("##color", rgb, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel |
                                                        ImGuiColorEditFlags_NoOptions | ImGuiColorEditFlags_NoAlpha |
                                                        ImGuiColorEditFlags_NoBorder);
    // (NoBorder: ImGui outlines a swatch in the field color by default, a
    // thin line no theme draws; our raised edge below is its only frame.)
    if (changed)
    {
        uint32_t picked = 0xFF000000u;
        for (int i = 0; i < 3; i++)
        {
            float channel = rgb[i] < 0.0f ? 0.0f : (rgb[i] > 1.0f ? 1.0f : rgb[i]);
            picked |= static_cast<uint32_t>(channel * 255.0f + 0.5f) << (16 - 8 * i);
        }
        *argb = picked;
    }
    retro_ui_raised_item_edge();
    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("#%06X", static_cast<unsigned>(*argb & 0xFFFFFFu));
    ImGui::PopID();
    // The swatch has its own size: a width or reserved button set for this
    // control is used up here, not left for the next one.
    g_retro_ui.row.next_reserved = 0.0f;
    g_retro_ui.row.next_width = 0.0f;
    return changed;
}

bool retro_ui_text_field(const char* id, const char* hint, const char* value, char* edited, size_t edited_size)
{
    return retro_ui_text_field_max(id, hint, value, edited, edited_size, 0);
}

// --- The edit field ---------------------------------------------------------

// UTF-8 characters in `text` (continuation bytes 10xxxxxx don't count).
static uint32_t character_count(const char* text, int32_t length)
{
    uint32_t count = 0;
    for (int32_t i = 0; i < length; i++)
    {
        if ((static_cast<unsigned char>(text[i]) & 0xC0u) != 0x80u)
        {
            count++;
        }
    }
    return count;
}

// Byte offset where character number `characters` starts (or the end).
static int32_t offset_of_character(const char* text, int32_t length, uint32_t characters)
{
    uint32_t count = 0;
    for (int32_t i = 0; i < length; i++)
    {
        if ((static_cast<unsigned char>(text[i]) & 0xC0u) != 0x80u)
        {
            if (count == characters)
            {
                return i;
            }
            count++;
        }
    }
    return length;
}

// At most `most` characters (0: no limit): what is typed or pasted past them goes.
static void cut_to_characters(ImGuiInputTextCallbackData* data, uint32_t most)
{
    if (most > 0 && character_count(data->Buf, data->BufTextLen) > most)
    {
        int32_t cut = offset_of_character(data->Buf, data->BufTextLen, most);
        data->DeleteChars(cut, data->BufTextLen - cut);
    }
}

// Dear ImGui limits a field in bytes; the caller counts characters. Numbers
// take digits only. UserData: the RetroUiEditField.
static int edit_field_callback(ImGuiInputTextCallbackData* data)
{
    const RetroUiEditField* field = static_cast<const RetroUiEditField*>(data->UserData);
    if (data->EventFlag == ImGuiInputTextFlags_CallbackCharFilter)
    {
        bool digit = data->EventChar >= '0' && data->EventChar <= '9';
        return field->digits_only && !digit ? 1 : 0;   // 1 = drop the character
    }
    if (data->EventFlag == ImGuiInputTextFlags_CallbackEdit)
    {
        cut_to_characters(data, field->max_characters);
    }
    return 0;
}

int retro_ui_max_characters_callback(ImGuiInputTextCallbackData* data)
{
    const uint32_t* max_characters = static_cast<const uint32_t*>(data->UserData);
    if (data->EventFlag == ImGuiInputTextFlags_CallbackEdit && max_characters != nullptr)
    {
        cut_to_characters(data, *max_characters);
    }
    return 0;
}

bool retro_ui_text_field_max(const char* id, const char* hint, const char* value, char* edited, size_t edited_size,
                             uint32_t max_characters)
{
    // ImGui keeps its own copy of the text while the field is being edited;
    // `edited` only seeds it, and holds the result when editing ends.
    ImGui::PushID(id);
    std::snprintf(edited, edited_size, "%s", value);
    ImGui::SetNextItemWidth(retro_ui_internal_take_control_width());
    retro_ui_push_field_text();
    ImGui::InputTextWithHint("##text", hint != nullptr ? hint : "", edited, edited_size, ImGuiInputTextFlags_CallbackEdit,
                             retro_ui_max_characters_callback, &max_characters);
    retro_ui_pop_field_text();
    bool done = ImGui::IsItemDeactivatedAfterEdit();
    ImGui::PopID();
    return done;
}

// The code boxes' field: an edit field's filtering, and its caret kept at
// the end, so a click or an arrow key can't send the next digit into the
// middle while the boxes edge the last one (they show no caret of their own).
static int code_boxes_callback(ImGuiInputTextCallbackData* data)
{
    if (data->EventFlag == ImGuiInputTextFlags_CallbackAlways)
    {
        data->CursorPos = data->BufTextLen;
        data->SelectionStart = data->BufTextLen;
        data->SelectionEnd = data->BufTextLen;
        return 0;
    }
    return edit_field_callback(data);
}

bool retro_ui_edit_field(const char* id, char* buffer, size_t buffer_size, const RetroUiEditField* field)
{
    ImGui::PushID(id);
    if (field->focus)
    {
        ImGui::SetKeyboardFocusHere();
    }
    ImGui::SetNextItemWidth(retro_ui_internal_take_control_width());
    ImGuiInputTextFlags flags = ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CallbackEdit |
                                ImGuiInputTextFlags_CallbackCharFilter;
    if (field->read_only)
    {
        flags |= ImGuiInputTextFlags_ReadOnly;
    }
    if (field->decimal)
    {
        flags |= ImGuiInputTextFlags_CharsDecimal;
    }
    if (field->uppercase)
    {
        flags |= ImGuiInputTextFlags_CharsUppercase;
    }
    RetroUiEditField options = *field;   // (Dear ImGui's UserData isn't const)
    retro_ui_push_field_text();
    bool entered = false;
    if (field->hint != nullptr)
    {
        entered = ImGui::InputTextWithHint("##edit", field->hint, buffer, buffer_size, flags, edit_field_callback, &options);
    }
    else
    {
        entered = ImGui::InputText("##edit", buffer, buffer_size, flags, edit_field_callback, &options);
    }
    retro_ui_pop_field_text();
    ImGui::PopID();
    return entered;
}

// --- Code boxes -------------------------------------------------------------

// The code boxes' bigger font's size (one whole step up: the pixel font stays sharp).
static float code_font_size()
{
    return PIXEL_FONT_IMGUI_UNIT * (retro_ui_internal_block() + 1.0f);
}

float retro_ui_code_boxes_height()
{
    return code_font_size() + retro_ui_internal_block() * 6.0f;
}

bool retro_ui_code_boxes(const char* id, char* digits, size_t digits_size, const RetroUiCodeBoxes* boxes)
{
    uint32_t groups = boxes->groups > 0 ? boxes->groups : 1;
    uint32_t group_digits = boxes->group_digits > 0 ? boxes->group_digits : 1;
    uint32_t total = groups * group_digits;
    float block = retro_ui_internal_block();
    float big = code_font_size();
    float width = retro_ui_internal_take_control_width();
    float height = retro_ui_code_boxes_height();
    ImGui::PushID(id);
    ImVec2 origin = ImGui::GetCursorScreenPos();
    bool entered = false;
    bool typing = false;
    if (boxes->editable)
    {
        // One field over all the boxes, invisible (its frame, text and caret):
        // it takes the keys, the clicks and the gamepad's focus (and the
        // touch keyboard), and the boxes drawn over it show what it holds.
        if (boxes->focus)
        {
            ImGui::SetKeyboardFocusHere();
        }
        ImVec4 clear = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
        ImGui::PushStyleColor(ImGuiCol_Text, clear);
        ImGui::PushStyleColor(ImGuiCol_FrameBg, clear);
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, clear);
        ImGui::PushStyleColor(ImGuiCol_FrameBgActive, clear);
        ImGui::PushStyleColor(ImGuiCol_TextSelectedBg, clear);
        ImGui::PushStyleColor(ImGuiCol_InputTextCursor, clear);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                            ImVec2(ImGui::GetStyle().FramePadding.x, std::floor((height - ImGui::GetFontSize()) * 0.5f)));
        ImGui::SetNextItemWidth(width);
        RetroUiEditField field = {};
        field.digits_only = true;
        field.max_characters = total;
        void* user_data = &field;
        entered = ImGui::InputText("##code", digits, digits_size,
                                   ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CallbackEdit |
                                       ImGuiInputTextFlags_CallbackCharFilter | ImGuiInputTextFlags_CallbackAlways,
                                   code_boxes_callback, user_data);
        typing = ImGui::IsItemActive();
        ImGui::PopStyleVar();
        ImGui::PopStyleColor(6);
    }
    else
    {
        ImGui::Dummy(ImVec2(width, height));
    }
    // The boxes, over it. GetColorU32 takes the style's alpha: greyed out
    // inside retro_ui_begin_disabled, like the controls around.
    const RetroUiPalette* palette = retro_ui_palette();
    ImU32 face = ImGui::GetColorU32(retro_ui_color_vec4(palette->field_face));
    ImU32 edge = ImGui::GetColorU32(retro_ui_color_vec4(palette->highlight));
    ImU32 edge_typing = ImGui::GetColorU32(retro_ui_color_vec4(palette->text_highlight));
    ImU32 text = ImGui::GetColorU32(retro_ui_color_vec4(palette->field_text));
    ImU32 missing = ImGui::GetColorU32(retro_ui_color_vec4(palette->text_disabled));
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImFont* font = ImGui::GetFont();
    float gap = retro_ui_item_spacing();
    float column = std::floor((width - gap * static_cast<float>(groups - 1)) / static_cast<float>(groups));
    float digit_width = font->CalcTextSizeA(big, 1.0e6f, 0.0f, "0").x;
    float pitch = digit_width + block * 2.0f;   // the digits a little apart, "_" too
    float group_width = pitch * static_cast<float>(group_digits) - block * 2.0f;
    size_t length = std::strlen(digits);
    uint32_t next = length < total ? static_cast<uint32_t>(length) : total - 1;   // where typing goes
    for (uint32_t g = 0; g < groups; g++)
    {
        float x = origin.x + (column + gap) * static_cast<float>(g);
        float this_width = g + 1 < groups ? column : width - (column + gap) * static_cast<float>(groups - 1);
        ImVec2 min = ImVec2(x, origin.y);
        ImVec2 max = ImVec2(x + this_width, origin.y + height);
        draw_list->AddRectFilled(min, max, face);
        bool here = typing && next / group_digits == g;
        float thickness = here ? block * 2.0f : block;
        ImU32 outline = here ? edge_typing : edge;
        draw_list->AddRectFilled(min, ImVec2(max.x, min.y + thickness), outline);
        draw_list->AddRectFilled(ImVec2(min.x, max.y - thickness), max, outline);
        draw_list->AddRectFilled(min, ImVec2(min.x + thickness, max.y), outline);
        draw_list->AddRectFilled(ImVec2(max.x - thickness, min.y), max, outline);
        float digit_x = std::floor(x + (this_width - group_width) * 0.5f);
        float digit_y = std::floor(origin.y + (height - big) * 0.5f);
        for (uint32_t d = 0; d < group_digits; d++)
        {
            size_t index = static_cast<size_t>(g * group_digits + d);
            char glyph[2] = {index < length ? digits[index] : '_', '\0'};
            draw_list->AddText(font, big, ImVec2(digit_x + pitch * static_cast<float>(d), digit_y),
                               index < length ? text : missing, glyph);
        }
    }
    ImGui::PopID();
    return entered;
}

// --- Picker ------------------------------------------------------

bool retro_ui_picker_field(const char* id, const char* hint, const char* value, const char* help)
{
    // Read-only: it looks like any other field (and a long path can be
    // scrolled), but a click opens the picker, as "..." does for whoever
    // doesn't think of clicking the field.
    ImGui::PushID(id);
    const char* dots = "...";
    char buffer[4096] = {};
    std::snprintf(buffer, sizeof(buffer), "%s", value);
    ImGui::SetNextItemWidth(retro_ui_internal_take_control_width() - retro_ui_button_width(dots) - retro_ui_item_spacing());
    retro_ui_push_field_text();
    ImGui::InputTextWithHint("##field", hint != nullptr ? hint : "", buffer, sizeof(buffer),
                             ImGuiInputTextFlags_ReadOnly);
    retro_ui_pop_field_text();
    bool clicked = ImGui::IsItemClicked(ImGuiMouseButton_Left);
    if (help != nullptr)
    {
        retro_ui_item_tooltip(help);
    }
    ImGui::SameLine();
    if (retro_ui_button(dots))
    {
        clicked = true;
    }
    if (help != nullptr)
    {
        retro_ui_item_tooltip(help);
    }
    ImGui::PopID();
    return clicked;
}
