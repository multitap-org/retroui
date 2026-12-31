# retroui: the retro-style UI shared by multitap's frontends (piccolo,
# piccoletto): the 5x5 pixel font, the themes (palettes), themed Dear ImGui
# widgets, the controller picture, the ports view (tabs, DEVICES board) and the
# touch UI with the touch pads (piccoletto's screens; both frontends' pads).
# Three libraries: retroui_font (the font alone), retroui_core (what needs no
# ImGui: the RetroPad, the themes as data, the touch fingers; a frontend's
# logic links it) and retroui (everything, with ImGui; links both).
# A library: it doesn't build alone. The frontend adds hosts-common and
# frontends-common first (pad_picture draws frontends-common's input layouts)
# and defines imgui and SDL3::SDL3.

# The font alone (no ImGui, no SDL): tools that only measure or draw text,
# and the HD font's glyphs and their outlines (hd_font_imgui.cpp puts them in ImGui).
add_library(retroui_font STATIC
    pixel_font.cpp
    hd_glyphs.cpp
    hd_glyph_shape.cpp
)
target_include_directories(retroui_font PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(retroui_font PUBLIC host_common)   # host_utf8
multitap_set_project_flags(retroui_font)

multitap_require(retroui host_common imgui SDL3::SDL3 frontend_settings frontend_common)

# The pieces with no ImGui: the RetroPad, the
# themes' names and palettes as data, the touch fingers, the pads' slide
# grace. Built without ImGui's include path, so a frontend's logic (its
# settings, its network) links this and stays blind to the screens: an
# #include "imgui.h" there fails to compile (tests/no_imgui_test.cpp checks
# it). retroui links it.
add_library(retroui_core STATIC
    retropad.cpp
    retro_ui_theme.cpp
    retro_ui_help_lines.cpp
    touch_fingers.cpp
    pad_grace.cpp
    pad_glyphs.cpp
    pad_extras.cpp
    pad_align.cpp
    ui_icons.cpp
    ui_icons_list.cpp
)
target_include_directories(retroui_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(retroui_core PUBLIC SDL3::SDL3 frontend_settings)
multitap_set_project_flags(retroui_core)

add_library(retroui STATIC
    pixel_font_imgui.cpp
    hd_font_imgui.cpp
    ui_icons_imgui.cpp
    retro_ui_internal.cpp
    retro_ui_palette.cpp
    retro_ui_color.cpp
    retro_ui_screen.cpp
    retro_ui_menu_bar.cpp
    retro_ui_layer.cpp
    retro_ui_window.cpp
    retro_ui_widgets.cpp
    retro_ui_frame_end.cpp
    retro_ui_help_bar.cpp
    guide_bar.cpp
    retro_ui_controls_choice.cpp
    retro_ui_controls_fields.cpp
    retro_ui_controls_lists.cpp
    retro_ui_controls_buttons.cpp
    retro_ui_controls_windows.cpp
    retro_ui_controls_layout.cpp
    retro_ui_controls_canvas.cpp
    game_view.cpp
    shader_check_view.cpp
    continue_view.cpp
    continue_view_phone.cpp
    pad_picture.cpp
    ports_view.cpp
    bottom_sheet.cpp
    port_indicators.cpp
    dvr_view.cpp
    dvr_view_phone.cpp
    hud_view.cpp
    hud_chip.cpp
    key_text.cpp
    stats_hud.cpp
    vhs_osd.cpp
    touch_header.cpp
    touch_list.cpp
    touch_sidebar.cpp
    side_panel.cpp
    touch_columns.cpp
    touch_ui.cpp
    pad_layout.cpp
    pad_layout_parts.cpp
    pad_shape.cpp
    pad_layout_play.cpp
    pad_layouts.cpp
    pad_arrangement.cpp
    pad_editor.cpp
    hud_squares.cpp
    pad_extras_view.cpp
    snow_view.cpp
    loading_view.cpp
)
target_include_directories(retroui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(retroui PUBLIC retroui_core retroui_font imgui SDL3::SDL3 frontend_common)
multitap_set_project_flags(retroui)

# Development tool: writes a PNG of every glyph + sample text, to judge the font by eye.
add_executable(pixel_font_preview tools/pixel_font_preview.cpp)
target_link_libraries(pixel_font_preview PRIVATE retroui_font)
multitap_set_project_flags(pixel_font_preview)

if(MULTITAP_BUILD_TESTS)
    # Table well formed, no character defined twice, no two glyphs identical.
    add_test(NAME retroui_pixel_font COMMAND pixel_font_preview --check)
    set_tests_properties(retroui_pixel_font PROPERTIES PASS_REGULAR_EXPRESSION "table OK")

    # Where the touch pad goes around a picture (landscape, below, over a tall one).
    add_executable(retroui_pad_placement_test tests/pad_placement_test.cpp)
    target_link_libraries(retroui_pad_placement_test PRIVATE host_test retroui)
    multitap_set_project_flags(retroui_pad_placement_test)
    add_test(NAME retroui_pad_placement COMMAND retroui_pad_placement_test)

    # Every layout's parts apart and on screen; the d-pad's eight directions.
    add_executable(retroui_pad_layouts_test tests/pad_layouts_test.cpp)
    target_link_libraries(retroui_pad_layouts_test PRIVATE host_test retroui)
    multitap_set_project_flags(retroui_pad_layouts_test)
    add_test(NAME retroui_pad_layouts COMMAND retroui_pad_layouts_test)

    # The touch pad played without drawing: fingers to the RetroPad, the stick's owner.
    add_executable(retroui_pad_play_test tests/pad_play_test.cpp)
    target_link_libraries(retroui_pad_play_test PRIVATE host_test retroui)
    multitap_set_project_flags(retroui_pad_play_test)
    add_test(NAME retroui_pad_play COMMAND retroui_pad_play_test)
    set_tests_properties(retroui_pad_play PROPERTIES PASS_REGULAR_EXPRESSION "pad play: all checks passed")

    # The connection HUD: the level's table, the card's place and snap, the finger that moves it (the pad on top).
    add_executable(retroui_stats_hud_test tests/stats_hud_test.cpp)
    target_link_libraries(retroui_stats_hud_test PRIVATE host_test retroui)
    multitap_set_project_flags(retroui_stats_hud_test)
    add_test(NAME retroui_stats_hud COMMAND retroui_stats_hud_test)
    set_tests_properties(retroui_stats_hud PROPERTIES PASS_REGULAR_EXPRESSION "stats hud: all checks passed")

    # SLIDE GRACE's rules: a button slid off held for a while, the d-pad's own case, crossings.
    add_executable(retroui_pad_grace_test tests/pad_grace_test.cpp)
    target_link_libraries(retroui_pad_grace_test PRIVATE host_test retroui_core)
    multitap_set_project_flags(retroui_pad_grace_test)
    add_test(NAME retroui_pad_grace COMMAND retroui_pad_grace_test)
    set_tests_properties(retroui_pad_grace PROPERTIES PASS_REGULAR_EXPRESSION "pad grace: all checks passed")

    # EDIT LAYOUT's gestures: a tap, a swipe and a pinch where there is nothing, the menu's place.
    add_executable(retroui_pad_editor_test tests/pad_editor_test.cpp tests/headless_imgui.cpp)
    target_link_libraries(retroui_pad_editor_test PRIVATE host_test retroui)
    multitap_set_project_flags(retroui_pad_editor_test)
    add_test(NAME retroui_pad_editor COMMAND retroui_pad_editor_test)
    set_tests_properties(retroui_pad_editor PROPERTIES PASS_REGULAR_EXPRESSION "pad editor: all checks passed")

    # The icons: every drawing read, whole pixels and smooth edges at the sizes shown.
    add_executable(retroui_ui_icons_test tests/ui_icons_test.cpp)
    target_link_libraries(retroui_ui_icons_test PRIVATE host_test retroui_core)
    multitap_set_project_flags(retroui_ui_icons_test)
    add_test(NAME retroui_ui_icons COMMAND retroui_ui_icons_test)
    set_tests_properties(retroui_ui_icons PROPERTIES PASS_REGULAR_EXPRESSION "ui icons: all checks passed")

    # The loose buttons and menus: the file, the places, a menu opened and picked, the mouse area.
    add_executable(retroui_pad_align_test tests/pad_align_test.cpp)
    target_link_libraries(retroui_pad_align_test PRIVATE host_test retroui_core)
    multitap_set_project_flags(retroui_pad_align_test)
    add_test(NAME retroui_pad_align COMMAND retroui_pad_align_test)
    set_tests_properties(retroui_pad_align PROPERTIES PASS_REGULAR_EXPRESSION "pad align: all checks passed")

    add_executable(retroui_pad_extras_test tests/pad_extras_test.cpp)
    target_link_libraries(retroui_pad_extras_test PRIVATE host_test retroui_core)
    multitap_set_project_flags(retroui_pad_extras_test)
    add_test(NAME retroui_pad_extras COMMAND retroui_pad_extras_test)
    set_tests_properties(retroui_pad_extras PROPERTIES PASS_REGULAR_EXPRESSION "pad extras: all checks passed")

    # The block for a window, either way up.
    add_executable(retroui_scale_test tests/scale_test.cpp)
    target_link_libraries(retroui_scale_test PRIVATE host_test retroui)
    multitap_set_project_flags(retroui_scale_test)
    add_test(NAME retroui_scale COMMAND retroui_scale_test)

    # The CONTINUE card's picture at the aspect it was played at.
    add_executable(retroui_continue_view_test tests/continue_view_test.cpp)
    target_link_libraries(retroui_continue_view_test PRIVATE host_test retroui)
    multitap_set_project_flags(retroui_continue_view_test)
    add_test(NAME retroui_continue_view COMMAND retroui_continue_view_test)
    set_tests_properties(retroui_continue_view PROPERTIES PASS_REGULAR_EXPRESSION "continue view: all checks passed")

    # Every theme's texts, marks and squares read on what is behind them.
    add_executable(retroui_theme_contrast_test tests/theme_contrast_test.cpp)
    target_link_libraries(retroui_theme_contrast_test PRIVATE host_test retroui)
    multitap_set_project_flags(retroui_theme_contrast_test)
    add_test(NAME retroui_theme_contrast COMMAND retroui_theme_contrast_test)

    # The HUD's stacks: icons top right, cards bottom right, nothing overlapping.
    add_executable(retroui_hud_view_test tests/hud_view_test.cpp)
    target_link_libraries(retroui_hud_view_test PRIVATE host_test retroui)
    multitap_set_project_flags(retroui_hud_view_test)
    add_test(NAME retroui_hud_view COMMAND retroui_hud_view_test)

    # The HD font keeps the pixel font's grid (widths, line, case, symbols) and rounds the glyphs.
    add_executable(retroui_hd_font_test tests/hd_font_test.cpp tests/headless_imgui.cpp)
    target_link_libraries(retroui_hd_font_test PRIVATE host_test retroui)
    multitap_set_project_flags(retroui_hd_font_test)
    add_test(NAME retroui_hd_font COMMAND retroui_hd_font_test)
    set_tests_properties(retroui_hd_font PROPERTIES PASS_REGULAR_EXPRESSION "hd font: all checks passed")

    # The tappable HUD chip: its time and fade, then tapped / not tapped / gone after its time.
    add_executable(retroui_hud_chip_test tests/hud_chip_test.cpp tests/headless_imgui.cpp)
    target_link_libraries(retroui_hud_chip_test PRIVATE host_test retroui)
    multitap_set_project_flags(retroui_hud_chip_test)
    add_test(NAME retroui_hud_chip COMMAND retroui_hud_chip_test)
    set_tests_properties(retroui_hud_chip PROPERTIES PASS_REGULAR_EXPRESSION "hud chip: all checks passed")

    # A shown name with "##" in it is not cut by ImGui's id marker.
    add_executable(retroui_shown_text_test tests/shown_text_test.cpp)
    target_link_libraries(retroui_shown_text_test PRIVATE host_test retroui)
    multitap_set_project_flags(retroui_shown_text_test)
    add_test(NAME retroui_shown_text COMMAND retroui_shown_text_test)
    set_tests_properties(retroui_shown_text PROPERTIES PASS_REGULAR_EXPRESSION "shown text: all checks passed")

    # touch_card's size: between the minimum and the screen, its lines and button.
    add_executable(retroui_touch_card_test tests/touch_card_test.cpp)
    target_link_libraries(retroui_touch_card_test PRIVATE host_test retroui)
    multitap_set_project_flags(retroui_touch_card_test)
    add_test(NAME retroui_touch_card COMMAND retroui_touch_card_test)
    set_tests_properties(retroui_touch_card PROPERTIES PASS_REGULAR_EXPRESSION "touch card: all checks passed")

    # The side panel's width by the screen's shape, and its minimum.
    add_executable(retroui_side_panel_test tests/side_panel_test.cpp)
    target_link_libraries(retroui_side_panel_test PRIVATE host_test retroui)
    multitap_set_project_flags(retroui_side_panel_test)
    add_test(NAME retroui_side_panel COMMAND retroui_side_panel_test)
    set_tests_properties(retroui_side_panel PROPERTIES PASS_REGULAR_EXPRESSION "side panel: all checks passed")

    # The side panel driven by keys, with ImGui but no window or GPU.
    add_executable(retroui_side_panel_input_test tests/side_panel_input_test.cpp tests/headless_imgui.cpp)
    target_link_libraries(retroui_side_panel_input_test PRIVATE host_test retroui)
    multitap_set_project_flags(retroui_side_panel_input_test)
    add_test(NAME retroui_side_panel_input COMMAND retroui_side_panel_input_test)
    set_tests_properties(retroui_side_panel_input PROPERTIES PASS_REGULAR_EXPRESSION "side panel input: all checks passed")

    # Two columns driven by keys.
    add_executable(retroui_touch_columns_test tests/touch_columns_test.cpp tests/headless_imgui.cpp)
    target_link_libraries(retroui_touch_columns_test PRIVATE host_test retroui)
    multitap_set_project_flags(retroui_touch_columns_test)
    add_test(NAME retroui_touch_columns COMMAND retroui_touch_columns_test)
    set_tests_properties(retroui_touch_columns PROPERTIES PASS_REGULAR_EXPRESSION "touch columns: all checks passed")

    # A list a finger scrolls.
    add_executable(retroui_finger_area_test tests/finger_area_test.cpp tests/headless_imgui.cpp)
    target_link_libraries(retroui_finger_area_test PRIVATE host_test retroui)
    multitap_set_project_flags(retroui_finger_area_test)
    add_test(NAME retroui_finger_area COMMAND retroui_finger_area_test)
    set_tests_properties(retroui_finger_area PROPERTIES PASS_REGULAR_EXPRESSION "finger area: all checks passed")

    # A list's cards: their face, and the keys from one to the next.
    add_executable(retroui_list_card_test tests/list_card_test.cpp tests/headless_imgui.cpp)
    target_link_libraries(retroui_list_card_test PRIVATE host_test retroui)
    multitap_set_project_flags(retroui_list_card_test)
    add_test(NAME retroui_list_card COMMAND retroui_list_card_test)
    set_tests_properties(retroui_list_card PROPERTIES PASS_REGULAR_EXPRESSION "list card: all checks passed")

    # Windows driven by keys, with ImGui but no window or GPU.
    add_executable(retroui_window_focus_test tests/window_focus_test.cpp tests/headless_imgui.cpp)
    target_link_libraries(retroui_window_focus_test PRIVATE host_test retroui)
    multitap_set_project_flags(retroui_window_focus_test)
    add_test(NAME retroui_window_focus COMMAND retroui_window_focus_test)
    set_tests_properties(retroui_window_focus PROPERTIES PASS_REGULAR_EXPRESSION "window focus: all checks passed")

    # The help bar's text in lines, no ImGui.
    add_executable(retroui_help_lines_test tests/help_lines_test.cpp)
    target_link_libraries(retroui_help_lines_test PRIVATE host_test retroui_core)
    multitap_set_project_flags(retroui_help_lines_test)
    add_test(NAME retroui_help_lines COMMAND retroui_help_lines_test)
    set_tests_properties(retroui_help_lines PROPERTIES PASS_REGULAR_EXPRESSION "help lines: all checks passed")

    # A window's help bar by keys: its height, the focused row's help, a greyed row's why (headless ImGui).
    add_executable(retroui_help_bar_test tests/help_bar_test.cpp tests/headless_imgui.cpp)
    target_link_libraries(retroui_help_bar_test PRIVATE host_test retroui)
    multitap_set_project_flags(retroui_help_bar_test)
    add_test(NAME retroui_help_bar COMMAND retroui_help_bar_test)
    set_tests_properties(retroui_help_bar PROPERTIES PASS_REGULAR_EXPRESSION "help bar: all checks passed")

    # A page's modals: a choice's list, the answers' big buttons (headless ImGui).
    add_executable(retroui_page_modal_test tests/page_modal_test.cpp tests/headless_imgui.cpp)
    target_link_libraries(retroui_page_modal_test PRIVATE host_test retroui)
    multitap_set_project_flags(retroui_page_modal_test)
    add_test(NAME retroui_page_modal COMMAND retroui_page_modal_test)
    set_tests_properties(retroui_page_modal PROPERTIES PASS_REGULAR_EXPRESSION "page modal: all checks passed")

    # Which windows end above the button guide's line, and which are drawn over it.
    add_executable(retroui_guide_precedence_test tests/guide_precedence_test.cpp tests/headless_imgui.cpp)
    target_link_libraries(retroui_guide_precedence_test PRIVATE host_test retroui)
    multitap_set_project_flags(retroui_guide_precedence_test)
    add_test(NAME retroui_guide_precedence COMMAND retroui_guide_precedence_test)

    # A pad picture with several parts lit, and the ones already done.
    add_executable(retroui_pad_picture_set_test tests/pad_picture_set_test.cpp tests/headless_imgui.cpp)
    target_link_libraries(retroui_pad_picture_set_test PRIVATE host_test retroui)
    multitap_set_project_flags(retroui_pad_picture_set_test)
    add_test(NAME retroui_pad_picture_set COMMAND retroui_pad_picture_set_test)

    # PORT MANAGER's board by keys and clicks: the pick, its copies, the link cable's console cards.
    add_executable(retroui_ports_board_test tests/ports_board_test.cpp tests/headless_imgui.cpp)
    target_link_libraries(retroui_ports_board_test PRIVATE host_test retroui)
    multitap_set_project_flags(retroui_ports_board_test)
    add_test(NAME retroui_ports_board COMMAND retroui_ports_board_test)

    # A theme's swatches in a choice, on a page and in a combo.
    add_executable(retroui_swatch_test tests/swatch_test.cpp tests/headless_imgui.cpp)
    target_link_libraries(retroui_swatch_test PRIVATE host_test retroui)
    multitap_set_project_flags(retroui_swatch_test)
    add_test(NAME retroui_swatch COMMAND retroui_swatch_test)
    set_tests_properties(retroui_swatch PROPERTIES PASS_REGULAR_EXPRESSION "swatches: all checks passed")

    # Helpers without ImGui: the countdown, the UTF-8 decoder, the palette by index.
    add_executable(retroui_helpers_test tests/retro_ui_test.cpp)
    target_link_libraries(retroui_helpers_test PRIVATE host_test retroui)
    multitap_set_project_flags(retroui_helpers_test)
    add_test(NAME retroui_helpers COMMAND retroui_helpers_test)
    set_tests_properties(retroui_helpers PROPERTIES PASS_REGULAR_EXPRESSION "retro ui: all checks passed")

    # retroui_core shows no ImGui: the file doesn't compile if it does.
    add_executable(retroui_no_imgui_test tests/no_imgui_test.cpp)
    target_link_libraries(retroui_no_imgui_test PRIVATE host_test retroui_core)
    multitap_set_project_flags(retroui_no_imgui_test)
    add_test(NAME retroui_no_imgui COMMAND retroui_no_imgui_test)
    set_tests_properties(retroui_no_imgui PROPERTIES PASS_REGULAR_EXPRESSION "no imgui: all checks passed")

    # The menu snow: the 36 Hz step, wrapping, the start from the sky, the season, the sleigh.
    add_executable(retroui_snow_view_test tests/snow_view_test.cpp)
    target_link_libraries(retroui_snow_view_test PRIVATE host_test retroui)
    multitap_set_project_flags(retroui_snow_view_test)
    add_test(NAME retroui_snow_view COMMAND retroui_snow_view_test)

    # The loading screen's bar: known progress in whole pixels, the sliding block.
    add_executable(retroui_loading_view_test tests/loading_view_test.cpp)
    target_link_libraries(retroui_loading_view_test PRIVATE host_test retroui)
    multitap_set_project_flags(retroui_loading_view_test)
    add_test(NAME retroui_loading_view COMMAND retroui_loading_view_test)
    set_tests_properties(retroui_loading_view PROPERTIES PASS_REGULAR_EXPRESSION "loading view: all checks passed")

    # The phone HOME's pieces: drag to scroll, the rows, the sidebar sliding in
    # (plain numbers, then the widgets in a headless ImGui with a pretend finger).
    add_executable(retroui_touch_home_test tests/touch_home_test.cpp tests/headless_imgui.cpp)
    target_link_libraries(retroui_touch_home_test PRIVATE host_test retroui)
    multitap_set_project_flags(retroui_touch_home_test)
    add_test(NAME retroui_touch_home COMMAND retroui_touch_home_test)
    set_tests_properties(retroui_touch_home PROPERTIES PASS_REGULAR_EXPRESSION "touch home: all checks passed")
endif()
