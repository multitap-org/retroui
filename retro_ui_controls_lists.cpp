// List rows, clipped lists, tables and the text a list shows. The other parts of
// the controls are listed in retro_ui_controls.h.

#include "retro_ui_controls.h"

#include <cstdio>
#include <cstring>

#include "imgui.h"
#include "imgui_internal.h"   // whether an item was clicked or activated
#include "retro_ui.h"
#include "retro_ui_context.h"
#include "retro_ui_internal.h"

// --- Shown text -------------------------------------------------------------

// What the list-style rows below show. They take the caller's text as the
// row's whole text and give ImGui their own id ("###item" / the index), but
// ImGui hides everything after the first "##" of a label. A name from outside
// (a peer's file name "report.pdf##.exe", a controller or game name) could so
// be cut for the person reading it. Controls whose label may carry the
// caller's own "text##id" (retro_ui_button*, retro_ui_collapsing_header,
// retro_ui_choice_buttons) do not go through here.
void retro_ui_shown_text(const char* text, char* out, size_t out_size)
{
    if (out_size == 0)
    {
        return;
    }
    size_t used = 0;
    for (size_t i = 0; text[i] != '\0' && used + 1 < out_size; i++)
    {
        // A space between two '#' keeps the text readable and ImGui sees no "##".
        if (text[i] == '#' && i > 0 && text[i - 1] == '#')
        {
            out[used] = ' ';
            used++;
            if (used + 1 >= out_size)
            {
                break;
            }
        }
        out[used] = text[i];
        used++;
    }
    out[used] = '\0';
}

// --- List rows --------------------------------------------------------------

// A row's ImGui label: the caller's text as shown ("##" kept readable) and the
// row's own id after "###".
// `width` > 0: cut with "…" to fit it (true when cut).
static bool shown_row_label(const char* label, const char* id, char* out, size_t out_size, float width = 0.0f)
{
    char shown[480] = {};   // room left for the "###..." id in the label
    retro_ui_shown_text(label, shown, sizeof(shown));
    bool cut = false;
    if (width > 0.0f)
    {
        char whole[480] = {};
        std::snprintf(whole, sizeof(whole), "%s", shown);
        cut = retro_ui_internal_fit(whole, width, shown, sizeof(shown));
    }
    // A text ending in '#' would make "##" with the id's "###" and lose its
    // last character ("TEST#" shown "TEST"): a space between them.
    size_t length = std::strlen(shown);
    const char* gap = length > 0 && shown[length - 1] == '#' ? " " : "";
    std::snprintf(out, out_size, "%s%s###%s", shown, gap, id);
    return cut;
}

bool retro_ui_list_item(uint32_t index, const char* label, bool selected, const char* note)
{
    ImGui::PushID(static_cast<int>(index));
    // With a note, the name stops before it (cut with "…"), as retro_ui_list_item_detail.
    float width = 0.0f;
    if (note != nullptr)
    {
        width = ImGui::GetWindowWidth() - ImGui::GetCursorPosX() - ImGui::CalcTextSize(note).x -
                retro_ui_item_spacing() * 3.0f - ImGui::GetStyle().FramePadding.x;
        width = width > 1.0f ? width : 1.0f;
    }
    char imgui_label[512] = {};
    bool cut = shown_row_label(label, "item", imgui_label, sizeof(imgui_label), width);
    bool clicked = ImGui::Selectable(imgui_label, selected);
    if (cut)
    {
        retro_ui_item_tooltip(label);
    }
    if (note != nullptr)
    {
        // At the list's right end, whether its scroll bar shows or not.
        ImGui::SameLine(ImGui::GetWindowWidth() - ImGui::CalcTextSize(note).x - retro_ui_item_spacing() * 2.0f);
        ImGui::TextDisabled("%s", note);
    }
    ImGui::PopID();
    return clicked;
}

