// The built-in themes (THEMES), the palette in use and how it is set, pushed and
// popped, the danger twin of a palette and the palette as ImGui's style colors.
// The other parts of the UI are listed in retro_ui.h.

#include "retro_ui.h"

#include <cmath>

#include "imgui.h"

#include "retro_ui_context.h"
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
        .text_disabled = 0xFFA8B6D0U,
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
        .hd_font = false,
        .button_bottom = 0xFF4A6898u,
        .cursor_edge = 0xFF8CB4F0u,
        .lit = 0xFFFFDC50U, .lit_done = 0xFF8CB4F0U,
        .edge = 0xFFFFFFFFU, .button_idle = 0xFF4A6898U, .button_idle_text = 0xFFE0E6F0U,
        .face_a = 0xFF4A6898U, .face_b = 0xFF4A6898U, .face_x = 0xFF4A6898U, .face_y = 0xFF4A6898U, .control = 0xFF8CB4F0U,
        .override_core = 0xFF6C9EE8U, .override_folder = 0xFFA6C9F8U, .override_game = 0xFFE6F0FFU,
        .player_1 = 0xFF2A5AB0U, .player_2 = 0xFF6096E6U, .player_3 = 0xFFA2C6F8U, .player_4 = 0xFFEAF2FFU,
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
        .corner_radius = 0u,
    },
    // INDIGO (once ATOMIC PURPLE; the names are the GameCube's colors, Andrés,
    // 2026-12-21): the GameCube controller in indigo (Andrés, 2026-11-27):
    // indigo windows, the C-stick's yellow on headings and checks; on the pad
    // a green A, a red B, light grey X and Y, grey d-pad, stick and START,
    // lighter indigo shoulders. No drop shadows on windows. The cards (and
    // the idle buttons) are the GameCube's light grey, with dark text (Andrés,
    // 2026-12-22: "no tan oscuro").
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
        .text_disabled = 0xFFB8B0E0U,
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
        .hd_font = true,
        .button_bottom = 0xFF5E50A0u,
        .cursor_edge = 0xFFB4A8F0u,
        .lit = 0xFFF5C518U, .lit_done = 0xFF8F80D0U,
        .edge = 0xFFF5C518U, .button_idle = 0xFFB4B2BEU, .button_idle_text = 0xFF262046U,
        .face_a = 0xFF00A050U, .face_b = 0xFFD02828U, .face_x = 0xFFC8C6D2U, .face_y = 0xFFC8C6D2U, .control = 0xFFB8B0E0U,
        .override_core = 0xFFF5C518U, .override_folder = 0xFFD02828U, .override_game = 0xFF00A050U,
        .player_1 = 0xFF00A050U, .player_2 = 0xFFD02828U, .player_3 = 0xFF86DDAFU, .player_4 = 0xFFF59C96U,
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
        .corner_radius = 0u,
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
        .text_disabled = 0xFFC0C0D8U,
        .text_shadow = 0xFF292521u,
        .title_top = 0xFF7C76A6u,
        .title_bottom = 0xFF383C5Fu,
        .check = 0xFFB01818u,
        .section = 0xFFD8D8A0U,
        .button_face = 0xFF7C76A6u,
        .button_light = 0xFFA29EC8u,
        .button_dark = 0xFF262840u,
        .button_text = 0xFFFFFFFFU,
        .field_text = 0xFF00E000u,
        .theme_cursor = true,
        .cursor = 0xFFF56F37u,
        .hd_font = false,
        .button_bottom = 0xFF383C5Fu,
        .cursor_edge = 0xFFF64D25u,
        .lit = 0xFFFFDC50U, .lit_done = 0xFF9C9C68U,
        .edge = 0xFFFFFFFFU, .button_idle = 0xFF7C76A6U, .button_idle_text = 0xFFFFFFFFU,
        .face_a = 0xFFB01818U, .face_b = 0xFFB01818U, .face_x = 0xFF3439BAU, .face_y = 0xFF3439BAU, .control = 0xFFA29EC8U,
        .override_core = 0xFFFFDC50U, .override_folder = 0xFFE04040U, .override_game = 0xFF8C90F0U,
        .player_1 = 0xFFB01818U, .player_2 = 0xFF3439BAU, .player_3 = 0xFFF08078U, .player_4 = 0xFF9FA3F5U,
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
        .corner_radius = 0u,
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
        .text_disabled = 0xFFA8B0BEU,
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
        .hd_font = false,
        .button_bottom = 0xFF2E3440u,
        .cursor_edge = 0xFFB4BAC6u,
        .lit = 0xFFFFDC50U, .lit_done = 0xFF8A93A6U,
        .edge = 0xFFE6E9EFU, .button_idle = 0xFF2E3440U, .button_idle_text = 0xFFE6E9EFU,
        .face_a = 0xFF4C566AU, .face_b = 0xFF4C566AU, .face_x = 0xFF4C566AU, .face_y = 0xFF4C566AU, .control = 0xFF8A93A6U,
        .override_core = 0xFFC99A1EU, .override_folder = 0xFFFFDC50U, .override_game = 0xFFFFF0B0U,
        .player_1 = 0xFF8A6510U, .player_2 = 0xFFC99A1EU, .player_3 = 0xFFFFDC50U, .player_4 = 0xFFFFF6D0U,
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
        .corner_radius = 0u,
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
        .text_disabled = 0xFFD4D4D8U,
        .text_shadow = 0xFF1A1A1CU,
        .title_top = 0xFF1A1A1CU,
        .title_bottom = 0xFF1A1A1CU,
        .check = 0xFFE86A62U,
        .section = 0xFFF4A09AU,
        .button_face = 0xFF6A6876U,
        .button_light = 0xFFBDBDC1U,
        .button_dark = 0xFF34333CU,
        .button_text = 0xFFF4F4F6U,
        .field_text = 0xFFF4F4F6U,
        .theme_cursor = false,
        .cursor = 0xFFF4F4F6U,
        .hd_font = false,
        .button_bottom = 0xFF6A6876U,
        .cursor_edge = 0xFFB5121BU,
        .lit = 0xFFE86A62U, .lit_done = 0xFFBDBDC1U,
        .edge = 0xFFF4F4F6U, .button_idle = 0xFF6A6876U, .button_idle_text = 0xFFFFFFFFU,
        .face_a = 0xFFB5121BU, .face_b = 0xFFB5121BU, .face_x = 0xFFB5121BU, .face_y = 0xFFB5121BU, .control = 0xFFBDBDC1U,
        .override_core = 0xFFE03A3EU, .override_folder = 0xFFEE7F7CU, .override_game = 0xFFF8BDBAU,
        .player_1 = 0xFFB5121BU, .player_2 = 0xFFE8565AU, .player_3 = 0xFFF29F9CU, .player_4 = 0xFFFBDAD8U,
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
        .corner_radius = 0u,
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
        .text_disabled = 0xFFE0B8BCU,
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
        .hd_font = false,
        .button_bottom = 0xFF9A2A34U,
        .cursor_edge = 0xFFC9A55AU,
        .lit = 0xFFC9A55AU, .lit_done = 0xFFD47A82U,
        .edge = 0xFFF4F4F6U, .button_idle = 0xFF9A2A34U, .button_idle_text = 0xFFFFFFFFU,
        .face_a = 0xFFC8323CU, .face_b = 0xFFC8323CU, .face_x = 0xFFC8323CU, .face_y = 0xFFC8323CU, .control = 0xFFC9A55AU,
        .override_core = 0xFFC9A55AU, .override_folder = 0xFFE8D29AU, .override_game = 0xFFFFF8E6U,
        .player_1 = 0xFF86652AU, .player_2 = 0xFFC9A55AU, .player_3 = 0xFFF0DDA0U, .player_4 = 0xFFFFFDF5U,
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
        .corner_radius = 0u,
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
        .panel_dark = 0xFF222127U,
        .field_face = 0xFF302F38U,
        .field_hover = 0xFF3C3B46U,
        .highlight = 0xFF4F3F87U,
        .text = 0xFFF0F0F4U,
        .text_highlight = 0xFFFFFFFFU,
        .text_disabled = 0xFFE0DEE8U,
        .text_shadow = 0xFF28272EU,
        .title_top = 0xFF3E3D45U,
        .title_bottom = 0xFF3E3D45U,
        .check = 0xFFA49FCBU,
        .section = 0xFFD6D2EEU,
        .button_face = 0xFF858393U,
        .button_light = 0xFFABA9B6U,
        .button_dark = 0xFF4C4A56U,
        .button_text = 0xFFF0F0F4U,
        .field_text = 0xFFF0F0F4U,
        .theme_cursor = false,
        .cursor = 0xFFF0F0F4U,
        .hd_font = false,
        .button_bottom = 0xFF858393U,
        .cursor_edge = 0xFF4F3F87U,
        .lit = 0xFFA49FCBU, .lit_done = 0xFF6D6B7AU,
        .edge = 0xFFC4C3CCU, .button_idle = 0xFFA49FCBU, .button_idle_text = 0xFF28272EU,
        // The controls in the purple: the lilac was the check boxes' own (button_idle), so no check showed (Andrés, 2026-12-15).
        .face_a = 0xFF4F3F87U, .face_b = 0xFF4F3F87U, .face_x = 0xFFA49FCBU, .face_y = 0xFFA49FCBU, .control = 0xFF4F3F87U,
        .override_core = 0xFF4F3F87U, .override_folder = 0xFF8A6FDCU, .override_game = 0xFFE4DEFAU,
        .player_1 = 0xFF4F3F87U, .player_2 = 0xFFA49FCBU, .player_3 = 0xFF8A6FDCU, .player_4 = 0xFFDDD8F5U,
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
        .corner_radius = 0u,
    },
    // 16-BIT GRAY B: the Japanese / European 16-bit console (Andrés, r2a077):
    // its own pure greys, the yellow button as the accent, the four face
    // buttons in their colors (red A, yellow B, blue X, green Y); few colors.
    {
        .background = 0xFF9A9A9AU,
        .shadows = false,
        .bar_face = 0xFF383838U,
        .bar_center = 0xFF383838U,
        .bar_light = 0xFF6A6A6AU,
        .bar_dark = 0xFF262626U,
        .menu_boxes = false,
        .menu_box_face = 0xFF383838U,
        .menu_box_light = 0xFFC8C8C8U,
        .menu_box_dark = 0xFFC8C8C8U,
        .menu_face = 0xFF6A6A6AU,
        .panel_face = 0xFF6A6A6AU,
        .panel_light = 0xFFC8C8C8U,
        .panel_dark = 0xFF242424U,
        .field_face = 0xFF2E2E2EU,
        .field_hover = 0xFF3A3A3AU,
        .highlight = 0xFF8A6E00U,
        .text = 0xFFF2F2F2U,
        .text_highlight = 0xFFFFFFFFU,
        .text_disabled = 0xFFD6D6D6U,
        .text_shadow = 0xFF242424U,
        .title_top = 0xFF383838U,
        .title_bottom = 0xFF383838U,
        .check = 0xFFF5C400U,
        .section = 0xFFF5C400U,
        .button_face = 0xFF848484U,
        .button_light = 0xFFAAAAAAU,
        .button_dark = 0xFF4A4A4AU,
        .button_text = 0xFFFFFFFFU,
        .field_text = 0xFFF2F2F2U,
        .theme_cursor = false,
        .cursor = 0xFFF2F2F2U,
        .hd_font = false,
        .button_bottom = 0xFF848484U,
        .cursor_edge = 0xFFF5C400U,
        .lit = 0xFFF5C400U, .lit_done = 0xFFC8C8C8U,
        .edge = 0xFFE0E0E0U, .button_idle = 0xFF848484U, .button_idle_text = 0xFFFFFFFFU,
        .face_a = 0xFFD2232AU, .face_b = 0xFFF5C400U, .face_x = 0xFF1E50A2U, .face_y = 0xFF00975AU, .control = 0xFFF5C400U,
        .override_core = 0xFFF5C400U, .override_folder = 0xFF1E50A2U, .override_game = 0xFF00975AU,
        .player_1 = 0xFFD2232AU, .player_2 = 0xFFF5C400U, .player_3 = 0xFF1E50A2U, .player_4 = 0xFF00975AU,
        .pad_background = 0xFFC8C8C8U,
        .pad_dpad = 0xFF383838U, .pad_dpad_held = 0xFF6A6A6AU, .pad_dpad_text = 0xFF9A9A9AU,
        .pad_a = 0xFFD2232AU, .pad_a_held = 0xFFEE5A5FU, .pad_a_text = 0xFFFFFFFFU,
        .pad_b = 0xFFF5C400U, .pad_b_held = 0xFFFBDD55U, .pad_b_text = 0xFF383838U,
        .pad_x = 0xFF1E50A2U, .pad_x_held = 0xFF5A86D0U, .pad_x_text = 0xFFFFFFFFU,
        .pad_y = 0xFF00975AU, .pad_y_held = 0xFF4CC48CU, .pad_y_text = 0xFFFFFFFFU,
        .pad_shoulder = 0xFF9A9A9AU, .pad_shoulder_held = 0xFF6A6A6AU, .pad_shoulder_text = 0xFF383838U,
        .pad_stick = 0xFF383838U, .pad_stick_held = 0xFF6A6A6AU, .pad_stick_nub = 0xFF9A9A9AU,
        .pad_center = 0xFF383838U, .pad_center_held = 0xFF6A6A6AU, .pad_center_text = 0xFFC8C8C8U,
        .pad_border = 0xFF383838U,
        .background_transparency = 40u,
        .pad_fill = 80u, .pad_border_opacity = 80u, .pad_labels = 80u, .pad_background_opacity = 100u,
        .corner_radius = 0u,
    },
    // XENON WHITE: the white console of the ring of green light (Andrés, 2026-12-05): white and silver,
    // its green; the four face buttons in their colors.
    {
        .background = 0xFFE9EAECU,
        .shadows = false,
        .bar_face = 0xFFC9CCD1U,
        .bar_center = 0xFFC9CCD1U,
        .bar_light = 0xFFF4F5F6U,
        .bar_dark = 0xFF8E949CU,
        .menu_boxes = false,
        .menu_box_face = 0xFFC9CCD1U,
        .menu_box_light = 0xFFF4F5F6U,
        .menu_box_dark = 0xFF8E949CU,
        .menu_face = 0xFFF4F5F6U,
        .panel_face = 0xFFF4F5F6U,
        .panel_light = 0xFFFFFFFFU,
        .panel_dark = 0xFF5E646EU,
        .field_face = 0xFFDCDEE2U,
        .field_hover = 0xFFCFD2D7U,
        .highlight = 0xFF3E8E1EU,
        .text = 0xFF23262BU,
        .text_highlight = 0xFFFFFFFFU,
        .text_disabled = 0xFF4E545CU,
        .text_shadow = 0xFFC8CBD0U,
        .title_top = 0xFFC9CCD1U,
        .title_bottom = 0xFFC9CCD1U,
        .check = 0xFF2F6F14U,
        .section = 0xFF2F6F14U,
        .button_face = 0xFFB9BDC4U,
        .button_light = 0xFFE2E4E7U,
        .button_dark = 0xFF8E949CU,
        .button_text = 0xFF23262BU,
        .field_text = 0xFF23262BU,
        .theme_cursor = false,
        .cursor = 0xFF3E8E1EU,
        .hd_font = true,
        .button_bottom = 0xFFB9BDC4U,
        .cursor_edge = 0xFF2F6F14U,
        .lit = 0xFF2F8A12U, .lit_done = 0xFF8AB86AU,
        .edge = 0xFF2F333AU, .button_idle = 0xFFB9BDC4U, .button_idle_text = 0xFF23262BU,
        .face_a = 0xFFD8312AU, .face_b = 0xFF3EA229U, .face_x = 0xFFE8B10FU, .face_y = 0xFF1F6FD1U, .control = 0xFF8AB86AU,
        .override_core = 0xFFE8B10FU, .override_folder = 0xFF1F6FD1U, .override_game = 0xFF3EA229U,
        .player_1 = 0xFFD8312AU, .player_2 = 0xFF3EA229U, .player_3 = 0xFFE8B10FU, .player_4 = 0xFF1F6FD1U,
        .pad_background = 0xFFF4F5F6U,
        .pad_dpad = 0xFF5E646EU, .pad_dpad_held = 0xFF8E949CU, .pad_dpad_text = 0xFFF4F5F6U,
        .pad_a = 0xFFD8312AU, .pad_a_held = 0xFF3E8E1EU, .pad_a_text = 0xFFFFFFFFU,
        .pad_b = 0xFF3EA229U, .pad_b_held = 0xFF3E8E1EU, .pad_b_text = 0xFFFFFFFFU,
        .pad_x = 0xFFE8B10FU, .pad_x_held = 0xFF3E8E1EU, .pad_x_text = 0xFFFFFFFFU,
        .pad_y = 0xFF1F6FD1U, .pad_y_held = 0xFF3E8E1EU, .pad_y_text = 0xFFFFFFFFU,
        .pad_shoulder = 0xFF8E949CU, .pad_shoulder_held = 0xFF5E646EU, .pad_shoulder_text = 0xFFF4F5F6U,
        .pad_stick = 0xFF5E646EU, .pad_stick_held = 0xFF8E949CU, .pad_stick_nub = 0xFFF4F5F6U,
        .pad_center = 0xFF5E646EU, .pad_center_held = 0xFF8E949CU, .pad_center_text = 0xFFF4F5F6U,
        .pad_border = 0xFF5E646EU,
        .background_transparency = 40u,
        .pad_fill = 80u, .pad_border_opacity = 80u, .pad_labels = 80u, .pad_background_opacity = 100u,
        .corner_radius = 0u,
    },
    // ACID BLACK: the black console with the green core (Andrés, 2026-12-05): black, its acid green; the
    // four face buttons in their colors.
    {
        .background = 0xFF101210U,
        .shadows = false,
        .bar_face = 0xFF1A1D1AU,
        .bar_center = 0xFF1A1D1AU,
        .bar_light = 0xFF2E332EU,
        .bar_dark = 0xFF5FB03AU,
        .menu_boxes = false,
        .menu_box_face = 0xFF1A1D1AU,
        .menu_box_light = 0xFF2E332EU,
        .menu_box_dark = 0xFF5FB03AU,
        .menu_face = 0xFF222622U,
        .panel_face = 0xFF222622U,
        .panel_light = 0xFF3A403AU,
        .panel_dark = 0xFF0A0C0AU,
        .field_face = 0xFF151815U,
        .field_hover = 0xFF1E221EU,
        .highlight = 0xFF2F7A12U,
        .text = 0xFFE8F0E4U,
        .text_highlight = 0xFFFFFFFFU,
        .text_disabled = 0xFFA6B4A0U,
        .text_shadow = 0xFF000000U,
        .title_top = 0xFF1A1D1AU,
        .title_bottom = 0xFF1A1D1AU,
        .check = 0xFF7DDB4AU,
        .section = 0xFF7DDB4AU,
        .button_face = 0xFF343A34U,
        .button_light = 0xFF4A524AU,
        .button_dark = 0xFF1A1D1AU,
        .button_text = 0xFFE8F0E4U,
        .field_text = 0xFFE8F0E4U,
        .theme_cursor = false,
        .cursor = 0xFF7DDB4AU,
        .hd_font = true,
        .button_bottom = 0xFF343A34U,
        .cursor_edge = 0xFF2F7A12U,
        .lit = 0xFF9BE04AU, .lit_done = 0xFF5E8A48U,
        .edge = 0xFFE8F0E4U, .button_idle = 0xFF343A34U, .button_idle_text = 0xFFE8F0E4U,
        .face_a = 0xFFD8312AU, .face_b = 0xFF3EA229U, .face_x = 0xFFE8B10FU, .face_y = 0xFF1F6FD1U, .control = 0xFF7DDB4AU,
        .override_core = 0xFFE8B10FU, .override_folder = 0xFF1F6FD1U, .override_game = 0xFF3EA229U,
        .player_1 = 0xFFD8312AU, .player_2 = 0xFF3EA229U, .player_3 = 0xFFE8B10FU, .player_4 = 0xFF1F6FD1U,
        .pad_background = 0xFF000000U,
        .pad_dpad = 0xFF343A34U, .pad_dpad_held = 0xFF5FB03AU, .pad_dpad_text = 0xFFE8F0E4U,
        .pad_a = 0xFFD8312AU, .pad_a_held = 0xFF5FB03AU, .pad_a_text = 0xFFFFFFFFU,
        .pad_b = 0xFF3EA229U, .pad_b_held = 0xFF5FB03AU, .pad_b_text = 0xFFFFFFFFU,
        .pad_x = 0xFFE8B10FU, .pad_x_held = 0xFF5FB03AU, .pad_x_text = 0xFFFFFFFFU,
        .pad_y = 0xFF1F6FD1U, .pad_y_held = 0xFF5FB03AU, .pad_y_text = 0xFFFFFFFFU,
        .pad_shoulder = 0xFF343A34U, .pad_shoulder_held = 0xFF5FB03AU, .pad_shoulder_text = 0xFFE8F0E4U,
        .pad_stick = 0xFF343A34U, .pad_stick_held = 0xFF5FB03AU, .pad_stick_nub = 0xFFE8F0E4U,
        .pad_center = 0xFF343A34U, .pad_center_held = 0xFF5FB03AU, .pad_center_text = 0xFFE8F0E4U,
        .pad_border = 0xFF7DDB4AU,
        .background_transparency = 40u,
        .pad_fill = 80u, .pad_border_opacity = 80u, .pad_labels = 80u, .pad_background_opacity = 100u,
        .corner_radius = 0u,
    },
    // DOLPHIN WHITE: the white console of the motion remote (Andrés, 2026-12-06): light grey on grey,
    // never pure white, blue accents (the earlier blue: Andrés liked it more than pure cyan); few colors.
    {
        .background = 0xFFD4D4D6U,
        .shadows = false,
        .bar_face = 0xFFC8C8CCU,
        .bar_center = 0xFFC8C8CCU,
        .bar_light = 0xFFE4E4E6U,
        .bar_dark = 0xFFA0A0A6U,
        .menu_boxes = false,
        .menu_box_face = 0xFFC8C8CCU,
        .menu_box_light = 0xFFE4E4E6U,
        .menu_box_dark = 0xFFA0A0A6U,
        .menu_face = 0xFFE4E4E6U,
        .panel_face = 0xFFE4E4E6U,
        .panel_light = 0xFFEEEEEEU,
        .panel_dark = 0xFF4A4A4EU,
        .field_face = 0xFFDADADCU,
        .field_hover = 0xFFCFCFD2U,
        .highlight = 0xFF1A7FAEU,
        .text = 0xFF38383CU,
        .text_highlight = 0xFFFFFFFFU,
        .text_disabled = 0xFF5E5E62U,
        .text_shadow = 0xFFBEBEC2U,
        .title_top = 0xFFC8C8CCU,
        .title_bottom = 0xFFC8C8CCU,
        .check = 0xFF1A7FAEU,
        .section = 0xFF1A7FAEU,
        .button_face = 0xFFD0D0D4U,
        .button_light = 0xFFECECEEU,
        .button_dark = 0xFFA0A0A6U,
        .button_text = 0xFF38383CU,
        .field_text = 0xFF38383CU,
        .theme_cursor = false,
        .cursor = 0xFF1F9AD6U,
        .hd_font = true,
        .button_bottom = 0xFFD0D0D4U,
        .cursor_edge = 0xFF1A7FAEU,
        .lit = 0xFF1F9AD6U, .lit_done = 0xFF8FC8E4U,
        .edge = 0xFF136FA0U, .button_idle = 0xFFD0D0D4U, .button_idle_text = 0xFF38383CU,
        .face_a = 0xFF9A9AA0U, .face_b = 0xFF9A9AA0U, .face_x = 0xFF9A9AA0U, .face_y = 0xFF9A9AA0U, .control = 0xFF1F9AD6U,
        .override_core = 0xFF0F5F8CU, .override_folder = 0xFF1F9AD6U, .override_game = 0xFF8AD0F2U,
        .player_1 = 0xFF0F5F8CU, .player_2 = 0xFF1F9AD6U, .player_3 = 0xFF8AD0F2U, .player_4 = 0xFFDDF3FCU,
        .pad_background = 0xFFE4E4E6U,
        .pad_dpad = 0xFF4A4A4EU, .pad_dpad_held = 0xFF34BEEDU, .pad_dpad_text = 0xFFE4E4E6U,
        .pad_a = 0xFF9A9AA0U, .pad_a_held = 0xFF34BEEDU, .pad_a_text = 0xFFE4E4E6U,
        .pad_b = 0xFF9A9AA0U, .pad_b_held = 0xFF34BEEDU, .pad_b_text = 0xFFE4E4E6U,
        .pad_x = 0xFF9A9AA0U, .pad_x_held = 0xFF34BEEDU, .pad_x_text = 0xFFE4E4E6U,
        .pad_y = 0xFF9A9AA0U, .pad_y_held = 0xFF34BEEDU, .pad_y_text = 0xFFE4E4E6U,
        .pad_shoulder = 0xFFA0A0A6U, .pad_shoulder_held = 0xFF34BEEDU, .pad_shoulder_text = 0xFFE4E4E6U,
        .pad_stick = 0xFF4A4A4EU, .pad_stick_held = 0xFF34BEEDU, .pad_stick_nub = 0xFFE4E4E6U,
        .pad_center = 0xFF4A4A4EU, .pad_center_held = 0xFF34BEEDU, .pad_center_text = 0xFFE4E4E6U,
        .pad_border = 0xFF4A4A4EU,
        .background_transparency = 40u,
        .pad_fill = 80u, .pad_border_opacity = 80u, .pad_labels = 80u, .pad_background_opacity = 100u,
        .corner_radius = 2u,
    },
    // DOLPHIN BLACK: the same console in black (Andrés, 2026-12-05): black with its celeste accents; few
    // colors.
    {
        .background = 0xFF111111U,
        .shadows = false,
        .bar_face = 0xFF1C1C1CU,
        .bar_center = 0xFF1C1C1CU,
        .bar_light = 0xFF323232U,
        .bar_dark = 0xFF0A0A0AU,
        .menu_boxes = false,
        .menu_box_face = 0xFF1C1C1CU,
        .menu_box_light = 0xFF323232U,
        .menu_box_dark = 0xFF0A0A0AU,
        .menu_face = 0xFF262626U,
        .panel_face = 0xFF262626U,
        .panel_light = 0xFF3E3E3EU,
        .panel_dark = 0xFF0A0A0AU,
        .field_face = 0xFF181818U,
        .field_hover = 0xFF202020U,
        .highlight = 0xFF1A7FAEU,
        .text = 0xFFE8E8E8U,
        .text_highlight = 0xFFFFFFFFU,
        .text_disabled = 0xFFA6A6A6U,
        .text_shadow = 0xFF000000U,
        .title_top = 0xFF1C1C1CU,
        .title_bottom = 0xFF1C1C1CU,
        .check = 0xFF34BEEDU,
        .section = 0xFF34BEEDU,
        .button_face = 0xFF383838U,
        .button_light = 0xFF4E4E4EU,
        .button_dark = 0xFF1C1C1CU,
        .button_text = 0xFFE8E8E8U,
        .field_text = 0xFFE8E8E8U,
        .theme_cursor = false,
        .cursor = 0xFF34BEEDU,
        .hd_font = true,
        .button_bottom = 0xFF383838U,
        .cursor_edge = 0xFF1A7FAEU,
        .lit = 0xFF34BEEDU, .lit_done = 0xFF4E7080U,
        .edge = 0xFFE8E8E8U, .button_idle = 0xFF383838U, .button_idle_text = 0xFFE8E8E8U,
        .face_a = 0xFF5A5A5AU, .face_b = 0xFF5A5A5AU, .face_x = 0xFF5A5A5AU, .face_y = 0xFF5A5A5AU, .control = 0xFF34BEEDU,
        .override_core = 0xFF1A82AEU, .override_folder = 0xFF34BEEDU, .override_game = 0xFFBCEDFCU,
        .player_1 = 0xFF14607FU, .player_2 = 0xFF34BEEDU, .player_3 = 0xFFA2E4F9U, .player_4 = 0xFFF2FBFFU,
        .pad_background = 0xFF000000U,
        .pad_dpad = 0xFF383838U, .pad_dpad_held = 0xFF34BEEDU, .pad_dpad_text = 0xFFE8E8E8U,
        .pad_a = 0xFF5A5A5AU, .pad_a_held = 0xFF34BEEDU, .pad_a_text = 0xFFE8E8E8U,
        .pad_b = 0xFF5A5A5AU, .pad_b_held = 0xFF34BEEDU, .pad_b_text = 0xFFE8E8E8U,
        .pad_x = 0xFF5A5A5AU, .pad_x_held = 0xFF34BEEDU, .pad_x_text = 0xFFE8E8E8U,
        .pad_y = 0xFF5A5A5AU, .pad_y_held = 0xFF34BEEDU, .pad_y_text = 0xFFE8E8E8U,
        .pad_shoulder = 0xFF383838U, .pad_shoulder_held = 0xFF34BEEDU, .pad_shoulder_text = 0xFFE8E8E8U,
        .pad_stick = 0xFF383838U, .pad_stick_held = 0xFF34BEEDU, .pad_stick_nub = 0xFFE8E8E8U,
        .pad_center = 0xFF383838U, .pad_center_held = 0xFF34BEEDU, .pad_center_text = 0xFFE8E8E8U,
        .pad_border = 0xFF34BEEDU,
        .background_transparency = 40u,
        .pad_fill = 80u, .pad_border_opacity = 80u, .pad_labels = 80u, .pad_background_opacity = 100u,
        .corner_radius = 2u,
    },
    // 32-BIT GRAY (a placeholder name, Andrés gave none): the gray 32-bit console (Andrés, 2026-12-05):
    // greys like the 16-bit ones, the four shape buttons in their pastel tones, the green of the triangle
    // as the accent; few colors.
    {
        .background = 0xFFA0A0A0U,
        .shadows = false,
        .bar_face = 0xFF3A3A3AU,
        .bar_center = 0xFF3A3A3AU,
        .bar_light = 0xFF6C6C6CU,
        .bar_dark = 0xFF262626U,
        .menu_boxes = false,
        .menu_box_face = 0xFF3A3A3AU,
        .menu_box_light = 0xFF6C6C6CU,
        .menu_box_dark = 0xFF262626U,
        .menu_face = 0xFF6C6C6CU,
        .panel_face = 0xFF6C6C6CU,
        .panel_light = 0xFFCACACAU,
        .panel_dark = 0xFF262626U,
        .field_face = 0xFF303030U,
        .field_hover = 0xFF3C3C3CU,
        .highlight = 0xFF2E7A50U,
        .text = 0xFFF2F2F2U,
        .text_highlight = 0xFFFFFFFFU,
        .text_disabled = 0xFFD8D8D8U,
        .text_shadow = 0xFF262626U,
        .title_top = 0xFF3A3A3AU,
        .title_bottom = 0xFF3A3A3AU,
        .check = 0xFF9AD8B4U,
        .section = 0xFF9AD8B4U,
        .button_face = 0xFF868686U,
        .button_light = 0xFFAAAAAAU,
        .button_dark = 0xFF4C4C4CU,
        .button_text = 0xFFFFFFFFU,
        .field_text = 0xFFF2F2F2U,
        .theme_cursor = false,
        .cursor = 0xFFF2F2F2U,
        .hd_font = false,
        .button_bottom = 0xFF868686U,
        .cursor_edge = 0xFF2E7A50U,
        .lit = 0xFF7FC9A0U, .lit_done = 0xFFCACACAU,
        .edge = 0xFFE0E0E0U, .button_idle = 0xFF868686U, .button_idle_text = 0xFFFFFFFFU,
        .face_a = 0xFFE8888FU, .face_b = 0xFF8FA8E0U, .face_x = 0xFF7FC9A0U, .face_y = 0xFFE8A6CFU, .control = 0xFF7FC9A0U,
        .override_core = 0xFFE8888FU, .override_folder = 0xFF8FA8E0U, .override_game = 0xFF7FC9A0U,
        .player_1 = 0xFFE8888FU, .player_2 = 0xFF8FA8E0U, .player_3 = 0xFF7FC9A0U, .player_4 = 0xFFE8A6CFU,
        .pad_background = 0xFFCACACAU,
        .pad_dpad = 0xFF3A3A3AU, .pad_dpad_held = 0xFF6C6C6CU, .pad_dpad_text = 0xFFA0A0A0U,
        .pad_a = 0xFFE8888FU, .pad_a_held = 0xFF6C6C6CU, .pad_a_text = 0xFFFFFFFFU,
        .pad_b = 0xFF8FA8E0U, .pad_b_held = 0xFF6C6C6CU, .pad_b_text = 0xFFFFFFFFU,
        .pad_x = 0xFF7FC9A0U, .pad_x_held = 0xFF6C6C6CU, .pad_x_text = 0xFFFFFFFFU,
        .pad_y = 0xFFE8A6CFU, .pad_y_held = 0xFF6C6C6CU, .pad_y_text = 0xFFFFFFFFU,
        .pad_shoulder = 0xFFA0A0A0U, .pad_shoulder_held = 0xFF6C6C6CU, .pad_shoulder_text = 0xFFA0A0A0U,
        .pad_stick = 0xFF3A3A3AU, .pad_stick_held = 0xFF6C6C6CU, .pad_stick_nub = 0xFFA0A0A0U,
        .pad_center = 0xFF3A3A3AU, .pad_center_held = 0xFF6C6C6CU, .pad_center_text = 0xFFA0A0A0U,
        .pad_border = 0xFF3A3A3AU,
        .background_transparency = 40u,
        .pad_fill = 80u, .pad_border_opacity = 80u, .pad_labels = 80u, .pad_background_opacity = 100u,
        .corner_radius = 0u,
    },
    // MONOLITH BLACK (a placeholder name, Andrés gave none): the black controller of the HD console
    // (Andrés, 2026-12-05): glossy black, black face buttons with their pastel symbols, the green of the
    // triangle as the accent; few colors.
    {
        .background = 0xFF0C0C0CU,
        .shadows = false,
        .bar_face = 0xFF161616U,
        .bar_center = 0xFF161616U,
        .bar_light = 0xFF2C2C2CU,
        .bar_dark = 0xFF060606U,
        .menu_boxes = false,
        .menu_box_face = 0xFF161616U,
        .menu_box_light = 0xFF2C2C2CU,
        .menu_box_dark = 0xFF060606U,
        .menu_face = 0xFF1E1E1EU,
        .panel_face = 0xFF1E1E1EU,
        .panel_light = 0xFF3A3A3AU,
        .panel_dark = 0xFF060606U,
        .field_face = 0xFF121212U,
        .field_hover = 0xFF1A1A1AU,
        .highlight = 0xFF2E7A50U,
        .text = 0xFFE8E8E8U,
        .text_highlight = 0xFFFFFFFFU,
        .text_disabled = 0xFFA8A8A8U,
        .text_shadow = 0xFF000000U,
        .title_top = 0xFF161616U,
        .title_bottom = 0xFF161616U,
        .check = 0xFF7FC9A0U,
        .section = 0xFF7FC9A0U,
        .button_face = 0xFF2E2E2EU,
        .button_light = 0xFF444444U,
        .button_dark = 0xFF161616U,
        .button_text = 0xFFE8E8E8U,
        .field_text = 0xFFE8E8E8U,
        .theme_cursor = false,
        .cursor = 0xFF7FC9A0U,
        .hd_font = true,
        .button_bottom = 0xFF2E2E2EU,
        .cursor_edge = 0xFF2E7A50U,
        .lit = 0xFF7FC9A0U, .lit_done = 0xFF4E6E5EU,
        .edge = 0xFFE8E8E8U, .button_idle = 0xFF2E2E2EU, .button_idle_text = 0xFFE8E8E8U,
        .face_a = 0xFFE8888FU, .face_b = 0xFF8FA8E0U, .face_x = 0xFF7FC9A0U, .face_y = 0xFFE8A6CFU, .control = 0xFF7FC9A0U,
        .override_core = 0xFFE8888FU, .override_folder = 0xFF8FA8E0U, .override_game = 0xFF7FC9A0U,
        .player_1 = 0xFFE8888FU, .player_2 = 0xFF8FA8E0U, .player_3 = 0xFF7FC9A0U, .player_4 = 0xFFE8A6CFU,
        .pad_background = 0xFF000000U,
        .pad_dpad = 0xFF1A1A1AU, .pad_dpad_held = 0xFF2E7A50U, .pad_dpad_text = 0xFFE8E8E8U,
        .pad_a = 0xFF1A1A1AU, .pad_a_held = 0xFF2E7A50U, .pad_a_text = 0xFFE8888FU,
        .pad_b = 0xFF1A1A1AU, .pad_b_held = 0xFF2E7A50U, .pad_b_text = 0xFF8FA8E0U,
        .pad_x = 0xFF1A1A1AU, .pad_x_held = 0xFF2E7A50U, .pad_x_text = 0xFF7FC9A0U,
        .pad_y = 0xFF1A1A1AU, .pad_y_held = 0xFF2E7A50U, .pad_y_text = 0xFFE8A6CFU,
        .pad_shoulder = 0xFF1A1A1AU, .pad_shoulder_held = 0xFF2E7A50U, .pad_shoulder_text = 0xFFE8E8E8U,
        .pad_stick = 0xFF1A1A1AU, .pad_stick_held = 0xFF2E7A50U, .pad_stick_nub = 0xFFE8E8E8U,
        .pad_center = 0xFF1A1A1AU, .pad_center_held = 0xFF2E7A50U, .pad_center_text = 0xFFE8E8E8U,
        .pad_border = 0xFF3A3A3AU,
        .background_transparency = 40u,
        .pad_fill = 80u, .pad_border_opacity = 80u, .pad_labels = 80u, .pad_background_opacity = 100u,
        .corner_radius = 0u,
    },
    // BLACK (HD): BLACK with the HD font, and its settings' cards without a face of
    // their own: the panel's color, the rows only their fields (Andrés, 2026-12-21).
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
        .text_disabled = 0xFFA8B0BEU,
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
        .hd_font = true,
        .button_bottom = 0xFF2E3440u,
        .cursor_edge = 0xFFB4BAC6u,
        .lit = 0xFFFFDC50U, .lit_done = 0xFF8A93A6U,
        .edge = 0xFFE6E9EFU, .button_idle = 0xFF1E222AU, .button_idle_text = 0xFFE6E9EFU,
        .face_a = 0xFF4C566AU, .face_b = 0xFF4C566AU, .face_x = 0xFF4C566AU, .face_y = 0xFF4C566AU, .control = 0xFF8A93A6U,
        .override_core = 0xFFC99A1EU, .override_folder = 0xFFFFDC50U, .override_game = 0xFFFFF0B0U,
        .player_1 = 0xFF8A6510U, .player_2 = 0xFFC99A1EU, .player_3 = 0xFFFFDC50U, .player_4 = 0xFFFFF6D0U,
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
        .corner_radius = 0u,
    },
    // SPICE: the same controller in its spice orange (Andrés,
    // 2026-12-21): INDIGO's shapes in burnt orange, dark enough for
    // white text; the C-stick's yellow, green A, red B, grey X, Y, d-pad; the
    // cards light grey with dark text, as INDIGO's, a warmer grey.
    {
        .background = 0xFFA4480Eu,
        .shadows = false,
        .bar_face = 0xFFA4480Eu,
        .bar_center = 0xFFA4480Eu,
        .bar_light = 0xFFD9772Eu,
        .bar_dark = 0xFF4A1F05u,
        .menu_boxes = false,
        .menu_box_face = 0xFFA4480Eu,
        .menu_box_light = 0xFFD9772Eu,
        .menu_box_dark = 0xFFD9772Eu,
        .menu_face = 0xFF8C3D0Bu,
        .panel_face = 0xFF8C3D0Bu,
        .panel_light = 0xFFD9772Eu,
        .panel_dark = 0xFF331503u,
        .field_face = 0xFF6A2D07u,
        .field_hover = 0xFF7C350Au,
        .highlight = 0xFFC0601Cu,
        .text = 0xFFF7EDE4u,
        .text_highlight = 0xFFFFFFFFu,
        .text_disabled = 0xFFF0C8A8U,
        .text_shadow = 0xFF331503u,
        .title_top = 0xFFA4480Eu,
        .title_bottom = 0xFFA4480Eu,
        .check = 0xFFF5C518u,
        .section = 0xFFF5C518u,
        .button_face = 0xFFB8540Fu,
        .button_light = 0xFFB8540Fu,
        .button_dark = 0xFFB8540Fu,
        .button_text = 0xFFF7EDE4u,
        .field_text = 0xFFF7EDE4u,
        .theme_cursor = false,
        .cursor = 0xFFF8C090u,
        .hd_font = true,
        .button_bottom = 0xFFB8540Fu,
        .cursor_edge = 0xFFF8C090u,
        .lit = 0xFFF5C518U, .lit_done = 0xFFF09A50U,
        .edge = 0xFFF5C518U, .button_idle = 0xFFBAB4AEU, .button_idle_text = 0xFF4A1F05U,
        .face_a = 0xFF00A050U, .face_b = 0xFFD02828U, .face_x = 0xFFC8C6D2U, .face_y = 0xFFC8C6D2U, .control = 0xFFF0C8A8U,
        .override_core = 0xFFF5C518U, .override_folder = 0xFFD02828U, .override_game = 0xFF00A050U,
        .player_1 = 0xFF00A050U, .player_2 = 0xFFD02828U, .player_3 = 0xFF86DDAFU, .player_4 = 0xFFF59C96U,
        .pad_background = 0xFFA4480EU,
        .pad_dpad = 0xFF9A98A6U, .pad_dpad_held = 0xFFC8C6D2U, .pad_dpad_text = 0xFF4A1F05U,
        .pad_a = 0xFF27A866U, .pad_a_held = 0xFF5CD394U, .pad_a_text = 0xFFFFFFFFU,
        .pad_b = 0xFFE03A2EU, .pad_b_held = 0xFFFF7468U, .pad_b_text = 0xFFFFFFFFU,
        .pad_x = 0xFFC8C6D2U, .pad_x_held = 0xFFE8E6F0U, .pad_x_text = 0xFFA4480EU,
        .pad_y = 0xFFC8C6D2U, .pad_y_held = 0xFFE8E6F0U, .pad_y_text = 0xFFA4480EU,
        .pad_shoulder = 0xFFD9772EU, .pad_shoulder_held = 0xFFF0A868U, .pad_shoulder_text = 0xFFFFFFFFU,
        .pad_stick = 0xFF8C8A96U, .pad_stick_held = 0xFFB0AEBAU, .pad_stick_nub = 0xFFD8D6E0U,
        .pad_center = 0xFF8C8A96U, .pad_center_held = 0xFFB0AEBAU, .pad_center_text = 0xFF4A1F05U,
        .pad_border = 0xFF4A1F05U,
        .background_transparency = 40u,
        .pad_fill = 80u, .pad_border_opacity = 80u, .pad_labels = 80u, .pad_background_opacity = 100u,
        .corner_radius = 0u,
    },
};

