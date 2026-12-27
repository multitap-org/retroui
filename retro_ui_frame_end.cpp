// What a frame draws after its windows: the scroll bars, the theme's cursor and
// the text shadows (in the order they are called). The other parts of the UI are
// listed in retro_ui.h.

#include <cmath>

#include "retro_ui.h"

#include "imgui.h"
#include "imgui_internal.h"   // ImGuiWindow, the window list

#include "debug_ui.h"   // debug_ui_set_draw_data_hook

#include "retro_ui_context.h"
#include "retro_ui_internal.h"

// --- Each window's scale ----------------------------------------------------

// The key in a window's StateStorage (ImGui's per-window store of ints).
static ImGuiID window_scale_key()
{
    static const ImGuiID key = ImHashStr("retro_ui_window_scale");
    return key;
}

void retro_ui_internal_keep_window_scale(int32_t scale)
{
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (window != nullptr)
    {
        window->StateStorage.SetInt(window_scale_key(), scale < 1 ? 1 : scale);
    }
}

// A child or a list inside a window takes the window's (its root's); a window
// retroui didn't begin (a popup, ImGui's own) takes the fallback.
float retro_ui_internal_window_block(const ImGuiWindow* window, int32_t fallback)
{
    const ImGuiWindow* root = window->RootWindow != nullptr ? window->RootWindow : window;
    int32_t scale = root->StateStorage.GetInt(window_scale_key(), fallback);
    return static_cast<float>(scale < 1 ? 1 : scale);
}

// The block a draw list was drawn at: its window's (one draw list per window).
static float draw_list_block(const ImDrawList* list, int32_t fallback)
{
    ImGuiContext* context = GImGui;
    for (int i = 0; context != nullptr && i < context->Windows.Size; i++)
    {
        if (context->Windows[i]->DrawList == list)
        {
            return retro_ui_internal_window_block(context->Windows[i], fallback);
        }
    }
    return static_cast<float>(fallback < 1 ? 1 : fallback);
}

// --- Scroll bars ------------------------------------------------------------

// One window's vertical scroll bar drawn over ImGui's: a track in the field
// color and a grip like a button (pressed while dragged); with the button
// edges, the track is sunken and the grip raised. The
// grip's size and place are worked out as ImGui does (ScrollbarEx).
static void draw_scrollbar(ImGuiWindow* window, float block)
{
    ImRect frame = ImGui::GetWindowScrollbarRect(window, ImGuiAxis_Y);
    // The gap on the left is left as the window's background.
    frame.Min.x = ImMin(frame.Min.x + RETRO_UI_SCROLLBAR_GAP * block, frame.Max.x);
    float width = frame.GetWidth();
    float height = frame.GetHeight();
    if (width <= 0.0f || height <= 0.0f || height < width)
    {
        return;
    }
    const ImGuiStyle& style = ImGui::GetStyle();
    ImRect track = frame;
    float padding = ImTrunc(ImMin(style.ScrollbarPadding, ImMin(width, height) * 0.5f));
    track.Expand(-padding);
    float size = track.GetHeight();
    if (size < 1.0f)
    {
        return;
    }
    float visible = window->InnerRect.Max.y - window->InnerRect.Min.y;
    float contents = window->ContentSize.y + window->WindowPadding.y * 2.0f;
    float whole = ImMax(ImMax(contents, visible), 1.0f);
    float grip = static_cast<float>(static_cast<int>(ImClamp(size * (visible / whole), ImMin(size, style.GrabMinSize), size)));
    float scroll_max = ImMax(1.0f, static_cast<float>(static_cast<int64_t>(contents) - static_cast<int64_t>(visible)));
    float ratio = ImSaturate(window->Scroll.y / scroll_max);
    float grip_y = static_cast<float>(static_cast<int>(track.Min.y + ratio * (size - grip)));
    bool held = ImGui::GetActiveID() == ImGui::GetWindowScrollbarID(window, ImGuiAxis_Y);

    ImDrawList* draw_list = window->DrawList;
    draw_list->PushClipRect(frame.Min, frame.Max, false);
    draw_list->PushTexture(ImGui::GetIO().Fonts->TexRef);
    // The track; sunken (dark top and left, light bottom and right) only in
    // a theme whose buttons have a raised edge: the flat ones stay flat.
    // Round corners: a window's bar ends in the window's own corner (or square,
    // over its help bar); an area's is a rounded bar.
    float corner = retro_ui_internal_corner(block);
    bool in_window = (window->Flags & ImGuiWindowFlags_ChildWindow) == 0;
    bool at_bottom = frame.Max.y >= window->Pos.y + window->Size.y - 1.0f;
    ImDrawFlags corners = !in_window ? ImDrawFlags_RoundCornersAll : at_bottom ? ImDrawFlags_RoundCornersBottomRight : ImDrawFlags_RoundCornersNone;
    draw_list->AddRectFilled(frame.Min, frame.Max, retro_ui_color_imgui(retro_ui_palette()->field_face), corner, corners);
    if (corner <= 0.0f && retro_ui_palette()->button_light != retro_ui_palette()->button_dark)
    {
        ImU32 dark = retro_ui_color_imgui(retro_ui_palette()->panel_dark);
        ImU32 light = retro_ui_color_imgui(retro_ui_palette()->panel_light);
        draw_list->AddRectFilled(frame.Min, ImVec2(frame.Max.x, frame.Min.y + block), dark);
        draw_list->AddRectFilled(frame.Min, ImVec2(frame.Min.x + block, frame.Max.y), dark);
        draw_list->AddRectFilled(ImVec2(frame.Min.x, frame.Max.y - block), frame.Max, light);
        draw_list->AddRectFilled(ImVec2(frame.Max.x - block, frame.Min.y), frame.Max, light);
    }
    // The grip.
    ImVec2 min(track.Min.x, grip_y);
    ImVec2 max(track.Max.x, grip_y + grip);
    // A control, not a button: the palette's lighter control color, flat (r2a077); held, the highlight.
    draw_list->AddRectFilled(min, max, retro_ui_color_imgui(held ? retro_ui_palette()->highlight : retro_ui_palette()->control), corner);
    draw_list->PopTexture();
    draw_list->PopClipRect();
}

