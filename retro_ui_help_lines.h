#pragma once

// The help bar's text in two lines of `columns` characters (the pixel font's
// letters all have the same advance), broken at spaces; what doesn't fit is
// cut with "…". `second` is empty when one line is enough. No ImGui.

#include <cstddef>
#include <cstdint>

void retro_ui_help_lines(const char* text, uint32_t columns, char* first, char* second, size_t size);
