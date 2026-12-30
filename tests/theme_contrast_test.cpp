// The built-in themes: no element's face is the color of what it sits on
// (Andrés, 2026-11-26: in BLUE a button was the screen's color, only its
// label showed). Each pair below is an element and its surface. And text
// reads on what it sits on (Andrés, r2a069: white on dark, dark on light):
// a WCAG contrast of 4.5 for text, 3 for secondary text, labels on buttons,
// the focus edge on a widget.

#include <cmath>
#include <cstdint>
#include <cstdio>

#include "retro_ui.h"
#include "test_check.h"

static void check_apart(const char* theme, uint32_t element, uint32_t surface, const char* what)
{
    if ((element & 0x00FFFFFFu) == (surface & 0x00FFFFFFu))
    {
        std::printf("FAILED: %s: %s are both %06X\n", theme, what, element & 0x00FFFFFFu);
        g_test_failures++;
    }
}

static float luminance(uint32_t argb)
{
    float channels[3] = {static_cast<float>((argb >> 16) & 0xFFu) / 255.0f, static_cast<float>((argb >> 8) & 0xFFu) / 255.0f,
                         static_cast<float>(argb & 0xFFu) / 255.0f};
    for (int i = 0; i < 3; i++)
    {
        float c = channels[i];
        channels[i] = c <= 0.03928f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f);
    }
    return 0.2126f * channels[0] + 0.7152f * channels[1] + 0.0722f * channels[2];
}

// CIE Lab: how different two colors look, the hue too (a contrast is only their light).
static void lab(uint32_t argb, float out[3])
{
    float c[3] = {};
    for (int i = 0; i < 3; i++)
    {
        float v = static_cast<float>((argb >> (16 - 8 * i)) & 0xFFu) / 255.0f;
        c[i] = v <= 0.04045f ? v / 12.92f : std::pow((v + 0.055f) / 1.055f, 2.4f);
    }
    float xyz[3] = {(0.4124f * c[0] + 0.3576f * c[1] + 0.1805f * c[2]) / 0.95047f, 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2],
                    (0.0193f * c[0] + 0.1192f * c[1] + 0.9505f * c[2]) / 1.08883f};
    for (int i = 0; i < 3; i++)
    {
        xyz[i] = xyz[i] > 0.008856f ? std::cbrt(xyz[i]) : 7.787f * xyz[i] + 16.0f / 116.0f;
    }
    out[0] = 116.0f * xyz[1] - 16.0f;
    out[1] = 500.0f * (xyz[0] - xyz[1]);
    out[2] = 200.0f * (xyz[1] - xyz[2]);
}

static void check_differs(const char* theme, uint32_t one, uint32_t other, const char* what)
{
    constexpr float LEAST = 20.0f;
    float a[3] = {};
    float b[3] = {};
    lab(one, a);
    lab(other, b);
    float distance = std::sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]));
    if (distance < LEAST)
    {
        std::printf("FAILED: %s: %s: %06X and %06X are too alike (%.1f)\n", theme, what, one & 0x00FFFFFFu, other & 0x00FFFFFFu,
                    static_cast<double>(distance));
        g_test_failures++;
    }
}

static void check_reads(const char* theme, uint32_t text, uint32_t surface, float least, const char* what)
{
    float a = luminance(text);
    float b = luminance(surface);
    float ratio = a > b ? (a + 0.05f) / (b + 0.05f) : (b + 0.05f) / (a + 0.05f);
    if (ratio < least)
    {
        std::printf("FAILED: %s: %s: %06X on %06X is %.2f, less than %.1f\n", theme, what, text & 0x00FFFFFFu,
                    surface & 0x00FFFFFFu, static_cast<double>(ratio), static_cast<double>(least));
        g_test_failures++;
    }
}