// All the UI's state (retro_ui_context.h). It is here because it starts with the first theme.
RetroUiContext g_retro_ui = {.palette = {.current = THEMES[0], .pushed_over = THEMES[0]}};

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
                         &out->button_bottom, &out->check,        &out->button_idle};   // (a button at rest paints button_idle when the theme has one)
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
    uint32_t a = g_retro_ui.palette.current.highlight;
    uint32_t b = g_retro_ui.palette.current.panel_face;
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
    const RetroUiPalette* palette = &g_retro_ui.palette.current;
    ImGui::PushStyleColor(ImGuiCol_Text, retro_ui_color_vec4(palette->text));
    ImGui::PushStyleColor(ImGuiCol_TextDisabled, retro_ui_color_vec4(palette->text_disabled));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, retro_ui_color_vec4(palette->panel_face));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, retro_ui_color_vec4(palette->field_face));
    ImGui::PushStyleColor(ImGuiCol_PopupBg, retro_ui_color_vec4(palette->panel_face));
    ImGui::PushStyleColor(ImGuiCol_Border, retro_ui_color_vec4(palette->panel_dark));
    ImGui::PushStyleColor(ImGuiCol_TitleBg, retro_ui_color_vec4(palette->bar_face));
    ImGui::PushStyleColor(ImGuiCol_TitleBgActive, retro_ui_color_vec4(palette->bar_face));
    ImGui::PushStyleColor(ImGuiCol_TitleBgCollapsed, retro_ui_color_vec4(palette->bar_face));
    ImGui::PushStyleColor(ImGuiCol_MenuBarBg, retro_ui_color_vec4(palette->bar_face));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, retro_ui_color_vec4(palette->field_face));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, retro_ui_color_vec4(palette->field_hover));
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, retro_ui_color_vec4(palette->field_hover));
    ImGui::PushStyleColor(ImGuiCol_Button, retro_ui_color_vec4(palette->button_face));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, retro_ui_color_vec4(palette->highlight));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, retro_ui_color_vec4(palette->highlight));
    ImGui::PushStyleColor(ImGuiCol_Header, retro_ui_color_vec4(selected_color()));
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, retro_ui_color_vec4(palette->highlight));
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, retro_ui_color_vec4(palette->highlight));
    ImGui::PushStyleColor(ImGuiCol_CheckMark, retro_ui_color_vec4(palette->text_highlight));
    // Scroll bars are drawn by retro_ui_scrollbars(); ImGui's are hidden.
    ImGui::PushStyleColor(ImGuiCol_ScrollbarBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabHovered, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabActive, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_NavCursor, retro_ui_color_vec4(palette->edge));
    ImGui::PushStyleColor(ImGuiCol_SliderGrab, retro_ui_color_vec4(palette->control));   // (a control, r2a077)
    ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, retro_ui_color_vec4(palette->highlight));
    ImGui::PushStyleColor(ImGuiCol_Tab, retro_ui_color_vec4(palette->bar_dark));
    ImGui::PushStyleColor(ImGuiCol_TabHovered, retro_ui_color_vec4(palette->highlight));
    ImGui::PushStyleColor(ImGuiCol_TabSelected, retro_ui_color_vec4(palette->bar_face));
    ImGui::PushStyleColor(ImGuiCol_TabSelectedOverline, retro_ui_color_vec4(palette->text_highlight));
    ImGui::PushStyleColor(ImGuiCol_TabDimmed, retro_ui_color_vec4(palette->bar_dark));
    ImGui::PushStyleColor(ImGuiCol_TabDimmedSelected, retro_ui_color_vec4(palette->bar_face));
    ImGui::PushStyleColor(ImGuiCol_Separator, retro_ui_color_vec4(palette->panel_dark));
}

