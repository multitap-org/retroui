// The phone HOME's shared pieces (touch_list, touch_sidebar): the drag's
// logic and the sidebar's layout as plain numbers, then the widgets in a
// headless ImGui (no window, no renderer) driven by a pretend finger: a tap
// on a row, a drag that scrolls and drops the row's tap, the wheel, a
// selected row's button, the sidebar sliding in and its taps.

#include <cmath>
#include <cstdint>
#include <cstdio>

#include "imgui.h"

#include "pixel_font.h"
#include "pixel_font_imgui.h"
#include "touch_header.h"
#include "touch_list.h"
#include "touch_sidebar.h"

static int g_failures = 0;

static void check(bool ok, const char* what)
{
    if (!ok)
    {
        std::printf("FAILED: %s\n", what);
        g_failures++;
    }
}

static void check_near(float got, float expected, const char* what)
{
    if (std::fabs(got - expected) > 0.001f)
    {
        std::printf("FAILED: %s: %.2f, expected %.2f\n", what, static_cast<double>(got), static_cast<double>(expected));
        g_failures++;
    }
}

// --- Plain numbers ----------------------------------------------------------

static void test_drag_step()
{
    TouchDrag drag;
    float scroll = 0.0f;
    TouchDragInput input;

    // A press inside, then small moves under TOUCH_DRAG_START: no scrolling yet.
    input.pressed = true;
    input.down = true;
    input.inside = true;
    input.delta_y = 50.0f;   // where the finger was before it touched: ignored
    check(!touch_drag_step(&drag, &input, 100.0f, 400.0f, &scroll), "drag: the press is not a drag");
    check(drag.armed && !drag.dragging && scroll == 0.0f, "drag: armed by a press inside");
    input.pressed = false;
    input.delta_y = -2.0f;
    check(!touch_drag_step(&drag, &input, 100.0f, 400.0f, &scroll) && scroll == 0.0f, "drag: 2 pixels is still a press");
    input.delta_y = -2.0f;
    check(touch_drag_step(&drag, &input, 100.0f, 400.0f, &scroll), "drag: 4 pixels starts it (once)");
    check_near(scroll, 2.0f, "drag: the frame it starts scrolls with the finger");
    input.delta_y = -10.0f;
    check(!touch_drag_step(&drag, &input, 100.0f, 400.0f, &scroll), "drag: started only once");
    check_near(scroll, 12.0f, "drag: follows the finger up");

    // Clamped at both ends.
    input.delta_y = -1000.0f;
    touch_drag_step(&drag, &input, 100.0f, 400.0f, &scroll);
    check_near(scroll, 300.0f, "drag: no further than the content's end");
    input.delta_y = 1000.0f;
    touch_drag_step(&drag, &input, 100.0f, 400.0f, &scroll);
    check_near(scroll, 0.0f, "drag: no further than the top");

    // Let go: disarmed; a press outside doesn't arm it.
    input.down = false;
    input.delta_y = 0.0f;
    touch_drag_step(&drag, &input, 100.0f, 400.0f, &scroll);
    check(!drag.armed && !drag.dragging, "drag: let go");
    input.pressed = true;
    input.down = true;
    input.inside = false;
    touch_drag_step(&drag, &input, 100.0f, 400.0f, &scroll);
    input.pressed = false;
    input.delta_y = -20.0f;
    check(!touch_drag_step(&drag, &input, 100.0f, 400.0f, &scroll) && scroll == 0.0f, "drag: a press outside doesn't scroll it");

    // The wheel, over it only; content that fits doesn't scroll.
    TouchDragInput wheel;
    wheel.inside = true;
    wheel.wheel = -1.0f;
    touch_drag_step(&drag, &wheel, 100.0f, 400.0f, &scroll);
    check_near(scroll, TOUCH_WHEEL_STEP, "wheel: one notch down");
    wheel.inside = false;
    touch_drag_step(&drag, &wheel, 100.0f, 400.0f, &scroll);
    check_near(scroll, TOUCH_WHEEL_STEP, "wheel: not while elsewhere");
    float fits = 0.0f;
    wheel.inside = true;
    touch_drag_step(&drag, &wheel, 100.0f, 80.0f, &fits);
    check_near(fits, 0.0f, "wheel: a list that fits stays put");
    check_near(touch_scroll_max(100.0f, 80.0f), 0.0f, "scroll max: fits");
    check_near(touch_scroll_max(100.0f, 380.0f), 280.0f, "scroll max: the overflow");
}

