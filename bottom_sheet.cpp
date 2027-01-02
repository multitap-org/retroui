#include "bottom_sheet.h"

#include <cmath>

#include "imgui.h"
#include "imgui_internal.h"   // the window under the mouse
#include "pixel_font_imgui.h"   // the hold ring
#include "retro_ui.h"
#include "retro_ui_controls.h"
#include "retro_ui_internal.h"

constexpr float SHEET_SHARE     = 0.4f;   // the share of the screen it takes from the bottom...
constexpr float SHEET_SHARE_MAX = 0.7f;   // ...more only if its contents need it, up to this
constexpr float EASE_RATE       = 14.0f;  // per second: how fast it closes in on where it's going
constexpr float LINE            = 7.0f;   // a line of the pixel font
constexpr float BUTTON_LIP      = 2.0f;   // a button's bottom rows, darker
constexpr float BUTTON_PADDING  = 4.0f;
constexpr float RING_GAP        = 3.0f;   // the hold ring to the label
constexpr float TITLE_INSET     = 6.0f;   // the title from the band's left, the hint from its right

void bottom_sheet_open(BottomSheet* sheet)
{
    sheet->rise = 0.0f;
    sheet->last_ms = 0;
    sheet->pressed_over = false;
}

void bottom_sheet_place(BottomSheet* sheet, float needed, float bottom_room, int32_t scale, uint64_t now_ms,
                        BottomSheetPlace* place)
{
    const ImGuiIO& io = ImGui::GetIO();
    float block = static_cast<float>(scale > 0 ? scale : 1);
    // The button guide's line stays under it, uncovered (and its help line above that: retro_ui_help_floor).
    float screen_height = io.DisplaySize.y - bottom_room * block;
    float floor = retro_ui_help_floor(block);
    screen_height = screen_height < floor ? screen_height : floor;
    float height = needed * block;
    height = height < SHEET_SHARE * screen_height ? SHEET_SHARE * screen_height : height;
    height = height > SHEET_SHARE_MAX * screen_height ? SHEET_SHARE_MAX * screen_height : height;
    float dt = sheet->last_ms == 0 || now_ms < sheet->last_ms ? 0.0f : static_cast<float>(now_ms - sheet->last_ms) / 1000.0f;
    sheet->last_ms = now_ms;
    dt = dt > 0.1f ? 0.1f : dt;
    sheet->rise += (1.0f - sheet->rise) * (1.0f - std::exp(-EASE_RATE * dt));
    sheet->rise = sheet->rise > 0.995f ? 1.0f : sheet->rise;

    *place = BottomSheetPlace{};
    place->block = block;
    place->width = io.DisplaySize.x;
    place->height = height;
    place->top = std::floor(screen_height - height * sheet->rise);
    sheet->top = place->top;
    place->margin = BOTTOM_SHEET_MARGIN * block;
    place->gap = BOTTOM_SHEET_GAP * block;
    place->inner_width = place->width - 2.0f * place->margin;
    place->header_y = place->top + place->margin;
    place->header_height = BOTTOM_SHEET_HEADER * block;
    place->content_y = place->header_y + place->header_height + place->gap;
    place->content_height = place->top + height - place->content_y - place->margin;   // (down to the sheet's bottom)
    place->content_height = place->content_height < 0.0f ? 0.0f : place->content_height;
}

bool bottom_sheet_tapped_over(BottomSheet* sheet)
{
    const ImGuiIO& io = ImGui::GetIO();
    if (io.MouseClicked[0])
    {
        const ImGuiWindow* under = ImGui::GetCurrentContext()->HoveredWindow;
        bool menu = under != nullptr && (under->Flags & (ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_Popup)) != 0;
        sheet->pressed_over = sheet->rise >= 1.0f && io.MousePos.y < sheet->top && !menu;
    }
    bool tapped = sheet->pressed_over && io.MouseReleased[0] && io.MousePos.y < sheet->top &&
                  io.MouseDragMaxDistanceSqr[0] < io.MouseDragThreshold * io.MouseDragThreshold;
    sheet->pressed_over = sheet->pressed_over && io.MouseDown[0];
    return tapped;
}

void bottom_sheet_draw_backdrop(const BottomSheetPlace* place)
{
    retro_ui_layer_rect(0.0f, place->top, place->width, place->height, retro_ui_widget_backdrop());   // every widget's (r2a073)
}

void bottom_sheet_draw_title(const BottomSheetPlace* place, float width, const char* title, const char* hint)
{
    const RetroUiPalette* palette = retro_ui_palette();
    float block = place->block;
    float x = place->margin;
    float y = place->header_y;
    float text_y = y + std::floor((BOTTOM_SHEET_HEADER - LINE) * 0.5f) * block;
    retro_ui_layer_rect(x, y, width, place->header_height, retro_ui_color_set_alpha(palette->panel_dark, RETRO_UI_CARD_ALPHA));
    // A narrow screen (a phone upright, a long word): the title is cut at the band's end.
    retro_ui_layer_clip(x, y, width, place->header_height);
    retro_ui_layer_text(x + TITLE_INSET * block, text_y, title, palette->text_highlight);
    if (hint != nullptr && hint[0] != '\0')
    {
        float hint_x = x + width - TITLE_INSET * block - retro_ui_layer_text_width(hint);
        if (hint_x > x + TITLE_INSET * block + retro_ui_layer_text_width(title) + 12.0f * block)
        {
            retro_ui_layer_text(hint_x, text_y, hint, palette->text_disabled);
        }
    }
    retro_ui_layer_unclip();
}

