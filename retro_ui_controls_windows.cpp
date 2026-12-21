// Windows, sections, tabs, scroll areas, modals and questions, and the keys a
// window reacts to. The other parts of the controls are listed in
// retro_ui_controls.h.

#include "retro_ui_controls.h"

#include <cmath>
#include <cstdio>

#include "imgui.h"
#include "imgui_internal.h"   // BringWindowToDisplayFront

#include "pixel_font_imgui.h"

#include "retro_ui.h"
#include "retro_ui_internal.h"
#include "side_panel.h"   // a panel's level: the side panel's header height
#include "touch_list.h"   // TouchDrag

// --- The focus on the first entry ---------------------------------------------

// The focus goes to the first entry of a window that opens, of a tab that comes
// up and, with a gamepad or the keyboard, of a window whose focused entry is gone
// (another view in it). Every window does it here. With the mouse or a finger it
// doesn't show, and the first arrow finds it there; never while something is held
// or typed in.
//
// ImGui's request takes the next entry of the current window only, and a scroll
// area is a window of its own: while nothing took it, the request is made again
// inside each scroll area, and after it.

static ImGuiID g_focus_lost_window = 0;   // the window (its id) that asks on its next frame
static bool    g_focus_asked = false;     // this frame, and not taken yet (focus_waiting)

static bool focus_wanted()
{
    return ImGui::GetCurrentContext()->ActiveId == 0;
}

static void ask_focus()
{
    ImGui::SetKeyboardFocusHere();
    // Only the focus: a text field that gets it isn't typed in (Android's keyboard).
    ImGui::GetCurrentContext()->NavMoveFlags &= ~ImGuiNavMoveFlags_Activate;
    g_focus_asked = true;
}

// Asked this frame, and no entry took it yet.
static bool focus_waiting()
{
    const ImGuiContext* context = ImGui::GetCurrentContext();
    if (g_focus_asked && (!context->NavMoveScoringItems || context->NavMoveResultLocal.ID != 0))
    {
        g_focus_asked = false;
    }
    return g_focus_asked;
}

constexpr int32_t WINDOW_DEPTH_MAX = 8;   // windows drawn inside each other
static int32_t g_window_depth = 0;

// The popups open when the window began, one entry per window being drawn.
static int32_t g_popups_before[WINDOW_DEPTH_MAX] = {};

static void window_focus_begin()
{
    if (g_window_depth < WINDOW_DEPTH_MAX)
    {
        g_popups_before[g_window_depth] = static_cast<int32_t>(ImGui::GetCurrentContext()->OpenPopupStack.Size);
    }
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    g_focus_asked = false;
    bool lost = g_focus_lost_window == window->ID;
    if (lost)
    {
        g_focus_lost_window = 0;
    }
    if ((ImGui::IsWindowAppearing() || lost) && focus_wanted())
    {
        ask_focus();
    }
}

// Nothing in the focused window has the focus: ask on its next frame.
static void window_focus_end()
{
    const ImGuiContext* context = ImGui::GetCurrentContext();
    const ImGuiWindow* window = ImGui::GetCurrentWindow();
    bool pending = context->NavInitRequest || context->NavMoveSubmitted;
    // A list that closed meanwhile gave the focus back to its row, drawn before
    // that: it isn't lost.
    if (g_window_depth >= 0 && g_window_depth < WINDOW_DEPTH_MAX)
    {
        pending = pending || static_cast<int32_t>(context->OpenPopupStack.Size) < g_popups_before[g_window_depth];
    }
    if (context->NavCursorVisible && focus_wanted() && !pending && context->NavWindow != nullptr && context->NavWindow->RootWindow == window &&
        !context->NavIdIsAlive)
    {
        g_focus_lost_window = window->ID;
    }
    g_focus_asked = false;
}

// A tab's contents, shown: the first entry when they weren't on the last frame.
static void tab_focus(const char* imgui_label)
{
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    ImGuiID key = ImHashStr("shown", 0, window->GetID(imgui_label));
    int frame = ImGui::GetFrameCount();
    int shown = window->StateStorage.GetInt(key, -1);
    window->StateStorage.SetInt(key, frame);
    if (shown != frame - 1 && focus_wanted())
    {
        ask_focus();
    }
}

// --- A page under its choice page ---------------------------------------------
//
// A choice on a page opens as a page of its own in the page's place
// (retro_ui_internal_begin_choice_page): the page's header, strip and help bar
// stay, and its contents are not drawn while the choice's page is over them
// (the game shows through both, so the list can't simply cover them). The
// page window's contents are clipped to nothing while its choice was up last
// frame (the scroll areas in it, its children, are clipped by it). Everything
// is still laid out: the choice is begun from the row that holds it. The
// strip draws outside that clip (retro_ui_rail_begin).

static ImGuiID g_choice_owner = 0;   // the root window the choice's page was up over
static int     g_choice_frame = -1;  // ... the frame it was last up

static bool choice_page_over(const ImGuiWindow* window)
{
    return g_choice_owner != 0 && window->RootWindow != nullptr && window->RootWindow->ID == g_choice_owner &&
           g_choice_frame >= ImGui::GetFrameCount() - 1;
}

// Before the contents: true when they are hidden (end with hideable_end then).
static bool hideable_begin()
{
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (!choice_page_over(window))
    {
        return false;
    }
    ImGui::PushClipRect(window->Pos, window->Pos, false);
    return true;
}

static void hideable_end()
{
    ImGui::PopClipRect();
}

// --- A page's list a finger drags ------------------------------------------------
//
// On a page no list has a scroll bar (Andrés, 2026-12-20): a finger or the
// mouse drags it, the page window's own list as a scroll area's, and small
// arrows at the right margin say rows are hidden above or below. Each one
// keeps its drag in its own storage; when areas are inside each other the
// innermost one that can scroll takes the drag.

static int  g_drag_taken_frame = -1;   // a list already scrolled with the finger this frame
static void drag_scroll_area();
static void follow_finger();
static int  g_finger_depth = 0;   // the drag areas being drawn (sliders wait for a sideways finger in them)

// The thin scrollbar's column (Andrés, 2026-12-21: "muy delgados y
// minimalistas", indicator and scrollbar at once): the bar and a gap each
// side, in blocks (RETRO_UI_THIN_SCROLL*, the side panel's the same).
static float more_column(float* block_out)
{
    float block = std::floor(ImGui::GetFontSize() / PIXEL_FONT_IMGUI_UNIT);
    block = block > 1.0f ? block : 1.0f;
    *block_out = block;
    return (RETRO_UI_THIN_SCROLL + 2.0f * RETRO_UI_THIN_SCROLL_GAP) * block;
}

// A list that scrolls keeps that column at its right: its rows end before
// it, so the bar never covers a control (Andrés, 2026-12-21). Called right
// after the list's Begin: the rows' room is narrower from there on. (It
// scrolled last frame: a page that starts to scroll moves its rows once.)
static void reserve_more_column()
{
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (window->ScrollMax.y <= 0.0f)
    {
        return;
    }
    float block = 1.0f;
    float column = more_column(&block);
    window->WorkRect.Max.x -= column;
    window->ContentRegionRect.Max.x -= column;
}

// The bar's track and thumb, in the column (top to bottom of the list).
struct ThinBar
{
    ImRect column;
    ImRect track;
    float  thumb_top = 0.0f;
    float  thumb_height = 0.0f;
};

