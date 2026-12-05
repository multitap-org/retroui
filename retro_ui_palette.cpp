// The built-in themes (THEMES), the palette in use and how it is set, pushed and
// popped, the danger twin of a palette and the palette as ImGui's style colors.
// The other parts of the UI are listed in retro_ui.h.

#include "retro_ui.h"

#include <cmath>

#include "imgui.h"

#include "retro_ui_internal.h"

// --- The built-in themes ----------------------------------------------------

// The built-in themes (0xAARRGGBB). No element's face is the color of what
// it sits on (Andrés, 2026-11-26: a button the screen's color is only its
// label): checked by tests/theme_contrast_test.cpp.
static const RetroUiPalette THEMES[] = {
    // BLUE: piccolo's colors, navy blue, the default; no drop shadows on windows.
    {
        .background = 0xFF34507Cu,
        .shadows = false,
        .bar_face = 0xFF34507Cu,
        .bar_center = 0xFF34507Cu,
        .bar_light = 0xFF5878A8u,
        .bar_dark = 0xFF1A2840u,
        .menu_boxes = false,
        .menu_box_face = 0xFF34507Cu,
        .menu_box_light = 0xFF5878A8u,
        .menu_box_dark = 0xFF5878A8u,
        .menu_face = 0xFF2A4068u,
        .panel_face = 0xFF2A4068u,
        .panel_light = 0xFF5878A8u,
        .panel_dark = 0xFF101828u,
        .field_face = 0xFF1E2E4Cu,
        .field_hover = 0xFF26385Cu,
        .highlight = 0xFF7090C8u,
        .text = 0xFFE0E6F0u,
        .text_highlight = 0xFFFFFFFFu,
        .text_disabled = 0xFF8090B0u,
        .text_shadow = 0xFF101828u,
        .title_top = 0xFF34507Cu,
        .title_bottom = 0xFF34507Cu,
        .check = 0xFFFFFFFFu,
        .section = 0xFFE0E6F0u,
        .button_face = 0xFF4A6898u,
        .button_light = 0xFF4A6898u,
        .button_dark = 0xFF4A6898u,
        .button_text = 0xFFE0E6F0u,
        .field_text = 0xFFE0E6F0u,
        .theme_cursor = false,
        .cursor = 0xFF8CB4F0u,
        .button_bottom = 0xFF4A6898u,
        .cursor_edge = 0xFF8CB4F0u,
        .lit = 0xFFFFDC50U, .lit_done = 0xFF8CB4F0U,
        .pad_background = 0xFF000000U,
        .pad_dpad = 0xFF4A6898U, .pad_dpad_held = 0xFFFFDC50U, .pad_dpad_text = 0xFFFFFFFFU,
        .pad_a = 0xFF4A6898U, .pad_a_held = 0xFFFFDC50U, .pad_a_text = 0xFFFFFFFFU,
        .pad_b = 0xFF4A6898U, .pad_b_held = 0xFFFFDC50U, .pad_b_text = 0xFFFFFFFFU,
        .pad_x = 0xFF4A6898U, .pad_x_held = 0xFFFFDC50U, .pad_x_text = 0xFFFFFFFFU,
        .pad_y = 0xFF4A6898U, .pad_y_held = 0xFFFFDC50U, .pad_y_text = 0xFFFFFFFFU,
        .pad_shoulder = 0xFF4A6898U, .pad_shoulder_held = 0xFFFFDC50U, .pad_shoulder_text = 0xFFFFFFFFU,
        .pad_stick = 0xFF4A6898U, .pad_stick_held = 0xFFFFDC50U, .pad_stick_nub = 0xFF8CB4F0U,
        .pad_center = 0xFF4A6898U, .pad_center_held = 0xFFFFDC50U, .pad_center_text = 0xFFFFFFFFU,
        .pad_border = 0xFF8CB4F0U,
        .background_transparency = 40u,
        .pad_fill = 20u, .pad_border_opacity = 50u, .pad_labels = 70u, .pad_background_opacity = 100u,
    },
    // ATOMIC PURPLE: the GameCube controller in indigo (Andrés, 2026-11-27):
    // indigo windows, the C-stick's yellow on headings and checks; on the pad
    // a green A, a red B, light grey X and Y, grey d-pad, stick and START,
    // lighter indigo shoulders. No drop shadows on windows.
    {
        .background = 0xFF4B3E85u,
        .shadows = false,
        .bar_face = 0xFF4B3E85u,
        .bar_center = 0xFF4B3E85u,
        .bar_light = 0xFF7466B0u,
        .bar_dark = 0xFF262046u,
        .menu_boxes = false,
        .menu_box_face = 0xFF4B3E85u,
        .menu_box_light = 0xFF7466B0u,
        .menu_box_dark = 0xFF7466B0u,
        .menu_face = 0xFF3E3370u,
        .panel_face = 0xFF3E3370u,
        .panel_light = 0xFF7466B0u,
        .panel_dark = 0xFF1A1530u,
        .field_face = 0xFF2E2656u,
        .field_hover = 0xFF392F66u,
        .highlight = 0xFF8F80D0u,
        .text = 0xFFE6E3F2u,
        .text_highlight = 0xFFFFFFFFu,
        .text_disabled = 0xFF9890B8u,
        .text_shadow = 0xFF1A1530u,
        .title_top = 0xFF4B3E85u,
        .title_bottom = 0xFF4B3E85u,
        .check = 0xFFF5C518u,
        .section = 0xFFF5C518u,
        .button_face = 0xFF5E50A0u,
        .button_light = 0xFF5E50A0u,
        .button_dark = 0xFF5E50A0u,
        .button_text = 0xFFE6E3F2u,
        .field_text = 0xFFE6E3F2u,
        .theme_cursor = false,
        .cursor = 0xFFB4A8F0u,
        .button_bottom = 0xFF5E50A0u,
        .cursor_edge = 0xFFB4A8F0u,
        .lit = 0xFFF5C518U, .lit_done = 0xFF8F80D0U,
        .pad_background = 0xFF4B3E85U,
        .pad_dpad = 0xFF9A98A6U, .pad_dpad_held = 0xFFC8C6D2U, .pad_dpad_text = 0xFF262046U,
        .pad_a = 0xFF27A866U, .pad_a_held = 0xFF5CD394U, .pad_a_text = 0xFFFFFFFFU,
        .pad_b = 0xFFE03A2EU, .pad_b_held = 0xFFFF7468U, .pad_b_text = 0xFFFFFFFFU,
        .pad_x = 0xFFC8C6D2U, .pad_x_held = 0xFFE8E6F0U, .pad_x_text = 0xFF4B3E85U,
        .pad_y = 0xFFC8C6D2U, .pad_y_held = 0xFFE8E6F0U, .pad_y_text = 0xFF4B3E85U,
        .pad_shoulder = 0xFF7466B0U, .pad_shoulder_held = 0xFF9C90D6U, .pad_shoulder_text = 0xFFFFFFFFU,
        .pad_stick = 0xFF8C8A96U, .pad_stick_held = 0xFFB0AEBAU, .pad_stick_nub = 0xFFD8D6E0U,
        .pad_center = 0xFF8C8A96U, .pad_center_held = 0xFFB0AEBAU, .pad_center_text = 0xFF262046U,
        .pad_border = 0xFF262046U,
        .background_transparency = 40u,
        .pad_fill = 80u, .pad_border_opacity = 80u, .pad_labels = 80u, .pad_background_opacity = 100u,
    },
    // ZSNES: purple background, a deep blue gradient bar with grey boxes
    // behind the menu titles, grey menus with a magenta highlight, blue
    // windows with black fields, drop shadows everywhere.
    {
        .background = 0xFF422D84u,
        .shadows = true,
        .bar_face = 0xFF002D8Cu,
        .bar_center = 0xFF0049FFu,
        .bar_light = 0xFF0049FFu,
        .bar_dark = 0xFF001A5Cu,
        .menu_boxes = true,
        .menu_box_face = 0xFF5B5552u,
        .menu_box_light = 0xFF7B7573u,
        .menu_box_dark = 0xFF3A3531u,
        .menu_face = 0xFF5B5D5Bu,
        .panel_face = 0xFF2120ACu,
        .panel_light = 0xFF3439BAu,
        .panel_dark = 0xFF00008Cu,
        .field_face = 0xFF000000u,
        .field_hover = 0xFF101060u,
        .highlight = 0xFFA50052u,
        .text = 0xFFCECFCEu,
        .text_highlight = 0xFFFFFFFFu,
        .text_disabled = 0xFF8C8682u,
        .text_shadow = 0xFF292521u,
        .title_top = 0xFF7C76A6u,
        .title_bottom = 0xFF383C5Fu,
        .check = 0xFFB01818u,
        .section = 0xFF9C9C68u,
        .button_face = 0xFF7C76A6u,
        .button_light = 0xFFA29EC8u,
        .button_dark = 0xFF262840u,
        .button_text = 0xFFCECFCEu,
        .field_text = 0xFF00E000u,
        .theme_cursor = true,
        .cursor = 0xFFF56F37u,
        .button_bottom = 0xFF383C5Fu,
        .cursor_edge = 0xFFF64D25u,
        .lit = 0xFFFFDC50U, .lit_done = 0xFF9C9C68U,
        .pad_background = 0xFF000000U,
        .pad_dpad = 0xFF7C76A6U, .pad_dpad_held = 0xFFFFDC50U, .pad_dpad_text = 0xFFFFFFFFU,
        .pad_a = 0xFF7C76A6U, .pad_a_held = 0xFFFFDC50U, .pad_a_text = 0xFFFFFFFFU,
        .pad_b = 0xFF7C76A6U, .pad_b_held = 0xFFFFDC50U, .pad_b_text = 0xFFFFFFFFU,
        .pad_x = 0xFF7C76A6U, .pad_x_held = 0xFFFFDC50U, .pad_x_text = 0xFFFFFFFFU,
        .pad_y = 0xFF7C76A6U, .pad_y_held = 0xFFFFDC50U, .pad_y_text = 0xFFFFFFFFU,
        .pad_shoulder = 0xFF7C76A6U, .pad_shoulder_held = 0xFFFFDC50U, .pad_shoulder_text = 0xFFFFFFFFU,
        .pad_stick = 0xFF7C76A6U, .pad_stick_held = 0xFFFFDC50U, .pad_stick_nub = 0xFFA29EC8U,
        .pad_center = 0xFF7C76A6U, .pad_center_held = 0xFFFFDC50U, .pad_center_text = 0xFFFFFFFFU,
        .pad_border = 0xFFA29EC8U,
        .background_transparency = 40u,
        .pad_fill = 20u, .pad_border_opacity = 50u, .pad_labels = 70u, .pad_background_opacity = 100u,
    },
    // BLACK: flat and dark, never a shadow; the menus are the bar's color.
    {
        .background = 0xFF000000u,
        .shadows = false,
        .bar_face = 0xFF1E222Au,
        .bar_center = 0xFF1E222Au,
        .bar_light = 0xFF1E222Au,
        .bar_dark = 0xFF1E222Au,
        .menu_boxes = false,
        .menu_box_face = 0xFF1E222Au,
        .menu_box_light = 0xFF1E222Au,
        .menu_box_dark = 0xFF1E222Au,
        .menu_face = 0xFF1E222Au,
        .panel_face = 0xFF262B34u,
        .panel_light = 0xFF333944u,
        .panel_dark = 0xFF15181Du,
        .field_face = 0xFF181B21u,
        .field_hover = 0xFF222630u,
        .highlight = 0xFF3D7BD9u,
        .text = 0xFFE6E9EFu,
        .text_highlight = 0xFFFFFFFFu,
        .text_disabled = 0xFF7D8494u,
        .text_shadow = 0xFF0F1115u,
        .title_top = 0xFF1E222Au,
        .title_bottom = 0xFF1E222Au,
        .check = 0xFFFFFFFFu,
        .section = 0xFFE6E9EFu,
        .button_face = 0xFF2E3440u,
        .button_light = 0xFF2E3440u,
        .button_dark = 0xFF2E3440u,
        .button_text = 0xFFE6E9EFu,
        .field_text = 0xFFE6E9EFu,
        .theme_cursor = false,
        .cursor = 0xFFB4BAC6u,
        .button_bottom = 0xFF2E3440u,
        .cursor_edge = 0xFFB4BAC6u,
        .lit = 0xFFFFDC50U, .lit_done = 0xFF8A93A6U,
        .pad_background = 0xFF000000U,
        .pad_dpad = 0xFF2E3440U, .pad_dpad_held = 0xFFFFDC50U, .pad_dpad_text = 0xFFFFFFFFU,
        .pad_a = 0xFF2E3440U, .pad_a_held = 0xFFFFDC50U, .pad_a_text = 0xFFFFFFFFU,
        .pad_b = 0xFF2E3440U, .pad_b_held = 0xFFFFDC50U, .pad_b_text = 0xFFFFFFFFU,
        .pad_x = 0xFF2E3440U, .pad_x_held = 0xFFFFDC50U, .pad_x_text = 0xFFFFFFFFU,
        .pad_y = 0xFF2E3440U, .pad_y_held = 0xFFFFDC50U, .pad_y_text = 0xFFFFFFFFU,
        .pad_shoulder = 0xFF2E3440U, .pad_shoulder_held = 0xFFFFDC50U, .pad_shoulder_text = 0xFFFFFFFFU,
        .pad_stick = 0xFF2E3440U, .pad_stick_held = 0xFFFFDC50U, .pad_stick_nub = 0xFFB4BAC6U,
        .pad_center = 0xFF2E3440U, .pad_center_held = 0xFFFFDC50U, .pad_center_text = 0xFFFFFFFFU,
        .pad_border = 0xFFB4BAC6U,
        .background_transparency = 40u,
        .pad_fill = 20u, .pad_border_opacity = 50u, .pad_labels = 70u, .pad_background_opacity = 100u,
    },
    // The console themes take their colors from the hardware (Andrés, 2026-11-26),
    // the plastic and the buttons, not the consoles' video palettes. Flat: no
    // shadows, no menu boxes.
    // 8-BIT GRAY: the 8-bit console: cool light grey, purplish dark grey, the
    // controller's charcoal and red.
    {
        .background = 0xFF5E5C6CU,
        .shadows = false,
        .bar_face = 0xFF1A1A1CU,
        .bar_center = 0xFF1A1A1CU,
        .bar_light = 0xFF34333CU,
        .bar_dark = 0xFFB5121BU,
        .menu_boxes = false,
        .menu_box_face = 0xFF1A1A1CU,
        .menu_box_light = 0xFFBDBDC1U,
        .menu_box_dark = 0xFFBDBDC1U,
        .menu_face = 0xFF4F4C5AU,
        .panel_face = 0xFF4F4C5AU,
        .panel_light = 0xFFBDBDC1U,
        .panel_dark = 0xFF1A1A1CU,
        .field_face = 0xFF1A1A1CU,
        .field_hover = 0xFF2A2A30U,
        .highlight = 0xFFB5121BU,
        .text = 0xFFF4F4F6U,
        .text_highlight = 0xFFFFFFFFU,
        .text_disabled = 0xFFA09EAAU,
        .text_shadow = 0xFF1A1A1CU,
        .title_top = 0xFF1A1A1CU,
        .title_bottom = 0xFF1A1A1CU,
        .check = 0xFFE86A62U,
        .section = 0xFFE86A62U,
        .button_face = 0xFF6A6876U,
        .button_light = 0xFFBDBDC1U,
        .button_dark = 0xFF34333CU,
        .button_text = 0xFFF4F4F6U,
        .field_text = 0xFFF4F4F6U,
        .theme_cursor = false,
        .cursor = 0xFFF4F4F6U,
        .button_bottom = 0xFF6A6876U,
        .cursor_edge = 0xFFB5121BU,
        .lit = 0xFFE86A62U, .lit_done = 0xFFBDBDC1U,
        .pad_background = 0xFFBDBDC1U,
        .pad_dpad = 0xFF1A1A1CU, .pad_dpad_held = 0xFF6A6876U, .pad_dpad_text = 0xFF6A6876U,
        .pad_a = 0xFFB5121BU, .pad_a_held = 0xFFE03A3EU, .pad_a_text = 0xFFF4F4F6U,
        .pad_b = 0xFFB5121BU, .pad_b_held = 0xFFE03A3EU, .pad_b_text = 0xFFF4F4F6U,
        .pad_x = 0xFFB5121BU, .pad_x_held = 0xFFE03A3EU, .pad_x_text = 0xFFF4F4F6U,
        .pad_y = 0xFFB5121BU, .pad_y_held = 0xFFE03A3EU, .pad_y_text = 0xFFF4F4F6U,
        .pad_shoulder = 0xFF1A1A1CU, .pad_shoulder_held = 0xFF6A6876U, .pad_shoulder_text = 0xFFBDBDC1U,
        .pad_stick = 0xFF1A1A1CU, .pad_stick_held = 0xFF34333CU, .pad_stick_nub = 0xFF6A6876U,
        .pad_center = 0xFF6A6876U, .pad_center_held = 0xFF1A1A1CU, .pad_center_text = 0xFFF4F4F6U,
        .pad_border = 0xFF1A1A1CU,
        .background_transparency = 40u,
        .pad_fill = 80u, .pad_border_opacity = 80u, .pad_labels = 80u, .pad_background_opacity = 100u,
    },
    // 8-BIT RED: the Famicom: its deep red, the controllers' gold plate, the
    // console's cream for text.
    {
        .background = 0xFF5E1620U,
        .shadows = false,
        .bar_face = 0xFF2E0A10U,
        .bar_center = 0xFF2E0A10U,
        .bar_light = 0xFF7E1E2AU,
        .bar_dark = 0xFFC9A55AU,
        .menu_boxes = false,
        .menu_box_face = 0xFF2E0A10U,
        .menu_box_light = 0xFFC9A55AU,
        .menu_box_dark = 0xFFC9A55AU,
        .menu_face = 0xFF7E1E2AU,
        .panel_face = 0xFF7E1E2AU,
        .panel_light = 0xFFC9A55AU,
        .panel_dark = 0xFF2E0A10U,
        .field_face = 0xFF3E0C14U,
        .field_hover = 0xFF4E1018U,
        .highlight = 0xFFC8323CU,
        .text = 0xFFE9E3D3U,
        .text_highlight = 0xFFFFFFFFU,
        .text_disabled = 0xFFB89C8CU,
        .text_shadow = 0xFF2E0A10U,
        .title_top = 0xFF8B1E2BU,
        .title_bottom = 0xFF8B1E2BU,
        .check = 0xFFC9A55AU,
        .section = 0xFFC9A55AU,
        .button_face = 0xFF9A2A34U,
        .button_light = 0xFFB84A50U,
        .button_dark = 0xFF5E1620U,
        .button_text = 0xFFE9E3D3U,
        .field_text = 0xFFE9E3D3U,
        .theme_cursor = false,
        .cursor = 0xFFE9E3D3U,
        .button_bottom = 0xFF9A2A34U,
        .cursor_edge = 0xFFC9A55AU,
        .lit = 0xFFC9A55AU, .lit_done = 0xFFD47A82U,
        .pad_background = 0xFF8B1E2BU,
        .pad_dpad = 0xFF1A1A1CU, .pad_dpad_held = 0xFF4A0C14U, .pad_dpad_text = 0xFFC9A55AU,
        .pad_a = 0xFF5A1018U, .pad_a_held = 0xFF8B1E2BU, .pad_a_text = 0xFFC9A55AU,
        .pad_b = 0xFF5A1018U, .pad_b_held = 0xFF8B1E2BU, .pad_b_text = 0xFFC9A55AU,
        .pad_x = 0xFF5A1018U, .pad_x_held = 0xFF8B1E2BU, .pad_x_text = 0xFFC9A55AU,
        .pad_y = 0xFF5A1018U, .pad_y_held = 0xFF8B1E2BU, .pad_y_text = 0xFFC9A55AU,
        .pad_shoulder = 0xFF1A1A1CU, .pad_shoulder_held = 0xFF4A0C14U, .pad_shoulder_text = 0xFFC9A55AU,
        .pad_stick = 0xFF1A1A1CU, .pad_stick_held = 0xFF4A0C14U, .pad_stick_nub = 0xFFC9A55AU,
        .pad_center = 0xFFC9A55AU, .pad_center_held = 0xFFE9E3D3U, .pad_center_text = 0xFF8B1E2BU,
        .pad_border = 0xFFC9A55AU,
        .background_transparency = 40u,
        .pad_fill = 80u, .pad_border_opacity = 80u, .pad_labels = 80u, .pad_background_opacity = 100u,
    },
    // 16-BIT GRAY A: the American 16-bit console: lavender greys, purple A and
    // B, lilac X and Y.
    {
        .background = 0xFF8E8C99U,
        .shadows = false,
        .bar_face = 0xFF3E3D45U,
        .bar_center = 0xFF3E3D45U,
        .bar_light = 0xFF6D6B7AU,
        .bar_dark = 0xFF4F3F87U,
        .menu_boxes = false,
        .menu_box_face = 0xFF3E3D45U,
        .menu_box_light = 0xFFC4C3CCU,
        .menu_box_dark = 0xFFC4C3CCU,
        .menu_face = 0xFF6D6B7AU,
        .panel_face = 0xFF6D6B7AU,
        .panel_light = 0xFFC4C3CCU,
        .panel_dark = 0xFF28272EU,
        .field_face = 0xFF302F38U,
        .field_hover = 0xFF3C3B46U,
        .highlight = 0xFF4F3F87U,
        .text = 0xFFF0F0F4U,
        .text_highlight = 0xFFFFFFFFU,
        .text_disabled = 0xFFABA9B6U,
        .text_shadow = 0xFF28272EU,
        .title_top = 0xFF3E3D45U,
        .title_bottom = 0xFF3E3D45U,
        .check = 0xFFA49FCBU,
        .section = 0xFFA49FCBU,
        .button_face = 0xFF858393U,
        .button_light = 0xFFABA9B6U,
        .button_dark = 0xFF4C4A56U,
        .button_text = 0xFFF0F0F4U,
        .field_text = 0xFFF0F0F4U,
        .theme_cursor = false,
        .cursor = 0xFFF0F0F4U,
        .button_bottom = 0xFF858393U,
        .cursor_edge = 0xFF4F3F87U,
        .lit = 0xFFA49FCBU, .lit_done = 0xFF6D6B7AU,
        .pad_background = 0xFFC4C3CCU,
        .pad_dpad = 0xFF3E3D45U, .pad_dpad_held = 0xFF6D6B7AU, .pad_dpad_text = 0xFF8E8C99U,
        .pad_a = 0xFF4F3F87U, .pad_a_held = 0xFF7563B0U, .pad_a_text = 0xFFF0F0F4U,
        .pad_b = 0xFF4F3F87U, .pad_b_held = 0xFF7563B0U, .pad_b_text = 0xFFF0F0F4U,
        .pad_x = 0xFFA49FCBU, .pad_x_held = 0xFFC6C2E4U, .pad_x_text = 0xFF3E3D45U,
        .pad_y = 0xFFA49FCBU, .pad_y_held = 0xFFC6C2E4U, .pad_y_text = 0xFF3E3D45U,
        .pad_shoulder = 0xFF8E8C99U, .pad_shoulder_held = 0xFF6D6B7AU, .pad_shoulder_text = 0xFF3E3D45U,
        .pad_stick = 0xFF3E3D45U, .pad_stick_held = 0xFF6D6B7AU, .pad_stick_nub = 0xFF8E8C99U,
        .pad_center = 0xFF3E3D45U, .pad_center_held = 0xFF6D6B7AU, .pad_center_text = 0xFFC4C3CCU,
        .pad_border = 0xFF3E3D45U,
        .background_transparency = 40u,
        .pad_fill = 80u, .pad_border_opacity = 80u, .pad_labels = 80u, .pad_background_opacity = 100u,
    },
    // 16-BIT GRAY B: the Japanese / European 16-bit console: the same greys,
    // red A, yellow B, blue X, green Y.
    {
        .background = 0xFF8E8C99U,
        .shadows = false,
        .bar_face = 0xFF3E3D45U,
        .bar_center = 0xFF3E3D45U,
        .bar_light = 0xFF6D6B7AU,
        .bar_dark = 0xFFD2232AU,
        .menu_boxes = false,
        .menu_box_face = 0xFF3E3D45U,
        .menu_box_light = 0xFFC4C3CCU,
        .menu_box_dark = 0xFFC4C3CCU,
        .menu_face = 0xFF6D6B7AU,
        .panel_face = 0xFF6D6B7AU,
        .panel_light = 0xFFC4C3CCU,
        .panel_dark = 0xFF28272EU,
        .field_face = 0xFF302F38U,
        .field_hover = 0xFF3C3B46U,
        .highlight = 0xFFD2232AU,
        .text = 0xFFF0F0F4U,
        .text_highlight = 0xFFFFFFFFU,
        .text_disabled = 0xFFABA9B6U,
        .text_shadow = 0xFF28272EU,
        .title_top = 0xFF3E3D45U,
        .title_bottom = 0xFF3E3D45U,
        .check = 0xFFF5C400U,
        .section = 0xFFF5C400U,
        .button_face = 0xFF858393U,
        .button_light = 0xFFABA9B6U,
        .button_dark = 0xFF4C4A56U,
        .button_text = 0xFFF0F0F4U,
        .field_text = 0xFFF0F0F4U,
        .theme_cursor = false,
        .cursor = 0xFFF0F0F4U,
        .button_bottom = 0xFF858393U,
        .cursor_edge = 0xFFD2232AU,
        .lit = 0xFFF5C400U, .lit_done = 0xFF6D6B7AU,
        .pad_background = 0xFFC4C3CCU,
        .pad_dpad = 0xFF3E3D45U, .pad_dpad_held = 0xFF6D6B7AU, .pad_dpad_text = 0xFF8E8C99U,
        .pad_a = 0xFFD2232AU, .pad_a_held = 0xFFEE5A5FU, .pad_a_text = 0xFFFFFFFFU,
        .pad_b = 0xFFF5C400U, .pad_b_held = 0xFFFBDD55U, .pad_b_text = 0xFF3E3D45U,
        .pad_x = 0xFF1E50A2U, .pad_x_held = 0xFF5A86D0U, .pad_x_text = 0xFFFFFFFFU,
        .pad_y = 0xFF00975AU, .pad_y_held = 0xFF4CC48CU, .pad_y_text = 0xFFFFFFFFU,
        .pad_shoulder = 0xFF8E8C99U, .pad_shoulder_held = 0xFF6D6B7AU, .pad_shoulder_text = 0xFF3E3D45U,
        .pad_stick = 0xFF3E3D45U, .pad_stick_held = 0xFF6D6B7AU, .pad_stick_nub = 0xFF8E8C99U,
        .pad_center = 0xFF3E3D45U, .pad_center_held = 0xFF6D6B7AU, .pad_center_text = 0xFFC4C3CCU,
        .pad_border = 0xFF3E3D45U,
        .background_transparency = 40u,
        .pad_fill = 80u, .pad_border_opacity = 80u, .pad_labels = 80u, .pad_background_opacity = 100u,
    },
};