void retro_ui_scrollbars(int32_t scale)
{
    const ImGuiContext* context = ImGui::GetCurrentContext();
    for (int i = 0; i < context->Windows.Size; i++)
    {
        ImGuiWindow* window = context->Windows[i];
        if (window->Active && !window->Hidden && !window->Collapsed && window->ScrollbarY)
        {
            draw_scrollbar(window, retro_ui_internal_window_block(window, scale));
        }
    }
}

// --- The cursor -------------------------------------------------------------

// The theme cursor: an arrow, 8 x 8 retro pixels, the tip at the top left.
// 'e' is the edge, 'o' the body.
static const char* const CURSOR_SHAPE[] = {
    "eeeee...",
    "ooee....",
    "oooe....",
    "ooooe...",
    "o..oee..",
    "....oee.",
    ".....oee",
    "......o.",
};
constexpr int CURSOR_ROWS = static_cast<int>(sizeof(CURSOR_SHAPE) / sizeof(CURSOR_SHAPE[0]));

// The HD themes' (hd_font): a pointer at twice the detail, its cells half a
// retro pixel, so it takes about the room of the other (Andrés, 2026-12-20:
// the HD themes had the pixel one).
static const char* const CURSOR_SHAPE_HD[] = {
    "e...........",
    "ee..........",
    "eoe.........",
    "eooe........",
    "eoooe.......",
    "eooooe......",
    "eoooooe.....",
    "eooooooe....",
    "eoooooooe...",
    "eooooooooe..",
    "eoooooeeeee.",
    "eooeooe.....",
    "eoe.eooe....",
    "ee..eooe....",
    "e....eooe...",
    ".....eeee...",
};
constexpr int CURSOR_ROWS_HD = static_cast<int>(sizeof(CURSOR_SHAPE_HD) / sizeof(CURSOR_SHAPE_HD[0]));

