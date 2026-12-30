// The themed ImGui widgets: buttons, arrow and choice buttons, checkbox, list
// box, collapsing header, combo, tooltips and the field and section text colors.
// The other parts of the UI are listed in retro_ui.h.

#include "retro_ui.h"

#include <cmath>
#include <cstdio>

#include "imgui.h"
#include "imgui_internal.h"   // ImGuiWindow, the window list

#include "pixel_font_imgui.h"
#include "retro_ui_controls.h"   // retro_ui_end_scroll_area (a list on a page)
#include "retro_ui_context.h"
#include "retro_ui_internal.h"
#include "side_panel.h"   // the items' measures

// --- Raised edges ------------------------------------------------------------

// The theme's corner radius in window pixels (0: square; the HD themes round).
static float corner()
{
    return retro_ui_internal_corner(retro_ui_internal_block());
}

// A face filled in one color, rounded when the theme says so.
static void fill_face(ImVec2 min, ImVec2 max, uint32_t argb)
{
    ImGui::GetWindowDrawList()->AddRectFilled(min, max, retro_ui_color_imgui(argb), corner());
}

// The raised edge of a button or check box: light top/left, dark bottom/right.
// Rounded themes: a rounded edge in the dark color instead (a bevel's square
// corners would show past the rounded face).
static void draw_raised(ImVec2 min, ImVec2 max, float block)
{
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    if (corner() > 0.0f)
    {
        draw_list->AddRect(min, max, retro_ui_color_imgui(retro_ui_palette()->button_dark), corner(), 0, block);
        return;
    }
    ImU32 light = retro_ui_color_imgui(retro_ui_palette()->button_light);
    ImU32 dark = retro_ui_color_imgui(retro_ui_palette()->button_dark);
    draw_list->AddRectFilled(min, ImVec2(max.x, min.y + block), light);
    draw_list->AddRectFilled(min, ImVec2(min.x + block, max.y), light);
    draw_list->AddRectFilled(ImVec2(min.x, max.y - block), max, dark);
    draw_list->AddRectFilled(ImVec2(max.x - block, min.y), max, dark);
}

// The button being drawn is greyed: by retro_ui_grey_button_sized, or drawn
// between retro_ui_begin_disabled and its end.
static bool greyed()
{
    return g_retro_ui.button.dim_label || (ImGui::GetItemFlags() & ImGuiItemFlags_Disabled) != 0;
}

// A button's face: a vertical gradient (button_face -> button_bottom),
// upside down while pressed.
static void draw_button_face(ImVec2 min, ImVec2 max, bool pressed)
{
    if (greyed())   // the field's color, as the side panel's greyed items: the grey text reads on it
    {
        fill_face(min, max, retro_ui_palette()->field_face);
        return;
    }
    if (g_retro_ui.button.primary_face)
    {
        fill_face(min, max, retro_ui_palette()->highlight);
        return;
    }
    const RetroUiPalette* palette = retro_ui_palette();
    if (!pressed && palette->button_idle != palette->button_face)
    {
        // At rest, the theme's second button color (r2a071), flat.
        fill_face(min, max, palette->button_idle);
        return;
    }
    if (corner() > 0.0f)
    {
        // Rounded: flat (ImGui's gradient fill has no rounded corners).
        fill_face(min, max, pressed ? palette->button_bottom : palette->button_face);
        return;
    }
    ImU32 top = retro_ui_color_imgui(pressed ? retro_ui_palette()->button_bottom : retro_ui_palette()->button_face);
    ImU32 bottom = retro_ui_color_imgui(pressed ? retro_ui_palette()->button_face : retro_ui_palette()->button_bottom);
    ImGui::GetWindowDrawList()->AddRectFilledMultiColor(min, max, top, top, bottom, bottom);
}

// --- Buttons ----------------------------------------------------------------

bool retro_ui_grey_button_sized(const char* label, float width, float height)
{
    g_retro_ui.button.dim_label = true;
    bool pressed = retro_ui_button_sized(label, width, height);
    g_retro_ui.button.dim_label = false;
    return pressed;
}