static void test_keep_focus()
{
    TouchFocus focus;
    float scroll = 30.0f;
    touch_ui_keep_focus_in_view(&focus, 40.0f, 100.0f, &scroll);
    check_near(scroll, 30.0f, "focus: none, no move");
    focus.has = true;
    focus.y = 150.0f;   // under the list's bottom (140)
    focus.height = 34.0f;
    touch_ui_keep_focus_in_view(&focus, 40.0f, 100.0f, &scroll);
    check_near(scroll, 30.0f, "focus: out of view but not just come, the list stays (the wheel moved it)");
    focus.arrived = true;
    touch_ui_keep_focus_in_view(&focus, 40.0f, 100.0f, &scroll);
    check_near(scroll, 30.0f + 150.0f + 34.0f + TOUCH_UI_GAP - 140.0f, "focus: below, scrolls it up into view");
    scroll = 30.0f;
    focus.y = 20.0f;   // above the top (40)
    touch_ui_keep_focus_in_view(&focus, 40.0f, 100.0f, &scroll);
    check_near(scroll, 30.0f - (40.0f - (20.0f - TOUCH_UI_GAP)), "focus: above, scrolls down to it");
    scroll = 30.0f;
    focus.y = 60.0f;
    touch_ui_keep_focus_in_view(&focus, 40.0f, 100.0f, &scroll);
    check_near(scroll, 30.0f, "focus: in view, no move");
}

static void test_sidebar_layout()
{
    TouchSidebar side;   // piccolo's shares
    check_near(touch_sidebar_width(&side, 195.0f, 422.0f), 175.0f, "sidebar: 90% upright");
    check_near(touch_sidebar_width(&side, 422.0f, 195.0f), 261.0f, "sidebar: 62% sideways");
    side.share_portrait = 0.9f;   // piccoletto's quick menu
    side.share_landscape = 0.5f;
    check_near(touch_sidebar_width(&side, 195.0f, 422.0f), 175.0f, "sidebar: the caller's share upright");
    check_near(touch_sidebar_width(&side, 422.0f, 195.0f), 211.0f, "sidebar: the caller's share sideways");
    check_near(touch_sidebar_x(195.0f, 152.0f, 0.0f), 195.0f, "sidebar: just off the right edge at the start");
    check_near(touch_sidebar_x(195.0f, 152.0f, 1.0f), 43.0f, "sidebar: against the right edge once in");
    check_near(touch_sidebar_x(195.0f, 152.0f, 0.5f), 119.0f, "sidebar: halfway, whole pixels");
    touch_sidebar_open(&side, 5000);
    check(side.opened_ms == 5000, "sidebar: opening starts the slide");
}

// --- Headless ImGui ---------------------------------------------------------

constexpr int32_t SCALE = 2;
constexpr float SCREEN_WIDTH = 210.0f;    // retro pixels (420 x 900 window pixels)
constexpr float SCREEN_HEIGHT = 450.0f;
constexpr float LIST_X = 8.0f;
constexpr float LIST_Y = 40.0f;
constexpr float LIST_WIDTH = 194.0f;
constexpr float LIST_HEIGHT = 100.0f;
constexpr int32_t ROW_COUNT = 10;

static ImFont* g_font = nullptr;
static uint64_t g_now_ms = 10000;

static void no_sampler(const ImDrawList* list, const ImDrawCmd* command)
{
    (void)list;
    (void)command;
}

static bool imgui_start()
{
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = ImVec2(SCREEN_WIDTH * SCALE, SCREEN_HEIGHT * SCALE);
    io.ConfigInputTrickleEventQueue = false;   // a frame's pos and button together
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;   // the keys move the focus (a list keeps it in view)
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
    ImGuiPlatformIO& platform = ImGui::GetPlatformIO();
    platform.DrawCallback_SetSamplerNearest = no_sampler;
    platform.DrawCallback_SetSamplerLinear = no_sampler;
    pixel_font_init();
    g_font = pixel_font_imgui_add();
    return g_font != nullptr;
}