int main()
{
    const char* names[] = {"BLUE",        "INDIGO", "ZSNES",         "BLACK",         "8-BIT GRAY",
                           "8-BIT RED",   "16-BIT GRAY A", "16-BIT GRAY B", "XENON WHITE",   "ACID BLACK",
                           "DOLPHIN WHITE", "DOLPHIN BLACK", "32-BIT GRAY", "MONOLITH BLACK", "BLACK (HD)", "SPICE"};
    static_assert(sizeof(names) / sizeof(names[0]) == static_cast<size_t>(RetroUiTheme::count), "a name for every theme");
    for (int32_t i = 0; i < static_cast<int32_t>(RetroUiTheme::count); i++)
    {
        const RetroUiPalette* p = retro_ui_theme_palette(static_cast<RetroUiTheme>(i));
        const char* name = names[i];
        check_apart(name, p->button_face, p->background, "a button and the screen");
        check_apart(name, p->button_face, p->panel_face, "a button and a window");
        check_apart(name, p->button_face, p->field_face, "a button and a field (a card)");
        check_apart(name, p->panel_face, p->background, "a window (a list row) and the screen");
        check_apart(name, p->field_face, p->panel_face, "a field and a window");
        check_apart(name, p->field_face, p->background, "a field (a card) and the screen");
        check_apart(name, p->menu_face, p->background, "a menu and the screen");
        check_apart(name, p->highlight, p->button_face, "the highlight and a button");
        check_apart(name, p->highlight, p->field_face, "the highlight and a field");
        check_apart(name, p->highlight, p->panel_face, "the highlight and a window");
        check_apart(name, p->lit, p->button_face, "a lit part and a pad's body");
        check_apart(name, p->lit_done, p->button_face, "a mapped part and a pad's body");
        check_apart(name, p->control, p->field_face, "a control (a check mark, a slider) and its field");
        // A check box is a button at rest (retro_ui_checkbox): its mark must show on it (16-BIT GRAY A's didn't).
        check_reads(name, retro_ui_check_on_palette(p, p->button_idle), p->button_idle, 1.5f, "a check mark on its box");
        check_reads(name, retro_ui_check_on_palette(p, p->field_face), p->field_face, 1.5f, "a check mark on a touch row's box");
        // A held action's ring on every button face (16-BIT GRAY A's was its idle button's own color).
        check_reads(name, retro_ui_ring_on_palette(p, p->button_idle), p->button_idle, 1.5f, "a hold ring on a button");
        check_reads(name, retro_ui_ring_on_palette(p, p->button_face), p->button_face, 1.5f, "a hold ring on a pressed button");
        check_reads(name, retro_ui_ring_on_palette(p, p->highlight), p->highlight, 1.5f, "a hold ring on the main button");
        check_reads(name, p->text, p->panel_face, 4.5f, "text on a window");
        check_reads(name, p->text, p->field_face, 4.5f, "text on a field");
        check_reads(name, p->field_text, p->field_face, 4.5f, "a field's text");
        check_reads(name, p->text, p->bar_face, 4.5f, "text on a widget's backdrop (the title bar's color)");
        check_reads(name, p->text_disabled, p->panel_face, 3.0f, "secondary text on a window");
        check_reads(name, p->text_disabled, p->field_face, 3.0f, "a greyed button's label");
        // Seen on the menu, and told from an item that can be picked (INDIGO's wasn't).
        check_reads(name, retro_ui_menu_disabled_on_palette(p), p->menu_face, 1.9f, "a greyed menu item");
        check_reads(name, p->text, retro_ui_menu_disabled_on_palette(p), 1.9f, "a menu item beside a greyed one");
        check_reads(name, p->section, p->panel_face, 3.0f, "a section title on a window");
        check_reads(name, p->button_text, p->button_face, 3.0f, "a button's label");
        check_reads(name, p->button_idle_text, p->button_idle, 3.0f, "a button's label at rest");
        check_reads(name, p->text_highlight, p->highlight, 3.0f, "text on the highlight");
        check_reads(name, p->edge, p->bar_face, 3.0f, "the focus edge on a widget");
        // The override colors: told apart, and seen on a window, a field, a card and a widget.
        const uint32_t overrides[3] = {p->override_core, p->override_folder, p->override_game};
        const uint32_t surfaces[4] = {p->panel_face, p->field_face, p->button_idle, p->bar_face};
        for (int o = 0; o < 3; o++)
        {
            check_differs(name, overrides[o], overrides[(o + 1) % 3], "two override colors");
            for (int f = 0; f < 4; f++)
            {
                check_differs(name, overrides[o], surfaces[f], "an override color and what it sits on");
            }
        }
        // The players' colors: told apart, and a label reads on each (retro_ui_color_on's pick).
        const uint32_t players[4] = {p->player_1, p->player_2, p->player_3, p->player_4};
        for (int a = 0; a < 4; a++)
        {
            for (int b = a + 1; b < 4; b++)
            {
                check_differs(name, players[a], players[b], "two players' colors");
            }
            bool dark = luminance(players[a]) > 0.35f;
            check_reads(name, dark ? p->panel_dark : p->text_highlight, players[a], 2.9f, "a label on a player's color");
        }
        // Bright text (titles, names) on any surface picks what reads (retro_ui_text_on).
        check_reads(name, retro_ui_text_on_palette(p, p->background), p->background, 4.5f, "a title on the screen");
        check_reads(name, retro_ui_text_on_palette(p, p->panel_face), p->panel_face, 4.5f, "a name on a card");
        check_reads(name, retro_ui_text_on_palette(p, p->field_face), p->field_face, 4.5f, "a name on a field");
        check_reads(name, retro_ui_text_on_palette(p, p->bar_face), p->bar_face, 4.5f, "a title on a bar");
        // The chosen tab beside the others (BLACK's were the same color).
        uint32_t chosen = retro_ui_chosen_tab_color(p);
        check_reads(name, chosen, p->bar_dark, 1.2f, "the chosen tab and the others");
        check_reads(name, p->text, chosen, 3.0f, "the chosen tab's name");
        // The rounded HD font: the themes after the 32-bit era (Andrés, 2026-12-06: "post PSX"); the
        // rounded corners stay the two DOLPHIN themes' alone.
        bool dolphin = i == static_cast<int32_t>(RetroUiTheme::dolphin_white) || i == static_cast<int32_t>(RetroUiTheme::dolphin_black);
        bool modern = dolphin || i == static_cast<int32_t>(RetroUiTheme::purple) || i == static_cast<int32_t>(RetroUiTheme::xenon_white) ||
                      i == static_cast<int32_t>(RetroUiTheme::acid_black) || i == static_cast<int32_t>(RetroUiTheme::monolith_black) ||
                      i == static_cast<int32_t>(RetroUiTheme::black_hd) || i == static_cast<int32_t>(RetroUiTheme::spice);
        if (dolphin != (p->corner_radius > 0u) || modern != p->hd_font)
        {
            std::printf("FAILED: %s: corner_radius %u, hd_font %d: the HD font is the post-32-bit themes', the corners DOLPHIN's\n",
                        name, static_cast<unsigned>(p->corner_radius), p->hd_font ? 1 : 0);
            g_test_failures++;
        }
    }
    return test_result("theme contrast");
}
