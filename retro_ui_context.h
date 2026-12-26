#pragma once

// Everything the retro UI keeps between two calls, in one place. Private: never
// included by a frontend, which sets and reads it with the functions in
// retro_ui.h and retro_ui_controls.h.
//
// Why it is global: the UI is drawn in immediate mode, as Dear ImGui's, so a
// begin leaves here what its end needs, and a "next" call (retro_ui_next_width)
// what the control after it needs. ImGui keeps its own state the same way: one
// current window, one line, one ID stack. There is one UI, and only the thread
// that draws it touches this.
//
// One struct per part, named after what it is about; the comment over each says
// which file owns it. Another file asks the owner through a function of
// retro_ui_internal.h, it doesn't reach into the struct.
//
// Not here: what a view keeps for one screen, which is in the struct its caller
// passes (PortsView, HudView...), and the glyph tables of the two fonts, which
// belong to a library with no ImGui (pixel_font.cpp, hd_glyphs.cpp).

#include <cstddef>
#include <cstdint>

#include "imgui.h"

#include "retro_ui.h"
#include "retro_ui_controls.h"   // RetroUiHost, RETRO_UI_SWATCHES

struct ImGuiWindow;

// --- The whole UI -------------------------------------------------------------

// retro_ui_palette.cpp: the colors and the font in use.
struct RetroUiPaletteState
{
    RetroUiPalette current = {};               // retro_ui_palette
    RetroUiPalette pushed_over = {};           // the one retro_ui_pop_palette puts back (one level: never nested)
    bool           on_card = false;            // current's text and text_disabled are a card's (retro_ui_internal_card_text_begin)
    uint32_t       window_text = 0;            // ... and these the window's, put back at the card's end
    uint32_t       window_text_disabled = 0;
    ImFont*        hd_font = nullptr;          // drawn while the palette asks for it
};

// retro_ui_screen.cpp: what the frontend says about the screen.
struct RetroUiScreenState
{
    bool  page_mode = false;         // windows fill the screen, rows stack (retro_ui_set_page_mode)
    bool  console = false;           // retro_ui_set_console
    float guide_height = 0.0f;       // the button guide's line, retro pixels
    float bottom_reserved = 0.0f;    // window pixels
    int   page_request = 0;          // PAGE LEFT / PAGE RIGHT, until some tabs take it (retro_ui_tab_switch)
};

// retro_ui_frame_end.cpp: the text shadows.
struct RetroUiTextShadowState
{
    // debug_ui's hook gets ImGui's draw data from inside its own frame end, so
    // the scale must already be here (retro_ui_set_text_shadow_scale).
    int32_t             scale = 1;
    // The new index list of each draw list, swapped with its own: kept from
    // frame to frame (with what it swaps in), so once the buffers are big
    // enough a frame allocates nothing.
    ImVector<ImDrawIdx> indices = {};
};

// retro_ui_layer.cpp: the layers marked as popups this frame (a few: the ports' board).
constexpr int32_t RETRO_UI_POPUP_LAYERS_MAX = 8;
struct RetroUiPopupLayerState
{
    ImGuiWindow* layers[RETRO_UI_POPUP_LAYERS_MAX] = {};
    int32_t      count = 0;
    int32_t      frame = -1;   // the frame they were marked in: one that never raised them forgets them
};

// --- Windows --------------------------------------------------------------------

// retro_ui_controls_windows.cpp: the windows being drawn, one inside another.
constexpr int32_t RETRO_UI_WINDOW_DEPTH_MAX = 8;
struct RetroUiWindowState
{
    bool         next_returns = false;   // the next window begun comes back (retro_ui_window_returns)
    int32_t      depth = 0;
    // One entry per window being drawn, by its depth.
    int32_t      popups_before[RETRO_UI_WINDOW_DEPTH_MAX] = {};   // the popups open when it began
    bool         returned[RETRO_UI_WINDOW_DEPTH_MAX] = {};        // it comes back this frame
    bool         visible[RETRO_UI_WINDOW_DEPTH_MAX] = {};         // retro_ui_begin_window ran: its end must too
    bool         hidden[RETRO_UI_WINDOW_DEPTH_MAX] = {};          // its contents are under a choice's page
    bool         drags[RETRO_UI_WINDOW_DEPTH_MAX] = {};           // a finger drags its own list
    RetroUiHost* host[RETRO_UI_WINDOW_DEPTH_MAX] = {};            // drawn inside a side panel: what it hands out at its end
};

// retro_ui_controls_windows.cpp: the focus on a window's first entry.
struct RetroUiFocusState
{
    ImGuiID lost_window = 0;   // the window (its id) that asks on its next frame
    bool    asked = false;     // this frame, and not taken yet (focus_waiting)
};

