// The help bar (retro_ui_set_help_bar): the focused item's help at the bottom
// of its window, edge to edge, in place of its tooltip. The tooltip calls and
// the rows give it their text (retro_ui_internal_help_*), so no window knows.
//
// A window that has shown any help gets the bar's height added (a size of its
// own or its contents') and keeps it whatever has the focus, so it doesn't
// jump from item to item; a window without help has no bar.

#include "retro_ui.h"

#include <cmath>
#include <cstdio>

#include "imgui.h"
#include "imgui_internal.h"   // the window's inner rectangles, the focus

#include "pixel_font_imgui.h"
#include "retro_ui_controls.h"   // RetroUiHost
#include "retro_ui_help_lines.h"
#include "retro_ui_internal.h"
#include "side_panel.h"   // SIDE_PANEL_WHY

constexpr float HELP_PAD = 4.0f;   // inside the bar, retro pixels (as the side panel's)
constexpr float HELP_EDGE = 1.0f;  // the line over it
constexpr size_t HELP_TEXT_MAX = 512;
constexpr size_t HELP_NAME_MAX = 128;

// What a window's bar shows, kept between frames (by the window's id).
struct HelpWindow
{
    ImGuiID id = 0;
    bool    has_help = false;   // some item had help: it has a bar from its next frame on
    bool    why = false;        // a greyed item: why it's greyed
    char    name[HELP_NAME_MAX] = {};
    char    text[HELP_TEXT_MAX] = {};
};

// Being drawn (windows nest when one is drawn inside another's begin / end).
struct HelpScope
{
    HelpWindow* window = nullptr;
    ImGuiWindow* imgui = nullptr;
    float       height = 0.0f;   // its bar's, 0: none this frame
    float       block = 1.0f;
    bool        found = false;   // the focused item gave its help
    bool        no_bar = false;  // a window that asked for none
    bool        alive_before = false;   // a row: the focus was already drawn when it began
    float       panel_width = 0.0f;     // a panel's level: its width (window pixels), 0: not one
    bool        hosted = false;         // inside a side panel: no bar, its help handed out
};

constexpr size_t HELP_WINDOWS_MAX = 48;
constexpr int32_t HELP_SCOPES_MAX = 8;
static bool       g_on = false;
static HelpWindow g_windows[HELP_WINDOWS_MAX];
static size_t     g_window_count = 0;
static HelpScope  g_scopes[HELP_SCOPES_MAX];
static int32_t    g_scope_count = 0;
static const char* g_drawn = "";   // the last bar drawn's text

void retro_ui_set_help_bar(bool on)
{
    g_on = on;
}

bool retro_ui_help_bar_on()
{
    return g_on;
}

static HelpWindow* window_of(ImGuiID id)
{
    for (size_t i = 0; i < g_window_count; i++)
    {
        if (g_windows[i].id == id)
        {
            return &g_windows[i];
        }
    }
    if (g_window_count == HELP_WINDOWS_MAX)
    {
        return nullptr;   // no bar for it: its tooltips stay
    }
    HelpWindow* window = &g_windows[g_window_count];
    g_window_count++;
    window->id = id;
    return window;
}

static int32_t g_help_offset = -1;

void retro_ui_set_help_size_offset(int32_t offset)
{
    g_help_offset = offset;
}

// UI HELP SIZE: whole steps from the UI's scale, never under 1x (Andrés,
// 2026-12-21: "la misma metrica que ui size (2x, 3x etc)").
static float small_block(float block)
{
    float scale = block + static_cast<float>(g_help_offset);
    return scale > 1.0f ? scale : 1.0f;
}

int32_t retro_ui_help_scale(int32_t scale)
{
    return static_cast<int32_t>(small_block(static_cast<float>(scale)));
}

constexpr uint32_t HELP_LINES = 2;
constexpr float    HELP_LETTERS_UPRIGHT = 130.0f;   // an upright phone's bar holds this many letters, name included