static bool thin_bar(ImGuiWindow* window, ThinBar* bar)
{
    float most = window->ScrollMax.y;
    if (most <= 0.0f || choice_page_over(window))
    {
        return false;
    }
    float block = 1.0f;
    float column = more_column(&block);
    ImRect inner = window->InnerRect;
    float left = window->WorkRect.Max.x;
    bar->column = ImRect(left, inner.Min.y, left + column, inner.Max.y);
    float x = left + RETRO_UI_THIN_SCROLL_GAP * block;
    bar->track = ImRect(x, inner.Min.y + block, x + RETRO_UI_THIN_SCROLL * block, inner.Max.y - block);
    float height = bar->track.GetHeight();
    float visible = inner.GetHeight();
    float least = RETRO_UI_THIN_SCROLL_THUMB_LEAST * block;
    float thumb = height * visible / (visible + most);
    bar->thumb_height = std::floor(thumb > least ? (thumb < height ? thumb : height) : least);
    float ratio = ImSaturate(window->Scroll.y / most);
    bar->thumb_top = std::floor(bar->track.Min.y + ratio * (height - bar->thumb_height));
    return true;
}

// The window whose bar the mouse or a finger holds (0: none).
static ImGuiID g_thin_bar_held = 0;

// Held on its column: the list follows the finger (the thumb's middle under
// it). Before drag_scroll_area: the press is the bar's, not a drag of the rows.
static void thin_bar_input()
{
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    ThinBar bar;
    if (!thin_bar(window, &bar))
    {
        if (g_thin_bar_held == window->ID)
        {
            g_thin_bar_held = 0;
        }
        return;
    }
    const ImGuiIO& io = ImGui::GetIO();
    if (ImGui::IsMouseClicked(0) && ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows) &&
        ImGui::IsMouseHoveringRect(bar.column.Min, bar.column.Max, false))
    {
        g_thin_bar_held = window->ID;
    }
    if (g_thin_bar_held != window->ID)
    {
        return;
    }
    if (!io.MouseDown[0])
    {
        g_thin_bar_held = 0;
        return;
    }
    float room = bar.track.GetHeight() - bar.thumb_height;
    float ratio = room > 0.0f ? ImSaturate((io.MousePos.y - bar.track.Min.y - bar.thumb_height * 0.5f) / room) : 0.0f;
    ImGui::SetScrollY(window, std::floor(ratio * window->ScrollMax.y));
    g_drag_taken_frame = ImGui::GetFrameCount();   // the rows don't drag too
}

// The track (a faint line) and the thumb (the theme's accent).
static void draw_more_arrows()
{
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    ThinBar bar;
    if (!thin_bar(window, &bar))
    {
        return;
    }
    const RetroUiPalette* palette = retro_ui_palette();
    ImDrawList* draw = window->DrawList;
    draw->PushClipRect(window->Pos, ImVec2(window->Pos.x + window->Size.x, window->Pos.y + window->Size.y), false);
    draw->AddRectFilled(bar.track.Min, bar.track.Max, retro_ui_color_imgui(palette->panel_dark));
    draw->AddRectFilled(ImVec2(bar.track.Min.x, bar.thumb_top), ImVec2(bar.track.Max.x, bar.thumb_top + bar.thumb_height),
                        retro_ui_color_imgui(palette->highlight));
    draw->PopClipRect();
}

// --- Windows ----------------------------------------------------------------

// retro_ui_window_end needs to know whether retro_ui_begin_window ran.
static bool g_window_visible[WINDOW_DEPTH_MAX] = {};

// Page mode's header height in retro pixels (piccoletto's title bar: a 24
// pixel icon square).
constexpr float PAGE_HEADER = 24.0f;
constexpr float MODAL_PADDING = 8.0f;   // a page modal's, inside its edges

// A page modal's title row as ImGui draws it, under ours: the same dark as the
// screen, its title invisible (the header draws it).
constexpr int DARK_TITLE_COLORS = 4;

static void push_dark_title(uint32_t argb)
{
    ImVec4 dark = retro_ui_color_vec4(argb);
    ImGui::PushStyleColor(ImGuiCol_TitleBg, dark);
    ImGui::PushStyleColor(ImGuiCol_TitleBgActive, dark);
    ImGui::PushStyleColor(ImGuiCol_TitleBgCollapsed, dark);
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
}

static bool g_closed_all = false;
static bool g_closed_all_next = false;   // a choice's page's ×: the page's level closes on its next frame

bool retro_ui_window_closed_all()
{
    return g_closed_all;
}

bool retro_ui_window_take_closed_all()
{
    bool closed = g_closed_all;
    g_closed_all = false;
    return closed;
}

// What a page window being drawn does besides ImGui's (one per depth).
static bool g_window_hidden[WINDOW_DEPTH_MAX] = {};   // its contents are under a choice's page
static bool g_window_drags[WINDOW_DEPTH_MAX] = {};      // a finger drags its own list
static RetroUiHost* g_window_host[WINDOW_DEPTH_MAX] = {};   // drawn inside a side panel: what it hands out at its end

// A window drawn inside a side panel, its contents done: what it hands the
// panel. LEFT found nothing when ImGui's move to the left, in this window,
// scored no row (a slider or a choice's arrows own the key while they have
// the focus, so they never ask for one).
static void hosted_end(RetroUiHost* host, bool visible)
{
    const ImGuiContext* context = ImGui::GetCurrentContext();
    const ImGuiWindow* window = ImGui::GetCurrentWindow();
    bool here = visible && context->NavWindow != nullptr && context->NavWindow->RootWindow == window;
    host->focused = here;
    host->left_edge = here && context->NavMoveScoringItems && context->NavMoveDir == ImGuiDir_Left &&
                      (context->NavMoveFlags & ImGuiNavMoveFlags_IsTabbing) == 0 && context->NavMoveResultLocal.ID == 0 &&
                      context->NavMoveResultLocalVisible.ID == 0 && context->NavMoveResultOther.ID == 0 &&
                      context->OpenPopupStack.Size == 0;
    retro_ui_internal_help_hosted(host->help_name, sizeof(host->help_name), host->help_text, sizeof(host->help_text),
                                  &host->help_why);
}