// retro_ui_controls_windows.cpp: a choice's page over the page that holds it.
struct RetroUiChoicePageState
{
    ImGuiID owner = 0;                  // the root window it was up over
    int     frame = -1;                 // ... the frame it was last up
    bool    closed_all = false;         // its × was pressed: everything closes (retro_ui_window_closed_all)
    bool    closed_all_next = false;    // ... pressed this frame: the panel closes on the page's next one
};

// retro_ui_window.cpp: a window's title bar or page header.
struct RetroUiWindowFrameState
{
    bool modal_page = false;   // the page being drawn is a modal
};

// retro_ui_controls_windows.cpp: a list dragged with a finger (or on a page, the mouse).
struct RetroUiFingerState
{
    int     area_depth = 0;            // the drag areas being drawn (sliders wait for a sideways finger in them)
    bool    sideways = false;          // the finger went sideways first: it's a slider's
    bool    up_down = false;           // ... up or down: it scrolls
    int     drag_taken_frame = -1;     // the frame a list last scrolled with it: the ones around that list don't
    ImGuiID thin_bar_held = 0;         // the window whose thin bar it holds (0: none)
    bool    focus_next_area = false;   // the next finger area gives the focus to its first item
};

// retro_ui_controls_windows.cpp: the scroll areas being drawn, one inside another.
constexpr int32_t RETRO_UI_SCROLL_AREA_DEPTH_MAX = 8;
struct RetroUiScrollAreaState
{
    int32_t depth = 0;
    bool    visible[RETRO_UI_SCROLL_AREA_DEPTH_MAX] = {};   // its begin showed the contents
    bool    drags[RETRO_UI_SCROLL_AREA_DEPTH_MAX] = {};     // a finger (or on a page, the mouse) drags it
};

// retro_ui_controls_windows.cpp: the tab bars being drawn, one inside another.
//
// Tabs split the bar's full width equally (Andrés, testing round 1). ImGui
// lays a bar out on its first tab, before the others are submitted, so the
// count is the one the bar had on its last frame: the tabs submitted then
// (ImGui drops the others on that layout). A bar's first frame has no count
// and its tabs take their labels' width for that one frame.
struct RetroUiTabBarLayout
{
    float    width = 0.0f;   // the bar's width, at its begin
    uint32_t count = 0;      // its tabs last frame (0: unknown)
    uint32_t next = 0;       // the next tab's index this frame
};
constexpr int32_t RETRO_UI_TAB_BAR_DEPTH_MAX = 8;
struct RetroUiTabBarState
{
    int32_t             depth = 0;
    RetroUiTabBarLayout bars[RETRO_UI_TAB_BAR_DEPTH_MAX] = {};
};

// retro_ui_help_bar.cpp: what a window's help bar shows, kept between frames (by the window's id).
constexpr size_t RETRO_UI_HELP_NAME_MAX = 128;
constexpr size_t RETRO_UI_HELP_TEXT_MAX = 512;
struct RetroUiHelpWindow
{
    ImGuiID id = 0;
    bool    has_help = false;   // some item had help: it has a bar from its next frame on
    bool    why = false;        // a greyed item: why it's greyed
    char    name[RETRO_UI_HELP_NAME_MAX] = {};
    char    text[RETRO_UI_HELP_TEXT_MAX] = {};
};

// retro_ui_help_bar.cpp: a window being drawn (they nest when one is drawn inside another's begin / end).
struct RetroUiHelpScope
{
    RetroUiHelpWindow* window = nullptr;
    ImGuiWindow*       imgui = nullptr;
    float              height = 0.0f;           // its bar's, 0: none this frame
    float              block = 1.0f;
    bool               found = false;           // the focused item gave its help
    bool               no_bar = false;          // a window that asked for none
    bool               alive_before = false;    // a row: the focus was already drawn when it began
    bool               hosted = false;          // inside a side panel: no bar, its help handed out
};

constexpr size_t  RETRO_UI_HELP_WINDOWS_MAX = 48;
constexpr int32_t RETRO_UI_HELP_SCOPES_MAX = 8;
struct RetroUiHelpBarState
{
    bool              on = false;           // retro_ui_set_help_bar
    int32_t           size_offset = -1;     // UI HELP SIZE: whole steps from the UI's scale
    size_t            window_count = 0;
    RetroUiHelpWindow windows[RETRO_UI_HELP_WINDOWS_MAX] = {};
    int32_t           scope_count = 0;
    RetroUiHelpScope  scopes[RETRO_UI_HELP_SCOPES_MAX] = {};
    const char*       drawn = "";           // the last bar drawn's text
};

// --- Rows and controls ------------------------------------------------------------