// Two lines; a phone held upright is narrow, so it gets as many as its help
// needs (P62: none cut short), the same for every item. A panel's level (a
// phone's one panel) as many as the side panel's bar has at its width
// (side_panel_help_lines): the same bar on every level (Andrés, 2026-12-21).
static uint32_t bar_lines(float block, float panel_width)
{
    if (panel_width > 0.0f)
    {
        float letter = 6.0f * small_block(block) / block;   // the pixel font's advance, retro pixels
        int32_t lines = side_panel_help_lines(panel_width / block - 2.0f * HELP_PAD - HELP_EDGE, letter);
        uint32_t count = lines > 0 ? static_cast<uint32_t>(lines) : HELP_LINES;
        return count < RETRO_UI_HELP_LINES_MAX ? count : RETRO_UI_HELP_LINES_MAX;
    }
    if (!retro_ui_page_upright())
    {
        return HELP_LINES;
    }
    float letter = 6.0f * small_block(block);   // the pixel font's advance
    float columns = std::floor((ImGui::GetIO().DisplaySize.x - 2.0f * HELP_PAD * block) / letter);
    float lines = columns >= 1.0f ? std::ceil(HELP_LETTERS_UPRIGHT / columns) : static_cast<float>(RETRO_UI_HELP_LINES_MAX);
    uint32_t count = static_cast<uint32_t>(lines);
    count = count < HELP_LINES ? HELP_LINES : count;
    return count < RETRO_UI_HELP_LINES_MAX ? count : RETRO_UI_HELP_LINES_MAX;
}

static float bar_height(float block, float panel_width)
{
    return std::ceil(static_cast<float>(bar_lines(block, panel_width)) * PIXEL_FONT_IMGUI_UNIT * small_block(block) + (2.0f * HELP_PAD + HELP_EDGE) * block);
}

// The scope of the window being drawn (its scroll areas included), or
// nullptr: a list or popup over it, or nothing that can have a bar.
static HelpScope* current_scope()
{
    if (!g_on || g_scope_count <= 0 || g_scope_count > HELP_SCOPES_MAX)
    {
        return nullptr;
    }
    HelpScope* scope = &g_scopes[g_scope_count - 1];
    if (scope->window == nullptr || ImGui::GetCurrentWindow()->RootWindow != scope->imgui)
    {
        return nullptr;
    }
    return scope;
}

// Being drawn in a window that asked for no bar, with the keys: no help at all.
static bool without_bar()
{
    return g_on && g_scope_count > 0 && g_scope_count <= HELP_SCOPES_MAX && g_scopes[g_scope_count - 1].no_bar;
}

// --- The window's own begin and end -------------------------------------------

float retro_ui_internal_help_height(const char* imgui_title, float block)
{
    if (!g_on)
    {
        return 0.0f;
    }
    const HelpWindow* window = window_of(ImHashStr(imgui_title));
    return window != nullptr && window->has_help ? bar_height(block, 0.0f) : 0.0f;
}

void retro_ui_internal_help_begin(const char* imgui_title, float block, bool visible, bool no_bar, float panel_width,
                                  bool hosted)
{
    g_scope_count++;
    if (g_scope_count > HELP_SCOPES_MAX)
    {
        return;
    }
    HelpScope* scope = &g_scopes[g_scope_count - 1];
    *scope = HelpScope{};
    scope->no_bar = no_bar;
    scope->panel_width = panel_width;
    scope->hosted = hosted;
    if (!visible || !g_on || no_bar)
    {
        return;
    }
    scope->window = window_of(ImHashStr(imgui_title));
    scope->imgui = ImGui::GetCurrentWindow();
    scope->block = block;
    if (scope->window == nullptr || !scope->window->has_help || hosted)
    {
        return;
    }
    // The contents end where the bar starts.
    scope->height = bar_height(block, scope->panel_width);
    ImGuiWindow* window = scope->imgui;
    window->ContentRegionRect.Max.y -= scope->height;
    window->WorkRect.Max.y -= scope->height;
    window->InnerRect.Max.y -= scope->height;
    window->InnerClipRect.Max.y -= scope->height;
    ImGui::PushClipRect(window->InnerClipRect.Min, window->InnerClipRect.Max, true);
}

