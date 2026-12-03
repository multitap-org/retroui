// Two columns by keys (touch_columns.h).

#include "touch_columns.h"

#include <cmath>

#include "imgui.h"
#include "imgui_internal.h"   // NavMoveRequestCancel, the focus without starting to type

// The left column's item to land on from `from`: where it was left, else the
// one nearest in height.
static void mark_side_landing(TouchColumns* columns)
{
    const SidePanelSpot* from = nullptr;
    SidePanelSpot* best = nullptr;
    for (uint32_t i = 0; i < columns->count; i++)
    {
        from = columns->spots[i].id == columns->focused ? &columns->spots[i] : from;
    }
    for (uint32_t i = 0; i < columns->count; i++)
    {
        SidePanelSpot* spot = &columns->spots[i];
        spot->open = false;
        if (!spot->tab)
        {
            continue;
        }
        if (spot->id == columns->side_focused)
        {
            best = spot;
            break;
        }
        if (best == nullptr || (from != nullptr && std::fabs(spot->y - from->y) < std::fabs(best->y - from->y)))
        {
            best = spot;
        }
    }
    if (best != nullptr)
    {
        best->open = true;
    }
}

// The first item on `id`'s row: going up or down lands on a row's name, not
// on the buttons inside it.
static uint32_t row_start(const TouchColumns* columns, uint32_t id)
{
    const SidePanelSpot* spot = nullptr;
    for (uint32_t i = 0; i < columns->count; i++)
    {
        spot = columns->spots[i].id == id ? &columns->spots[i] : spot;
    }
    const SidePanelSpot* first = spot;
    for (uint32_t i = 0; spot != nullptr && i < columns->count; i++)
    {
        const SidePanelSpot* other = &columns->spots[i];
        bool same_row = other->tab == spot->tab && other->y < spot->y + spot->height && spot->y < other->y + other->height;
        first = same_row && other->x < first->x ? other : first;
    }
    return first != nullptr ? first->id : 0;
}

void touch_columns_begin(TouchColumns* columns)
{
    if (!ImGui::IsAnyItemActive())
    {
        ImGui::NavMoveRequestCancel();
        SidePanelMove move = ImGui::IsKeyPressed(ImGuiKey_UpArrow)      ? SidePanelMove::up
                             : ImGui::IsKeyPressed(ImGuiKey_DownArrow)  ? SidePanelMove::down
                             : ImGui::IsKeyPressed(ImGuiKey_LeftArrow)  ? SidePanelMove::left
                             : ImGui::IsKeyPressed(ImGuiKey_RightArrow) ? SidePanelMove::right
                                                                        : SidePanelMove::none;
        if (move != SidePanelMove::none)
        {
            mark_side_landing(columns);
            columns->list_focused = columns->list_focused != 0 ? columns->list_focused : columns->list_first;
            columns->move_to = side_panel_move(columns->spots, columns->count, columns->focused, columns->list_focused, move);
            if (move == SidePanelMove::up || move == SidePanelMove::down)
            {
                columns->move_to = row_start(columns, columns->move_to);
            }
            ImGui::SetNavCursorVisible(true);
        }
    }
    columns->count = 0;
    columns->focused = 0;
    columns->list_first = 0;
}

// (ImGui's own call starts typing in a text field.)
static void focus_next()
{
    ImGui::SetKeyboardFocusHere();
    ImGui::GetCurrentContext()->NavMoveFlags &= ~ImGuiNavMoveFlags_Activate;
}

void touch_columns_before(TouchColumns* columns, const char* id)
{
    if (columns->focus_list && columns->part == TouchColumnsPart::list)
    {
        columns->focus_list = false;
        focus_next();
    }
    else if (columns->move_to != 0 && columns->move_to == static_cast<uint32_t>(ImGui::GetID(id)))
    {
        columns->move_to = 0;
        focus_next();
    }
}

void touch_columns_after(TouchColumns* columns, float x, float y, float width, float height)
{
    uint32_t id = static_cast<uint32_t>(ImGui::GetItemID());
    bool side = columns->part == TouchColumnsPart::side;
    if (columns->count < SIDE_PANEL_SPOTS)
    {
        columns->spots[columns->count] = {id, side, false, x, y, width, height};
        columns->count++;
    }
    if (columns->part == TouchColumnsPart::list && columns->list_first == 0)
    {
        columns->list_first = id;
    }
    if (!ImGui::IsItemFocused())
    {
        return;
    }
    columns->focused = id;
    if (side)
    {
        columns->side_focused = id;
    }
    else if (columns->part == TouchColumnsPart::list)
    {
        columns->list_focused = id;
    }
}