// --- The palette in use -----------------------------------------------------

void retro_ui_set_palette(const RetroUiPalette* palette)
{
    g_retro_ui.palette.current = *palette;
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
    // The focus outline everywhere, the touch screens too (they push no
    // theme): the theme's edge, square (Andrés, r2a066 / r2a070: it was
    // ImGui's own light blue, rounded; rounding maybe one day in an HD theme).
    ImGui::GetStyle().Colors[ImGuiCol_NavCursor] = retro_ui_color_vec4(g_retro_ui.palette.current.edge);
    // Rounded corners need the UI scale, which isn't known here: they are
    // pushed with the rest of the theme (retro_ui_push_theme), and the shared
    // drawing helpers (touch_ui_face, ...) read corner_radius themselves.
    ImGui::GetStyle().FrameRounding = 0.0f;
    ImGui::GetStyle().WindowRounding = 0.0f;
    ImGui::GetStyle().ChildRounding = 0.0f;
    ImGui::GetStyle().PopupRounding = 0.0f;
    ImGui::GetStyle().GrabRounding = 0.0f;
}

const RetroUiPalette* retro_ui_palette()
{
    return &g_retro_ui.palette.current;
}

// Each channel halfway from `a` to `b`, opaque.
static uint32_t halfway(uint32_t a, uint32_t b)
{
    uint32_t mixed = 0xFF000000u;
    for (uint32_t shift = 0; shift < 24; shift += 8)
    {
        uint32_t from = (a >> shift) & 0xFFu;
        uint32_t to = (b >> shift) & 0xFFu;
        mixed |= ((from + to) / 2u) << shift;
    }
    return mixed;
}