bool retro_ui_primary_button_sized(const char* label, float width, float height)
{
    g_retro_ui.button.primary_face = true;
    bool pressed = retro_ui_button_sized(label, width, height);
    g_retro_ui.button.primary_face = false;
    return pressed;
}

bool retro_ui_button_sized(const char* label, float width, float height)
{
    float block = retro_ui_internal_block();
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    bool pressed = ImGui::Button(label, ImVec2(width, height));
    ImGui::PopStyleColor();
    ImVec2 min = ImGui::GetItemRectMin();
    ImVec2 max = ImGui::GetItemRectMax();
    bool held = ImGui::IsItemActive() && ImGui::IsItemHovered();
    draw_button_face(min, max, held);
    if (!held)
    {
        draw_raised(min, max, block);   // pressed: flat
    }
    // The label, centered like ImGui's (an item's at the left); down a pixel while pressed.
    const char* end = ImGui::FindRenderedTextEnd(label);
    ImVec2 text = ImGui::CalcTextSize(label, end);
    // (Centered on its ink: the measured width counts the last letter's 1-pixel gap.)
    float x = static_cast<float>(static_cast<int32_t>(min.x + (max.x - min.x - (text.x - block)) * 0.5f));
    if (g_retro_ui.button.label_left)
    {
        x = std::floor(min.x + SIDE_PANEL_TEXT_INSET * block);
    }
    float y = static_cast<float>(static_cast<int32_t>(min.y + (max.y - min.y - text.y) * 0.5f)) + (held ? block : 0.0f);
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    bool disabled = greyed();
    const RetroUiPalette* palette = retro_ui_palette();
    bool primary = g_retro_ui.button.primary_face;
    draw_list->AddText(ImVec2(x, y), retro_ui_color_imgui(disabled  ? retro_ui_internal_window_text_disabled()
                                                          : primary ? palette->text_highlight
                                                                    : retro_ui_rest_text(palette, held)), label, end);
    if (!disabled)
    {
        uint32_t face = primary ? palette->highlight : held ? palette->button_face : palette->button_idle;
        retro_ui_internal_ring_over(draw_list, ImGui::GetFont(), ImGui::GetFontSize(), ImVec2(x, y), label, face);
    }
    return pressed;
}

bool retro_ui_button(const char* label)
{
    return retro_ui_button_sized(label, 0.0f, 0.0f);
}

// --- Items (the side panel's look in a window) ------------------------------

void retro_ui_begin_items()
{
    float gap = SIDE_PANEL_GAP * retro_ui_internal_block();
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(gap, gap));
}

void retro_ui_end_items()
{
    ImGui::PopStyleVar();
}

float retro_ui_item_height()
{
    return SIDE_PANEL_ROW * retro_ui_internal_block();
}

float retro_ui_item_step()
{
    return retro_ui_item_height() + ImGui::GetStyle().ItemSpacing.y;
}

bool retro_ui_item_button(const char* label, float width, bool primary)
{
    float shown_width = width > 0.0f ? width : ImGui::GetContentRegionAvail().x;
    g_retro_ui.button.label_left = true;
    g_retro_ui.button.primary_face = primary;
    bool pressed = retro_ui_button_sized(label, shown_width, retro_ui_item_height());
    g_retro_ui.button.primary_face = false;
    g_retro_ui.button.label_left = false;
    return pressed;
}

void retro_ui_item_separator()
{
    // One retro pixel of the panel's light, across the line (side_panel's line before the widgets).
    float block = retro_ui_internal_block();
    ImVec2 at = ImGui::GetCursorScreenPos();
    float width = ImGui::GetContentRegionAvail().x;
    ImGui::GetWindowDrawList()->AddRectFilled(at, ImVec2(at.x + width, at.y + block),
                                              retro_ui_color_imgui(retro_ui_palette()->panel_light));
    ImGui::Dummy(ImVec2(width, block));
}

