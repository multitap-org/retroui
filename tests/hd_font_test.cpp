// The HD font keeps the pixel font's grid: in a headless ImGui (no window, no
// renderer) a text measures the same in both fonts at every size, lowercase
// draws as its capital, the symbols the pixel font has still draw, and the
// capitals stand about 6 retro pixels tall. argv[1]: the fonts/ folder.

#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>

#include "imgui.h"

#include "hd_font_imgui.h"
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

static void no_sampler(const ImDrawList* list, const ImDrawCmd* command)
{
    (void)list;
    (void)command;
}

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

static float width_of(ImFont* font, float size, const char* text)
{
    return font->CalcTextSizeA(size, FLT_MAX, 0.0f, text).x;
}

static void check_same_size(ImFont* hd, ImFont* pixel, int32_t block, const char* text)
{
    float size = PIXEL_FONT_IMGUI_UNIT * static_cast<float>(block);
    float hd_size = width_of(hd, size, text);
    float pixel_size = width_of(pixel, size, text);
    if (std::fabs(hd_size - pixel_size) > 0.001f)
    {
        std::printf("FAILED: \"%s\" at block %d: HD %.2f wide, pixel font %.2f\n", text, static_cast<int>(block),
                    static_cast<double>(hd_size), static_cast<double>(pixel_size));
        g_failures++;
    }
    float hd_height = hd->CalcTextSizeA(size, FLT_MAX, 0.0f, text).y;
    float pixel_height = pixel->CalcTextSizeA(size, FLT_MAX, 0.0f, text).y;
    check(std::fabs(hd_height - pixel_height) < 0.001f, "the line is as tall as the pixel font's");
    check(std::fabs(hd_height - size) < 0.001f, "a line is 8 retro pixels");
}

int main(int argc, char** argv)
{
    if (argc < 2)
    {
        std::printf("usage: hd_font_test <fonts folder>\n");
        return 2;
    }
    std::string path = std::string(argv[1]) + "/" + HD_FONT_FILE_NAME;

    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = ImVec2(640.0f, 480.0f);
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
    ImGuiPlatformIO& platform = ImGui::GetPlatformIO();
    platform.DrawCallback_SetSamplerNearest = no_sampler;
    platform.DrawCallback_SetSamplerLinear = no_sampler;
    pixel_font_init();
    ImFont* pixel = pixel_font_imgui_add();
    ImFont* hd = hd_font_imgui_add(path.c_str());
    check(pixel != nullptr, "the pixel font loads");
    check(hd != nullptr, "the HD font loads");
    if (pixel == nullptr || hd == nullptr)
    {
        return 1;
    }
    io.DeltaTime = 1.0f / 60.0f;
    ImGui::NewFrame();
    ImGui::Render();
    textures_done();

    char spinner[4] = {};
    pixel_font_imgui_spinner(0.5f, spinner);
    const char* texts[] = {"ABCDE", "abcde", "MENU: Quit game?", "W.M.i.l", "\xC3\xA1\xC3\xA9\xC3\xB1 \xC3\x81\xC3\x89\xC3\x91",
                           PIXEL_FONT_UTF8_ARROW_UP, PIXEL_FONT_UTF8_CHECK, PIXEL_FONT_UTF8_MENU, PIXEL_FONT_UTF8_ROTATE,
                           PIXEL_FONT_UTF8_LINK, spinner, "A\xE2\x96\xB6 B"};
    for (int32_t block = 1; block <= 4; block++)
    {
        for (size_t i = 0; i < sizeof(texts) / sizeof(texts[0]); i++)
        {
            check_same_size(hd, pixel, block, texts[i]);
        }
    }

    // Lowercase is its capital's glyph (same drawing, same place).
    float size = PIXEL_FONT_IMGUI_UNIT * 3.0f;
    ImFontBaked* baked = hd->GetFontBaked(size);
    ImFontGlyph* lower = baked->FindGlyph('e');
    ImFontGlyph* capital = baked->FindGlyph('E');
    check(lower != nullptr && capital != nullptr && lower->Visible && capital->Visible, "e and E have glyphs");
    if (lower != nullptr && capital != nullptr)
    {
        check(std::fabs(lower->X0 - capital->X0) < 0.001f && std::fabs(lower->X1 - capital->X1) < 0.001f &&
                  std::fabs(lower->Y0 - capital->Y0) < 0.001f && std::fabs(lower->Y1 - capital->Y1) < 0.001f,
              "lowercase draws as its capital");
        // Capitals about 6 retro pixels tall, baseline on the pixel font's row.
        float height = (capital->Y1 - capital->Y0) / 3.0f;
        check(height > 5.0f && height < 7.5f, "capitals stand about 6 retro pixels tall");
        check(capital->Y1 / 3.0f <= 8.0f && capital->Y0 >= 0.0f, "a capital sits inside the 8-pixel line");
        float center = (capital->X0 + capital->X1) * 0.5f;
        check(std::fabs(center - 9.0f) < 1.5f, "the glyph is centered in its 6-pixel cell");
    }
    // The symbols come from the pixel font: the same box as its own.
    ImFontBaked* pixel_baked = pixel->GetFontBaked(size);
    ImFontGlyph* arrow = baked->FindGlyph(0x25B2);
    ImFontGlyph* pixel_arrow = pixel_baked->FindGlyph(0x25B2);
    check(arrow != nullptr && pixel_arrow != nullptr && std::fabs(arrow->X1 - pixel_arrow->X1) < 0.001f &&
              std::fabs(arrow->Y1 - pixel_arrow->Y1) < 0.001f,
          "the arrows are the pixel font's");

    ImGui::DestroyContext();
    if (g_failures == 0)
    {
        std::printf("hd font: all checks passed\n");
        return 0;
    }
    return 1;
}