bool retro_ui_window_begin(const RetroUiWindow* window, int32_t scale, bool* closed)
{
    float rail_before = 0.0f;   // the rail it had last frame (retro_ui_rail_begin)
    if (closed != nullptr)
    {
        *closed = false;
    }
    const ImGuiIO& io = ImGui::GetIO();
    char title[300] = {};
    retro_ui_internal_label_with_id(title, sizeof(title), window->title != nullptr ? window->title : "", window->id);
    // The help bar's two lines on top of a fixed height (a window the user
    // resizes keeps its own: the bar takes them from its contents).
    float block = static_cast<float>(scale);
    float help_height = retro_ui_internal_help_height(title, block);
    // Its help bar ends above the button guide's line (retro_ui_help_floor).
    float floor = retro_ui_help_floor(block);
    float height = window->height;
    if (height > 0.0f && !window->resizable)
    {
        height += help_height;
        height = height < floor ? height : floor;
    }
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings;
    if (window->width > 0.0f || window->height > 0.0f)
    {
        ImGui::SetNextWindowSize(ImVec2(window->width, height),
                                 window->resizable ? ImGuiCond_FirstUseEver : ImGuiCond_Always);
    }
    // A side left at 0 follows the contents every frame (the other one, when
    // given, stays as set: ImGui leaves a side set by SetNextWindowSize).
    bool sized = window->width > 0.0f && window->height > 0.0f;
    if ((window->width <= 0.0f && window->height <= 0.0f) || (!sized && !window->resizable))
    {
        flags |= ImGuiWindowFlags_AlwaysAutoResize;
    }
    if (!window->resizable)
    {
        flags |= ImGuiWindowFlags_NoResize;
    }
    if (!window->scrolls)
    {
        flags |= ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
    }
    if (retro_ui_page_mode())
    {
        flags |= ImGuiWindowFlags_NoScrollbar;   // a finger drags it (drag_scroll_area)
    }
    if (window->centered)
    {
        ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_Always,
                                ImVec2(0.5f, 0.5f));
        flags |= ImGuiWindowFlags_NoMove;
    }
    else if (window->centered_on_open)
    {
        ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_Appearing,
                                ImVec2(0.5f, 0.5f));
    }
    else
    {
        ImGui::SetNextWindowPos(ImVec2(window->x, window->y), ImGuiCond_FirstUseEver);
    }
    // Page mode: the whole screen, whatever size the window asked for; its
    // title bar as tall as piccoletto's header (PAGE_HEADER retro pixels).
    // Inside a side panel (RetroUiHost): a page without its header, rail, help bar or backdrop.
    bool hosted = window->host != nullptr && window->host->on;
    bool strip = window->strip && retro_ui_page_mode() && !window->full_screen && !hosted;
    bool page = ((retro_ui_page_mode() && !strip) || window->full_screen) && !hosted;
    if (strip)
    {
        // Along the bottom (over the help bar's room only), edge to edge; its height follows its contents.
        ImGui::SetNextWindowPos(ImVec2(0.0f, floor), ImGuiCond_Always, ImVec2(0.0f, 1.0f));
        ImGui::SetNextWindowSize(ImVec2(io.DisplaySize.x, 0.0f), ImGuiCond_Always);
        flags |= ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize;
    }
    bool modal = page && (window->modal || window->full_screen);
    retro_ui_internal_modal_page(modal);
    if (modal)
    {
        // (Beside what it leaves free, nothing shows through it.)
        bool beside = window->page_left > 0.0f || window->page_top > 0.0f;
        uint32_t dark = retro_ui_internal_modal_dark() | (beside ? 0xFF000000u : 0u);
        ImGui::PushStyleColor(ImGuiCol_WindowBg, retro_ui_color_vec4(dark));
        push_dark_title(dark);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(MODAL_PADDING * block, MODAL_PADDING * block));
    }
    float header_padding = 0.0f;
    if (page)
    {
        // A page narrower than the screen hugs its right edge, like the side panel.
        float page_width = window->page_width > 0.0f ? window->page_width : io.DisplaySize.x - window->page_left;
        float page_x = window->page_width > 0.0f ? io.DisplaySize.x - page_width : window->page_left;
        ImGui::SetNextWindowPos(ImVec2(page_x, window->page_top), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(page_width, floor - window->page_top), ImGuiCond_Always);
        flags &= ~ImGuiWindowFlags_AlwaysAutoResize;
        flags |= ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize;
        float header = PAGE_HEADER;
        if (window->page_width > 0.0f && !window->modal && !window->full_screen)
        {
            // A panel's level: its header as tall as the side panel's, the
            // list under it where the side panel's starts (one frame for every
            // level, Andrés 2026-12-21).
            TouchUi ui;
            ui.font = ImGui::GetFont();
            ui.scale = scale;
            header = side_panel_top(&ui);
        }
        header_padding = (header * static_cast<float>(scale) - ImGui::GetFontSize()) * 0.5f;
        header_padding = header_padding > 0.0f ? header_padding : 0.0f;
        // (ImGui sizes the title bar from FramePadding when the window begins.)
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, header_padding));
    }
    if (!strip && !page && !hosted && help_height > 0.0f)
    {
        // Anywhere else, a window with a help bar that would reach the guide's
        // line goes up (by last frame's size; a centered one from the middle).
        const ImGuiWindow* last = ImGui::FindWindowByName(title);
        if (last != nullptr && last->WasActive)
        {
            float x = window->centered ? std::floor((io.DisplaySize.x - last->Size.x) * 0.5f) : last->Pos.x;
            float y = window->centered ? std::floor((io.DisplaySize.y - last->Size.y) * 0.5f) : last->Pos.y;
            float top = retro_ui_keep_above(y, last->Size.y, floor);
            if (top != y)
            {
                ImGui::SetNextWindowPos(ImVec2(x, top), ImGuiCond_Always);
            }
        }
    }
    if (hosted)
    {
        // The list's place: the panel draws everything around it, and its
        // background shows through (the window has none).
        const RetroUiHost* host = window->host;
        ImGui::SetNextWindowPos(ImVec2(host->x, host->y), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(host->width, host->height), ImGuiCond_Always);
        flags &= ~ImGuiWindowFlags_AlwaysAutoResize;
        flags |= ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoTitleBar |
                 ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar;
        if (host->take_focus)
        {
            ImGui::SetNextWindowFocus();   // (ImGui gives it back its last focused row)
        }
    }
    if (window->focus)
    {
        ImGui::SetNextWindowFocus();
    }
    bool backdrop = strip || (page && !modal && window->page_backdrop);
    // A panel's level: its own (a page as wide as the panel), or drawn inside the panel.
    bool panel = hosted || (page && !modal && window->page_width > 0.0f);
    retro_ui_internal_panel_page(panel && !hosted);
    g_closed_all = panel && g_closed_all_next;
    g_closed_all_next = false;
    if (backdrop)
    {
        // Every widget's backdrop over the game (PORT MANAGER's): the game shows
        // through; a panel's level, the sidebar's, opaque (retro_ui_panel_backdrop).
        uint32_t back = panel ? retro_ui_panel_backdrop() : retro_ui_widget_backdrop();
        ImGui::PushStyleColor(ImGuiCol_WindowBg, retro_ui_color_vec4(back));
    }
    if (page && !modal)
    {
        // The page's header draws its title (draw_page_header): ImGui's own
        // would show under it, twice where the header has no background (a panel's).
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    }
    bool visible = ImGui::Begin(title, nullptr, flags);
    if (page && !modal)
    {
        ImGui::PopStyleColor();
    }
    retro_ui_internal_keep_window_scale(scale);   // its scroll bar and text shadows at its own size
    if (backdrop)
    {
        ImGui::PopStyleColor();
    }
    if (modal)
    {
        ImGui::PopStyleVar();
        ImGui::PopStyleColor(1 + DARK_TITLE_COLORS);
    }
    if (page)
    {
        ImGui::PopStyleVar();
    }
    if (visible)
    {
        retro_ui_begin_window(scale);
        if (hosted)
        {
            // No header: the panel's (its ◀ and × are the panel's to report).
        }
        else if (panel && window->closable)
        {
            bool back = false;
            bool close_all = false;
            retro_ui_internal_panel_header(&back, &close_all);
            if (back && closed != nullptr)
            {
                *closed = true;
            }
            g_closed_all = g_closed_all || close_all;
        }
        else if (window->closable && retro_ui_close_button() && closed != nullptr)
        {
            *closed = true;
        }
        if (window->focus_on_open && ImGui::IsWindowAppearing())
        {
            ImGui::SetWindowFocus();
        }
        if (ImGui::IsWindowAppearing())
        {
            retro_ui_internal_forget_picked_card();   // a page that opens has no card picked
        }
        rail_before = ImGui::GetCurrentWindow()->StateStorage.GetFloat(ImHashStr("retro_ui_rail"), 0.0f);
        ImGui::GetCurrentWindow()->StateStorage.SetFloat(ImHashStr("retro_ui_rail"), 0.0f);   // (its rail sets it)
        ImGui::GetCurrentWindow()->StateStorage.SetBool(ImHashStr("retro_ui_panel"), panel);   // (a choice's page's header)
        ImGui::GetCurrentWindow()->StateStorage.SetBool(ImHashStr("retro_ui_page"), (page && !modal) || hosted);
        // Inside a panel, a choice's page covers the panel's header and starts right of its strip.
        float host_header = hosted ? window->host->header : 0.0f;
        ImGui::GetCurrentWindow()->StateStorage.SetFloat(ImHashStr("retro_ui_host_header"), host_header);
        if (hosted)
        {
            ImGui::GetCurrentWindow()->StateStorage.SetFloat(ImHashStr("retro_ui_host_left"), window->host->panel_x);
            ImGui::GetCurrentWindow()->StateStorage.SetFloat(ImHashStr("retro_ui_rail"), window->host->x - window->host->panel_x);
        }
        window_focus_begin();
    }
    retro_ui_internal_modal_page(false);
    retro_ui_internal_panel_page(false);
    retro_ui_internal_set_label(nullptr);
    // A panel's page: its help bar is in the list's column, right of the rail (as last frame's).
    // Inside a panel: its help is collected for the panel's bar, none drawn here.
    float panel_width = panel && !hosted ? ImGui::GetWindowSize().x - rail_before : 0.0f;
    retro_ui_internal_help_begin(title, block, visible, window->no_help_bar, panel_width, hosted);
    bool drags = visible && (page || hosted) && !modal && window->scrolls;
    if (g_window_depth < WINDOW_DEPTH_MAX)
    {
        g_window_visible[g_window_depth] = visible;
        g_window_hidden[g_window_depth] = visible && (page || hosted) && !modal && hideable_begin();
        g_window_drags[g_window_depth] = drags;
        g_window_host[g_window_depth] = hosted ? window->host : nullptr;
    }
    if (drags)
    {
        follow_finger();
        g_finger_depth++;
        reserve_more_column();
    }
    g_window_depth++;
    return visible;
}