void retro_ui_internal_card_text_begin()
{
    RetroUiPaletteState* state = &g_retro_ui.palette;
    if (state->on_card)
    {
        return;
    }
    state->on_card = true;
    state->window_text = state->current.text;
    state->window_text_disabled = state->current.text_disabled;
    state->current.text = state->current.button_idle_text;
    state->current.text_disabled = halfway(state->current.button_idle_text, state->current.button_idle);
    ImGui::PushStyleColor(ImGuiCol_Text, retro_ui_color_vec4(state->current.text));
    ImGui::PushStyleColor(ImGuiCol_TextDisabled, retro_ui_color_vec4(state->current.text_disabled));
}

uint32_t retro_ui_internal_window_text_disabled()
{
    const RetroUiPaletteState* state = &g_retro_ui.palette;
    return state->on_card ? state->window_text_disabled : state->current.text_disabled;
}

void retro_ui_internal_card_text_end()
{
    RetroUiPaletteState* state = &g_retro_ui.palette;
    if (!state->on_card)
    {
        return;
    }
    state->on_card = false;
    state->current.text = state->window_text;
    state->current.text_disabled = state->window_text_disabled;
    ImGui::PopStyleColor(2);
}

void retro_ui_set_hd_font(RetroUiFont* font)
{
    g_retro_ui.palette.hd_font = font;
}

bool retro_ui_hd_font_active()
{
    return g_retro_ui.palette.current.hd_font && g_retro_ui.palette.hd_font != nullptr;
}

ImFont* retro_ui_internal_font(ImFont* pixel_font)
{
    return retro_ui_hd_font_active() ? g_retro_ui.palette.hd_font : pixel_font;
}

void retro_ui_push_palette(const RetroUiPalette* palette)
{
    g_retro_ui.palette.pushed_over = g_retro_ui.palette.current;
    g_retro_ui.palette.current = *palette;
    retro_ui_internal_push_theme_colors();
}

void retro_ui_pop_palette()
{
    ImGui::PopStyleColor(RETRO_UI_INTERNAL_THEME_COLOR_COUNT);
    g_retro_ui.palette.current = g_retro_ui.palette.pushed_over;
}