static RetroUiPalette g_palette = THEMES[0];

// retro_ui_push_palette's saved palette (one level: never nested).
static RetroUiPalette g_palette_before = THEMES[0];

const RetroUiPalette* retro_ui_theme_palette(RetroUiTheme theme)
{
    uint32_t index = static_cast<uint32_t>(theme);
    return &THEMES[index < static_cast<uint32_t>(RetroUiTheme::count) ? index : 0];
}

void retro_ui_palette_swatches(const RetroUiPalette* palette, uint32_t out[RETRO_UI_SWATCHES])
{
    out[0] = palette->background;
    out[1] = palette->button_face;
    out[2] = palette->highlight;
}

// --- The danger twin --------------------------------------------------------

// ARGB -> its hue moved to red, lightness kept (HSL), alpha kept.
static uint32_t red_twin(uint32_t argb)
{
    float r = static_cast<float>((argb >> 16) & 0xFFu) / 255.0f;
    float g = static_cast<float>((argb >> 8) & 0xFFu) / 255.0f;
    float b = static_cast<float>(argb & 0xFFu) / 255.0f;
    float high = r > g ? (r > b ? r : b) : (g > b ? g : b);
    float low = r < g ? (r < b ? r : b) : (g < b ? g : b);
    float lightness = (high + low) / 2.0f;
    float delta = high - low;
    float saturation = 0.0f;
    if (delta > 0.0f)
    {
        saturation = delta / (1.0f - std::fabs(2.0f * lightness - 1.0f));
    }
    if (saturation < 0.45f)
    {
        saturation = 0.45f;   // a grey face turns red too
    }
    if (saturation > 1.0f)
    {
        saturation = 1.0f;
    }
    // Hue 350 degrees: a red with a touch of crimson, like the mockups' #682a36.
    float chroma = (1.0f - std::fabs(2.0f * lightness - 1.0f)) * saturation;
    float hue = 350.0f / 60.0f;   // sector 5: red high, blue between, green low
    float x = chroma * (1.0f - std::fabs(std::fmod(hue, 2.0f) - 1.0f));
    float m = lightness - chroma / 2.0f;
    float out_r = chroma + m;
    float out_g = m;
    float out_b = x + m;
    uint32_t red = static_cast<uint32_t>(std::lround(out_r * 255.0f));
    uint32_t green = static_cast<uint32_t>(std::lround(out_g * 255.0f));
    uint32_t blue = static_cast<uint32_t>(std::lround(out_b * 255.0f));
    return (argb & 0xFF000000u) | (red << 16) | (green << 8) | blue;
}