void retro_ui_internal_help_bar_draw(ImDrawList* draw_list, ImFont* font, const RetroUiInternalHelpBar* bar)
{
    const RetroUiPalette* palette = retro_ui_palette();
    float block = bar->block;
    ImU32 line = retro_ui_color_imgui(palette->panel_dark);
    draw_list->AddRectFilled(bar->min, bar->max, retro_ui_color_imgui(palette->field_face), bar->corner, ImDrawFlags_RoundCornersBottom);
    draw_list->AddRectFilled(bar->min, ImVec2(bar->max.x, bar->min.y + HELP_EDGE * block), line);
    if (bar->line_left)
    {
        draw_list->AddRectFilled(bar->min, ImVec2(bar->min.x + HELP_EDGE * block, bar->max.y), line);
    }
    if (bar->text == nullptr)
    {
        return;
    }
    char full[HELP_NAME_MAX + HELP_TEXT_MAX + 4] = {};
    char head[HELP_NAME_MAX + 2] = {};
    if (bar->name[0] != '\0')
    {
        std::snprintf(head, sizeof(head), "%s:", bar->name);
        std::snprintf(full, sizeof(full), "%s %s", head, bar->text);
    }
    else
    {
        std::snprintf(full, sizeof(full), "%s", bar->text);
    }
    float size = PIXEL_FONT_IMGUI_UNIT * small_block(block);
    float letter = font->CalcTextSizeA(size, FLT_MAX, 0.0f, "M").x;
    float room = bar->max.x - bar->min.x - 2.0f * HELP_PAD * block;
    float tall = bar->max.y - bar->min.y - (2.0f * HELP_PAD + HELP_EDGE) * block;
    uint32_t columns = letter > 0.0f && room > 0.0f ? static_cast<uint32_t>(room / letter) : 0;
    char lines[RETRO_UI_HELP_LINES_MAX][RETRO_UI_HELP_LINE_BYTES];
    uint32_t count = retro_ui_help_lines(full, columns, tall > 0.0f ? static_cast<uint32_t>(tall / size) : 0, lines);
    ImU32 body = retro_ui_color_imgui(bar->why ? SIDE_PANEL_WHY : palette->text);
    ImU32 name = retro_ui_color_imgui(bar->why ? SIDE_PANEL_WHY : palette->highlight);
    ImVec2 at(bar->min.x + HELP_PAD * block, bar->min.y + (HELP_EDGE + HELP_PAD) * block);
    for (uint32_t i = 0; i < count; i++)
    {
        draw_list->AddText(font, size, ImVec2(at.x, at.y + size * static_cast<float>(i)), body, lines[i]);
    }
    // The name again over its own letters, in the accent color (the same glyphs cover exactly).
    draw_list->AddText(font, size, at, name, head);
}

static void draw_bar(const HelpScope* scope)
{
    ImGuiWindow* window = scope->imgui;
    ImDrawList* draw_list = window->DrawList;
    float block = scope->block;
    const HelpWindow* help = scope->window;
    // A panel's page: right of its rail, in the list's column (retro_ui_rail_begin).
    float rail = scope->panel_width > 0.0f ? window->StateStorage.GetFloat(ImHashStr("retro_ui_rail"), 0.0f) : 0.0f;
    RetroUiInternalHelpBar bar;
    bar.max = ImVec2(window->Pos.x + window->Size.x, window->Pos.y + window->Size.y);
    bar.min = ImVec2(window->Pos.x + rail, bar.max.y - scope->height);
    bar.block = block;
    bar.line_left = rail > 0.0f;
    bar.name = help->name;
    bar.text = help->text[0] != '\0' ? help->text : nullptr;
    bar.why = help->why;
    bar.corner = window->WindowRounding;
    g_drawn = help->text;
    draw_list->PushClipRect(window->Pos, bar.max, false);
    retro_ui_internal_help_bar_draw(draw_list, ImGui::GetFont(), &bar);
    if (!retro_ui_page_mode())
    {
        // The window's own edge, drawn before its contents, again around the bar.
        ImU32 edge = retro_ui_color_imgui(retro_ui_palette()->panel_light);
        if (bar.corner > 0.0f)
        {
            draw_list->PushClipRect(bar.min, bar.max, false);
            retro_ui_internal_draw_bevel(window->Pos, window->Size, block, retro_ui_palette()->panel_light, retro_ui_palette()->panel_light, true);
            draw_list->PopClipRect();
            draw_list->PopClipRect();
            return;
        }
        draw_list->AddRectFilled(bar.min, ImVec2(bar.min.x + block, bar.max.y), edge);
        draw_list->AddRectFilled(ImVec2(bar.max.x - block, bar.min.y), bar.max, edge);
        draw_list->AddRectFilled(ImVec2(bar.min.x, bar.max.y - block), bar.max, edge);
    }
    draw_list->PopClipRect();
}

