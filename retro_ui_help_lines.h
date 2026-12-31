#pragma once

// The help bar's text in up to `max_lines` lines of `columns` characters (the
// pixel font's letters all have the same advance), broken at spaces; what
// doesn't fit is cut with "…". No ImGui.

#include <cstddef>
#include <cstdint>

constexpr uint32_t RETRO_UI_HELP_LINES_MAX = 6;
constexpr size_t   RETRO_UI_HELP_LINE_BYTES = 700;   // the longest help in one line

// The lines a bar `columns` characters wide needs for the longest help: from 2
// to RETRO_UI_HELP_LINES_MAX, the same whatever is explained.
uint32_t retro_ui_help_line_count(uint32_t columns);

// Returns how many lines have text.
uint32_t retro_ui_help_lines(const char* text, uint32_t columns, uint32_t max_lines,
                             char lines[RETRO_UI_HELP_LINES_MAX][RETRO_UI_HELP_LINE_BYTES]);
