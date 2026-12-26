# retroui

The retro-style UI shared by multitap's frontends (piccolo, piccoletto):

The files are in one folder; their prefixes group them. A header's first
comment says what its files draw and for whom.

## The font

- `pixel_font`: the 5x5 pixel font (drawn from scratch for piccolo).
  `pixel_font_imgui`: the same font as a Dear ImGui font, crisp at every
  whole-number scale.
- `hd_glyphs`, `hd_glyph_shape`, `hd_font_imgui`: the HD font, the same grid
  drawn rounded and smooth (its letters, their shapes at any size, the ImGui font).
- `retro_ui_font.h`: the font as a frontend holds it, without ImGui.
- `tools/pixel_font_preview`: a PNG of every glyph; `--check` is a test.

## The core: themes, windows, widgets

- `retro_ui.h`: the palette and its themes (`RetroUiTheme`), the scale (the
  largest whole one that still leaves 640x360), the menu bar, windows with
  bevels, widgets, the theme cursor, text shadows. One `.cpp` per part, in
  the table below.
- `retro_ui_theme`: the palette as named keys, for settings and theme files.
- `retro_ui_help_lines`, `retro_ui_help_bar`: the help bar at a window's foot (its text cut
  into lines; the bar).
- Page mode (`retro_ui_set_page_mode`): on a phone every window is a full-screen
  page with a back arrow, rows with the label above the control; the same
  windows and widgets as the desktop.

## The controls

- `retro_ui_controls.h`: what a window draws, with no ImGui in the signatures
  (plain ids, labels, values, ARGB colors): rows, fields, lists, tables,
  buttons, tabs, scroll areas, questions and modals, a canvas. A frontend's
  windows draw with these. What is drawn as a touch screen on every
  platform (piccolo's QUICK MENU, the phone's panel) uses the touch part instead.

## The touch part

- `touch_ui`: the touch UI's pieces (piccoletto's screens, piccolo's phone UI).
  `touch_fingers`: every finger on the screen.
- `touch_header`, `touch_list`, `touch_sidebar`, `touch_columns`: a screen's
  header, a list a finger scrolls, the sidebar from the right, a screen of two columns.
- `ui_icons`, `ui_icons_imgui`: the icons of the overlay, the squares over the
  game and the menus' tabs. Their drawings are `icons/*/*.png`; after changing
  one, `python3 -I tools/make_ui_icons.py`.
- `side_panel`: the panel from the right edge over the game, for every input
  (piccolo's QUICK MENU). `bottom_sheet`: a sheet from the bottom.

## The pads

- `retropad`: a RetroPad's buttons and sticks.
- `pad_layout`, `pad_layout_parts`, `pad_layout_play`, `pad_layouts`: the touch
  pads of both frontends (the data, the look, the play, every layout).
- `pad_editor`: EDIT LAYOUT. `pad_grace`: SLIDE GRACE.
- `pad_extras`, `pad_extras_view`: the loose buttons, menus and mouse areas the
  user adds. `pad_glyphs`: the glyphs of their actions.
- `pad_picture`: a controller drawn as blocks, some parts lit.

## The views

- `game_view`: the game's picture on screen (frontends-common's `ShownImage`).
- `continue_view`, `continue_view_phone`: the CONTINUE card, on the desktop and on a phone.
- `dvr_view`, `dvr_view_phone`: the rewind DVR's strip.
- `hud_view`: the HUD cards over the game. `hud_chip`: a chip that can be tapped.
- `stats_hud`: the connection HUD over a streamed game.
- `guide_bar`: the button guide's line. `ports_view`: who plays on which port, and the
  DEVICES board. `port_indicators`: port LEDs and ping bars.
- `shader_check_view`: the question when a shader preset is too slow.
- `loading_view`: a loading screen. `snow_view`: the menu snow. `vhs_osd`: the VHS look's words.

## Which file to open

| To change... | Open |
|---|---|
| a theme's colors, the palette in use, push / pop a palette | `retro_ui_palette.cpp` |
| the menu bar, its dropdowns | `retro_ui_menu_bar.cpp` |
| a window's title bar, edge, close button; the theme around windows | `retro_ui_window.cpp` |
| a button, checkbox, combo, list box, tooltip | `retro_ui_widgets.cpp` |
| scroll bars, the theme cursor, text shadows | `retro_ui_frame_end.cpp` |
| the scale, page mode, PAGE LEFT / RIGHT | `retro_ui_screen.cpp` |
| layers over the game | `retro_ui_layer.cpp` |
| ARGB helpers, the ease-out curve | `retro_ui_color.cpp` |
| what several of these share (bevel, shadow, columns, "label###id") | `retro_ui_internal.cpp` |
| what the UI remembers between two calls (one struct per part) | `retro_ui_context.h` |
| a row and its fields (check, number, slider, color, text, choice) | `retro_ui_controls_fields.cpp` |
| list rows, tables | `retro_ui_controls_lists.cpp` |
| id / equal-width / end buttons, tiles | `retro_ui_controls_buttons.cpp` |
| windows, tabs, scroll areas, modals, keys | `retro_ui_controls_windows.cpp` |
| text, spacing, greying out, ids, metrics | `retro_ui_controls_layout.cpp` |
| a canvas, ping bars | `retro_ui_controls_canvas.cpp` |
| a touch pad layout's data, edits, rectangles | `pad_layout.cpp` |
| how a pad part looks | `pad_layout_parts.cpp` |
| which pad parts fingers hold, `pad_layout_draw` | `pad_layout_play.cpp` |
| the help bar | `retro_ui_help_bar.cpp` |
| the QUICK MENU's panel | `side_panel.cpp` |
| a touch screen's buttons, text, sizes | `touch_ui.cpp` |
| the touch pad's loose buttons and menus | `pad_extras.cpp` / `pad_extras_view.cpp` |
| the CONTINUE panel / its phone card and cover | `continue_view.cpp` / `continue_view_phone.cpp` |

A library: it doesn't build on its own. A frontend adds it as a submodule
(`deps/common/retroui`) after hosts-common and frontends-common, and defines
`imgui` and `SDL3::SDL3`. Targets:

- `retroui_font`: the font only, no ImGui.
- `retroui_core`: what needs no ImGui (the RetroPad, the themes as data, the
  help bar's lines, the touch fingers, SLIDE GRACE, the pad's extras). A frontend's logic
  links it and can't reach the screens.
- `retroui`: everything.

MIT License (see LICENSE).