void retro_ui_window_end()
{
    g_window_depth--;
    bool tracked = g_window_depth >= 0 && g_window_depth < WINDOW_DEPTH_MAX;
    if (tracked && g_window_hidden[g_window_depth])
    {
        hideable_end();
    }
    if (tracked && g_window_drags[g_window_depth])
    {
        thin_bar_input();
        drag_scroll_area();
        g_finger_depth--;
        draw_more_arrows();
    }
    retro_ui_internal_help_end();
    if (tracked && g_window_host[g_window_depth] != nullptr)
    {
        hosted_end(g_window_host[g_window_depth], g_window_visible[g_window_depth]);
        g_window_host[g_window_depth] = nullptr;
    }
    if (tracked && g_window_visible[g_window_depth])
    {
        window_focus_end();
        retro_ui_end_window();
    }
    ImGui::End();
}

// --- A strip of glyph tabs (the rail's, the side panel's) ----------------------

constexpr int GLYPH_SIZE = 9;   // a glyph is 9 x 9 retro pixels

void retro_ui_glyph_tab_back(float x, float y, float width, float height, float block, bool open)
{
    if (!open)
    {
        return;
    }
    const RetroUiPalette* palette = retro_ui_palette();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(ImVec2(x, y), ImVec2(x + width, y + height), retro_ui_color_imgui(palette->panel_face));
    draw->AddRectFilled(ImVec2(x, y), ImVec2(x + 2.0f * block, y + height), retro_ui_color_imgui(palette->highlight));
}

void retro_ui_glyph_tab_glyph(float x, float y, float width, float height, float block, const char* const* glyph,
                              bool open, bool enabled)
{
    if (glyph == nullptr)
    {
        return;
    }
    const RetroUiPalette* palette = retro_ui_palette();
    uint32_t argb = !enabled ? palette->text_disabled : open ? palette->text_highlight : palette->text;
    ImU32 color = retro_ui_color_imgui(argb);
    ImDrawList* draw = ImGui::GetWindowDrawList();
    float size = static_cast<float>(GLYPH_SIZE) * block;
    float left = x + std::floor((width - size) * 0.5f / block) * block;
    float up = y + std::floor((height - size) * 0.5f / block) * block;
    for (int row = 0; row < GLYPH_SIZE; row++)
    {
        for (int column = 0; column < GLYPH_SIZE; column++)
        {
            if (glyph[row][column] == '#')
            {
                ImVec2 at(left + static_cast<float>(column) * block, up + static_cast<float>(row) * block);
                draw->AddRectFilled(at, ImVec2(at.x + block, at.y + block), color);
            }
        }
    }
}

float retro_ui_strip_foot_height(float tab_height, int count)
{
    if (count <= 0)
    {
        return 0.0f;
    }
    return RETRO_UI_STRIP_FOOT_LINE + RETRO_UI_STRIP_FOOT_PAD +
           static_cast<float>(count) * (tab_height + RETRO_UI_STRIP_TAB_GAP);
}

void retro_ui_strip_foot_line(float x, float y, float width, float block)
{
    ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(x, y), ImVec2(x + width, y + RETRO_UI_STRIP_FOOT_LINE * block),
                                              retro_ui_color_imgui(retro_ui_palette()->panel_dark));
}

void retro_ui_strip_divider(float x, float y, float width, float block)
{
    // Inset like the mockup's: a line between the groups, not a border.
    float inset = 4.0f * block;
    ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(x + inset, y),
                                              ImVec2(x + width - inset, y + RETRO_UI_STRIP_DIVIDER * block),
                                              retro_ui_color_imgui(retro_ui_palette()->panel_light));
}

static float g_rail_indent = 0.0f;

int retro_ui_rail_begin(const RetroUiRailTab* tabs, int count)
{
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    const RetroUiPalette* palette = retro_ui_palette();
    float block = std::floor(ImGui::GetFontSize() / PIXEL_FONT_IMGUI_UNIT);
    block = block > 1.0f ? block : 1.0f;
    float width = RETRO_UI_RAIL_WIDTH * block;
    float tab = RETRO_UI_RAIL_TAB * block;
    float gap = RETRO_UI_STRIP_TAB_GAP * block;
    // Down to the window's bottom: the help bar is in the list's column, right
    // of the rail (Andrés, 2026-12-21, as the side panel's strip).
    ImVec2 top(window->Pos.x, window->Pos.y + window->TitleBarHeight);
    ImVec2 bottom(window->Pos.x + width, window->Pos.y + window->Size.y);
    ImDrawList* draw = window->DrawList;
    // (Its own clip, not the contents': under a choice's page the strip stays.)
    window->StateStorage.SetFloat(ImHashStr("retro_ui_rail"), width);   // the choice's page starts right of it
    draw->PushClipRect(top, ImVec2(bottom.x, window->Pos.y + window->Size.y), false);   // over the contents' clip: it never scrolls
    draw->AddRectFilled(top, ImVec2(bottom.x, window->Pos.y + window->Size.y), retro_ui_color_imgui(palette->field_face));
    bool here = ImGui::IsWindowHovered(ImGuiHoveredFlags_RootAndChildWindows);
    int feet = 0;
    for (int i = 0; i < count; i++)
    {
        feet += tabs[i].foot ? 1 : 0;
    }
    float foot_top = bottom.y - retro_ui_strip_foot_height(RETRO_UI_RAIL_TAB, feet) * block;
    if (feet > 0)
    {
        retro_ui_strip_foot_line(top.x, foot_top, width, block);
    }
    int tapped = -1;
    float y = top.y + 4.0f * block;
    float foot_y = foot_top + (RETRO_UI_STRIP_FOOT_LINE + RETRO_UI_STRIP_FOOT_PAD) * block;
    for (int i = 0; i < count; i++)
    {
        float* at = tabs[i].foot ? &foot_y : &y;
        if (tabs[i].divider && !tabs[i].foot)
        {
            retro_ui_strip_divider(top.x, y, width, block);
            y += (RETRO_UI_STRIP_DIVIDER + RETRO_UI_STRIP_TAB_GAP) * block;
        }
        ImVec2 min(top.x, *at);
        ImVec2 max(top.x + width, *at + tab);
        retro_ui_glyph_tab_back(min.x, min.y, width, tab, block, tabs[i].open);
        if (here && tabs[i].enabled && ImGui::IsMouseHoveringRect(min, max, false) &&
            ImGui::IsMouseClicked(ImGuiMouseButton_Left))
        {
            tapped = i;
        }
        retro_ui_glyph_tab_glyph(min.x, min.y, width, tab, block, tabs[i].glyph, tabs[i].open, tabs[i].enabled);
        *at += tab + gap;
    }
    draw->PopClipRect();
    g_rail_indent = width;
    ImGui::Indent(width);
    return tapped;
}

