#include "headless_imgui.h"

#include "imgui.h"

static void no_sampler(const ImDrawList* list, const ImDrawCmd* command)
{
    (void)list;
    (void)command;
}

void headless_imgui_context(float width, float height)
{
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.DisplaySize = ImVec2(width, height);
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;   // (nothing is drawn)
    ImGui::GetPlatformIO().DrawCallback_SetSamplerNearest = no_sampler;
    ImGui::GetPlatformIO().DrawCallback_SetSamplerLinear = no_sampler;
}

void headless_imgui_begin(float width, float height)
{
    headless_imgui_context(width, height);
    ImGui::GetIO().Fonts->AddFontDefault();
}