void retro_ui_danger_palette(const RetroUiPalette* base, RetroUiPalette* out)
{
    *out = *base;
    uint32_t* faces[] = {&out->bar_face,      &out->bar_center,   &out->bar_light,    &out->bar_dark,
                         &out->menu_box_face, &out->menu_box_light, &out->menu_box_dark, &out->menu_face,
                         &out->panel_face,    &out->panel_light,  &out->panel_dark,   &out->field_face,
                         &out->field_hover,   &out->highlight,    &out->title_top,    &out->title_bottom,
                         &out->section,       &out->button_face,  &out->button_light, &out->button_dark,
                         &out->button_bottom, &out->check};
    for (size_t i = 0; i < sizeof(faces) / sizeof(faces[0]); i++)
    {
        *faces[i] = red_twin(*faces[i]);
    }
}

// --- The palette as ImGui's colors ------------------------------------------

// A selected list entry: halfway between the highlight and the window, so
// it can be told apart from the hovered one (the highlight) next to it.
static uint32_t selected_color()
{
    uint32_t a = g_palette.highlight;
    uint32_t b = g_palette.panel_face;
    uint32_t mixed = 0xFF000000u;
    for (int shift = 0; shift <= 16; shift += 8)
    {
        uint32_t channel = (((a >> shift) & 0xFFu) + ((b >> shift) & 0xFFu)) / 2;
        mixed |= channel << shift;
    }
    return mixed;
}