int retro_ui_seconds_left(uint64_t now_ms, uint64_t started_ms, uint64_t total_ms)
{
    // A clock that went back (now before the start): nothing elapsed yet,
    // as retro_ui_ease_out reads it, not a wrapped-around "0 left".
    uint64_t elapsed = now_ms >= started_ms ? now_ms - started_ms : 0;
    return static_cast<int>((total_ms - (elapsed < total_ms ? elapsed : total_ms) + 999) / 1000);
}

bool retro_ui_countdown_button(const char* format, int seconds, const char* id)
{
    char label[128] = {};
    int written = std::snprintf(label, sizeof(label), format, seconds);
    if (written > 0 && static_cast<size_t>(written) < sizeof(label))
    {
        std::snprintf(label + written, sizeof(label) - static_cast<size_t>(written), "###%s", id);
    }
    return retro_ui_button(label);
}

// One button of a choice row, where the cursor is: pressed in while it's the chosen one. True when clicked.
static bool choice_button(uint32_t index, const char* label, bool chosen, float width)
{
    float block = retro_ui_internal_block();
    ImGui::PushID(static_cast<int>(index));
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    bool clicked = ImGui::Button(label, ImVec2(width, 0.0f));
    ImGui::PopStyleColor();
    ImGui::PopID();
    chosen = chosen || clicked;
    ImVec2 min = ImGui::GetItemRectMin();
    ImVec2 max = ImGui::GetItemRectMax();
    bool held = ImGui::IsItemActive() && ImGui::IsItemHovered();
    const RetroUiPalette* palette = retro_ui_palette();
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    if (chosen)
    {
        // Pressed in: the highlight color, sunken (dark top and left).
        draw_list->AddRectFilled(min, max, retro_ui_color_imgui(palette->highlight));
        draw_list->AddRectFilled(min, ImVec2(max.x, min.y + block), retro_ui_color_imgui(palette->button_dark));
        draw_list->AddRectFilled(min, ImVec2(min.x + block, max.y), retro_ui_color_imgui(palette->button_dark));
    }
    else
    {
        draw_button_face(min, max, held);
        if (!held && !greyed())
        {
            draw_raised(min, max, block);
        }
    }
    uint32_t color = chosen ? palette->text_highlight : retro_ui_rest_text(palette, held);
    if (greyed() && !chosen)
    {
        color = retro_ui_internal_window_text_disabled();
    }
    const char* end = ImGui::FindRenderedTextEnd(label);
    ImVec2 text = ImGui::CalcTextSize(label, end);
    float x = std::floor(min.x + (max.x - min.x - (text.x - block)) * 0.5f) + (chosen ? block : 0.0f);
    float y = std::floor(min.y + (max.y - min.y - text.y) * 0.5f) + (chosen || held ? block : 0.0f);
    draw_list->AddText(ImVec2(x, y), retro_ui_color_imgui(color), label, end);
    return clicked;
}

bool retro_ui_choice_buttons_help(const char* id, const RetroUiChoiceButton* buttons, uint32_t count, uint32_t* current,
                                  float width)
{
    float row = width > 0.0f ? width : ImGui::GetContentRegionAvail().x;
    row = row > 1.0f ? row : 1.0f;
    float gap = ImGui::GetStyle().ItemSpacing.x;
    bool changed = false;
    ImGui::PushID(id);
    for (uint32_t i = 0; i < count; i++)
    {
        if (i > 0)
        {
            ImGui::SameLine(0.0f, gap);
        }
        retro_ui_begin_disabled(!buttons[i].enabled);
        // Whole pixels; the last takes what rounding left, so the row ends at its width.
        if (choice_button(i, buttons[i].label, i == *current, retro_ui_internal_equal_column(row, gap, count, i)) && i != *current)
        {
            *current = i;
            changed = true;
        }
        if (buttons[i].help != nullptr)
        {
            retro_ui_disabled_item_tooltip(buttons[i].help);
        }
        retro_ui_end_disabled();
    }
    ImGui::PopID();
    return changed;
}