// The focused row above the bar: ImGui scrolls it into the window's whole
// height, and the bar covers the bottom of that. What is in a scroll area of
// its own counts as far as that area is seen.
static void keep_focus_above(const HelpScope* scope)
{
    const ImGuiContext* context = ImGui::GetCurrentContext();
    ImGuiWindow* window = scope->imgui;
    ImGuiWindow* focused = context->NavWindow;
    if (focused == nullptr || focused->RootWindow != window || !context->NavIdIsAlive ||
        context->NavLayer != ImGuiNavLayer_Main)
    {
        return;
    }
    ImRect row = ImGui::WindowRectRelToAbs(focused, focused->NavRectRel[ImGuiNavLayer_Main]);
    float bottom = row.Max.y;
    if (focused != window)
    {
        float end = focused->Pos.y + focused->Size.y;
        bottom = bottom < end ? bottom : end;
    }
    float below = bottom + ImGui::GetStyle().ItemSpacing.y - window->InnerRect.Max.y;
    float above = row.Min.y - window->InnerRect.Min.y;   // a row taller than the room: its top stays
    below = below < above ? below : above;
    if (below > 0.0f)
    {
        ImGui::SetScrollY(window, window->Scroll.y + below);
    }
}

// With the window's contents done, before its End.
void retro_ui_internal_help_end(RetroUiHost* host)
{
    if (host != nullptr)
    {
        host->help_name[0] = '\0';
        host->help_text[0] = '\0';
        host->help_why = false;
    }
    g_scope_count--;
    if (g_scope_count < 0 || g_scope_count >= HELP_SCOPES_MAX)
    {
        return;
    }
    HelpScope* scope = &g_scopes[g_scope_count];
    if (scope->window == nullptr)
    {
        return;
    }
    const ImGuiContext* context = ImGui::GetCurrentContext();
    bool here = context->NavWindow != nullptr && context->NavWindow->RootWindow == scope->imgui;
    if (!scope->found && (here || context->OpenPopupStack.Size == 0))
    {
        scope->window->text[0] = '\0';   // nothing to say (with a list open over it, what it said stays)
    }
    if (scope->hosted)
    {
        if (host != nullptr)
        {
            // The panel's bar says it.
            std::snprintf(host->help_name, sizeof(host->help_name), "%s", scope->window->name);
            std::snprintf(host->help_text, sizeof(host->help_text), "%s", scope->window->text);
            host->help_why = scope->window->why;
        }
        return;
    }
    if (scope->height <= 0.0f)
    {
        return;
    }
    ImGui::PopClipRect();
    keep_focus_above(scope);
    // Its height counts as contents: a window that follows them grows, one that scrolls reaches its end.
    ImGuiWindow* window = scope->imgui;
    window->DC.CursorMaxPos.y += scope->height;
    window->DC.IdealMaxPos.y += scope->height;
    draw_bar(scope);
}

const char* retro_ui_internal_help_drawn()
{
    return g_drawn;
}

float retro_ui_internal_help_current_height()
{
    if (g_scope_count <= 0 || g_scope_count > HELP_SCOPES_MAX)
    {
        return 0.0f;
    }
    return g_scopes[g_scope_count - 1].height;
}

