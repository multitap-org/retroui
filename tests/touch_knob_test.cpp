// The pixel knob: its angle, how far a drag turns it, and the keys taking it
// and letting it go (ImGui, no window or GPU).

#include <cmath>
#include <cstdint>
#include <cstdio>

#include "imgui.h"
#include "touch_knob.h"

static int g_failures = 0;

static void check(bool ok, const char* what)
{
    if (!ok)
    {
        std::printf("FAILED: %s\n", what);
        g_failures++;
    }
}

static void no_callback(const ImDrawList* list, const ImDrawCmd* command)
{
    (void)list;
    (void)command;
}

static bool near(float a, float b)
{
    return std::fabs(a - b) < 0.001f;
}

static float g_value = 0.0f;
static bool  g_turning = false;
static bool  g_enabled = true;
static bool  g_first = true;
static bool  g_reset = false;
static bool  g_second_focused = false;

static void frame()
{
    ImGui::GetIO().DeltaTime = 0.016f;
    ImGui::NewFrame();
    TouchUi ui;
    ui.font = ImGui::GetFont();
    ui.scale = 1;
    touch_ui_begin_overlay(&ui, "##page");
    TouchKnob knob;
    knob.label = "HUE";
    knob.min = -1.0f;
    knob.max = 1.0f;
    knob.start = 0.0f;
    knob.step = 0.1f;
    knob.enabled = g_enabled;
    TouchKnobResult result;
    if (g_first)
    {
        g_first = false;
        touch_ui_focus_next();
    }
    touch_knob(&ui, "##knob", 100.0f, 50.0f, 60.0f, &knob, &g_value, &g_turning, &result);
    g_reset = g_reset || result.reset;
    float other = 0.0f;
    bool other_turning = false;
    touch_knob(&ui, "##other", 200.0f, 50.0f, 60.0f, &knob, &other, &other_turning, &result);
    g_second_focused = result.focused;
    touch_ui_end_screen();
    ImGui::Render();
}

static void frames(int count)
{
    for (int i = 0; i < count; i++)
    {
        frame();
    }
}

static void press(ImGuiKey key)
{
    ImGui::GetIO().AddKeyEvent(key, true);
    frame();
    ImGui::GetIO().AddKeyEvent(key, false);
    frames(4);
}

static void test_numbers()
{
    const float pi = 3.14159265f;
    check(near(touch_knob_angle(0.0f, 0.0f, 1.0f), pi * 0.75f), "the lowest: bottom left");
    check(near(touch_knob_angle(0.5f, 0.0f, 1.0f), pi * 1.5f), "the middle: straight up");
    check(near(touch_knob_angle(9.0f, 0.0f, 1.0f), pi * 2.25f), "past the highest: bottom right");
    check(near(touch_knob_dragged(0.0f, TOUCH_KNOB_DRAG, -1.0f, 1.0f), 1.0f), "a drag stops at the highest");
    check(near(touch_knob_dragged(0.0f, 25.0f, -1.0f, 1.0f), 0.5f), "a quarter of the drag: a quarter of the range");
}

static void test_row()
{
    const float names[4] = {48.0f, 38.0f, 48.0f, 14.0f};
    TouchKnobRow row = touch_knob_row(names, 4, 8.0f, 196.0f);
    check(row.pitch == 49.0f && row.name_lines == 1.0f, "room: an equal share each, one line of names");
    const float wide[4] = {60.0f, 48.0f, 60.0f, 18.0f};
    row = touch_knob_row(wide, 4, 11.0f, 194.0f);
    check(row.name_lines == 2.0f, "names that would touch: two lines");
    check(row.pitch * 3.0f + 60.0f <= 194.0f, "the end ones aren't cut");
    check(row.pitch * 2.0f >= 60.0f + 3.0f, "two on the same line don't touch");
}

static void test_keys()
{
    frames(5);
    press(ImGuiKey_RightArrow);
    check(g_value == 0.0f && g_second_focused, "not taken: the arrows move the focus");
    press(ImGuiKey_LeftArrow);
    check(!g_second_focused, "and back");
    press(ImGuiKey_Enter);
    check(g_turning, "taken");
    press(ImGuiKey_RightArrow);
    press(ImGuiKey_RightArrow);
    check(near(g_value, 0.2f) && !g_second_focused, "taken: right turns it, the focus stays");
    press(ImGuiKey_LeftArrow);
    check(near(g_value, 0.1f), "left turns it back");
    press(ImGuiKey_Enter);
    check(!g_turning, "let go");
    press(ImGuiKey_RightArrow);
    check(near(g_value, 0.1f) && g_second_focused, "the arrows move the focus again");
}

// Where the mouse is, down or not, for a frame.
static void mouse(float x, float y, bool down, bool finger)
{
    ImGuiIO& io = ImGui::GetIO();
    io.AddMouseSourceEvent(finger ? ImGuiMouseSource_TouchScreen : ImGuiMouseSource_Mouse);
    io.AddMousePosEvent(x, y);
    io.AddMouseButtonEvent(0, down);
    frames(2);
}

static void test_pointer()
{
    g_value = 0.0f;
    mouse(100.0f, 80.0f, false, false);
    mouse(100.0f, 80.0f, true, false);
    mouse(110.0f, 70.0f, true, false);
    check(near(g_value, 0.4f), "the mouse: right and up raise it");
    mouse(110.0f, 70.0f, false, false);
    ImGui::GetIO().AddMouseWheelEvent(0.0f, -1.0f);
    frames(2);
    check(near(g_value, 0.3f), "the wheel: a step");
    g_value = 0.0f;
    frames(60);   // not a double click
    mouse(100.0f, 80.0f, true, true);
    mouse(100.0f, 60.0f, true, true);
    check(near(g_value, 0.0f), "a finger up or down: nothing");
    mouse(125.0f, 60.0f, true, true);
    check(near(g_value, 0.5f), "a finger sideways turns it");
    mouse(125.0f, 60.0f, false, true);
    frames(60);
    g_reset = false;
    mouse(100.0f, 80.0f, true, false);
    mouse(100.0f, 80.0f, false, false);
    mouse(100.0f, 80.0f, true, false);
    mouse(100.0f, 80.0f, false, false);
    check(g_reset && near(g_value, 0.0f), "a double click: its start value");
    g_enabled = false;
    mouse(100.0f, 80.0f, true, false);
    mouse(150.0f, 80.0f, true, false);
    check(near(g_value, 0.0f), "grey: nothing");
}

int main()
{
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = ImVec2(400.0f, 300.0f);
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;   // nothing is drawn
    ImGui::GetPlatformIO().DrawCallback_SetSamplerNearest = no_callback;
    ImGui::GetPlatformIO().DrawCallback_SetSamplerLinear = no_callback;
    io.Fonts->AddFontDefault();
    test_numbers();
    test_row();
    test_keys();
    test_pointer();
    ImGui::DestroyContext();
    if (g_failures == 0)
    {
        std::printf("touch knob: all checks passed\n");
    }
    return g_failures;
}
