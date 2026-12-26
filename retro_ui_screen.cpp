// The frame-wide switches: the scale for a window, page mode, centering the
// windows after a turn and the PAGE LEFT / PAGE RIGHT request. The other parts
// of the UI are listed in retro_ui.h.

#include "retro_ui.h"

#include <cmath>

#include "imgui.h"
#include "imgui_internal.h"   // ImGuiWindow, the window list

#include "retro_ui_context.h"

// --- Scale and page mode ----------------------------------------------------

int32_t retro_ui_scale_for_window(float window_width, float window_height)
{
    // The biggest whole block that still leaves 640 retro pixels along the
    // window's long side and 360 along its short side: the UI is then the
    // same share of any window (and the windows fit: MAP CONTROLLER is
    // 252 + 24 tall, the biggest ones 360 x 240 and they shrink to the
    // window). The long side, not the width: an upright phone (1080 x 2340)
    // asked for 640 across got block 1, one physical pixel per retro pixel;
    // as 360 across it gets 3, the same as sideways. The display's scale
    // (density) isn't added on top: a bigger block wouldn't fit, and the
    // window's size is already in the display's units (points on macOS /
    // Wayland, CSS pixels in a browser, pixels on Android and Windows), so
    // the UI has the same share either way. The SHIELD Portable (1920 x 1080
    // at 320 dpi) gets 3.
    float long_side = window_width > window_height ? window_width : window_height;
    float short_side = window_width > window_height ? window_height : window_width;
    int32_t along = static_cast<int32_t>(long_side / 640.0f);
    int32_t across = static_cast<int32_t>(short_side / 360.0f);
    int32_t scale = along < across ? along : across;
    return scale < 1 ? 1 : scale;
}

int32_t retro_ui_scale_with_offset(int32_t automatic, int32_t offset)
{
    int32_t scale = automatic + offset;
    return scale < 1 ? 1 : scale;
}

void retro_ui_set_page_mode(bool on)
{
    g_retro_ui.screen.page_mode = on;
}

void retro_ui_set_console(bool on)
{
    g_retro_ui.screen.console = on;
}

bool retro_ui_console()
{
    return g_retro_ui.screen.console;
}

void retro_ui_set_guide_height(float retro_pixels)
{
    g_retro_ui.screen.guide_height = retro_pixels;
}

float retro_ui_guide_height()
{
    return g_retro_ui.screen.guide_height;
}

void retro_ui_set_bottom_reserved(float pixels)
{
    g_retro_ui.screen.bottom_reserved = pixels;
}

float retro_ui_bottom_reserved()
{
    return g_retro_ui.screen.bottom_reserved;
}

float retro_ui_help_floor_for(float screen_height, float bottom_reserved, float guide_height, float block)
{
    float guide = guide_height * block;
    float kept = bottom_reserved > guide ? bottom_reserved : guide;
    float floor = screen_height - kept;
    return floor > 0.0f ? floor : 0.0f;
}

float retro_ui_help_floor(float block)
{
    return retro_ui_help_floor_for(ImGui::GetIO().DisplaySize.y, g_retro_ui.screen.bottom_reserved, g_retro_ui.screen.guide_height, block);
}

float retro_ui_keep_above(float top, float height, float floor)
{
    if (top + height <= floor)
    {
        return top;
    }
    float moved = floor - height;
    return moved > 0.0f ? moved : 0.0f;
}

bool retro_ui_page_mode()
{
    return g_retro_ui.screen.page_mode;
}

bool retro_ui_page_upright()
{
    const ImGuiIO& io = ImGui::GetIO();
    return g_retro_ui.screen.page_mode && io.DisplaySize.y > io.DisplaySize.x;
}

void retro_ui_center_windows(void)
{
    const ImGuiContext* context = ImGui::GetCurrentContext();
    const ImGuiIO& io = ImGui::GetIO();
    for (int32_t i = 0; i < context->Windows.Size; i++)
    {
        ImGuiWindow* window = context->Windows[i];
        // Popups, tooltips and child windows follow what opened them.
        ImGuiWindowFlags follows = ImGuiWindowFlags_ChildWindow | ImGuiWindowFlags_Popup | ImGuiWindowFlags_Tooltip;
        if (!window->WasActive || (window->Flags & follows) != 0)
        {
            continue;
        }
        // Sizes that follow the window are set again this frame; the old one
        // may be bigger than the new window, so it's clamped to it here.
        float width = window->Size.x < io.DisplaySize.x ? window->Size.x : io.DisplaySize.x;
        float height = window->Size.y < io.DisplaySize.y ? window->Size.y : io.DisplaySize.y;
        ImVec2 position(std::floor((io.DisplaySize.x - width) * 0.5f), std::floor((io.DisplaySize.y - height) * 0.5f));
        ImGui::SetWindowPos(window, position, ImGuiCond_Always);
    }
}

// --- Tabs by PAGE LEFT / PAGE RIGHT -----------------------------------------

void retro_ui_set_page_request(int delta)
{
    g_retro_ui.screen.page_request = delta;
}

int retro_ui_tab_switch(int current, int count)
{
    if (count <= 0 || !ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows))
    {
        return -1;
    }
    // Page Up / Page Down are the tabs' here, not ImGui's too: it moved the
    // focus down the tab on the same press, and its border flickered on
    // another row before the new tab's first entry took it (Andrés,
    // 2026-12-25). Owned every frame: ImGui looks at them before the next one.
    ImGuiID owner = ImGui::GetID("retro_ui_tab_keys");
    ImGui::SetKeyOwner(ImGuiKey_PageUp, owner);
    ImGui::SetKeyOwner(ImGuiKey_PageDown, owner);
    if (g_retro_ui.screen.page_request == 0)
    {
        return -1;
    }
    int target = (current + g_retro_ui.screen.page_request + count) % count;   // wraps around
    g_retro_ui.screen.page_request = 0;
    return target;
}
