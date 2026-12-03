#pragma once

// A touch screen of two columns (LOAD GAME sideways: the choices, the list) by
// keys: the arrows go through side_panel_move's rules instead of ImGui's own
// nearest item. Up and down stay in their column; left and right go to the
// other one, to where it was left, else to the choice at the same height (the
// left column) or to the first row (the list). Beside each other on one row
// (LOAD, BROWSE) they're neighbours.
//
//   ui.columns = &columns;          // the items drawn with that TouchUi take part
//   touch_columns_begin(&columns);  // before them
//   columns.part = TouchColumnsPart::side;   // ... whose items follow
//
// Not called, or not set in the TouchUi: ImGui's own arrows.

#include <cstdint>

#include "side_panel.h"   // SidePanelSpot

enum class TouchColumnsPart
{
    side,     // the left column
    list,     // the right one
    header,   // over the list (X): reached going up, never landed on from the left
};

struct TouchColumns
{
    SidePanelSpot spots[SIDE_PANEL_SPOTS];   // as drawn last frame
    uint32_t count = 0;
    uint32_t focused = 0;        // an item's id, 0: none of them
    uint32_t side_focused = 0;   // where each column was left
    uint32_t list_focused = 0;
    uint32_t list_first = 0;     // the list's first item drawn
    uint32_t move_to = 0;        // takes the focus when it's drawn
    bool     focus_list = false; // the list's first item takes it (another folder's list)
    TouchColumnsPart part = TouchColumnsPart::list;
};

// The arrows, from where last frame's items were (not while text is typed).
void touch_columns_begin(TouchColumns* columns);

// touch_ui's items call these: before the item, and after it.
void touch_columns_before(TouchColumns* columns, const char* id);
void touch_columns_after(TouchColumns* columns, float x, float y, float width, float height);