float retro_ui_rail_room()
{
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    float block = std::floor(ImGui::GetFontSize() / PIXEL_FONT_IMGUI_UNIT);
    block = block > 1.0f ? block : 1.0f;
    return (window->Size.y - window->TitleBarHeight) / block - 4.0f;   // (the tabs start 4 under its top)
}

void retro_ui_rail_end()
{
    ImGui::Unindent(g_rail_indent);
    g_rail_indent = 0.0f;
}

bool retro_ui_window_appearing()
{
    return ImGui::IsWindowAppearing();
}

void retro_ui_window_rect(float* x, float* y, float* width, float* height)
{
    *x = ImGui::GetWindowPos().x;
    *y = ImGui::GetWindowPos().y;
    *width = ImGui::GetWindowSize().x;
    *height = ImGui::GetWindowSize().y;
}

bool retro_ui_window_focused()
{
    return ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);
}

void retro_ui_bring_window_to_front()
{
    ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());
}

void retro_ui_window_chrome(float* width, float* height)
{
    const ImGuiStyle& style = ImGui::GetStyle();
    *width = style.WindowPadding.x * 2.0f;
    *height = style.WindowPadding.y * 2.0f + ImGui::GetFrameHeight();   // the title bar: a frame's height
}

// --- Sections ---------------------------------------------------------------

bool retro_ui_section_header(const char* id, const char* label, bool open_at_first)
{
    char imgui_label[300] = {};
    retro_ui_internal_label_with_id(imgui_label, sizeof(imgui_label), label, id);
    return retro_ui_collapsing_header(imgui_label, open_at_first ? ImGuiTreeNodeFlags_DefaultOpen : 0);
}

bool retro_ui_section_header_open(const char* id, const char* label, bool open)
{
    ImGui::SetNextItemOpen(open, ImGuiCond_Always);
    return retro_ui_section_header(id, label, false);
}

// --- Tabs -------------------------------------------------------------------

// Tabs split the bar's full width equally (Andrés, testing round 1). ImGui
// lays a bar out on its first tab, before the others are submitted, so the
// count is the one the bar had on its last frame: the tabs submitted then
// (ImGui drops the others on that layout). A bar's first frame has no count
// and its tabs take their labels' width for that one frame. Bars nest (a
// tab with tabs of its own): one entry per open bar.
constexpr int32_t TAB_BAR_DEPTH_MAX = 8;
struct TabBarLayout
{
    float    width = 0.0f;   // the bar's width, at its begin
    uint32_t count = 0;      // its tabs last frame (0: unknown)
    uint32_t next = 0;       // the next tab's index this frame
};
static TabBarLayout g_tab_bars[TAB_BAR_DEPTH_MAX] = {};
static int32_t g_tab_bar_depth = 0;

bool retro_ui_begin_tabs(const char* id)
{
    float width = ImGui::GetContentRegionAvail().x;
    if (!ImGui::BeginTabBar(id))
    {
        return false;
    }
    if (g_tab_bar_depth < TAB_BAR_DEPTH_MAX)
    {
        TabBarLayout* layout = &g_tab_bars[g_tab_bar_depth];
        ImGuiTabBar* bar = ImGui::GetCurrentTabBar();
        layout->width = width;
        layout->count = 0;
        layout->next = 0;
        for (int i = 0; bar != nullptr && i < bar->Tabs.Size; i++)
        {
            if (bar->Tabs[i].LastFrameVisible >= bar->PrevFrameVisible && bar->PrevFrameVisible >= 0)
            {
                layout->count++;
            }
        }
    }
    g_tab_bar_depth++;
    return true;
}

void retro_ui_end_tabs()
{
    ImGui::EndTabBar();
    g_tab_bar_depth--;
}

bool retro_ui_begin_tab(const char* id, const char* label, bool select)
{
    char imgui_label[300] = {};
    retro_ui_internal_label_with_id(imgui_label, sizeof(imgui_label), label, id);
    if (g_tab_bar_depth > 0 && g_tab_bar_depth <= TAB_BAR_DEPTH_MAX)
    {
        TabBarLayout* layout = &g_tab_bars[g_tab_bar_depth - 1];
        uint32_t index = layout->next;
        layout->next++;
        if (layout->count > 0 && index < layout->count)
        {
            // Whole pixels; the last tab takes what rounding left, so the bar
            // ends exactly at its right edge.
            float this_width =
                retro_ui_internal_equal_column(layout->width, ImGui::GetStyle().ItemInnerSpacing.x, layout->count, index);
            ImGui::SetNextItemWidth(this_width > 1.0f ? this_width : 1.0f);
        }
    }
    if (!ImGui::BeginTabItem(imgui_label, nullptr, select ? ImGuiTabItemFlags_SetSelected : 0))
    {
        return false;
    }
    tab_focus(imgui_label);
    return true;
}

void retro_ui_end_tab()
{
    ImGui::EndTabItem();
}

// --- Scroll areas -----------------------------------------------------------

// retro_ui_end_scroll_area needs to know whether its begin showed the contents.
constexpr int32_t SCROLL_AREA_DEPTH_MAX = 8;
static bool g_scroll_area_visible[SCROLL_AREA_DEPTH_MAX] = {};
static bool g_scroll_area_drags[SCROLL_AREA_DEPTH_MAX] = {};   // a finger (or on a page, the mouse) drags it
static int32_t g_scroll_area_depth = 0;

// Both push the child's background color (ARGB; 0: none); retro_ui_end_scroll_area pops it.
// On a page (a phone, a console, a TV) no scroll area has a bar: as on any
// phone, a finger or the mouse drags it (Andrés, 2026-12-20).
static bool begin_scroll_area(const char* id, float width, float height, uint32_t background, bool finger, int child_flags)
{
    bool drags = finger || retro_ui_page_mode();
    if (drags)
    {
        follow_finger();
        g_finger_depth++;
    }
    ImGui::PushStyleColor(ImGuiCol_ChildBg, retro_ui_color_vec4(background));
    bool waiting = focus_waiting();
    // NavFlattened, the one rule for the d-pad and the arrows: a scroll area is
    // part of its window's navigation, as a list is (retro_ui_begin_list). Up
    // from its first row reaches what is above it (a header, the SCOPE row,
    // tabs), down from there comes back in, and the same past its last row.
    // Without it ImGui keeps the focus on its side of the edge: SETTINGS on the
    // X1 went down into a page and never back up.
    bool visible = ImGui::BeginChild(id, ImVec2(width, height), ImGuiChildFlags_NavFlattened | child_flags,
                                     retro_ui_page_mode() ? ImGuiWindowFlags_NoScrollbar : 0);
    if (waiting && visible)
    {
        ask_focus();
    }
    if (visible)
    {
        // A child has its own draw list: the pixel font needs nearest sampling here too.
        retro_ui_internal_text_sampler(ImGui::GetWindowDrawList());
        if (drags && retro_ui_page_mode())
        {
            reserve_more_column();   // its thin bar (draw_more_arrows at its end)
        }
    }
    if (g_scroll_area_depth < SCROLL_AREA_DEPTH_MAX)
    {
        g_scroll_area_visible[g_scroll_area_depth] = visible;
        g_scroll_area_drags[g_scroll_area_depth] = drags;
    }
    g_scroll_area_depth++;
    return visible;
}

bool retro_ui_begin_scroll_area(const char* id, float width, float height)
{
    return begin_scroll_area(id, width, height, 0x00000000u, false, 0);
}

// A list box on a page: a scroll area that keeps a list's padding, so it
// drags with a finger or the mouse and has no scroll bar, as every list there.
bool retro_ui_internal_begin_page_list(const char* id, float width, float height)
{
    return begin_scroll_area(id, width, height, 0x00000000u, false, ImGuiChildFlags_AlwaysUseWindowPadding);
}