// retro_ui_controls_fields.cpp: the row being drawn and the controls in it.
struct RetroUiRowState
{
    bool    stacked = false;               // retro_ui_set_rows_stacked
    ImVec2  corner = {};                   // where it starts
    // Room kept on the right of the controls: the row's end button (for every
    // control in the row) and a reserved button (for the next control only).
    float   reserved = 0.0f;
    float   next_reserved = 0.0f;
    float   next_width = 0.0f;             // the next control's, set by retro_ui_next_width (0: none)
    bool    focus_before = false;          // the focus was already drawn when it began
    bool    focused = false;               // the row just ended had it (retro_ui_row_focused)
    int     box_clicked = -1;              // the marker box a click cleared on the last row begun (-1: none)
    // Its end button with a hold (RetroUiRow::end_button_hold).
    ImGuiID end_hold_id = 0;               // the one held now
    float   end_hold_progress = 0.0f;      // ... and how far, for its ring
    ImGuiID end_hold_spent = 0;            // the one whose hold went off: letting go of it isn't a press
    bool    end_held = false;              // the row just ended was held (retro_ui_row_end_held)
};

// retro_ui_controls_fields.cpp: the row's card, on a page.
struct RetroUiCardState
{
    bool               drawing = false;    // the row being drawn is a card
    ImDrawListSplitter splitter = {};      // the card goes under the row, drawn once its height is known
    ImVec2             corner = {};        // its face's top left corner
    float              inset = 0.0f;       // taken off the right of the window's work area
    ImGuiID            id = 0;             // its cover's id, and its height's key in the window's storage
    bool               picked = false;     // the first tap picked it: its contents act
};

// retro_ui_controls_choice.cpp: the next choice, and the next item of its list.
struct RetroUiChoiceState
{
    bool     open_next = false;                 // retro_ui_next_choice_open
    bool     arrows_next = false;               // retro_ui_next_choice_arrows, on a page
    bool     arrow_less = false;                // ... which of them can be used
    bool     arrow_more = false;
    int32_t  step = 0;                          // what one of them did, until retro_ui_choice_step takes it
    uint32_t swatches[RETRO_UI_SWATCHES] = {};  // retro_ui_next_choice_swatches
    uint32_t swatch_count = 0;
    bool     swatch_led = false;                // the one swatch is an activity LED (retro_ui_next_choice_led)
    bool     icon_next = false;                 // retro_ui_next_choice_picture
    const UiIconPicture* icon = nullptr;        // ... nullptr: only its room
};

// retro_ui_widgets.cpp: how the button being drawn looks.
struct RetroUiButtonState
{
    bool primary_face = false;   // in the highlight color
    bool dim_label = false;      // greyed (retro_ui_grey_button_sized)
    bool label_left = false;     // an item: its label at the left
};

// retro_ui_controls_layout.cpp: greying out. retro_ui_begin_disabled(false)
// must not reach ImGui (its swatches then draw with a saved opacity that may
// be 0): a stack of what each begin did.
constexpr int32_t RETRO_UI_DISABLED_DEPTH_MAX = 16;
struct RetroUiDisabledState
{
    int32_t depth = 0;
    bool    disabled[RETRO_UI_DISABLED_DEPTH_MAX] = {};
};

// retro_ui_controls_layout.cpp: the item held (retro_ui_item_hold), one at a time.
struct RetroUiHoldState
{
    ImGuiID item = 0;
    double  since = 0.0;
    bool    done = false;   // nothing more until it's let go
};

// --- The one instance ---------------------------------------------------------------

struct RetroUiContext
{
    RetroUiPaletteState     palette = {};
    RetroUiScreenState      screen = {};
    RetroUiTextShadowState  text_shadow = {};
    RetroUiPopupLayerState  popup_layer = {};

    RetroUiWindowState      window = {};
    RetroUiFocusState       focus = {};
    RetroUiChoicePageState  choice_page = {};
    RetroUiWindowFrameState window_frame = {};
    RetroUiFingerState      finger = {};
    RetroUiScrollAreaState  scroll_area = {};
    RetroUiTabBarState      tab_bar = {};
    RetroUiHelpBarState     help_bar = {};

    RetroUiRowState         row = {};
    RetroUiCardState        card = {};
    RetroUiChoiceState      choice = {};
    RetroUiButtonState      button = {};
    RetroUiDisabledState    disabled = {};
    RetroUiHoldState        hold = {};
    const char*             last_label = nullptr;    // retro_ui_controls_layout.cpp: the label last drawn, until a list takes it
    ImGuiListClipper        clipper = {};            // retro_ui_controls_lists.cpp: the clipped list being drawn (one at a time)
    ImVec2                  canvas_corner = {};      // retro_ui_controls_canvas.cpp: the last canvas' top left, screen pixels
    bool                    pad_on_dark = false;     // pad_picture.cpp: nothing behind the pad being drawn: the parts
                                                     // outside its body in the body's color
    float                   continue_first_hold = 0.0f;   // continue_view.cpp: how far the first button is held (one card
                                                          // takes presses at a time)
};

// Defined in retro_ui_palette.cpp, whose first theme is the palette it starts with.
extern RetroUiContext g_retro_ui;
