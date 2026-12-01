// The tappable HUD chip: its time and fade as plain numbers, then the chip in
// a headless ImGui (no window, no renderer) driven by a pretend finger: a tap
// on it, a tap beside it, a tap once its time is up.

#include <cmath>
#include <cstdint>
#include <cstdio>

#include "imgui.h"

#include "hud_chip.h"
#include "pixel_font.h"
#include "pixel_font_imgui.h"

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
        std::printf("FAILED: %s: %.3f, expected %.3f\n", what, static_cast<double>(got), static_cast<double>(expected));
        g_failures++;
    }
}

// --- Plain numbers ----------------------------------------------------------

static void test_time()
{
    HudChip chip;
    check(!hud_chip_update(&chip, 1000), "time: hidden until shown");
    hud_chip_show(&chip, 1000, 4000);
    check(hud_chip_update(&chip, 1000), "time: shown");
    check(hud_chip_update(&chip, 4999), "time: still shown just before its time is up");
    check_near(hud_chip_alpha(&chip, 3500), 1.0f, "fade: none before the last 500 ms");
    check_near(hud_chip_alpha(&chip, 4750), 0.5f, "fade: halfway through the last 500 ms");
    check(!hud_chip_update(&chip, 5000), "time: hidden once its time is up");

    hud_chip_show(&chip, 1000, 4000);
    hud_chip_show(&chip, 3000, 4000);
    check(hud_chip_update(&chip, 6000), "time: shown again starts its time over");
    check(!hud_chip_update(&chip, 2000), "time: a clock that went back hides it");

    hud_chip_show(&chip, 1000, 0);
    check(hud_chip_update(&chip, 1000000), "time: 0 stays until hidden");
    check_near(hud_chip_alpha(&chip, 1000000), 1.0f, "fade: none without a time");
    hud_chip_hide(&chip);
    check(!hud_chip_update(&chip, 1000), "time: hidden by the caller");

    hud_chip_show(&chip, 0, 200);   // shorter than the fade: fades all along
    check_near(hud_chip_alpha(&chip, 100), 0.5f, "fade: a short time fades all along");
}

// --- Headless ImGui ---------------------------------------------------------

constexpr int32_t SCALE = 2;
constexpr float SCREEN_WIDTH = 210.0f;    // retro pixels (420 x 900 window pixels)
constexpr float SCREEN_HEIGHT = 450.0f;
constexpr float CHIP_X = 178.0f;          // where piccolo's ROTATE goes: the header's right icon
constexpr float CHIP_Y = 8.0f;
constexpr uint64_t SHOWN_MS = 4000;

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

// One frame with the finger at (x, y) retro pixels, down or not: the chip in
// an overlay over the game, as piccolo draws ROTATE. True when it was tapped.
static bool chip_frame(HudChip* chip, float x, float y, bool down)
{
    ImGuiIO& io = ImGui::GetIO();
    io.DeltaTime = 1.0f / 60.0f;
    io.AddMousePosEvent(x * SCALE + 1.0f, y * SCALE + 1.0f);
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, down);
    ImGui::NewFrame();
    g_now_ms += 16;
    TouchUi ui;
    ui.font = g_font;
    ui.scale = SCALE;
    touch_ui_begin_overlay(&ui, "##test_overlay");
    bool tapped = hud_chip_draw(chip, &ui, "##test_chip", PIXEL_FONT_UTF8_ROTATE, CHIP_X, CHIP_Y, g_now_ms);
    touch_ui_end_screen();
    ImGui::Render();
    textures_done();
    return tapped;
}

// Two frames without the finger (ImGui hides a new window on its first frame
// and finds the window under the finger from the frame before), down, up.
static bool tap(HudChip* chip, float x, float y)
{
    bool tapped = false;
    tapped = chip_frame(chip, x, y, false) || tapped;
    tapped = chip_frame(chip, x, y, false) || tapped;
    tapped = chip_frame(chip, x, y, true) || tapped;
    tapped = chip_frame(chip, x, y, false) || tapped;
    return tapped;
}

static void test_taps()
{
    TouchUi ui;
    ui.font = g_font;
    ui.scale = SCALE;
    check_near(hud_chip_width(&ui, PIXEL_FONT_UTF8_ROTATE), HUD_CHIP_SIZE, "width: a glyph's chip is the square");
    check(hud_chip_width(&ui, "ROTATE THE SCREEN") > HUD_CHIP_SIZE, "width: a long text's chip is wider");

    float middle_x = CHIP_X + HUD_CHIP_SIZE * 0.5f;
    float middle_y = CHIP_Y + HUD_CHIP_SIZE * 0.5f;

    HudChip chip;
    hud_chip_show(&chip, g_now_ms, SHOWN_MS);
    check(tap(&chip, middle_x, middle_y), "tap: on the chip, tapped");
    check(!chip.shown, "tap: a tapped chip goes");

    hud_chip_show(&chip, g_now_ms, SHOWN_MS);
    check(!tap(&chip, 20.0f, 200.0f), "tap: beside it, not tapped");
    check(chip.shown, "tap: beside it, it stays");
    check(!tap(&chip, CHIP_X - 4.0f, middle_y), "tap: just left of it, not tapped");

    hud_chip_hide(&chip);
    check(!tap(&chip, middle_x, middle_y), "tap: hidden, nothing to tap");

    hud_chip_show(&chip, g_now_ms, SHOWN_MS);
    g_now_ms += SHOWN_MS;
    check(!tap(&chip, middle_x, middle_y), "tap: once its time is up, not tapped");
    check(!chip.shown, "time: hidden after its time");
}

int main()
{
    test_time();
    if (!imgui_start())
    {
        std::printf("FAILED: no pixel font in ImGui\n");
        return 1;
    }
    test_taps();
    ImGui::DestroyContext();
    if (g_failures != 0)
    {
        return 1;
    }
    std::printf("hud chip: all checks passed\n");
    return 0;
}