bool retro_ui_begin_scroll_field(const char* id, float width, float height)
{
    return begin_scroll_area(id, width, height, retro_ui_palette()->field_face, false, 0);
}

// --- A finger's drag (retro_ui_begin_finger_area) ---

constexpr float FINGER_START = 3.0f;   // retro pixels it goes before it's a drag
static TouchDrag g_finger_drag;
static bool      g_finger_sideways = false;   // it went sideways first: it's a slider's
static bool      g_finger_up_down = false;    // ... up or down: it scrolls
static bool      g_finger_row = false;        // the area is a row (retro_ui_begin_finger_row): sideways scrolls it

static void follow_finger()
{
    const ImGuiIO& io = ImGui::GetIO();
    if (ImGui::IsMouseClicked(0) || !io.MouseDown[0])
    {
        g_finger_sideways = false;
        g_finger_up_down = false;
        return;
    }
    float start = FINGER_START * std::floor(ImGui::GetFontSize() / PIXEL_FONT_IMGUI_UNIT);
    ImVec2 moved = ImGui::GetMouseDragDelta(0, 0.0f);
    if (!g_finger_sideways && !g_finger_up_down && (std::fabs(moved.x) >= start || std::fabs(moved.y) >= start))
    {
        g_finger_sideways = std::fabs(moved.x) > std::fabs(moved.y);
        g_finger_up_down = !g_finger_sideways;
    }
}

bool retro_ui_internal_finger_waits()
{
    // On a page the mouse drags a list as a finger does, so it waits too, but
    // only while its button is down: an arrow or the d-pad never waits.
    const ImGuiIO& io = ImGui::GetIO();
    bool finger = io.MouseSource == ImGuiMouseSource_TouchScreen;
    bool mouse_drag = retro_ui_page_mode() && io.MouseDown[0];
    if (!finger && !mouse_drag)
    {
        return false;
    }
    return (g_finger_depth > 0 && !g_finger_sideways) || (g_finger_row && !g_finger_up_down);
}

static bool g_finger_takes_focus = false;

void retro_ui_focus_finger_area_first()
{
    g_finger_takes_focus = true;
}

// The focus on the first item of the area being drawn (a field that gets it isn't typed in).
static void take_area_focus()
{
    g_finger_takes_focus = false;
    ImGui::SetKeyboardFocusHere();
    ImGui::GetCurrentContext()->NavMoveFlags &= ~ImGuiNavMoveFlags_Activate;
}

bool retro_ui_begin_finger_area(const char* id, float width, float height)
{
    bool visible = begin_scroll_area(id, width, height, 0x00000000u, true, 0);
    if (visible && g_finger_takes_focus)
    {
        take_area_focus();
    }
    return visible;
}

void retro_ui_end_finger_area()
{
    retro_ui_end_scroll_area();
}

// A drag in the list being ended (a scroll area, or a page window's own): its
// scroll follows the finger. Its drag is kept in its window's storage; an
// inner list that scrolled with the finger this frame keeps it from the outer one.
static void drag_scroll_area()
{
    const ImGuiIO& io = ImGui::GetIO();
    if (io.MouseSource != ImGuiMouseSource_TouchScreen && !retro_ui_page_mode())
    {
        return;
    }
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    ImGuiStorage* storage = &window->StateStorage;
    ImGuiID armed_key = ImHashStr("retro_ui_drag_armed");
    ImGuiID dragging_key = ImHashStr("retro_ui_drag_dragging");
    ImGuiID moved_key = ImHashStr("retro_ui_drag_moved");
    TouchDrag drag;
    drag.armed = storage->GetBool(armed_key, false);
    drag.dragging = storage->GetBool(dragging_key, false);
    drag.moved = storage->GetFloat(moved_key, 0.0f);
    // The list's own part: a page window's, under its header and above its help bar.
    ImRect inner = window->InnerRect;
    bool taken = g_drag_taken_frame == ImGui::GetFrameCount();
    TouchDragInput input;
    input.pressed = ImGui::IsMouseClicked(0);
    input.down = io.MouseDown[0] && !g_finger_sideways && !taken;
    input.inside = ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows | ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) &&
                   ImGui::IsMouseHoveringRect(inner.Min, inner.Max, false);
    input.delta_y = g_finger_up_down ? io.MouseDelta.y : 0.0f;
    float scroll = ImGui::GetScrollY();
    float before = scroll;
    float most = ImGui::GetScrollMaxY();
    if (touch_drag_step(&drag, &input, inner.GetHeight(), inner.GetHeight() + most, &scroll))
    {
        ImGui::ClearActiveID();   // what was pressed lets go
    }
    if (drag.dragging && most > 0.0f)
    {
        g_drag_taken_frame = ImGui::GetFrameCount();
    }
    if (scroll != before)
    {
        ImGui::SetScrollY(scroll);
    }
    storage->SetBool(armed_key, drag.armed);
    storage->SetBool(dragging_key, drag.dragging);
    storage->SetFloat(moved_key, drag.moved);
}

// A row: the same drag, sideways (follow_finger's "sideways" is its scroll here).
bool retro_ui_begin_finger_row(const char* id, float width, float height)
{
    follow_finger();
    g_finger_row = true;
    ImGui::PushStyleColor(ImGuiCol_ChildBg, retro_ui_color_vec4(0x00000000u));
    bool visible = ImGui::BeginChild(id, ImVec2(width, height), ImGuiChildFlags_NavFlattened,
                                     ImGuiWindowFlags_HorizontalScrollbar | ImGuiWindowFlags_NoScrollbar);
    if (visible)
    {
        retro_ui_internal_text_sampler(ImGui::GetWindowDrawList());
    }
    return visible;
}

void retro_ui_end_finger_row()
{
    const ImGuiIO& io = ImGui::GetIO();
    if (io.MouseSource == ImGuiMouseSource_TouchScreen || retro_ui_page_mode())
    {
        ImVec2 at = ImGui::GetWindowPos();
        ImVec2 size = ImGui::GetWindowSize();
        TouchDragInput input;
        input.pressed = ImGui::IsMouseClicked(0);
        input.down = io.MouseDown[0] && !g_finger_up_down;
        input.inside = ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows | ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) &&
                       ImGui::IsMouseHoveringRect(at, ImVec2(at.x + size.x, at.y + size.y), false);
        input.delta_y = g_finger_sideways ? io.MouseDelta.x : 0.0f;
        float scroll = ImGui::GetScrollX();
        float before = scroll;
        if (touch_drag_step(&g_finger_drag, &input, size.x, size.x + ImGui::GetScrollMaxX(), &scroll))
        {
            ImGui::ClearActiveID();   // what was pressed lets go
        }
        if (scroll != before)
        {
            ImGui::SetScrollX(scroll);
        }
    }
    g_finger_row = false;
    ImGui::GetWindowDrawList()->AddCallback(ImGui::GetPlatformIO().DrawCallback_SetSamplerLinear, nullptr);
    ImGui::EndChild();
    ImGui::PopStyleColor();
}

void retro_ui_end_scroll_area()
{
    g_scroll_area_depth--;
    bool tracked = g_scroll_area_depth >= 0 && g_scroll_area_depth < SCROLL_AREA_DEPTH_MAX;
    if (tracked && g_scroll_area_drags[g_scroll_area_depth])
    {
        if (retro_ui_page_mode())
        {
            thin_bar_input();
        }
        drag_scroll_area();
        g_finger_depth--;
        if (retro_ui_page_mode())
        {
            draw_more_arrows();
        }
    }
    if (tracked && g_scroll_area_visible[g_scroll_area_depth])
    {
        ImGui::GetWindowDrawList()->AddCallback(ImGui::GetPlatformIO().DrawCallback_SetSamplerLinear, nullptr);
    }
    bool waiting = focus_waiting();
    ImGui::EndChild();
    ImGui::PopStyleColor();
    if (waiting)
    {
        ask_focus();   // nothing to focus in it: the next entry after it
    }
}