// The pretend renderer: every texture is "uploaded" at once.
static void textures_done()
{
    ImVector<ImTextureData*>& textures = ImGui::GetPlatformIO().Textures;
    for (int i = 0; i < textures.Size; i++)
    {
        ImTextureData* texture = textures[i];
        if (texture->Status == ImTextureStatus_WantCreate)
        {
            texture->SetTexID(static_cast<ImTextureID>(1));
            texture->SetStatus(ImTextureStatus_OK);
        }
        else if (texture->Status == ImTextureStatus_WantUpdates)
        {
            texture->SetStatus(ImTextureStatus_OK);
        }
        else if (texture->Status == ImTextureStatus_WantDestroy)
        {
            texture->SetTexID(ImTextureID_Invalid);
            texture->SetStatus(ImTextureStatus_Destroyed);
        }
    }
}

// A frame with the finger at (x, y) retro pixels, down or not.
static void frame_begin(float x, float y, bool down)
{
    ImGuiIO& io = ImGui::GetIO();
    io.DeltaTime = 1.0f / 60.0f;
    io.AddMousePosEvent(x * SCALE + 1.0f, y * SCALE + 1.0f);
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, down);
    ImGui::NewFrame();
    g_now_ms += 16;
}

static void frame_end()
{
    ImGui::Render();
    textures_done();
}

static TouchUi make_ui()
{
    TouchUi ui;
    ui.font = g_font;
    ui.scale = SCALE;
    return ui;
}

// A list of ROW_COUNT two-line rows; *tapped the row tapped, if one was.
struct ListState
{
    TouchDrag drag;
    float     scroll = 0.0f;
    int32_t   tapped = -1;
};

static void draw_list(ListState* list)
{
    TouchUi ui = make_ui();
    touch_ui_begin_screen(&ui, "##test_list");
    TouchFocus focus;
    TouchUi list_ui = ui;
    list_ui.focus = &focus;
    touch_ui_push_clip(&ui, LIST_X, LIST_Y, LIST_WIDTH, LIST_HEIGHT);
    for (int32_t i = 0; i < ROW_COUNT; i++)
    {
        char id[16];
        std::snprintf(id, sizeof(id), "##row%d", static_cast<int>(i));
        TouchRow row;
        row.name = "SUPER MARIO WORLD";
        row.detail = "SNES9X";
        float y = LIST_Y + static_cast<float>(i) * (TOUCH_ROW_TWO_LINES + TOUCH_UI_GAP) - list->scroll;
        if (touch_ui_row(&list_ui, id, LIST_X, y, LIST_WIDTH, TOUCH_ROW_TWO_LINES, &row) == TouchRowTap::row)
        {
            list->tapped = i;
        }
    }
    float content = static_cast<float>(ROW_COUNT) * (TOUCH_ROW_TWO_LINES + TOUCH_UI_GAP);
    touch_ui_keep_focus_in_view(&focus, LIST_Y, LIST_HEIGHT, &list->scroll);
    touch_ui_drag_scroll(&ui, &list->drag, LIST_X, LIST_Y, LIST_WIDTH, LIST_HEIGHT, content, &list->scroll);
    touch_ui_pop_clip();
    touch_ui_end_screen();
}

static void list_frame(ListState* list, float x, float y, bool down)
{
    frame_begin(x, y, down);
    draw_list(list);
    frame_end();
}