void retro_ui_internal_push_theme_colors()
{
    ImGui::PushStyleColor(ImGuiCol_Text, retro_ui_color_vec4(g_palette.text));
    ImGui::PushStyleColor(ImGuiCol_TextDisabled, retro_ui_color_vec4(g_palette.text_disabled));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, retro_ui_color_vec4(g_palette.panel_face));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, retro_ui_color_vec4(g_palette.field_face));
    ImGui::PushStyleColor(ImGuiCol_PopupBg, retro_ui_color_vec4(g_palette.panel_face));
    ImGui::PushStyleColor(ImGuiCol_Border, retro_ui_color_vec4(g_palette.panel_dark));
    ImGui::PushStyleColor(ImGuiCol_TitleBg, retro_ui_color_vec4(g_palette.bar_face));
    ImGui::PushStyleColor(ImGuiCol_TitleBgActive, retro_ui_color_vec4(g_palette.bar_face));
    ImGui::PushStyleColor(ImGuiCol_TitleBgCollapsed, retro_ui_color_vec4(g_palette.bar_face));
    ImGui::PushStyleColor(ImGuiCol_MenuBarBg, retro_ui_color_vec4(g_palette.bar_face));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, retro_ui_color_vec4(g_palette.field_face));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, retro_ui_color_vec4(g_palette.field_hover));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, retro_ui_color_vec4(g_palette.field_hover));
    ImGui::PushStyleColor(ImGuiCol_Button, retro_ui_color_vec4(g_palette.button_face));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, retro_ui_color_vec4(g_palette.highlight));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, retro_ui_color_vec4(g_palette.highlight));
    ImGui::PushStyleColor(ImGuiCol_Header, retro_ui_color_vec4(selected_color()));
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, retro_ui_color_vec4(g_palette.highlight));
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, retro_ui_color_vec4(g_palette.highlight));
    ImGui::PushStyleColor(ImGuiCol_CheckMark, retro_ui_color_vec4(g_palette.text_highlight));
    // Scroll bars are drawn by retro_ui_scrollbars(); ImGui's are hidden.
    ImGui::PushStyleColor(ImGuiCol_ScrollbarBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabHovered, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabActive, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_NavCursor, retro_ui_color_vec4(g_palette.text_highlight));
    ImGui::PushStyleColor(ImGuiCol_SliderGrab, retro_ui_color_vec4(g_palette.bar_light));
    ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, retro_ui_color_vec4(g_palette.highlight));
    ImGui::PushStyleColor(ImGuiCol_Tab, retro_ui_color_vec4(g_palette.bar_dark));
    ImGui::PushStyleColor(ImGuiCol_TabHovered, retro_ui_color_vec4(g_palette.highlight));
    ImGui::PushStyleColor(ImGuiCol_TabSelected, retro_ui_color_vec4(g_palette.bar_face));
    ImGui::PushStyleColor(ImGuiCol_TabSelectedOverline, retro_ui_color_vec4(g_palette.text_highlight));
    ImGui::PushStyleColor(ImGuiCol_TabDimmed, retro_ui_color_vec4(g_palette.bar_dark));
    ImGui::PushStyleColor(ImGuiCol_TabDimmedSelected, retro_ui_color_vec4(g_palette.bar_face));
    ImGui::PushStyleColor(ImGuiCol_Separator, retro_ui_color_vec4(g_palette.panel_dark));
}