void retro_ui_focus_next()
{
    ask_focus();
    g_focus_asked = false;   // not a window's first focus: retro_ui_focus_past_here leaves it
}

void retro_ui_focus_past_here()
{
    // Asked this frame and taken by something above: asked again, for the
    // next entry (the ask starts over from here).
    if (g_focus_asked && ImGui::GetCurrentContext()->NavMoveResultLocal.ID != 0)
    {
        ask_focus();
    }
}

// --- Modals and questions ---------------------------------------------------

bool retro_ui_begin_modal(const RetroUiModal* modal, bool open)
{
    char title[300] = {};
    retro_ui_internal_label_with_id(title, sizeof(title), modal->title != nullptr ? modal->title : "", modal->id);
    if (open && !ImGui::IsPopupOpen(title))
    {
        ImGui::OpenPopup(title);
    }
    const ImGuiIO& io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f), ImGuiCond_Appearing,
                            ImVec2(0.5f, 0.5f));
    if (retro_ui_page_mode())
    {
        bool closed = false;
        bool shown = retro_ui_internal_begin_page_popup(title, false, &closed);
        return shown;   // (no X: every one of them has an answer that leaves it)
    }
    ImGui::SetNextWindowSize(ImVec2(modal->width, modal->height), ImGuiCond_Appearing);
    return ImGui::BeginPopupModal(title, nullptr, ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove);
}

// --- A page's modals --------------------------------------------------------

// A popup over the whole screen, dark, with the page's header: BeginPopupModal's
// rules (EndPopup when true). *closed: its X was pressed (only with `closable`).
bool retro_ui_internal_begin_page_popup(const char* title, bool closable, bool* closed)
{
    const ImGuiIO& io = ImGui::GetIO();
    float block = std::floor(ImGui::GetFontSize() / PIXEL_FONT_IMGUI_UNIT);
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(io.DisplaySize.x, retro_ui_help_floor(block)), ImGuiCond_Always);
    float padding = std::floor((PAGE_HEADER * block - ImGui::GetFontSize()) * 0.5f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, padding > 0.0f ? padding : 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(MODAL_PADDING * block, MODAL_PADDING * block));
    push_dark_title(retro_ui_internal_modal_dark());
    ImGui::PushStyleColor(ImGuiCol_PopupBg, retro_ui_color_vec4(retro_ui_internal_modal_dark()));
    ImGui::PushStyleColor(ImGuiCol_ModalWindowDimBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    bool shown = ImGui::BeginPopupModal(title, nullptr, ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove |
                                                            ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);
    ImGui::PopStyleColor(2 + DARK_TITLE_COLORS);
    ImGui::PopStyleVar(2);
    if (!shown)
    {
        return false;
    }
    retro_ui_internal_text_sampler(ImGui::GetWindowDrawList());
    if (closable)
    {
        *closed = retro_ui_internal_modal_header();
    }
    else
    {
        retro_ui_internal_modal_header_plain();
    }
    return true;
}

// --- A choice's page ----------------------------------------------------------

constexpr float CHOICE_GAP = 4.0f;   // retro pixels between its rows (SIDE_PANEL_GAP)