static void test_list_taps()
{
    ListState list;
    // A tap on the second row: down, up, without moving.
    list_frame(&list, 50.0f, LIST_Y + 50.0f, false);
    list_frame(&list, 50.0f, LIST_Y + 50.0f, true);
    list_frame(&list, 50.0f, LIST_Y + 50.0f, false);
    check(list.tapped == 1, "list: a tap on a row taps it");
    check_near(list.scroll, 0.0f, "list: a tap doesn't scroll");

    // A press on a row that moves 20 up: it scrolls, the row isn't tapped.
    list.tapped = -1;
    float y = LIST_Y + 50.0f;   // the second row, all in view (a row half out comes into view when pressed)
    list_frame(&list, 50.0f, y, false);
    list_frame(&list, 50.0f, y, true);
    for (int32_t i = 0; i < 10; i++)
    {
        y -= 2.0f;
        list_frame(&list, 50.0f, y, true);
    }
    list_frame(&list, 50.0f, y, false);
    check(list.tapped == -1, "list: a drag drops the row's tap");
    check_near(list.scroll, 18.0f, "list: a drag scrolls with the finger, from TOUCH_DRAG_START on");

    // The wheel over it.
    frame_begin(50.0f, LIST_Y + 10.0f, false);
    ImGui::GetIO().AddMouseWheelEvent(0.0f, -1.0f);
    frame_end();
    list_frame(&list, 50.0f, LIST_Y + 10.0f, false);
    check_near(list.scroll, 18.0f + TOUCH_WHEEL_STEP, "list: the wheel scrolls it");

    // A row the keys focused, then the wheel past it: the list stays where
    // the wheel left it (it went back to the row, CHOOSE FOLDER 2026-12-21).
    ImGui::GetIO().AddKeyEvent(ImGuiKey_DownArrow, true);
    list_frame(&list, 50.0f, LIST_Y + 10.0f, false);
    ImGui::GetIO().AddKeyEvent(ImGuiKey_DownArrow, false);
    for (int32_t i = 0; i < 4; i++)
    {
        list_frame(&list, 50.0f, LIST_Y + 10.0f, false);
    }
    float focused_at = list.scroll;
    for (int32_t i = 0; i < 6; i++)
    {
        frame_begin(50.0f, LIST_Y + 10.0f, false);
        ImGui::GetIO().AddMouseWheelEvent(0.0f, -1.0f);
        draw_list(&list);
        frame_end();
    }
    for (int32_t i = 0; i < 4; i++)
    {
        list_frame(&list, 50.0f, LIST_Y + 10.0f, false);
    }
    check(list.scroll > focused_at + 4.0f * TOUCH_WHEEL_STEP, "list: the wheel scrolls past the focused row and stays");
}

// One selected row with RESUME, and a greyed one under it.
static TouchRowTap g_row_taps[2];

static void row_frame(float x, float y, bool down)
{
    frame_begin(x, y, down);
    TouchUi ui = make_ui();
    touch_ui_begin_screen(&ui, "##test_rows");
    TouchRow selected;
    selected.name = "SUPER MARIO WORLD (USA) WITH A NAME FAR TOO LONG FOR ITS ROW";
    selected.detail = "SNES9X";
    selected.selected = true;
    selected.action = "RESUME";
    TouchRowTap tap = touch_ui_row(&ui, "##selected", LIST_X, LIST_Y, LIST_WIDTH, TOUCH_ROW_TWO_LINES, &selected);
    g_row_taps[0] = tap != TouchRowTap::none ? tap : g_row_taps[0];
    TouchRow greyed;
    greyed.name = "CLOSE CONTENT";
    greyed.enabled = false;
    tap = touch_ui_row(&ui, "##greyed", LIST_X, LIST_Y + 40.0f, LIST_WIDTH, TOUCH_ROW_ONE_LINE, &greyed);
    g_row_taps[1] = tap != TouchRowTap::none ? tap : g_row_taps[1];
    touch_ui_end_screen();
    frame_end();
}

static void tap_row(float x, float y)
{
    g_row_taps[0] = TouchRowTap::none;
    g_row_taps[1] = TouchRowTap::none;
    // Two frames without the finger: ImGui hides a new window on its first
    // frame, and finds the window under the finger from the frame before.
    row_frame(x, y, false);
    row_frame(x, y, false);
    row_frame(x, y, true);
    row_frame(x, y, false);
}

static void test_rows()
{
    tap_row(LIST_X + LIST_WIDTH - 12.0f, LIST_Y + 17.0f);
    check(g_row_taps[0] == TouchRowTap::action, "row: its button at the right");
    tap_row(LIST_X + 20.0f, LIST_Y + 17.0f);
    check(g_row_taps[0] == TouchRowTap::row, "row: the rest of it");
    tap_row(LIST_X + 20.0f, LIST_Y + 50.0f);
    check(g_row_taps[1] == TouchRowTap::none, "row: a greyed one takes no tap");
}