// --- The palette in use -----------------------------------------------------

void retro_ui_set_palette(const RetroUiPalette* palette)
{
    g_palette = *palette;
    // Lines drawn from the font texture would look like text to
    // retro_ui_text_shadows(); without it they are plain shapes (and the
    // UI's lines are one pixel, square, anyway).
    ImGui::GetStyle().AntiAliasedLinesUseTex = false;
    // No dimming of ImGui's own behind a modal (a question, SAVE THEME) or
    // the window switcher: the frontend draws one backdrop behind every
    // window (piccolo's BACKDROP), and a second one over it darkened the
    // screen twice (Andrés, testing round 1). ImGui reads these colors
    // when it renders, after the theme's pushed colors are gone, so they
    // are set in the style itself.
    ImGui::GetStyle().Colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
    ImGui::GetStyle().Colors[ImGuiCol_NavWindowingDimBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
}

const RetroUiPalette* retro_ui_palette()
{
    return &g_palette;
}

void retro_ui_push_palette(const RetroUiPalette* palette)
{
    g_palette_before = g_palette;
    g_palette = *palette;
    retro_ui_internal_push_theme_colors();
}

void retro_ui_pop_palette()
{
    ImGui::PopStyleColor(RETRO_UI_INTERNAL_THEME_COLOR_COUNT);
    g_palette = g_palette_before;
}