// The arrow with its tip at x, y (screen pixels), all in `color`: its edge is a
// darker shade of it, never another color (Andrés, 2026-12-27: like ZSNES's).
static void draw_cursor(int32_t scale, float x, float y, uint32_t color)
{
    bool hd = retro_ui_palette()->hd_font;
    const char* const* shape = hd ? CURSOR_SHAPE_HD : CURSOR_SHAPE;
    int rows = hd ? CURSOR_ROWS_HD : CURSOR_ROWS;
    float block = static_cast<float>(scale);
    float cell_size = hd ? std::fmax(std::floor(block * 0.5f), 1.0f) : block;
    ImDrawList* draw_list = ImGui::GetForegroundDrawList();
    ImVec2 tip(std::floor(x), std::floor(y));
    ImU32 shadow = (retro_ui_color_imgui(retro_ui_palette()->text_shadow) & ~IM_COL32_A_MASK) | (128u << IM_COL32_A_SHIFT);
    ImU32 body = retro_ui_color_imgui(color);
    ImU32 edge = retro_ui_color_imgui(retro_ui_color_darker(retro_ui_color_darker(color)));
    // With the palette's shadows: the shape again, 2 pixels down and right.
    for (int pass = retro_ui_palette()->shadows ? 0 : 1; pass < 2; pass++)
    {
        float offset = pass == 0 ? 2.0f * cell_size : 0.0f;
        for (int row = 0; row < rows; row++)
        {
            for (int column = 0; shape[row][column] != '\0'; column++)
            {
                char cell = shape[row][column];
                if (cell == '.')
                {
                    continue;
                }
                ImU32 cell_color = pass == 0 ? shadow : (cell == 'e' ? edge : body);
                ImVec2 min(tip.x + offset + static_cast<float>(column) * cell_size,
                           tip.y + offset + static_cast<float>(row) * cell_size);
                draw_list->AddRectFilled(min, ImVec2(min.x + cell_size, min.y + cell_size), cell_color);
            }
        }
    }
}

void retro_ui_cursor(int32_t scale, bool visible)
{
    // The system's cursor is only hidden for ours (other themes keep it).
    // Through ImGui: its SDL backend sets the system cursor every frame, so
    // hiding it with SDL directly doesn't last.
    bool ours = retro_ui_palette()->theme_cursor && visible;
    if (retro_ui_palette()->theme_cursor)
    {
        ImGui::SetMouseCursor(ImGuiMouseCursor_None);
    }
    ImGuiIO& io = ImGui::GetIO();
    if (ours && ImGui::IsMousePosValid(&io.MousePos))
    {
        draw_cursor(scale, io.MousePos.x, io.MousePos.y, retro_ui_palette()->cursor);
    }
}

void retro_ui_player_cursor(int32_t scale, float x, float y, uint32_t color)
{
    ImGui::SetMouseCursor(ImGuiMouseCursor_None);   // the system's, for this frame
    draw_cursor(scale, x, y, color);
}

// --- Text shadows -----------------------------------------------------------

// A copy of three vertices (one triangle) moved by `offset` and colored
// `shadow` (with the original's opacity), at the end of the vertex buffer;
// their indices relative to the command's vertex offset go to `indices`.
static void add_shadow_triangle(ImDrawList* list, const ImDrawCmd* command, const ImDrawIdx* triangle, float offset,
                                ImU32 shadow, ImVector<ImDrawIdx>* indices)
{
    for (int corner = 0; corner < 3; corner++)
    {
        ImDrawVert vertex = list->VtxBuffer[static_cast<int>(command->VtxOffset) + triangle[corner]];
        vertex.pos.x += offset;
        vertex.pos.y += offset;
        uint32_t alpha = (vertex.col >> IM_COL32_A_SHIFT) & 0xFFu;
        vertex.col = (shadow & ~IM_COL32_A_MASK) | (alpha << IM_COL32_A_SHIFT);
        indices->push_back(static_cast<ImDrawIdx>(static_cast<unsigned int>(list->VtxBuffer.Size) - command->VtxOffset));
        list->VtxBuffer.push_back(vertex);
    }
}

// Is this triangle part of a letter (sampled from the font texture, not
// from its white pixel like every shape)?
static bool is_glyph(const ImDrawList* list, const ImDrawCmd* command, const ImDrawIdx* triangle, ImVec2 white)
{
    for (int corner = 0; corner < 3; corner++)
    {
        const ImDrawVert* vertex = &list->VtxBuffer[static_cast<int>(command->VtxOffset) + triangle[corner]];
        if (vertex->uv.x != white.x || vertex->uv.y != white.y)
        {
            return true;
        }
    }
    return false;
}