// The sidebar over a screen with a button under it.
struct SidebarState
{
    TouchSidebar    side;
    bool            back = false;     // its header's ◀ shown
    float           x = 0.0f;
    float           width = 0.0f;
    bool            outside = false;
    TouchSidebarTap tap = TouchSidebarTap::none;
    bool            screen_tapped = false;
};

static void sidebar_frame(SidebarState* state, float x, float y, bool down)
{
    frame_begin(x, y, down);
    TouchUi ui = make_ui();
    touch_ui_begin_screen(&ui, "##test_screen");
    if (touch_ui_button(&ui, "##under", 0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT, nullptr, TouchButton::card, TouchText::normal))
    {
        state->screen_tapped = true;
    }
    touch_ui_end_screen();
    state->outside = touch_sidebar_begin(&ui, "##test_sidebar", &state->side, g_now_ms, &state->x, &state->width) ||
                     state->outside;
    TouchSidebarTap tap = touch_sidebar_header(&ui, state->x, state->width, "MENU", state->back);
    state->tap = tap != TouchSidebarTap::none ? tap : state->tap;
    touch_sidebar_end();
    frame_end();
}

static void sidebar_tap(SidebarState* state, float x, float y)
{
    state->outside = false;
    state->tap = TouchSidebarTap::none;
    state->screen_tapped = false;
    sidebar_frame(state, x, y, false);
    sidebar_frame(state, x, y, true);
    sidebar_frame(state, x, y, false);
}

static void test_sidebar()
{
    SidebarState state;
    // It slides in: off the edge at the start, in after TOUCH_SIDEBAR_SLIDE_MS.
    touch_sidebar_open(&state.side, g_now_ms + 16);   // the next frame's time
    sidebar_frame(&state, 5.0f, 5.0f, false);
    check_near(state.x, SCREEN_WIDTH, "sidebar: starts off the right edge");
    float in_x = SCREEN_WIDTH - std::floor(SCREEN_WIDTH * 0.9f);
    for (int32_t i = 0; i < 4; i++)
    {
        sidebar_frame(&state, 5.0f, 5.0f, false);
    }
    check(state.x > in_x && state.x < SCREEN_WIDTH, "sidebar: on its way in");
    for (int32_t i = 0; i < 10; i++)
    {
        sidebar_frame(&state, 5.0f, 5.0f, false);
    }
    check_near(state.x, in_x, "sidebar: in, against the right edge");

    sidebar_tap(&state, 10.0f, 200.0f);
    check(state.outside && !state.screen_tapped, "sidebar: a tap on the dimmed screen closes it, the screen takes none");

    // Its header's icons, where the screen header's are (upright: 8 from the top).
    TouchUi ui = make_ui();
    float icon_y = touch_header_y(&ui) + TOUCH_HEADER_ICON * 0.5f;
    check_near(touch_sidebar_top(&ui), touch_header_bottom(&ui) + 4.0f, "sidebar: its content under its header");
    sidebar_tap(&state, SCREEN_WIDTH - TOUCH_HEADER_MARGIN - TOUCH_HEADER_ICON * 0.5f, icon_y);
    check(state.tap == TouchSidebarTap::close && !state.outside, "sidebar: › closes it");
    sidebar_tap(&state, in_x + TOUCH_HEADER_MARGIN + 10.0f, icon_y);
    check(state.tap == TouchSidebarTap::none, "sidebar: no ◀ on the first list");
    state.back = true;
    sidebar_tap(&state, in_x + TOUCH_HEADER_MARGIN + 10.0f, icon_y);
    check(state.tap == TouchSidebarTap::back, "sidebar: ◀ goes back");
    sidebar_tap(&state, in_x + 60.0f, 300.0f);
    check(state.tap == TouchSidebarTap::none && !state.outside && !state.screen_tapped,
          "sidebar: a tap on its empty part does nothing, nor reaches the screen");
}

int main()
{
    test_drag_step();
    test_keep_focus();
    test_sidebar_layout();
    if (!imgui_start())
    {
        std::printf("FAILED: no pixel font in ImGui\n");
        return 1;
    }
    test_list_taps();
    test_rows();
    test_sidebar();
    ImGui::DestroyContext();
    if (g_failures != 0)
    {
        return 1;
    }
    std::printf("touch home: all checks passed\n");
    return 0;
}