bool retro_ui_choice_buttons_equal(const char* id, const char* const* labels, uint32_t count, uint32_t* current,
                                   float width)
{
    float row = width > 0.0f ? width : ImGui::GetContentRegionAvail().x;
    row = row > 1.0f ? row : 1.0f;
    float gap = ImGui::GetStyle().ItemSpacing.x;
    bool changed = false;
    ImGui::PushID(id);
    for (uint32_t i = 0; i < count; i++)
    {
        if (i > 0)
        {
            ImGui::SameLine(0.0f, gap);
        }
        if (choice_button(i, labels[i], i == *current, retro_ui_internal_equal_column(row, gap, count, i)) && i != *current)
        {
            *current = i;
            changed = true;
        }
    }
    ImGui::PopID();
    return changed;
}

// --- Checkbox with the font's check mark ------------------------------------

bool retro_ui_checkbox(const char* label, bool* value)
{
    // ImGui draws the box, label and highlight; its check mark is made
    // invisible and ours drawn in its place, on a raised box.
    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, retro_ui_color_vec4(retro_ui_palette()->button_face));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, retro_ui_color_vec4(retro_ui_palette()->button_face));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, retro_ui_color_vec4(retro_ui_palette()->button_face));
    bool changed = ImGui::Checkbox(label, value);
    ImGui::PopStyleColor(4);
    float side = ImGui::GetFrameHeight();
    ImVec2 box = ImGui::GetItemRectMin();
    draw_button_face(box, ImVec2(box.x + side, box.y + side), false);
    draw_raised(box, ImVec2(box.x + side, box.y + side), retro_ui_internal_block());
    if (*value)
    {
        ImVec2 mark = ImGui::CalcTextSize(PIXEL_FONT_UTF8_CHECK);
        // Whole pixels, so the mark stays sharp.
        ImVec2 position(box.x + static_cast<float>(static_cast<int32_t>((side - mark.x) * 0.5f)),
                        box.y + static_cast<float>(static_cast<int32_t>((side - mark.y) * 0.5f)));
        ImGui::GetWindowDrawList()->AddText(position, retro_ui_color_imgui(retro_ui_check_on(greyed() ? retro_ui_palette()->field_face : retro_ui_palette()->button_idle)),
                                            PIXEL_FONT_UTF8_CHECK);
    }
    return changed;
}

// --- List box ---------------------------------------------------------------

bool retro_ui_begin_list(const char* id, float width, float height)
{
    // ImGui's border off; the padding a bordered child would have kept.
    // NavFlattened: the d-pad crosses the list's edge to the window's other
    // widgets. Without it a gamepad that entered the list could never leave
    // it (a move past its edge stays inside, and a B tap only reaches ImGui
    // while a popup is open): seen in TOOLS > CORES on the SHIELD.
    // On a page it's a scroll area: dragged, without a scroll bar (CHOOSE FOLDER).
    if (retro_ui_page_mode())
    {
        return retro_ui_internal_begin_page_list(id, width, height);
    }
    return ImGui::BeginChild(id, ImVec2(width, height),
                             ImGuiChildFlags_AlwaysUseWindowPadding | ImGuiChildFlags_NavFlattened);
}

void retro_ui_next_list_from_top()
{
    ImGui::SetNextWindowScroll(ImVec2(-1.0f, 0.0f));   // (negative: left as it is)
}

void retro_ui_end_list()
{
    if (retro_ui_page_mode())
    {
        retro_ui_end_scroll_area();
    }
    else
    {
        ImGui::EndChild();
    }
    if (retro_ui_palette()->button_light == retro_ui_palette()->button_dark)
    {
        return;   // a flat theme: no edge
    }
    // Sunken, as the scroll bar's track: dark top and left, light bottom and right.
    ImVec2 min = ImGui::GetItemRectMin();
    ImVec2 max = ImGui::GetItemRectMax();
    float block = retro_ui_internal_block();
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImU32 dark = retro_ui_color_imgui(retro_ui_palette()->panel_dark);
    ImU32 light = retro_ui_color_imgui(retro_ui_palette()->panel_light);
    draw_list->AddRectFilled(min, ImVec2(max.x, min.y + block), dark);
    draw_list->AddRectFilled(min, ImVec2(min.x + block, max.y), dark);
    draw_list->AddRectFilled(ImVec2(min.x, max.y - block), max, light);
    draw_list->AddRectFilled(ImVec2(max.x - block, min.y), max, light);
}