// A choice's page over the page that holds it (retro_ui_begin_choice on a
// page): a modal, so no tap reaches what is under it, as big as that page
// above its help bar, with no background of its own while the page's
// contents are dropped under it (choice_page_over). Its header covers the
// page's: ◀ (*back) and the choice's name, and × on a panel's level (the
// whole level closes, on the page's next frame). The list starts right of
// the page's strip, under a dim name, and scrolls with a finger.
bool retro_ui_internal_begin_choice_page(const char* title, const char* name, bool* back)
{
    *back = false;
    ImGuiWindow* owner = ImGui::GetCurrentWindow()->RootWindow;
    // A page window (not a modal's popup): its contents go under the choice's page.
    bool page = owner->StateStorage.GetBool(ImHashStr("retro_ui_page"), false);
    float block = std::floor(ImGui::GetFontSize() / PIXEL_FONT_IMGUI_UNIT);
    block = block > 1.0f ? block : 1.0f;
    // Down to where the page's contents end: its help bar stays seen.
    float bottom = owner->InnerRect.Max.y;
    ImVec2 position = owner->Pos;
    ImVec2 size(owner->Size.x, bottom - owner->Pos.y);
    float header_height = owner->TitleBarHeight;
    float host_header = page ? owner->StateStorage.GetFloat(ImHashStr("retro_ui_host_header"), 0.0f) : 0.0f;
    if (host_header > 0.0f)
    {
        // A page inside a side panel: over the panel's header, from its left
        // edge (its strip showing through, as a page's own rail does).
        float left = owner->StateStorage.GetFloat(ImHashStr("retro_ui_host_left"), owner->Pos.x);
        position = ImVec2(left, owner->Pos.y - host_header);
        size = ImVec2(owner->Pos.x + owner->Size.x - left, bottom - position.y);
        header_height = host_header;
    }
    ImGui::SetNextWindowPos(position, ImGuiCond_Always);
    ImGui::SetNextWindowSize(size, ImGuiCond_Always);
    // The header as tall as the page's (its title bar's height comes from FramePadding).
    float padding = std::floor((header_height - ImGui::GetFontSize()) * 0.5f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, padding > 0.0f ? padding : 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, owner->WindowPadding);
    // The header's background is the page's (a panel's is the bar's color),
    // over the page's title; ImGui's own title text hidden (ours is drawn).
    bool panel = page && owner->StateStorage.GetBool(ImHashStr("retro_ui_panel"), false);
    uint32_t header = panel ? retro_ui_palette()->bar_face : page ? retro_ui_palette()->background : retro_ui_internal_modal_dark();
    push_dark_title(header | 0xFF000000u);
    ImGui::PushStyleColor(ImGuiCol_PopupBg, retro_ui_color_vec4(page ? 0x00000000u : retro_ui_internal_modal_dark()));
    ImGui::PushStyleColor(ImGuiCol_ModalWindowDimBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    bool shown = ImGui::BeginPopupModal(title, nullptr, ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove |
                                                            ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse |
                                                            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleColor(2 + DARK_TITLE_COLORS);
    ImGui::PopStyleVar(2);
    if (!shown)
    {
        return false;
    }
    if (page)
    {
        g_choice_owner = owner->ID;
        g_choice_frame = ImGui::GetFrameCount();
    }
    retro_ui_internal_text_sampler(ImGui::GetWindowDrawList());
    bool close_all = false;
    retro_ui_internal_choice_header(panel, back, &close_all);
    if (close_all)
    {
        *back = true;
        g_closed_all_next = true;
    }
    float rail = page ? owner->StateStorage.GetFloat(ImHashStr("retro_ui_rail"), 0.0f) : 0.0f;
    ImGui::Indent(rail);
    ImGui::GetCurrentWindow()->StateStorage.SetFloat(ImHashStr("retro_ui_choice_rail"), rail);   // (its end unindents)
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(ImGui::GetStyle().ItemSpacing.x, CHOICE_GAP * block));
    retro_ui_dim_text(name, nullptr);
    begin_scroll_area("##choice_list", 0.0f, 0.0f, 0x00000000u, true, 0);
    return true;
}

void retro_ui_internal_end_choice_page()
{
    // A gap under the last row: the keys' focus around it (half the gap) is seen whole.
    ImGui::Dummy(ImVec2(0.0f, 0.0f));
    retro_ui_end_scroll_area();
    float rail = ImGui::GetCurrentWindow()->StateStorage.GetFloat(ImHashStr("retro_ui_choice_rail"), 0.0f);
    ImGui::PopStyleVar();
    ImGui::Unindent(rail);
    ImGui::EndPopup();
}

// Upright: one under the other, two in a row when there are more than two.
static uint32_t upright_rows(uint32_t count)
{
    return count > 2 ? (count + 1) / 2 : count;
}

float retro_ui_modal_buttons_height(uint32_t count)
{
    float block = std::floor(ImGui::GetFontSize() / PIXEL_FONT_IMGUI_UNIT);
    float rows = retro_ui_page_upright() ? static_cast<float>(upright_rows(count)) : 1.0f;
    return rows * RETRO_UI_MODAL_BUTTON * block + (rows - 1.0f) * ImGui::GetStyle().ItemSpacing.y;
}

int32_t retro_ui_modal_buttons(const RetroUiModalButton* buttons, uint32_t count)
{
    float block = std::floor(ImGui::GetFontSize() / PIXEL_FONT_IMGUI_UNIT);
    float height = RETRO_UI_MODAL_BUTTON * block;
    bool upright = retro_ui_page_upright();
    float width = ImGui::GetContentRegionAvail().x;
    // Low on the screen (under a longer text, where that ends).
    float left = ImGui::GetContentRegionAvail().y - retro_ui_modal_buttons_height(count);
    if (left > 0.0f)
    {
        ImGui::SetCursorPosY(std::floor(ImGui::GetCursorPosY() + left));
    }
    int32_t pressed = -1;
    for (uint32_t i = 0; i < count; i++)
    {
        float this_width = width;
        if (upright && count > 2)
        {
            bool alone = i + 1 == count && i % 2 == 0;
            this_width = alone ? width : retro_ui_internal_equal_column(width, retro_ui_item_spacing(), 2, i % 2);
            if (i % 2 == 1)
            {
                ImGui::SameLine();
            }
        }
        else if (!upright)
        {
            this_width = retro_ui_internal_equal_column(width, retro_ui_item_spacing(), count > 1 ? count : 2, i);
            if (count == 1)
            {
                ImGui::SetCursorPosX(std::floor(ImGui::GetCursorPosX() + (width - this_width) * 0.5f));
            }
            else if (i > 0)
            {
                ImGui::SameLine();
            }
        }
        char label[300] = {};
        retro_ui_internal_label_with_id(label, sizeof(label), buttons[i].label, buttons[i].id);
        retro_ui_begin_disabled(!buttons[i].enabled);
        bool hit = !buttons[i].enabled ? retro_ui_grey_button_sized(label, this_width, height)
                   : buttons[i].primary ? retro_ui_primary_button_sized(label, this_width, height)
                                      : retro_ui_button_sized(label, this_width, height);
        if (hit)
        {
            pressed = static_cast<int32_t>(i);
        }
        if (buttons[i].help != nullptr && !retro_ui_internal_help_item(buttons[i].label, buttons[i].help))
        {
            retro_ui_disabled_item_tooltip(buttons[i].help);
        }
        retro_ui_end_disabled();
    }
    return pressed;
}

void retro_ui_close_modal()
{
    ImGui::CloseCurrentPopup();
}

void retro_ui_end_modal()
{
    ImGui::EndPopup();
}

bool retro_ui_modal_escape_pressed()
{
    // A popup above this one: deeper in ImGui's open popups than the popups
    // being drawn (the modal's level). Kept in the modal's own storage for
    // the next frame.
    ImGuiContext* context = ImGui::GetCurrentContext();
    bool above_now = context->OpenPopupStack.Size > context->BeginPopupStack.Size;
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    static const ImGuiID key = ImHashStr("retro_ui_popup_above");
    bool above_before = window->StateStorage.GetBool(key, false);
    window->StateStorage.SetBool(key, above_now);
    return ImGui::IsKeyPressed(ImGuiKey_Escape, true) && !above_now && !above_before;
}

RetroUiAnswer retro_ui_question(const RetroUiQuestion* question, bool asking)
{
    RetroUiModal modal = {};
    modal.id = question->id;
    modal.title = question->title;
    modal.width = question->width;
    RetroUiAnswer answer = RetroUiAnswer::none;
    if (retro_ui_begin_modal(&modal, asking))
    {
        ImGui::PushTextWrapPos(0.0f);
        ImGui::TextUnformatted(question->text);
        ImGui::PopTextWrapPos();
        ImGui::Spacing();
        if (ImGui::IsKeyPressed(ImGuiKey_Escape))   // (B on a gamepad sends Escape while a popup is up)
        {
            answer = RetroUiAnswer::no;
        }
        if (retro_ui_page_mode())
        {
            RetroUiModalButton buttons[2] = {};
            buttons[0].id = "yes";
            buttons[0].label = question->yes;
            buttons[1].id = "no";
            buttons[1].label = question->no;
            int32_t pressed = retro_ui_modal_buttons(buttons, 2);
            answer = pressed == 0 ? RetroUiAnswer::yes : pressed == 1 ? RetroUiAnswer::no : answer;
        }
        else if (retro_ui_button(question->yes))
        {
            answer = RetroUiAnswer::yes;
        }
        if (!retro_ui_page_mode())
        {
            ImGui::SameLine();
        }
        if (!retro_ui_page_mode() && retro_ui_button(question->no))
        {
            answer = RetroUiAnswer::no;
        }
        if (question->no_first && ImGui::IsWindowAppearing())
        {
            ImGui::SetItemDefaultFocus();
            ImGui::SetNavCursorVisible(true);
        }
        if (answer != RetroUiAnswer::none)
        {
            retro_ui_close_modal();
        }
        retro_ui_end_modal();
    }
    return answer;
}

// --- Keys a window reacts to ------------------------------------------------

static ImGuiKey imgui_key(RetroUiKey key)
{
    // Digits and letters are in order in both enums.
    int32_t index = static_cast<int32_t>(key);
    int32_t digit_0 = static_cast<int32_t>(RetroUiKey::digit_0);
    int32_t letter_a = static_cast<int32_t>(RetroUiKey::a);
    if (index >= letter_a && index <= static_cast<int32_t>(RetroUiKey::z))
    {
        return static_cast<ImGuiKey>(static_cast<int32_t>(ImGuiKey_A) + index - letter_a);
    }
    if (index >= digit_0 && index <= static_cast<int32_t>(RetroUiKey::digit_9))
    {
        return static_cast<ImGuiKey>(static_cast<int32_t>(ImGuiKey_0) + index - digit_0);
    }
    switch (key)
    {
    case RetroUiKey::escape:
        return ImGuiKey_Escape;
    case RetroUiKey::enter:
        return ImGuiKey_Enter;
    case RetroUiKey::space:
        return ImGuiKey_Space;
    case RetroUiKey::tab:
        return ImGuiKey_Tab;
    case RetroUiKey::backspace:
        return ImGuiKey_Backspace;
    case RetroUiKey::f2:
        return ImGuiKey_F2;
    case RetroUiKey::delete_key:
        return ImGuiKey_Delete;
    default:
        break;
    }
    return ImGuiKey_None;
}

bool retro_ui_key_down(RetroUiKey key)
{
    ImGuiKey imgui = imgui_key(key);
    return imgui != ImGuiKey_None && ImGui::IsKeyDown(imgui);
}

bool retro_ui_key_pressed(RetroUiKey key, bool repeat)
{
    ImGuiKey imgui = imgui_key(key);
    return imgui != ImGuiKey_None && ImGui::IsKeyPressed(imgui, repeat);
}

bool retro_ui_ctrl_held()
{
    // ImGui swaps Cmd and Ctrl on macOS (ConfigMacOSXBehaviors): KeyCtrl is the one held.
    return ImGui::GetIO().KeyCtrl;
}

bool retro_ui_shift_held()
{
    return ImGui::GetIO().KeyShift;
}