bool retro_ui_list_item_detail(uint32_t index, const char* label, bool selected, const char* detail, bool dim)
{
    ImGui::PushID(static_cast<int>(index));
    if (dim)
    {
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    }
    float row_x = ImGui::GetCursorPosX();
    // The name stops before the detail's column, cut with "…" (Andrés,
    // 2026-12-17: "los nombres de archivo largos clipean"); all of it in the
    // tooltip and the help line then.
    float detail_width = ImGui::CalcTextSize(detail).x;
    float name_width = ImGui::GetContentRegionAvail().x - detail_width - retro_ui_item_spacing() * 2.0f -
                       ImGui::GetStyle().FramePadding.x;
    char imgui_label[512] = {};
    bool cut = shown_row_label(label, "item", imgui_label, sizeof(imgui_label), name_width > 1.0f ? name_width : 1.0f);
    bool clicked = ImGui::Selectable(imgui_label, selected);
    if (cut)
    {
        retro_ui_item_tooltip(label);
    }
    // The cursor is back at the row's start, on the next line: the width
    // left from there reaches the contents' right edge.
    ImGui::SameLine(row_x + ImGui::GetContentRegionAvail().x - ImGui::CalcTextSize(detail).x);
    ImGui::TextUnformatted(detail);
    if (dim)
    {
        ImGui::PopStyleColor();
    }
    ImGui::PopID();
    return clicked;
}

bool retro_ui_list_item_tall(uint32_t index, const char* label, bool selected, const char* detail, bool dim,
                             float height)
{
    ImGui::PushID(static_cast<int>(index));
    if (dim)
    {
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    }
    // Cut before the detail, as retro_ui_list_item_detail.
    float detail_width = detail != nullptr && detail[0] != '\0'
                             ? ImGui::CalcTextSize(detail).x + retro_ui_item_spacing() * 2.0f
                             : 0.0f;
    float name_width = ImGui::GetContentRegionAvail().x - detail_width - ImGui::GetStyle().FramePadding.x * 2.0f;
    char imgui_label[512] = {};
    bool cut = shown_row_label(label, "item", imgui_label, sizeof(imgui_label), name_width > 1.0f ? name_width : 1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_SelectableTextAlign, ImVec2(0.0f, 0.5f));
    bool clicked = ImGui::Selectable(imgui_label, selected, 0, ImVec2(0.0f, height));
    ImGui::PopStyleVar();
    if (cut)
    {
        retro_ui_item_tooltip(label);
    }
    if (detail != nullptr && detail[0] != '\0')
    {
        // Against the row's right end, in its middle, in the label's color.
        ImVec2 min = ImGui::GetItemRectMin();
        ImVec2 max = ImGui::GetItemRectMax();
        ImVec2 size = ImGui::CalcTextSize(detail);
        float padding = ImGui::GetStyle().FramePadding.x;
        ImVec2 at(max.x - size.x - padding, min.y + static_cast<float>(static_cast<int>((max.y - min.y - size.y) * 0.5f)));
        ImGui::GetWindowDrawList()->AddText(at, ImGui::GetColorU32(ImGuiCol_Text), detail);
    }
    if (dim)
    {
        ImGui::PopStyleColor();
    }
    ImGui::PopID();
    return clicked;
}

float retro_ui_list_height(uint32_t rows)
{
    return ImGui::GetFrameHeightWithSpacing() * static_cast<float>(rows) + ImGui::GetStyle().WindowPadding.y * 2.0f;
}

// A row's item that tells one click from two.
static RetroUiClick selectable_click(const char* imgui_label, bool selected)
{
    if (!ImGui::Selectable(imgui_label, selected, ImGuiSelectableFlags_AllowDoubleClick))
    {
        return RetroUiClick::none;
    }
    // A gamepad or the keyboard has no double click: ACCEPT on the item already selected is the second one.
    bool accepted = ImGui::GetCurrentContext()->NavActivateId == ImGui::GetItemID();
    bool twice = accepted ? selected : ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);
    return twice ? RetroUiClick::twice : RetroUiClick::once;
}

RetroUiClick retro_ui_list_item_click(uint32_t index, const char* label, bool selected)
{
    ImGui::PushID(static_cast<int>(index));
    char imgui_label[512] = {};
    shown_row_label(label, "item", imgui_label, sizeof(imgui_label));
    RetroUiClick click = selectable_click(imgui_label, selected);
    ImGui::PopID();
    return click;
}