// --- What the items say ---------------------------------------------------------

static void set_help(HelpScope* scope, const char* name, const char* text, bool why)
{
    scope->found = true;
    scope->window->why = why;
    std::snprintf(scope->window->text, sizeof(scope->window->text), "%s", text);
    const char* end = name != nullptr ? ImGui::FindRenderedTextEnd(name) : nullptr;
    std::snprintf(scope->window->name, sizeof(scope->window->name), "%.*s", name != nullptr ? static_cast<int>(end - name) : 0,
                  name != nullptr ? name : "");
}

static bool focused(const HelpScope* scope, ImGuiID id)
{
    const ImGuiContext* context = ImGui::GetCurrentContext();
    return id != 0 && context->NavId == id && context->NavWindow != nullptr &&
           context->NavWindow->RootWindow == scope->imgui;
}

// ImGui never gives the focus to a greyed item; this spot over it takes it, so
// the bar can say why it's greyed. It does nothing when pressed.
static void add_greyed_spot(HelpScope* scope, const ImRect* rect, ImGuiID id, const char* name, const char* why)
{
    ImGuiContext* context = ImGui::GetCurrentContext();
    ImGuiLastItemData last = context->LastItemData;
    ImGuiItemFlags flags = context->CurrentItemFlags;
    context->CurrentItemFlags &= ~ImGuiItemFlags_Disabled;
    ImGui::ItemAdd(*rect, id);
    context->CurrentItemFlags = flags;
    ImGui::RenderNavCursor(*rect, id);
    context->LastItemData = last;
    if (focused(scope, id))
    {
        set_help(scope, name, why, true);
    }
}

bool retro_ui_internal_help_item(const char* name, const char* text)
{
    if (without_bar())
    {
        return true;
    }
    HelpScope* scope = current_scope();
    if (scope == nullptr || text == nullptr)
    {
        return false;
    }
    scope->window->has_help = true;
    const ImGuiLastItemData* last = &ImGui::GetCurrentContext()->LastItemData;
    if (last->ID != 0 && (last->ItemFlags & ImGuiItemFlags_Disabled) != 0)
    {
        add_greyed_spot(scope, &last->Rect, ImHashStr("##greyed", 0, last->ID), name, text);
    }
    else if (focused(scope, last->ID))
    {
        set_help(scope, name, text, false);
    }
    return true;
}

void retro_ui_internal_help_row_begin()
{
    HelpScope* scope = current_scope();
    if (scope != nullptr)
    {
        scope->alive_before = ImGui::GetCurrentContext()->NavIdIsAlive;
    }
}

// The row's items are drawn: one of them has the focus when the focus came
// alive since its begin.
void retro_ui_internal_help_row_end(const char* name, const char* help)
{
    HelpScope* scope = current_scope();
    if (scope == nullptr || help == nullptr)
    {
        return;
    }
    scope->window->has_help = true;
    const ImGuiContext* context = ImGui::GetCurrentContext();
    if (!scope->found && !scope->alive_before && context->NavIdIsAlive && focused(scope, context->NavId))
    {
        set_help(scope, name, help, false);
    }
}

bool retro_ui_internal_help_greyed_row(ImVec2 corner, const char* name, const char* why)
{
    HelpScope* scope = current_scope();
    if (scope == nullptr || why == nullptr)
    {
        return false;
    }
    scope->window->has_help = true;
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    float bottom = ImGui::GetCurrentContext()->LastItemData.Rect.Max.y;
    ImRect row(corner, ImVec2(window->WorkRect.Max.x, bottom));
    add_greyed_spot(scope, &row, window->GetID("##greyed"), name, why);
    return true;
}

void retro_ui_internal_help_picked(const char* name, const char* help, bool why)
{
    HelpScope* scope = current_scope();
    if (scope == nullptr || help == nullptr)
    {
        return;
    }
    scope->window->has_help = true;
    set_help(scope, name, help, why);
}
