// Windows, sections, tabs, scroll areas, modals and questions, and the keys a
// window reacts to. The other parts of the controls are listed in
// retro_ui_controls.h.

#include "retro_ui_controls.h"

#include <cmath>
#include <cstdio>

#include "imgui.h"
#include "imgui_internal.h"   // BringWindowToDisplayFront

#include "retro_ui.h"
#include "retro_ui_internal.h"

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

static void window_focus_begin()
{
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

// --- Windows ----------------------------------------------------------------

// retro_ui_window_end needs to know whether retro_ui_begin_window ran.
constexpr int32_t WINDOW_DEPTH_MAX = 8;
static bool g_window_visible[WINDOW_DEPTH_MAX] = {};
static int32_t g_window_depth = 0;

// Page mode's header height in retro pixels (piccoletto's title bar: a 24
// pixel icon square).
constexpr float PAGE_HEADER = 24.0f;

bool retro_ui_window_begin(const RetroUiWindow* window, int32_t scale, bool* closed)
{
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
    float height = window->height;
    if (height > 0.0f && !window->resizable)
    {
        height += retro_ui_internal_help_height(title, block);
        height = height < io.DisplaySize.y ? height : io.DisplaySize.y;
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
    bool page = retro_ui_page_mode();
    float header_padding = 0.0f;
    if (page)
    {
        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
        ImGui::SetNextWindowSize(io.DisplaySize, ImGuiCond_Always);
        flags &= ~ImGuiWindowFlags_AlwaysAutoResize;
        flags |= ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize;
        header_padding = std::floor((PAGE_HEADER * static_cast<float>(scale) - ImGui::GetFontSize()) * 0.5f);
        header_padding = header_padding > 0.0f ? header_padding : 0.0f;
        // (ImGui sizes the title bar from FramePadding when the window begins.)
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(ImGui::GetStyle().FramePadding.x, header_padding));
    }
    if (window->focus)
    {
        ImGui::SetNextWindowFocus();
    }
    bool visible = ImGui::Begin(title, nullptr, flags);
    if (page)
    {
        ImGui::PopStyleVar();
    }
    if (visible)
    {
        retro_ui_begin_window(scale);
        if (window->closable && retro_ui_close_button() && closed != nullptr)
        {
            *closed = true;
        }
        if (window->focus_on_open && ImGui::IsWindowAppearing())
        {
            ImGui::SetWindowFocus();
        }
        window_focus_begin();
    }
    retro_ui_internal_help_begin(title, block, visible);
    if (g_window_depth < WINDOW_DEPTH_MAX)
    {
        g_window_visible[g_window_depth] = visible;
    }
    g_window_depth++;
    return visible;
}

void retro_ui_window_end()
{
    g_window_depth--;
    retro_ui_internal_help_end();
    if (g_window_depth >= 0 && g_window_depth < WINDOW_DEPTH_MAX && g_window_visible[g_window_depth])
    {
        window_focus_end();
        retro_ui_end_window();
    }
    ImGui::End();
}

bool retro_ui_window_appearing()
{
    return ImGui::IsWindowAppearing();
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
static int32_t g_scroll_area_depth = 0;

// Both push the child's background color (ARGB; 0: none); retro_ui_end_scroll_area pops it.
static bool begin_scroll_area(const char* id, float width, float height, uint32_t background)
{
    ImGui::PushStyleColor(ImGuiCol_ChildBg, retro_ui_color_vec4(background));
    bool waiting = focus_waiting();
    bool visible = ImGui::BeginChild(id, ImVec2(width, height));
    if (waiting && visible)
    {
        ask_focus();
    }
    if (visible)
    {
        // A child has its own draw list: the pixel font needs nearest sampling here too.
        ImGui::GetWindowDrawList()->AddCallback(ImGui::GetPlatformIO().DrawCallback_SetSamplerNearest, nullptr);
    }
    if (g_scroll_area_depth < SCROLL_AREA_DEPTH_MAX)
    {
        g_scroll_area_visible[g_scroll_area_depth] = visible;
    }
    g_scroll_area_depth++;
    return visible;
}

bool retro_ui_begin_scroll_area(const char* id, float width, float height)
{
    return begin_scroll_area(id, width, height, 0x00000000u);
}

bool retro_ui_begin_scroll_field(const char* id, float width, float height)
{
    return begin_scroll_area(id, width, height, retro_ui_palette()->field_face);
}

void retro_ui_end_scroll_area()
{
    g_scroll_area_depth--;
    if (g_scroll_area_depth >= 0 && g_scroll_area_depth < SCROLL_AREA_DEPTH_MAX &&
        g_scroll_area_visible[g_scroll_area_depth])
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
    ImGui::SetNextWindowSize(ImVec2(modal->width, modal->height), ImGuiCond_Appearing);
    return ImGui::BeginPopupModal(title, nullptr, ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove);
}

void retro_ui_close_modal()
{
    ImGui::CloseCurrentPopup();
}

void retro_ui_end_modal()
{
    ImGui::EndPopup();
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
        if (retro_ui_button(question->yes))
        {
            answer = RetroUiAnswer::yes;
        }
        ImGui::SameLine();
        if (retro_ui_button(question->no))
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
