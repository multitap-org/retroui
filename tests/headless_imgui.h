#pragma once

// ImGui with no window and no GPU, for the tests: nothing is drawn, the draw
// data can be looked at.

// A context `width` x `height`, driven by keys too; the test adds its font.
void headless_imgui_context(float width, float height);
// The same with ImGui's own font.
void headless_imgui_begin(float width, float height);
