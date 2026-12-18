# retroui

The retro-style UI shared by multitap's frontends (piccolo, piccoletto):

- `pixel_font`: the 5x5 pixel font (drawn from scratch for piccolo), and
  `pixel_font_imgui`, the same font as a Dear ImGui font, crisp at every
  whole-number scale. `retro_ui_font.h` hands the font around without ImGui.
- `retro_ui`: the themes (palettes: BLUE, ATOMIC PURPLE, ZSNES, BLACK and four
  console themes, 8-BIT GRAY, 8-BIT RED, 16-BIT GRAY A and B) and the
  frame of the UI: menu bar, windows with bevels, the theme cursor, text
  shadows, the scale (`retro_ui_scale_for_window`: the largest whole scale
  that still leaves 640x360). `retro_ui_theme`: the palette as named keys,
  for settings and theme files.
- `retro_ui_controls`: what a window draws, with no ImGui in the signatures
  (plain ids, labels, values, ARGB colors): rows with a label column, a
  marker and an END button; buttons, rows of equal-width buttons, checkboxes,
  number, text and color fields, sliders, choices, lists, tables, questions
  and modals, tabs that split the window's width, collapsible sections, code
  boxes, tiles with a picture, a canvas. A frontend's windows
  draw only with these, so another GUI toolkit would reimplement
  `retro_ui_controls_*.cpp`, `game_view` and the ImGui parts of `retro_ui`
  (`retro_ui.h` also has ImGui types in a few signatures).
- `game_view`: puts the game's picture on screen (frontends-common's
  `ShownImage`: a texture over a rectangle).
- `hud_view`: the HUD cards over the game; `dvr_view`: the rewind DVR's
  strip; `shader_check_view`: the question when a shader preset is too slow.
- `stats_hud`: the connection HUD over a streamed game: the signal square
  (its level from one table), the menu square and the movable card.
- `continue_view`: the CONTINUE card: the desktop panel, the phone's card and
  cover.
- `snow_view`: the menu snow (an easter egg after ZSNES's GUI snow), one
  pixel a flake behind every window, and the December 25 sleigh.
- `loading_view`: a loading screen (a title, a line, a bar that fills or a
  block that slides).
- `pad_picture`: a controller drawn as blocks, one part lit.
- `ports_view`: who plays on which port: tabs that rise from the bottom left
  when a port changes, and the full-screen DEVICES board; `port_indicators.h`
  the port LEDs and ping bars (sizes, colors, thresholds).
- `touch_ui`, `touch_fingers`, `pad_layout(s)`, `pad_editor`, `retropad`: the
  touch UI (piccoletto's screens) and the touch pads of both frontends, with
  EDIT LAYOUT.
- `touch_header`: a touch screen's header (name or back arrow at the left, icons
  at the right), piccoletto's title bar shared with piccolo's phone UI.
- Page mode (`retro_ui_set_page_mode`): on a phone every window is a full-screen
  page with a back arrow, rows with the label above the control; the same
  windows and widgets as the desktop.
- `tools/pixel_font_preview`: a PNG of every glyph; `--check` is a test.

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
| a row and its fields (check, number, slider, color, text, choice) | `retro_ui_controls_fields.cpp` |
| list rows, tables | `retro_ui_controls_lists.cpp` |
| id / equal-width / end buttons, tiles | `retro_ui_controls_buttons.cpp` |
| windows, tabs, scroll areas, modals, keys | `retro_ui_controls_windows.cpp` |
| text, spacing, greying out, ids, metrics | `retro_ui_controls_layout.cpp` |
| a canvas, ping bars | `retro_ui_controls_canvas.cpp` |
| a touch pad layout's data, edits, rectangles | `pad_layout.cpp` |
| how a pad part looks | `pad_layout_parts.cpp` |
| which pad parts fingers hold, `pad_layout_draw` | `pad_layout_play.cpp` |
| the CONTINUE panel / its phone card and cover | `continue_view.cpp` / `continue_view_phone.cpp` |

A library: it doesn't build on its own. A frontend adds it as a submodule
(`deps/common/retroui`) after hosts-common and frontends-common, and defines
`imgui` and `SDL3::SDL3`. Targets: `retroui_font` (the font only, no ImGui)
and `retroui`.

MIT License (see LICENSE).