void retro_ui_raised_item_edge()
{
    if (retro_ui_palette()->button_light == retro_ui_palette()->button_dark)
    {
        return;   // a flat theme
    }
    draw_raised(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), retro_ui_internal_block());
}

// --- Collapsing header ------------------------------------------------------

bool retro_ui_collapsing_header(const char* label, int flags)
{
    // ImGui draws the bar and the highlight; its arrow and label are made
    // invisible (both use the text color) and ours drawn in their place.
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    bool open = ImGui::CollapsingHeader(label, flags);
    ImGui::PopStyleColor();

    ImVec2 bar = ImGui::GetItemRectMin();
    const ImGuiStyle& style = ImGui::GetStyle();
    uint32_t color = retro_ui_color_imgui(ImGui::IsItemHovered() ? retro_ui_palette()->text_highlight : retro_ui_palette()->text);
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    // Whole pixels, so the glyphs stay sharp. ImGui puts the label after the
    // arrow's square (font size) and three frame paddings.
    float x = static_cast<float>(static_cast<int32_t>(bar.x + style.FramePadding.x));
    float y = static_cast<float>(static_cast<int32_t>(bar.y + style.FramePadding.y));
    draw_list->AddText(ImVec2(x, y), color, open ? PIXEL_FONT_UTF8_ARROW_DOWN : PIXEL_FONT_UTF8_ARROW_RIGHT);
    float text_x = static_cast<float>(static_cast<int32_t>(bar.x + ImGui::GetFontSize() + style.FramePadding.x * 3.0f));
    draw_list->AddText(ImVec2(text_x, y), color, label, ImGui::FindRenderedTextEnd(label));
    return open;
}

// --- Combo with the font's arrow --------------------------------------------

bool retro_ui_begin_combo(const char* label, const char* preview)
{
    // Where the combo's frame goes, worked out before BeginCombo: when it
    // opens, the current window becomes the popup and the item rect is gone.
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 position = ImGui::GetCursorScreenPos();
    float width = ImGui::CalcItemWidth();
    float height = ImGui::GetFrameHeight();

    ImGui::PushStyleColor(ImGuiCol_Text, retro_ui_color_vec4(retro_ui_palette()->field_text));   // the preview, in its field
    bool open = ImGui::BeginCombo(label, preview, ImGuiComboFlags_NoArrowButton);
    ImGui::PopStyleColor();

    // A square at the right end, button-colored, with the arrow glyph centered.
    ImVec2 square_min(position.x + width - height, position.y);
    ImVec2 square_max(position.x + width, position.y + height);
    draw_list->AddRectFilled(square_min, square_max, retro_ui_color_imgui(open ? retro_ui_palette()->highlight : retro_ui_palette()->bar_face),
                             corner(), ImDrawFlags_RoundCornersRight);   // (the field's own corners)
    ImVec2 arrow = ImGui::GetFont()->CalcTextSizeA(ImGui::GetFontSize(), FLT_MAX, 0.0f, PIXEL_FONT_UTF8_ARROW_DOWN);
    ImVec2 arrow_position(static_cast<float>(static_cast<int32_t>(square_min.x + (height - arrow.x) * 0.5f)),
                          static_cast<float>(static_cast<int32_t>(square_min.y + (height - arrow.y) * 0.5f)));
    draw_list->AddText(ImGui::GetFont(), ImGui::GetFontSize(), arrow_position, retro_ui_color_imgui(retro_ui_palette()->text),
                       PIXEL_FONT_UTF8_ARROW_DOWN);
    return open;
}