// Is it part of an icon (ui_icon_draw)? Its corners go round the other way.
// An icon has no shadow: it would fill the icon's own gaps.
static bool is_icon(const ImDrawList* list, const ImDrawCmd* command, const ImDrawIdx* triangle)
{
    const ImDrawVert* vertices = list->VtxBuffer.Data + command->VtxOffset;
    ImVec2 a = vertices[triangle[0]].pos;
    ImVec2 b = vertices[triangle[1]].pos;
    ImVec2 c = vertices[triangle[2]].pos;
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x) < 0.0f;
}

// Can `count` more vertices be indexed from this command's vertex offset?
static bool shadow_fits(const ImDrawList* list, const ImDrawCmd* command, int count)
{
    if (sizeof(ImDrawIdx) >= 4)
    {
        return true;
    }
    return static_cast<unsigned int>(list->VtxBuffer.Size + count) - command->VtxOffset <= 65536u;
}

void retro_ui_text_shadows(ImDrawData* draw_data, int32_t scale)
{
    // Off with the HD font: its outlines are anti-aliased, a copy a retro
    // pixel away would be a smeared double.
    if (!retro_ui_palette()->shadows || retro_ui_hd_font_active() || draw_data == nullptr)
    {
        return;
    }
    ImFontAtlas* atlas = ImGui::GetIO().Fonts;
    ImVec2 white = atlas->TexUvWhitePixel;
    ImU32 shadow = retro_ui_color_imgui(retro_ui_palette()->text_shadow);
    ImVector<ImDrawIdx>* indices = &g_retro_ui.text_shadow.indices;   // kept from frame to frame: nothing allocated
    for (int l = 0; l < draw_data->CmdLists.Size; l++)
    {
        ImDrawList* list = draw_data->CmdLists[l];
        float offset = draw_list_block(list, scale);   // the shadow one retro pixel away, at the window's size
        indices->resize(0);
        indices->reserve(list->IdxBuffer.Size * 2);
        for (int c = 0; c < list->CmdBuffer.Size; c++)
        {
            ImDrawCmd* command = &list->CmdBuffer[c];
            unsigned int first = static_cast<unsigned int>(indices->Size);
            const ImDrawIdx* source = list->IdxBuffer.Data + command->IdxOffset;
            unsigned int count = command->ElemCount;
            bool font = command->UserCallback == nullptr && command->TexRef._TexData == atlas->TexData;
            // A run of letters (one piece of text) gets all its shadows first,
            // then the letters, so no shadow covers a letter of its own text.
            unsigned int run = 0;
            for (unsigned int i = 0; i <= count; i += 3)
            {
                bool glyph = font && i < count && is_glyph(list, command, source + i, white) && !is_icon(list, command, source + i);
                if (glyph)
                {
                    continue;
                }
                if (i > run && shadow_fits(list, command, static_cast<int>(i - run)))
                {
                    for (unsigned int t = run; t < i; t += 3)
                    {
                        add_shadow_triangle(list, command, source + t, offset, shadow, indices);
                    }
                }
                for (unsigned int t = run; t < i + 3 && t < count; t++)
                {
                    indices->push_back(source[t]);
                }
                run = i + 3;
            }
            command->IdxOffset = first;
            command->ElemCount = static_cast<unsigned int>(indices->Size) - first;
        }
        list->IdxBuffer.swap(*indices);
    }
    int vertices = 0;
    int total_indices = 0;
    for (int l = 0; l < draw_data->CmdLists.Size; l++)
    {
        vertices += draw_data->CmdLists[l]->VtxBuffer.Size;
        total_indices += draw_data->CmdLists[l]->IdxBuffer.Size;
    }
    draw_data->TotalVtxCount = vertices;
    draw_data->TotalIdxCount = total_indices;
}

static void text_shadows_hook(ImDrawData* draw_data, void* user)
{
    static_cast<void>(user);
    retro_ui_text_shadows(draw_data, g_retro_ui.text_shadow.scale);
}

void retro_ui_start_text_shadows()
{
    debug_ui_set_draw_data_hook(text_shadows_hook, nullptr);
}

void retro_ui_set_text_shadow_scale(int32_t scale)
{
    g_retro_ui.text_shadow.scale = scale < 1 ? 1 : scale;
}
