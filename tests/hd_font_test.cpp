// The HD font is the pixel font drawn rounded: in a headless ImGui (no window,
// no renderer) a text measures the same in both fonts at every size, lowercase
// draws as its capital, the glyph boxes are the pixel font's, a letter's
// convex corners have intermediate alpha from block 2 up (its strokes stay
// opaque), and at block 1 the bitmap is the pixel font's own; straight
// strokes stay on the grid, and a HiDPI bake has the pixels the screen has.

#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "imgui.h"
#include "imgui_internal.h"   // the atlas rectangles, to read a glyph's bitmap back

#include "hd_font_imgui.h"
#include "hd_glyph_shape.h"
#include "hd_glyphs.h"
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

// The alpha bitmap ImGui packed for `glyph` in the atlas, copied out (width x height bytes).
static bool glyph_alpha(ImFont* font, float size, uint32_t codepoint, int32_t* width, int32_t* height, unsigned char* out,
                        int32_t out_size)
{
    ImFontBaked* baked = font->GetFontBaked(size);
    ImFontGlyph* glyph = baked->FindGlyph(static_cast<ImWchar>(codepoint));
    if (glyph == nullptr || !glyph->Visible)
    {
        return false;
    }
    ImTextureRect* rect = ImFontAtlasPackGetRect(ImGui::GetIO().Fonts, glyph->PackId);
    ImTextureData* texture = ImGui::GetIO().Fonts->TexData;
    *width = rect->w;
    *height = rect->h;
    if (*width * *height > out_size || (texture->Format != ImTextureFormat_Alpha8 && texture->Format != ImTextureFormat_RGBA32))
    {
        return false;
    }
    for (int32_t y = 0; y < *height; y++)
    {
        for (int32_t x = 0; x < *width; x++)
        {
            // Alpha8 atlases are one byte per pixel; RGBA32 ones keep the coverage in the last of four.
            unsigned char* pixel = static_cast<unsigned char*>(texture->GetPixelsAt(rect->x + x, rect->y + y));
            out[y * *width + x] = texture->Format == ImTextureFormat_Alpha8 ? pixel[0] : pixel[3];
        }
    }
    return true;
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

int main()
{
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = ImVec2(640.0f, 480.0f);
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
    ImGuiPlatformIO& platform = ImGui::GetPlatformIO();
    platform.DrawCallback_SetSamplerNearest = no_sampler;
    platform.DrawCallback_SetSamplerLinear = no_sampler;
    pixel_font_init();
    check(hd_glyphs_init(), "the HD glyph table validates");
    ImFont* pixel = pixel_font_imgui_add();
    ImFont* hd = hd_font_imgui_add();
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

    // Lowercase is its capital's glyph, and every glyph box is the pixel font's.
    for (int32_t block = 1; block <= 4; block++)
    {
        float size = PIXEL_FONT_IMGUI_UNIT * static_cast<float>(block);
        ImFontBaked* baked = hd->GetFontBaked(size);
        ImFontBaked* pixel_baked = pixel->GetFontBaked(size);
        const uint32_t codepoints[] = {'E', 'e', 0x25B2, 0x2714, 0x2630, 0x21BB, PIXEL_FONT_LINK_BMP, 0xE003, 0xC1};
        for (size_t i = 0; i < sizeof(codepoints) / sizeof(codepoints[0]); i++)
        {
            ImFontGlyph* glyph = baked->FindGlyph(static_cast<ImWchar>(codepoints[i]));
            ImFontGlyph* pixel_glyph = pixel_baked->FindGlyph(static_cast<ImWchar>(codepoints[i]));
            bool same_box = glyph != nullptr && pixel_glyph != nullptr && glyph->Visible == pixel_glyph->Visible &&
                            std::fabs(glyph->X0 - pixel_glyph->X0) < 0.001f && std::fabs(glyph->X1 - pixel_glyph->X1) < 0.001f &&
                            std::fabs(glyph->Y0 - pixel_glyph->Y0) < 0.001f && std::fabs(glyph->Y1 - pixel_glyph->Y1) < 0.001f &&
                            std::fabs(glyph->AdvanceX - pixel_glyph->AdvanceX) < 0.001f;
            check(same_box, "the glyph box and advance are the pixel font's");
        }
        ImFontGlyph* lower = baked->FindGlyph('e');
        ImFontGlyph* capital = baked->FindGlyph('E');
        check(lower != nullptr && capital != nullptr &&
                  std::fabs(lower->X0 - capital->X0) < 0.001f && std::fabs(lower->Y1 - capital->Y1) < 0.001f,
              "lowercase draws as its capital");
        unsigned char lower_alpha[40 * 4 * 4 * 8] = {};
        unsigned char capital_alpha[40 * 4 * 4 * 8] = {};
        int32_t width = 0;
        int32_t height = 0;
        int32_t other_width = 0;
        int32_t other_height = 0;
        bool got_lower = glyph_alpha(hd, size, 'e', &width, &height, lower_alpha, sizeof(lower_alpha));
        bool got_capital = glyph_alpha(hd, size, 'E', &other_width, &other_height, capital_alpha, sizeof(capital_alpha));
        check(got_lower && got_capital && width == other_width && height == other_height &&
                  std::memcmp(lower_alpha, capital_alpha, static_cast<size_t>(width * height)) == 0,
              "lowercase has its capital's bitmap");
    }

    // The bitmaps: 'I' is a plain 5-wide slab with serifs, 'O' a ring; use "E": its stem is
    // three wide in the middle. Look at the whole bitmap instead of guessing the shape.
    for (int32_t block = 1; block <= 4; block++)
    {
        float size = PIXEL_FONT_IMGUI_UNIT * static_cast<float>(block);
        unsigned char hd_alpha[PIXEL_FONT_GLYPH_WIDTH * 4 * PIXEL_FONT_CELL_HEIGHT * 4] = {};
        unsigned char pixel_alpha[PIXEL_FONT_GLYPH_WIDTH * 4 * PIXEL_FONT_CELL_HEIGHT * 4] = {};
        int32_t width = 0;
        int32_t height = 0;
        int32_t pixel_width = 0;
        int32_t pixel_height = 0;
        bool got_hd = glyph_alpha(hd, size, 'E', &width, &height, hd_alpha, sizeof(hd_alpha));
        bool got_pixel = glyph_alpha(pixel, size, 'E', &pixel_width, &pixel_height, pixel_alpha, sizeof(pixel_alpha));
        check(got_hd && got_pixel && width == pixel_width && height == pixel_height, "E has a bitmap in both fonts");
        if (!got_hd || !got_pixel)
        {
            continue;
        }
        if (block == 1)
        {
            check(std::memcmp(hd_alpha, pixel_alpha, static_cast<size_t>(width * height)) == 0,
                  "at block 1 the HD bitmap is the pixel font's");
            continue;
        }
        // Where the pixel font is lit the HD font is opaque or (a corner) partly; where it is
        // off the HD font is clear, apart from the fillets in inner corners.
        int32_t partial = 0;
        int32_t opaque_where_lit = 0;
        int32_t lit = 0;
        for (int32_t i = 0; i < width * height; i++)
        {
            if (hd_alpha[i] > 0 && hd_alpha[i] < 255)
            {
                partial++;
            }
            if (pixel_alpha[i] != 0)
            {
                lit++;
                if (hd_alpha[i] == 255)
                {
                    opaque_where_lit++;
                }
            }
        }
        check(partial > 0, "the rounded corners have intermediate alpha");
        check(opaque_where_lit * 10 > lit * 7, "most of the strokes are fully opaque");
        // The glyph's top left pixel is a convex corner of the E: cut, not full.
        int32_t top = 2 * block;   // the letter starts on row 2 of the cell
        check(hd_alpha[top * width] < 255, "the top left corner of the E is rounded off");
        // The middle of a stroke is solid: the top bar of the E, halfway along and down.
        check(hd_alpha[(top + block / 2) * width + 2 * block] == 255, "the middle of a stroke is opaque");
    }

    // The hand-drawn glyphs: 'O' is round (ink at its top centre, none at its four corner half
    // pixels), 'A' has no single-pixel peak, and block 1 is the pixel font's bitmap.
    {
        uint16_t cell[HD_CELL_ROWS] = {};
        check(hd_glyph_rows('A', cell), "A is hand-drawn");
        int32_t lit = 0;
        for (int32_t x = 0; x < HD_GLYPH_COLUMNS; x++)
        {
            lit += (cell[HD_MARK_ROWS] >> x) & 1;
        }
        check(lit >= 4, "the top row of the A has at least 4 lit half pixels");
        check(hd_glyph_count() > 60, "the table has the letters, digits and punctuation");
        check(!hd_glyph_rows(0x4E2D, cell), "a glyph neither font has falls back");
        check(hd_glyph_rows(0xC1, cell) && cell[0] != 0 && cell[HD_MARK_ROWS + 6] == 0x3FF,
              "an accented capital is the rounded A with the pixel font's mark above");
        check(hd_glyph_rows('a', cell) && cell[HD_MARK_ROWS + 6] == 0x3FF, "lowercase is its capital");
    }
    // Everything the pixel font can draw is hand-drawn in the HD font: no fallback left.
    {
        for (uint32_t i = 0; i < pixel_font_glyph_count(); i++)
        {
            uint32_t codepoint = pixel_font_glyph_codepoint(i);
            if (!hd_glyph_drawn(codepoint))
            {
                std::printf("FAILED: U+%04X has no hand-drawn HD glyph\n", static_cast<unsigned>(codepoint));
                g_failures++;
            }
        }
        // Aliases (not in the pixel font's list), lowercase, and the spinner frames.
        const uint32_t more[] = {0xA0, PIXEL_FONT_LINK_BMP, 0x2018, 0x201D, 0x2013, 0x131, 'a', 0xE9, 0xE6, 0xF8, 0xFF, 0x153};
        for (size_t i = 0; i < sizeof(more) / sizeof(more[0]); i++)
        {
            check(hd_glyph_drawn(more[i]), "an alias or lowercase letter is hand-drawn");
        }
        for (uint32_t frame = 0; frame < PIXEL_FONT_SPINNER_FRAMES; frame++)
        {
            check(hd_glyph_drawn(PIXEL_FONT_SPINNER_FIRST + frame), "every spinner frame is hand-drawn");
        }
        check(!hd_glyph_drawn(0x4E2D), "an unknown character is not hand-drawn");
        // The ring is a shape, a capital's size (on the capitals' rows): at rest
        // solid all round, each frame the same ring with more of it solid and
        // the rest faint.
        {
            constexpr int32_t RING_BLOCK = 4;
            constexpr int32_t W = PIXEL_FONT_RING_WIDTH * RING_BLOCK;
            constexpr int32_t H = PIXEL_FONT_CELL_HEIGHT * RING_BLOCK;
            unsigned char rest[W * H] = {};
            hd_glyph_shape_draw(PIXEL_FONT_HOLD_RING, static_cast<float>(RING_BLOCK), W, H, rest);
            int32_t rest_solid = 0;
            int32_t rest_top = H;
            int32_t rest_bottom = -1;
            for (int32_t i = 0; i < W * H; i++)
            {
                rest_solid += rest[i] > 200 ? 1 : 0;
                rest_top = rest[i] > 0 && i / W < rest_top ? i / W : rest_top;
                rest_bottom = rest[i] > 0 && i / W > rest_bottom ? i / W : rest_bottom;
            }
            check(rest_solid > 0, "the ring at rest is drawn, solid");
            check(rest_top >= 2 * RING_BLOCK && rest_bottom < (2 + PIXEL_FONT_GLYPH_HEIGHT) * RING_BLOCK &&
                      rest_bottom - rest_top + 1 > (PIXEL_FONT_GLYPH_HEIGHT - 1) * RING_BLOCK,
                  "the ring is a capital's height, on the capitals' rows");
            int32_t previous_solid = 0;
            for (uint32_t frame = 0; frame < PIXEL_FONT_SPINNER_FRAMES; frame++)
            {
                unsigned char ring[W * H] = {};
                hd_glyph_shape_draw(PIXEL_FONT_SPINNER_FIRST + frame, static_cast<float>(RING_BLOCK), W, H, ring);
                int32_t solid = 0;
                bool same_place = true;
                for (int32_t i = 0; i < W * H; i++)
                {
                    solid += ring[i] > 200 ? 1 : 0;
                    same_place = same_place && (ring[i] > 0) == (rest[i] > 0);
                }
                check(same_place, "every ring frame lights the same pixels as the ring at rest");
                check(solid > previous_solid && solid < rest_solid, "each ring frame fills more of the ring");
                previous_solid = solid;
            }
        }
        // The spinner fills: each frame has every half pixel of the one before, and one more sector.
        uint16_t previous[HD_CELL_ROWS] = {};
        int32_t previous_lit = 0;
        for (uint32_t frame = 0; frame < PIXEL_FONT_SPINNER_FRAMES; frame++)
        {
            uint16_t current[HD_CELL_ROWS] = {};
            hd_glyph_rows(PIXEL_FONT_SPINNER_FIRST + frame, current);
            int32_t lit = 0;
            bool superset = true;
            for (int32_t y = 0; y < HD_CELL_ROWS; y++)
            {
                superset = superset && (current[y] & previous[y]) == previous[y];
                for (int32_t x = 0; x < HD_GLYPH_COLUMNS; x++)
                {
                    lit += (current[y] >> x) & 1;
                }
                previous[y] = current[y];
            }
            check(superset && lit > previous_lit, "each spinner frame lights more of the ring than the one before");
            previous_lit = lit;
        }
    }
    for (int32_t block = 1; block <= 5; block++)
    {
        float size = PIXEL_FONT_IMGUI_UNIT * static_cast<float>(block);
        unsigned char hd_alpha[PIXEL_FONT_GLYPH_WIDTH * 5 * PIXEL_FONT_CELL_HEIGHT * 5] = {};
        unsigned char pixel_alpha[PIXEL_FONT_GLYPH_WIDTH * 5 * PIXEL_FONT_CELL_HEIGHT * 5] = {};
        int32_t width = 0;
        int32_t height = 0;
        int32_t pixel_width = 0;
        int32_t pixel_height = 0;
        bool got_hd = glyph_alpha(hd, size, 'O', &width, &height, hd_alpha, sizeof(hd_alpha));
        bool got_pixel = glyph_alpha(pixel, size, 'O', &pixel_width, &pixel_height, pixel_alpha, sizeof(pixel_alpha));
        check(got_hd && got_pixel && width == pixel_width && height == pixel_height, "O has a bitmap in both fonts");
        if (!got_hd || !got_pixel)
        {
            continue;
        }
        if (block == 1)
        {
            check(std::memcmp(hd_alpha, pixel_alpha, static_cast<size_t>(width * height)) == 0,
                  "at block 1 the O is the pixel font's");
            continue;
        }
        int32_t top = 2 * block;                  // the letter starts on row 2 of the cell
        int32_t bottom = top + 5 * block - 1;     // its last window row
        int32_t right = 5 * block - 1;
        check(hd_alpha[top * width + right / 2] > 0, "the O has ink at its top centre");
        check(hd_alpha[top * width] == 0 && hd_alpha[top * width + right] == 0 && hd_alpha[bottom * width] == 0 &&
                  hd_alpha[bottom * width + right] == 0,
              "the O has no ink at its four corners (round)");
    }

    // The smoothing keeps straight strokes on the grid: the H's left stem (two
    // half pixels) is solid across its width and nothing leaks past it.
    for (int32_t block = 2; block <= 4; block++)
    {
        int32_t width = PIXEL_FONT_GLYPH_WIDTH * block;
        int32_t height = PIXEL_FONT_CELL_HEIGHT * block;
        unsigned char alpha[PIXEL_FONT_GLYPH_WIDTH * 4 * PIXEL_FONT_CELL_HEIGHT * 4] = {};
        hd_glyph_shape_draw('H', static_cast<float>(block), width, height, alpha);
        int32_t middle = 3 * block;   // half row 6: clear of the rounded top and the crossbar's fillet
        bool solid = true;
        for (int32_t x = 0; x < block; x++)
        {
            solid = solid && alpha[middle * width + x] == 255;
        }
        check(solid, "the H's stem is solid across its width");
        check(alpha[middle * width + block] == 0, "nothing of the H's stem leaks past its edge");
    }

    // On a HiDPI display ImGui bakes the font at the display's density: the
    // bitmap is drawn at that size, while the glyph keeps the UI's box.
    {
        ImFontBaked* baked = hd->GetFontBaked(PIXEL_FONT_IMGUI_UNIT * 2.0f, 2.0f);
        ImFontGlyph* glyph = baked->FindGlyph('E');
        ImTextureRect* rect = glyph != nullptr && glyph->Visible ? ImFontAtlasPackGetRect(io.Fonts, glyph->PackId) : nullptr;
        check(glyph != nullptr && std::fabs(glyph->X1 - glyph->X0 - 10.0f) < 0.001f &&
                  std::fabs(glyph->Y1 - glyph->Y0 - 16.0f) < 0.001f && std::fabs(glyph->AdvanceX - 12.0f) < 0.001f,
              "at density 2 the glyph keeps block 2's box and advance");
        check(rect != nullptr && rect->w == 20 && rect->h == 32, "at density 2 the bitmap has twice the pixels");
    }

    ImGui::DestroyContext();
    if (g_failures == 0)
    {
        std::printf("hd font: all checks passed\n");
        return 0;
    }
    return 1;
}