// A combo's field alone (a page's choice): its list is the caller's. True when pressed.
bool retro_ui_combo_field(const char* label, const char* preview, float width)
{
    float height = ImGui::GetFrameHeight();
    ImVec2 min = ImGui::GetCursorScreenPos();
    ImVec2 max(min.x + width, min.y + height);
    bool pressed = ImGui::InvisibleButton(label, ImVec2(width > 1.0f ? width : 1.0f, height), ImGuiButtonFlags_EnableNav);
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    draw_list->AddRectFilled(min, max, ImGui::GetColorU32(ImGui::IsItemHovered() ? ImGuiCol_FrameBgHovered : ImGuiCol_FrameBg), corner());
    ImVec2 square(max.x - height, min.y);
    bool disabled = (ImGui::GetItemFlags() & ImGuiItemFlags_Disabled) != 0;
    uint32_t text = disabled ? retro_ui_palette()->text_disabled : retro_ui_palette()->field_text;
    ImVec4 clip(min.x, min.y, square.x, max.y);
    draw_list->AddText(ImGui::GetFont(), ImGui::GetFontSize(),
                       ImVec2(min.x + ImGui::GetStyle().FramePadding.x, min.y + ImGui::GetStyle().FramePadding.y),
                       retro_ui_color_imgui(text), preview, nullptr, 0.0f, &clip);
    draw_list->AddRectFilled(square, max, retro_ui_color_imgui(retro_ui_palette()->bar_face), corner(), ImDrawFlags_RoundCornersRight);
    ImVec2 arrow = ImGui::CalcTextSize(PIXEL_FONT_UTF8_ARROW_DOWN);
    draw_list->AddText(ImVec2(std::floor(square.x + (height - arrow.x) * 0.5f), std::floor(square.y + (height - arrow.y) * 0.5f)),
                       retro_ui_color_imgui(retro_ui_palette()->text), PIXEL_FONT_UTF8_ARROW_DOWN);
    ImGui::RenderNavCursor(ImRect(min, max), ImGui::GetItemID());
    return pressed;
}

// --- Tooltips ---------------------------------------------------------------

static void tooltip_text(const char* text)
{
    // The pixel font's letters all have the same advance: "M" stands for any.
    // Never wider than the screen (an upright phone).
    float letter = ImGui::CalcTextSize("M").x;
    float room = ImGui::GetIO().DisplaySize.x - 2.0f * ImGui::GetStyle().WindowPadding.x - 2.0f * letter;
    float wrap = letter * RETRO_UI_TOOLTIP_CHARACTERS;
    ImGui::PushTextWrapPos(wrap < room ? wrap : room);
    ImGui::TextUnformatted(text);
    ImGui::PopTextWrapPos();
}

void retro_ui_named_item_tooltip(const char* name, const char* text)
{
    if (!retro_ui_internal_help_item(name, text))
    {
        retro_ui_item_tooltip(text);
    }
}

void retro_ui_item_tooltip(const char* text)
{
    if (retro_ui_internal_help_item(nullptr, text))
    {
        return;   // the window's help bar has it
    }
    if (ImGui::BeginItemTooltip())
    {
        tooltip_text(text);
        ImGui::EndTooltip();
    }
}

void retro_ui_tooltip(const char* text)
{
    if (ImGui::BeginTooltip())
    {
        tooltip_text(text);
        ImGui::EndTooltip();
    }
}

// --- Text colors ------------------------------------------------------------

void retro_ui_push_field_text()
{
    ImGui::PushStyleColor(ImGuiCol_Text, retro_ui_color_vec4(retro_ui_palette()->field_text));
}

void retro_ui_pop_field_text()
{
    ImGui::PopStyleColor();
}

void retro_ui_separator_text(const char* label)
{
    ImGui::PushStyleColor(ImGuiCol_Text, retro_ui_color_vec4(retro_ui_palette()->section));
    ImGui::SeparatorText(label);
    ImGui::PopStyleColor();
}

uint32_t retro_ui_section_color()
{
    // The section color, unless the theme's is the plain text color (as in
    // PICCOLO): then the highlight, so it still stands out.
    return (retro_ui_palette()->section & 0xFFFFFFu) != (retro_ui_palette()->text & 0xFFFFFFu) ? retro_ui_palette()->section : retro_ui_palette()->highlight;
}

void retro_ui_push_section_text()
{
    ImGui::PushStyleColor(ImGuiCol_Text, retro_ui_color_vec4(retro_ui_section_color()));
}

void retro_ui_pop_section_text()
{
    ImGui::PopStyleColor();
}