void bottom_sheet_draw_card(float x, float y, float width, float height, bool picked, float block)
{
    const RetroUiPalette* palette = retro_ui_palette();
    retro_ui_layer_face(x, y, width, height, retro_ui_color_set_alpha(palette->panel_face, RETRO_UI_CARD_ALPHA));
    if (picked)
    {
        retro_ui_layer_outline(x, y, width, height, block, palette->edge);
    }
}

void bottom_sheet_draw_button(const BottomSheetButton* button, float block)
{
    const RetroUiPalette* palette = retro_ui_palette();
    uint32_t face = !button->usable ? palette->field_face : (button->primary ? palette->highlight : palette->button_idle);
    uint32_t color = !button->usable ? palette->text_disabled
                                     : (button->primary ? palette->text_highlight : retro_ui_rest_text(palette, false));
    retro_ui_layer_lipped_face(button->x, button->y, button->width, button->height, BUTTON_LIP * block, face,
                               retro_ui_color_darker(face));
    if (button->focused)
    {
        retro_ui_layer_outline(button->x - block, button->y - block, button->width + 2.0f * block, button->height + 2.0f * block,
                               block, palette->edge);
    }
    float padding = BUTTON_PADDING * block;
    float spare = std::floor((button->width - (bottom_sheet_button_width(button, block) - 2.0f * padding)) * 0.5f);
    padding = spare < padding ? spare : padding;   // a narrow one: nearer its edges
    padding = padding < block ? block : padding;
    float text_y = button->y + std::floor((button->height / block - BUTTON_LIP - LINE) * 0.5f) * block;
    float left = button->x + padding;
    retro_ui_layer_clip(left, button->y, button->width - 2.0f * padding, button->height);
    if (button->hold)
    {
        // Its ring, as every held action's, in the accent color.
        char ring[4] = {};
        pixel_font_imgui_hold_ring(button->held, ring);
        retro_ui_layer_text(left, text_y, ring, retro_ui_ring_on(face));
        left += retro_ui_layer_text_width(ring) + RING_GAP * block;
    }
    retro_ui_layer_text(left, text_y, button->label, color);
    retro_ui_layer_unclip();
}

float bottom_sheet_button_width(const BottomSheetButton* button, float block)
{
    float width = retro_ui_layer_text_width(button->label) + 2.0f * BUTTON_PADDING * block;
    if (button->hold)
    {
        width += retro_ui_layer_text_width(PIXEL_FONT_UTF8_HOLD_RING) + RING_GAP * block;
    }
    return std::ceil(width);
}

void bottom_sheet_begin_window(const char* id, BottomSheetPlace* place, RetroUiFont* pixel_font, int32_t scale,
                               bool focus)
{
    ImGui::SetNextWindowPos(ImVec2(0.0f, place->top), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(place->width, place->height), ImGuiCond_Always);
    if (focus)
    {
        ImGui::SetNextWindowFocus();
    }
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);   // (ImGui would clip a pixel off at the screen's edges)
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoSavedSettings |
                             ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollWithMouse;
    ImGui::Begin(id, nullptr, flags);
    ImGui::PopStyleVar(2);
    float block = static_cast<float>(scale > 0 ? scale : 1);
    retro_ui_push_theme(pixel_font, scale > 0 ? scale : 1);   // (its cards' tooltips in the theme's look)
    retro_ui_internal_text_sampler(ImGui::GetWindowDrawList());
    // The help line (a pad or the keys): its own row at the sheet's bottom,
    // which ends above the button guide's line; the cards end above it.
    float help = retro_ui_internal_help_height(id, block);
    place->content_height = place->content_height > help ? place->content_height - help : 0.0f;
    retro_ui_internal_help_begin(id, block, true, false);
}

void bottom_sheet_end_window()
{
    retro_ui_internal_help_end();
    retro_ui_internal_use_linear_sampler();
    retro_ui_pop_theme();
    ImGui::End();
}

void bottom_sheet_card(const char* id, float x, float y, float width, float height, bool focus_now,
                       BottomSheetCardInput* input)
{
    *input = BottomSheetCardInput{};
    if (width < 1.0f || height < 1.0f)
    {
        return;
    }
    if (focus_now)
    {
        ImGui::SetKeyboardFocusHere();
    }
    ImGui::SetCursorScreenPos(ImVec2(x, y));
    // (The picked card's outline is the focus: ImGui's own cursor would be a second one.)
    ImGui::PushStyleColor(ImGuiCol_NavCursor, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    input->pressed = ImGui::InvisibleButton(id, ImVec2(width, height), ImGuiButtonFlags_EnableNav);
    ImGui::PopStyleColor();
    input->focused = ImGui::IsItemFocused();
}

float bottom_sheet_begin_list(const char* id, float x, float y, float width, float height, float* row_width)
{
    ImGui::SetCursorScreenPos(ImVec2(x, y));
    retro_ui_begin_finger_area(id, width, height);
    *row_width = ImGui::GetContentRegionAvail().x;
    return ImGui::GetCursorScreenPos().y;
}

void bottom_sheet_end_list(float contents)
{
    // (Each row was placed by hand: the list's height is said here.)
    ImGui::SetCursorPos(ImVec2(0.0f, 0.0f));
    ImGui::Dummy(ImVec2(1.0f, contents));
    retro_ui_end_finger_area();
}

void bottom_sheet_text_centered(float x, float y, float width, const char* text, uint32_t color)
{
    float text_width = retro_ui_layer_text_width(text);
    float at = text_width < width ? std::floor(x + (width - text_width) * 0.5f) : x;
    retro_ui_layer_text(at, y, text, color);
}