RetroUiClick retro_ui_list_item_click_detail(uint32_t index, const char* label, bool selected, const char* detail)
{
    ImGui::PushID(static_cast<int>(index));
    // Cut before the detail, as retro_ui_list_item_detail.
    float row_x = ImGui::GetCursorPosX();
    float detail_width = ImGui::CalcTextSize(detail).x;
    float name_width = ImGui::GetContentRegionAvail().x - detail_width - retro_ui_item_spacing() * 2.0f -
                       ImGui::GetStyle().FramePadding.x;
    char imgui_label[512] = {};
    bool cut = shown_row_label(label, "item", imgui_label, sizeof(imgui_label), name_width > 1.0f ? name_width : 1.0f);
    RetroUiClick click = selectable_click(imgui_label, selected);
    if (cut)
    {
        retro_ui_item_tooltip(label);
    }
    ImGui::SameLine(row_x + ImGui::GetContentRegionAvail().x - detail_width);
    ImGui::TextUnformatted(detail);
    ImGui::PopID();
    return click;
}

// --- Clipped lists ----------------------------------------------------------

void retro_ui_begin_clipped(uint32_t count)
{
    g_retro_ui.clipper.Begin(static_cast<int>(count));
}

bool retro_ui_clipped_step(uint32_t* first, uint32_t* end)
{
    if (!g_retro_ui.clipper.Step())
    {
        return false;   // Step ended the clipper
    }
    *first = static_cast<uint32_t>(g_retro_ui.clipper.DisplayStart);
    *end = static_cast<uint32_t>(g_retro_ui.clipper.DisplayEnd);
    return true;
}

// --- Tables -----------------------------------------------------------------

// retro_ui_end_table pops the padding begin_table pushed (only when it's open).
static bool begin_table(const char* id, const RetroUiColumn* columns, uint32_t count, float cell_padding)
{
    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(cell_padding, ImGui::GetStyle().CellPadding.y));
    if (!ImGui::BeginTable(id, static_cast<int>(count), ImGuiTableFlags_SizingFixedFit))
    {
        ImGui::PopStyleVar();
        return false;
    }
    for (uint32_t i = 0; i < count; i++)
    {
        if (columns[i].width > 0.0f)
        {
            ImGui::TableSetupColumn(columns[i].label, ImGuiTableColumnFlags_WidthFixed, columns[i].width);
        }
        else
        {
            ImGui::TableSetupColumn(columns[i].label, ImGuiTableColumnFlags_WidthStretch);
        }
    }
    return true;
}

bool retro_ui_begin_table(const char* id, const RetroUiColumn* columns, uint32_t count, float cell_padding)
{
    if (!begin_table(id, columns, count, cell_padding))
    {
        return false;
    }
    ImGui::TableHeadersRow();
    return true;
}

bool retro_ui_begin_table_part(const char* id, const RetroUiColumn* columns, uint32_t count, float cell_padding)
{
    return begin_table(id, columns, count, cell_padding);
}

void retro_ui_table_headers(const char* id, const RetroUiColumn* columns, uint32_t count, float cell_padding)
{
    if (retro_ui_begin_table(id, columns, count, cell_padding))
    {
        retro_ui_end_table();
    }
}

bool retro_ui_table_row(uint32_t index, const char* label, bool selected)
{
    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    ImGui::PushID(static_cast<int>(index));
    char imgui_label[512] = {};
    shown_row_label(label, "row", imgui_label, sizeof(imgui_label));
    bool clicked = ImGui::Selectable(imgui_label, selected, ImGuiSelectableFlags_SpanAllColumns);
    ImGui::PopID();
    return clicked;
}

void retro_ui_table_next_cell()
{
    ImGui::TableNextColumn();
}

void retro_ui_table_cell(const char* text)
{
    ImGui::TableNextColumn();
    ImGui::TextUnformatted(text);
}

void retro_ui_end_table()
{
    ImGui::EndTable();
    ImGui::PopStyleVar();
}
