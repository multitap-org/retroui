#include "touch_ui.h"

#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "imgui.h"
#include "imgui_internal.h"   // the focus without starting to type

#include "key_text.h"
#include "pixel_font_imgui.h"
#include "retro_ui.h"
#include "retro_ui_internal.h"   // the HD font and the sampler text needs
#include "touch_columns.h"

// Retro pixels across the short side of the screen (a phone's 390 dp at 2 dp
// per retro pixel: the mockups' size).
constexpr float SHORT_SIDE_RETRO_PIXELS = 195.0f;

// The lip under normal and primary buttons, in retro pixels, and the black
// that darkens the face there (28%: darker than any theme's face).
constexpr float BUTTON_LIP = 2.0f;
constexpr uint32_t LIP_SHADE = 0x48000000u;

// Window pixels per font pixel for a text size.
static float font_scale(const TouchUi* ui, TouchText size)
{
    if (size == TouchText::big)
    {
        return static_cast<float>((ui->scale * 3) / 2);
    }
    if (size == TouchText::help)
    {
        return static_cast<float>(retro_ui_help_scale(ui->scale));   // UI HELP SIZE's
    }
    if (size == TouchText::smaller)
    {
        return static_cast<float>(ui->scale > 2 ? ui->scale - 1 : ui->scale);   // whole blocks stay sharp
    }
    return static_cast<float>(ui->scale);
}

static float font_size(const TouchUi* ui, TouchText size)
{
    return PIXEL_FONT_IMGUI_UNIT * font_scale(ui, size);
}

// Retro pixels to window pixels, on whole pixels.
static float px(const TouchUi* ui, float retro)
{
    return std::floor(retro * static_cast<float>(ui->scale));
}

float touch_ui_swatches(const TouchUi* ui, float x, float y, const uint32_t* colors, uint32_t count, TouchText size)
{
    float block = static_cast<float>(ui->scale);
    float height = std::floor(touch_ui_text_height(ui, size) * block);
    float drawn = retro_ui_internal_swatches(ImGui::GetWindowDrawList(), px(ui, x), px(ui, y), block, height, colors, count);
    return drawn / block;
}

int32_t touch_ui_scale_for(float width, float height)
{
    float short_side = width < height ? width : height;
    int32_t scale = static_cast<int32_t>(short_side / SHORT_SIDE_RETRO_PIXELS);
    return scale < 1 ? 1 : scale;
}

int32_t touch_ui_scale_with_offset(float width, float height, int32_t offset)
{
    int32_t automatic = touch_ui_scale_for(width, height);
    int32_t scale = automatic + offset;
    float short_side = width < height ? width : height;
    // Bigger steps stop where the short side would hold too few retro pixels.
    while (scale > automatic && short_side / static_cast<float>(scale) < TOUCH_UI_MIN_SHORT_SIDE)
    {
        scale--;
    }
    return scale < 1 ? 1 : scale;
}

void touch_ui_phone_window_size(bool landscape, int32_t* width, int32_t* height)
{
    // A tall phone's proportions at 2 window pixels per retro pixel (the
    // short side 420 >= 2 x 195; the long side about 2.14 times it).
    constexpr int32_t PHONE_SHORT_SIDE = 420;
    constexpr int32_t PHONE_LONG_SIDE  = 900;
    *width  = landscape ? PHONE_LONG_SIDE : PHONE_SHORT_SIDE;
    *height = landscape ? PHONE_SHORT_SIDE : PHONE_LONG_SIDE;
}

void touch_ui_begin_screen(const TouchUi* ui, const char* id)
{
    const ImGuiIO& io = ImGui::GetIO();
    // Gamepad navigation needs a focused window: the screen's when none is
    // (at start, after a sheet closes).
    if (!ImGui::IsWindowFocused(ImGuiFocusedFlags_AnyWindow))
    {
        ImGui::SetNextWindowFocus();
    }
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
    ImGui::SetNextWindowSize(io.DisplaySize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, retro_ui_color_imgui(ui->palette.background));
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings |
                             ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoMove;
    ImGui::Begin(id, nullptr, flags);
    // The pixel font must be sampled with nearest filtering to stay sharp.
    retro_ui_internal_text_sampler(ImGui::GetWindowDrawList());
}

void touch_ui_begin_overlay(const TouchUi* ui, const char* id)
{
    ImGui::SetNextWindowFocus();
    touch_ui_begin_overlay_covered(ui, id);
}

void touch_ui_begin_overlay_covered(const TouchUi* ui, const char* id)
{
    (void)ui;
    const ImGuiIO& io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
    ImGui::SetNextWindowSize(io.DisplaySize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove |
                             ImGuiWindowFlags_NoBackground;
    ImGui::Begin(id, nullptr, flags);
    retro_ui_internal_text_sampler(ImGui::GetWindowDrawList());
}

void touch_ui_end_screen()
{
    ImGui::GetWindowDrawList()->AddCallback(ImGui::GetPlatformIO().DrawCallback_SetSamplerLinear, nullptr);
    ImGui::End();
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(3);
}

float touch_ui_width(const TouchUi* ui)
{
    return std::floor(ImGui::GetIO().DisplaySize.x / static_cast<float>(ui->scale));
}

float touch_ui_height(const TouchUi* ui)
{
    return std::floor((ImGui::GetIO().DisplaySize.y - retro_ui_bottom_reserved()) / static_cast<float>(ui->scale));
}

// A key named in a text (key_text_mark) is a chip.
static constexpr KeyTextChip WORDS_KEY = {};

// Window pixels per pixel of the font.
static float font_pixel(const TouchUi* ui, TouchText size)
{
    return font_size(ui, size) / PIXEL_FONT_IMGUI_UNIT;
}

float touch_ui_text_width(const TouchUi* ui, const char* text, TouchText size)
{
    if (key_text_marked(text))
    {
        return key_text_width(text, &WORDS_KEY) * font_pixel(ui, size) / static_cast<float>(ui->scale);
    }
    ImVec2 measured = retro_ui_internal_font(ui->font)->CalcTextSizeA(font_size(ui, size), FLT_MAX, 0.0f, text);
    return measured.x / static_cast<float>(ui->scale);
}

float touch_ui_text_height(const TouchUi* ui, TouchText size)
{
    return font_size(ui, size) / static_cast<float>(ui->scale);
}

float touch_ui_imgui_font_size(const TouchUi* ui, TouchText size)
{
    const ImGuiStyle& style = ImGui::GetStyle();
    float imgui_scale = style.FontScaleMain * style.FontScaleDpi;
    return font_size(ui, size) / (imgui_scale > 0.0f ? imgui_scale : 1.0f);
}

float touch_ui_text(const TouchUi* ui, float x, float y, const char* text, uint32_t argb, TouchText size)
{
    if (key_text_marked(text))
    {
        ImGui::PushFont(retro_ui_internal_font(ui->font), touch_ui_imgui_font_size(ui, size));
        key_text_draw(text, &WORDS_KEY, px(ui, x), px(ui, y), font_pixel(ui, size), argb, 1.0f);
        ImGui::PopFont();
        return touch_ui_text_width(ui, text, size);
    }
    ImGui::GetWindowDrawList()->AddText(retro_ui_internal_font(ui->font), font_size(ui, size), ImVec2(px(ui, x), px(ui, y)), retro_ui_color_imgui(argb), text);
    return touch_ui_text_width(ui, text, size);
}

void touch_ui_text_pixels(const TouchUi* ui, float x, float y, const char* text, uint32_t argb, float pixel)
{
    ImGui::GetWindowDrawList()->AddText(retro_ui_internal_font(ui->font), pixel * PIXEL_FONT_IMGUI_UNIT, ImVec2(px(ui, x), px(ui, y)),
                                        retro_ui_color_imgui(argb), text);
}

void touch_ui_text_fit(const TouchUi* ui, float x, float y, float width, const char* text, uint32_t argb, TouchText size)
{
    if (touch_ui_text_width(ui, text, size) <= width)
    {
        touch_ui_text(ui, x, y, text, argb, size);
        return;
    }
    const char* ellipsis = "\xE2\x80\xA6";
    char cut[512] = {};
    std::snprintf(cut, sizeof(cut) - 4, "%s", text);
    size_t length = std::strlen(cut);
    do
    {
        // One character less (a UTF-8 one whole), no space before the "…".
        while (length > 0 && (static_cast<unsigned char>(cut[length - 1]) & 0xC0u) == 0x80u)
        {
            length--;
        }
        length = length > 0 ? length - 1 : 0;
        while (length > 0 && cut[length - 1] == ' ')
        {
            length--;
        }
        std::snprintf(cut + length, 4, "%s", ellipsis);
    } while (length > 0 && touch_ui_text_width(ui, cut, size) > width);
    touch_ui_text(ui, x, y, cut, argb, size);
}

void touch_ui_focus_next()
{
    ImGui::SetKeyboardFocusHere();
}

void touch_ui_focus_next_quiet()
{
    ImGui::SetKeyboardFocusHere();
    ImGui::GetCurrentContext()->NavMoveFlags &= ~ImGuiNavMoveFlags_Activate;
}

void touch_ui_rect(const TouchUi* ui, float x, float y, float width, float height, uint32_t argb)
{
    ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(px(ui, x), px(ui, y)), ImVec2(px(ui, x + width), px(ui, y + height)),
                                              retro_ui_color_imgui(argb));
}

// The theme's corner radius in window pixels (0: square).
static float corner_px(const TouchUi* ui)
{
    return static_cast<float>(ui->palette.corner_radius * static_cast<uint32_t>(ui->scale));
}

static void outline_square(const TouchUi* ui, float x, float y, float width, float height, float thickness, uint32_t argb);

void touch_ui_face(const TouchUi* ui, float x, float y, float width, float height, uint32_t argb)
{
    ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(px(ui, x), px(ui, y)), ImVec2(px(ui, x + width), px(ui, y + height)),
                                              retro_ui_color_imgui(argb), corner_px(ui));
}

void touch_ui_lipped_face(const TouchUi* ui, float x, float y, float width, float height, float lip, uint32_t face,
                          uint32_t lip_color)
{
    if (corner_px(ui) > 0.0f)
    {
        // One rounded shape in the lip's color, with the face over all but its bottom band.
        touch_ui_face(ui, x, y, width, height, lip_color);
        touch_ui_face(ui, x, y, width, height - lip, face);
        return;
    }
    touch_ui_rect(ui, x, y, width, height, face);
    touch_ui_rect(ui, x, y + height - lip, width, lip, lip_color);
}

float touch_ui_text_wrapped_height(const TouchUi* ui, float width, const char* text, TouchText size)
{
    ImVec2 measured = retro_ui_internal_font(ui->font)->CalcTextSizeA(font_size(ui, size), FLT_MAX, px(ui, width), text);
    return std::ceil(measured.y / static_cast<float>(ui->scale));
}

float touch_ui_text_wrapped(const TouchUi* ui, float x, float y, float width, const char* text, uint32_t argb,
                            TouchText size)
{
    ImGui::GetWindowDrawList()->AddText(retro_ui_internal_font(ui->font), font_size(ui, size), ImVec2(px(ui, x), px(ui, y)),
                                        retro_ui_color_imgui(argb), text, nullptr, px(ui, width));
    return touch_ui_text_wrapped_height(ui, width, text, size);
}

void touch_ui_image(const TouchUi* ui, uint64_t texture, float x, float y, float width, float height,
                    float u_max, float v_max)
{
    ImGui::GetWindowDrawList()->AddImage(ImTextureRef(static_cast<ImTextureID>(texture)), ImVec2(px(ui, x), px(ui, y)),
                                         ImVec2(px(ui, x + width), px(ui, y + height)), ImVec2(0.0f, 0.0f), ImVec2(u_max, v_max));
}

void touch_ui_image_smooth(const TouchUi* ui, uint64_t texture, float x, float y, float width, float height,
                           float u_max, float v_max)
{
    // Bilinear for this image only, then back to the screen's nearest (the
    // pixel font's: touch_ui_begin_screen).
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    const ImGuiPlatformIO& platform_io = ImGui::GetPlatformIO();
    draw_list->AddCallback(platform_io.DrawCallback_SetSamplerLinear, nullptr);
    draw_list->AddImage(ImTextureRef(static_cast<ImTextureID>(texture)), ImVec2(px(ui, x), px(ui, y)),
                        ImVec2(px(ui, x + width), px(ui, y + height)), ImVec2(0.0f, 0.0f), ImVec2(u_max, v_max));
    retro_ui_internal_text_sampler(draw_list);
}

// Where text of `size` goes to look centered in a box `height` tall: the
// letters are rows 2..6 of the font's 8-row cell, so the cell sits half a
// font pixel higher than plain centering would put it.
float touch_ui_centered_text_y(const TouchUi* ui, float y, float height, TouchText size)
{
    float font_pixel = font_scale(ui, size) / static_cast<float>(ui->scale);
    float cell = touch_ui_text_height(ui, size);
    return std::floor(y + (height - cell) * 0.5f - 0.5f * font_pixel);
}

bool touch_ui_button(const TouchUi* ui, const char* id, float x, float y, float width, float height,
                     const char* label, TouchButton style, TouchText size)
{
    // ImGui does the hit testing and the press state; we draw everything.
    if (ui->columns != nullptr)
    {
        touch_columns_before(ui->columns, id);
    }
    ImGui::SetCursorScreenPos(ImVec2(px(ui, x), px(ui, y)));
    // EnableNav: reachable with a gamepad (ImGui draws the focus around it).
    bool tapped = ImGui::InvisibleButton(id, ImVec2(px(ui, x + width) - px(ui, x), px(ui, y + height) - px(ui, y)),
                                         ImGuiButtonFlags_EnableNav);
    if (ui->columns != nullptr)
    {
        touch_columns_after(ui->columns, x, y, width, height);
    }
    if (ui->focus != nullptr && ImGui::IsItemFocused())
    {
        ui->focus->has = true;
        ui->focus->y = y;
        ui->focus->height = height;
    }
    bool pressed = ImGui::IsItemActive();
    const RetroUiPalette* palette = &ui->palette;

    // At rest, the theme's second button color (r2a071; only buttons, r2a076).
    uint32_t face = pressed ? palette->button_face : palette->button_idle;
    uint32_t text = pressed ? palette->button_text : palette->button_idle_text;
    bool lip = true;
    if (style == TouchButton::primary)
    {
        face = palette->highlight;
        text = palette->text_highlight;
    }
    else if (style == TouchButton::card)
    {
        face = pressed ? palette->highlight : palette->panel_face;
        text = retro_ui_text_on(face);
        lip = false;
    }
    else if (style == TouchButton::field)
    {
        face = pressed ? palette->highlight : palette->field_face;
        text = palette->field_text;
        lip = false;
    }
    else if (style == TouchButton::ghost || style == TouchButton::plain)
    {
        text = pressed && style == TouchButton::plain ? palette->highlight : palette->text;
        lip = false;
    }

    // The lip is the face's bottom BUTTON_LIP rows, darkened. Pressed, the
    // face moves down by the lip's height and the lip is gone: pushed in.
    float face_top = y;
    float face_height = height;
    if (lip)
    {
        face_height = height - BUTTON_LIP;
        face_top = pressed ? y + BUTTON_LIP : y;
    }

    if (style == TouchButton::ghost)
    {
        // An outline one retro pixel thick.
        uint32_t edge = pressed ? palette->highlight : palette->panel_light;
        touch_ui_outline(ui, x, y, width, height, 1.0f, edge);
    }
    else if (style == TouchButton::plain)
    {
        // Nothing behind the label.
    }
    else if (lip && !pressed)
    {
        touch_ui_lipped_face(ui, x, y, width, height, BUTTON_LIP, face, LIP_SHADE);
    }
    else
    {
        touch_ui_face(ui, x, face_top, width, face_height, face);
    }

    if (label != nullptr && label[0] != '\0')
    {
        // Centered on its ink: the measured width counts the last letter's gap (a font pixel).
        float text_width = touch_ui_text_width(ui, label, size) - touch_ui_text_height(ui, size) / 8.0f;
        bool left = style == TouchButton::card || style == TouchButton::ghost;
        float text_x = left ? x + 10.0f
                                                                                 : std::floor(x + (width - text_width) * 0.5f);
        touch_ui_text(ui, text_x, touch_ui_centered_text_y(ui, face_top, face_height, size), label, text, size);
    }
    return tapped;
}

bool touch_ui_area(const TouchUi* ui, const char* id, float x, float y, float width, float height, bool* held,
                   TouchNav nav)
{
    ImGui::SetCursorScreenPos(ImVec2(px(ui, x), px(ui, y)));
    ImGuiButtonFlags flags = nav == TouchNav::reachable ? ImGuiButtonFlags_EnableNav : ImGuiButtonFlags_None;
    bool tapped = ImGui::InvisibleButton(id, ImVec2(px(ui, x + width) - px(ui, x), px(ui, y + height) - px(ui, y)), flags);
    *held = ImGui::IsItemActive();
    return tapped;
}

constexpr float FIELD_PADDING = 10.0f;   // as a row's text
constexpr float FIELD_LINE_GAP = 4.0f;

void touch_ui_field(const TouchUi* ui, const char* id, float x, float y, float width, float height, const char* label,
                    const char* hint, char* buffer, size_t buffer_size)
{
    const RetroUiPalette* palette = &ui->palette;
    touch_ui_rect(ui, x, y, width, height, palette->field_face);
    float line = touch_ui_text_height(ui, TouchText::normal);
    float top = y + std::ceil((height - 2.0f * line - FIELD_LINE_GAP) * 0.5f);
    touch_ui_text(ui, x + FIELD_PADDING, top, label, retro_ui_text_on(palette->field_face), TouchText::normal);
    // ImGui's own field over the whole row, its text on the second line: the
    // frame's padding puts it there.
    float text_y = top + line + FIELD_LINE_GAP - y;
    ImGui::PushFont(retro_ui_internal_font(ui->font), touch_ui_imgui_font_size(ui, TouchText::normal));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(px(ui, FIELD_PADDING), std::floor(px(ui, height - text_y - line) * 0.5f)));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_Text, retro_ui_color_vec4(palette->field_text));
    ImGui::PushStyleColor(ImGuiCol_TextDisabled, retro_ui_color_vec4(palette->text_disabled));
    float field_height = ImGui::GetFrameHeight();
    ImGui::SetCursorScreenPos(ImVec2(px(ui, x), px(ui, y + text_y + line) + std::floor(px(ui, height - text_y - line) * 0.5f) - field_height));
    ImGui::SetNextItemWidth(px(ui, x + width) - px(ui, x));
    if (ui->columns != nullptr)
    {
        touch_columns_before(ui->columns, id);
    }
    ImGui::InputTextWithHint(id, hint, buffer, buffer_size);
    if (ui->columns != nullptr)
    {
        touch_columns_after(ui->columns, x, y, width, height);
    }
    ImGui::PopStyleColor(3);
    ImGui::PopStyleVar();
    ImGui::PopFont();
    if (ui->focus != nullptr && ImGui::IsItemFocused())
    {
        ui->focus->has = true;
        ui->focus->y = y;
        ui->focus->height = height;
    }
}

void touch_ui_lamp(const TouchUi* ui, float x, float y, uint32_t argb)
{
    touch_ui_rect(ui, x, y + 2.0f, TOUCH_UI_LAMP, TOUCH_UI_LAMP, argb);
}

void touch_ui_push_clip(const TouchUi* ui, float x, float y, float width, float height)
{
    ImGui::PushClipRect(ImVec2(px(ui, x), px(ui, y)), ImVec2(px(ui, x + width), px(ui, y + height)), true);
}

void touch_ui_pop_clip()
{
    ImGui::PopClipRect();
}

int32_t touch_ui_choices(const TouchUi* ui, const char* id, const char* const* names, int32_t count, int32_t current,
                         float x, float y, float width, float height)
{
    if (count <= 0)
    {
        return -1;
    }
    float each = (width - static_cast<float>(count - 1) * TOUCH_UI_GAP) / static_cast<float>(count);
    int32_t picked = -1;
    // The ids on ImGui's stack (`id`, then the index), not built in a buffer
    // that a long `id` would cut (and the buttons then share one id).
    ImGui::PushID(id);
    for (int32_t i = 0; i < count; i++)
    {
        ImGui::PushID(static_cast<int>(i));
        TouchButton style = i == current ? TouchButton::primary : TouchButton::normal;
        if (touch_ui_button(ui, "##choice", x + static_cast<float>(i) * (each + TOUCH_UI_GAP), y, each, height, names[i],
                            style, TouchText::normal))
        {
            picked = i;
        }
        ImGui::PopID();
    }
    ImGui::PopID();
    return picked;
}

int32_t touch_ui_stepper(const TouchUi* ui, const char* id, const char* value, float x, float y, float width,
                         float height, TouchStep kind)
{
    bool list = kind == TouchStep::list;
    const RetroUiPalette* palette = &ui->palette;
    float value_x = x + height + TOUCH_UI_GAP;
    float value_width = width - 2.0f * (height + TOUCH_UI_GAP);
    int32_t step = 0;
    ImGui::PushID(id);   // (as touch_ui_choices: no buffer to cut a long id)
    if (touch_ui_button(ui, "##minus", x, y, height, height, list ? PIXEL_FONT_UTF8_ARROW_LEFT : "-", TouchButton::normal,
                        TouchText::big))
    {
        step = -1;
    }
    touch_ui_rect(ui, value_x, y, value_width, height, palette->field_face);
    float text_width = touch_ui_text_width(ui, value, TouchText::normal);
    float room = value_width - 2.0f * TOUCH_UI_GAP;
    float text_y = touch_ui_centered_text_y(ui, y, height, TouchText::normal);
    if (text_width > room)
    {
        touch_ui_text_fit(ui, std::floor(value_x + TOUCH_UI_GAP), text_y, room, value, palette->field_text, TouchText::normal);
    }
    else
    {
        touch_ui_text(ui, std::floor(value_x + (value_width - text_width) * 0.5f), text_y, value, palette->field_text,
                      TouchText::normal);
    }
    if (touch_ui_button(ui, "##plus", x + width - height, y, height, height, list ? PIXEL_FONT_UTF8_ARROW_RIGHT : "+",
                        TouchButton::normal, TouchText::big))
    {
        step = 1;
    }
    ImGui::PopID();
    return step;
}

bool touch_ui_slider(const TouchUi* ui, const char* id, float* value, const char* text, float x, float y, float width,
                     float height, const char* name)
{
    const RetroUiPalette* palette = &ui->palette;
    bool held = false;
    touch_ui_area(ui, id, x, y, width, height, &held, TouchNav::taps_only);
    bool changed = false;
    if (held && width > 0.0f)
    {
        float finger = ImGui::GetIO().MousePos.x / static_cast<float>(ui->scale);
        float wanted = (finger - x) / width;
        wanted = wanted < 0.0f ? 0.0f : (wanted > 1.0f ? 1.0f : wanted);
        wanted = std::round(wanted * 20.0f) / 20.0f;   // 5% steps
        changed = wanted != *value;
        *value = wanted;
    }
    touch_ui_rect(ui, x, y, width, height, palette->field_face);
    uint32_t fill = held ? palette->highlight : palette->control;   // (a control, r2a077)
    constexpr float NAMED_FILL = 0.45f;   // the field's text is read on it too
    touch_ui_rect(ui, x, y, std::floor(width * *value), height, name != nullptr ? retro_ui_color_with_alpha(fill, NAMED_FILL) : fill);
    outline_square(ui, x, y, width, height, 1.0f, palette->button_light);
    float text_width = touch_ui_text_width(ui, text, TouchText::normal);
    if (name != nullptr)
    {
        constexpr float SIDE = 5.0f;
        float text_y = touch_ui_centered_text_y(ui, y, height, TouchText::normal);
        touch_ui_text_fit(ui, x + SIDE, text_y, width - text_width - 3.0f * SIDE, name, palette->field_text, TouchText::normal);
        touch_ui_text(ui, x + width - text_width - SIDE, text_y, text, palette->field_text, TouchText::normal);
        return changed;
    }
    touch_ui_text(ui, std::floor(x + (width - text_width) * 0.5f), touch_ui_centered_text_y(ui, y, height, TouchText::normal), text,
                  palette->field_text, TouchText::normal);
    return changed;
}

// The outline as four rectangles, whatever the corner radius (a slider's
// track is square).
static void outline_square(const TouchUi* ui, float x, float y, float width, float height, float thickness, uint32_t argb)
{
    touch_ui_rect(ui, x, y, width, thickness, argb);
    touch_ui_rect(ui, x, y + height - thickness, width, thickness, argb);
    touch_ui_rect(ui, x, y, thickness, height, argb);
    touch_ui_rect(ui, x + width - thickness, y, thickness, height, argb);
}

void touch_ui_outline(const TouchUi* ui, float x, float y, float width, float height, float thickness, uint32_t argb)
{
    float radius = corner_px(ui);
    if (radius > 0.0f)
    {
        // The stroke is centered on the path: inset by half of it so it stays inside the rectangle.
        float half = thickness * 0.5f;
        float inner = radius - px(ui, half);
        ImGui::GetWindowDrawList()->AddRect(ImVec2(px(ui, x + half), px(ui, y + half)),
                                            ImVec2(px(ui, x + width - half), px(ui, y + height - half)),
                                            retro_ui_color_imgui(argb), inner > 0.0f ? inner : 0.0f, 0, px(ui, thickness));
        return;
    }
    outline_square(ui, x, y, width, height, thickness, argb);
}

// --- Card -------------------------------------------------------------------

// Inside the card: the padding at the sides, where the text starts under the
// title, the gap between text lines, and the button's size and margin.
constexpr float CARD_PADDING = 8.0f;
constexpr float CARD_TEXT_TOP = 28.0f;
constexpr float CARD_LINE_GAP = 3.0f;
constexpr float CARD_BOTTOM_PLAIN = 6.0f;
constexpr float CARD_BOTTOM_BUTTON = 32.0f;
constexpr float CARD_BUTTON_WIDTH = 60.0f;
constexpr float CARD_BUTTON_HEIGHT = 20.0f;
constexpr float CARD_BUTTON_MARGIN = 6.0f;   // under the button
constexpr uint32_t CARD_TEXT_DIM = 0xB0000000u;   // the text lines' opacity

float touch_card_text_width_max(float screen_width)
{
    return screen_width - 2.0f * TOUCH_CARD_SCREEN_MARGIN - 2.0f * CARD_PADDING;
}

float touch_card_width(float screen_width, float content_width)
{
    float widest = screen_width - 2.0f * TOUCH_CARD_SCREEN_MARGIN;
    float width = content_width + 2.0f * CARD_PADDING;
    width = width < TOUCH_CARD_MIN_WIDTH ? TOUCH_CARD_MIN_WIDTH : width;
    return width > widest ? widest : width;
}

float touch_card_height(int32_t line_count, float line_height, bool has_button)
{
    float lines = static_cast<float>(line_count) * line_height;
    return CARD_TEXT_TOP + lines + (has_button ? CARD_BOTTOM_BUTTON : CARD_BOTTOM_PLAIN);
}

// The text's next line from `start`: the most words that fit in `width`
// (one word alone when even that doesn't fit, as it is). Copied to `line`;
// returns where the line after it starts.
static const char* card_next_line(TouchCardMeasure measure, const void* user, TouchText size, const char* start,
                                  float width, char* line, size_t line_size)
{
    size_t length = std::strlen(start);
    size_t best = 0;
    for (size_t cut = 1; cut <= length; cut++)
    {
        if (cut < length && (start[cut] != ' ' || key_text_inside(start, cut)))
        {
            continue;
        }
        std::snprintf(line, line_size, "%.*s", static_cast<int>(cut), start);
        float line_width = measure(user, line, size);
        if (line_width > width && best > 0)
        {
            break;
        }
        best = cut;
        if (line_width > width)
        {
            break;   // one word too wide: alone, as it is
        }
    }
    std::snprintf(line, line_size, "%.*s", static_cast<int>(best), start);
    const char* next = start + best;
    while (*next == ' ')
    {
        next++;
    }
    return next;
}

// `line` is the last one shown and more text follows: it ends with "..."
// instead, words (or, for one long word, characters) taken off until it fits.
static void card_end_cut(TouchCardMeasure measure, const void* user, TouchText size, float width, char* line,
                         size_t line_size)
{
    char shown[TOUCH_CARD_LINE_BYTES + 4] = {};
    size_t length = std::strlen(line);
    if (line_size < 4)
    {
        return;
    }
    if (length > line_size - 4)
    {
        length = line_size - 4;   // room for the dots (at a UTF-8 sequence's start)
        while (length > 0 && (static_cast<unsigned char>(line[length]) & 0xC0u) == 0x80u)
        {
            length--;
        }
    }
    while (true)
    {
        std::snprintf(shown, sizeof(shown), "%.*s...", static_cast<int>(length), line);
        if (length == 0 || measure(user, shown, size) <= width)
        {
            break;
        }
        size_t space = length;
        while (space > 0 && line[space - 1] != ' ')
        {
            space--;
        }
        if (space > 0)
        {
            length = space - 1;   // the last word off, and its space
        }
        else
        {
            length--;   // one word: a character off (a whole UTF-8 sequence)
            while (length > 0 && (static_cast<unsigned char>(line[length]) & 0xC0u) == 0x80u)
            {
                length--;
            }
        }
        while (length > 0 && line[length - 1] == ' ')
        {
            length--;
        }
    }
    std::snprintf(line, line_size, "%s", shown);
}

// `text` broken into at most `max_lines` lines of `lines` (`*count` set),
// the last ending with "..." when there was more. True if it was cut.
static bool card_break(TouchCardMeasure measure, const void* user, TouchText size, const char* text, float width,
                       char (*lines)[TOUCH_CARD_LINE_BYTES], int32_t max_lines, int32_t* count)
{
    *count = 0;
    const char* rest = text;
    while (rest[0] != '\0' && *count < max_lines)
    {
        rest = card_next_line(measure, user, size, rest, width, lines[*count], TOUCH_CARD_LINE_BYTES);
        (*count)++;
    }
    if (rest[0] == '\0' || *count == 0)
    {
        return false;
    }
    card_end_cut(measure, user, size, width, lines[*count - 1], TOUCH_CARD_LINE_BYTES);
    return true;
}

// Under a title in normal text, before the text lines.
constexpr float CARD_TITLE_GAP = 6.0f;

void touch_card_layout(const TouchCard* card, float screen_width, float screen_height, float normal_height,
                       TouchCardMeasure measure, const void* user, TouchCardLayout* layout)
{
    *layout = TouchCardLayout{};
    float text_width_max = touch_card_text_width_max(screen_width);
    bool has_button = card->button != nullptr;
    layout->line_height = normal_height + CARD_LINE_GAP;

    // The title: big if it fits, else normal, broken if it must.
    float content_width = 0.0f;
    if (measure(user, card->title, TouchText::big) <= text_width_max)
    {
        layout->title_size = TouchText::big;
        layout->title_line_count = 1;
        std::snprintf(layout->title_lines[0], TOUCH_CARD_LINE_BYTES, "%s", card->title);
        layout->text_top = CARD_TEXT_TOP;
    }
    else
    {
        layout->title_size = TouchText::normal;
        layout->cut = card_break(measure, user, TouchText::normal, card->title, text_width_max, layout->title_lines,
                                 TOUCH_CARD_TITLE_MAX_LINES, &layout->title_line_count);
        layout->text_top = CARD_PADDING + static_cast<float>(layout->title_line_count) * layout->line_height +
                           CARD_TITLE_GAP;
    }
    for (int32_t i = 0; i < layout->title_line_count; i++)
    {
        float title_width = measure(user, layout->title_lines[i], layout->title_size);
        content_width = title_width > content_width ? title_width : content_width;
    }

    // The text: as many lines as the screen has room for, at least
    // TOUCH_CARD_MAX_LINES.
    float bottom = has_button ? CARD_BOTTOM_BUTTON : CARD_BOTTOM_PLAIN;
    float room = screen_height - 2.0f * TOUCH_CARD_SCREEN_MARGIN - layout->text_top - bottom;
    int32_t max_lines = room > 0.0f ? static_cast<int32_t>(room / layout->line_height) : 0;
    max_lines = max_lines < TOUCH_CARD_MAX_LINES ? TOUCH_CARD_MAX_LINES : max_lines;
    max_lines = max_lines > TOUCH_CARD_LINES_LIMIT ? TOUCH_CARD_LINES_LIMIT : max_lines;
    bool text_cut = card_break(measure, user, TouchText::normal, card->text, text_width_max, layout->lines, max_lines,
                               &layout->line_count);
    layout->cut = layout->cut || text_cut;
    for (int32_t i = 0; i < layout->line_count; i++)
    {
        float line_width = measure(user, layout->lines[i], TouchText::normal);
        content_width = line_width > content_width ? line_width : content_width;
    }
    layout->width = touch_card_width(screen_width, content_width);
    layout->height = layout->text_top + static_cast<float>(layout->line_count) * layout->line_height + bottom;
}

static float card_measure_ui(const void* user, const char* text, TouchText size)
{
    return touch_ui_text_width(static_cast<const TouchUi*>(user), text, size);
}

bool touch_card(const TouchUi* ui, const char* id, const TouchCard* card)
{
    float screen_width = touch_ui_width(ui);
    float screen_height = touch_ui_height(ui);
    TouchCardLayout layout;
    touch_card_layout(card, screen_width, screen_height, touch_ui_text_height(ui, TouchText::normal), card_measure_ui,
                      ui, &layout);
    bool has_button = card->button != nullptr;
    float width = layout.width;
    float height = layout.height;
    float x = (screen_width - width) / 2.0f;
    float y = (screen_height - height) / 2.0f;
    touch_ui_rect(ui, x, y, width, height, ui->palette.panel_face);
    for (int32_t i = 0; i < layout.title_line_count; i++)
    {
        float title_y = y + CARD_PADDING + static_cast<float>(i) * layout.line_height;
        touch_ui_text(ui, x + CARD_PADDING, title_y, layout.title_lines[i], retro_ui_text_on(ui->palette.panel_face),
                      layout.title_size);
    }
    uint32_t dim = (ui->palette.text & 0x00FFFFFFu) | CARD_TEXT_DIM;
    for (int32_t i = 0; i < layout.line_count; i++)
    {
        float line_y = y + layout.text_top + static_cast<float>(i) * layout.line_height;
        touch_ui_text(ui, x + CARD_PADDING, line_y, layout.lines[i], dim, TouchText::normal);
    }
    if (!has_button)
    {
        return false;
    }
    float button_x = x + width - CARD_PADDING - CARD_BUTTON_WIDTH;
    float button_y = y + height - CARD_BUTTON_MARGIN - CARD_BUTTON_HEIGHT;
    return touch_ui_button(ui, id, button_x, button_y, CARD_BUTTON_WIDTH, CARD_BUTTON_HEIGHT, card->button,
                           TouchButton::primary, TouchText::normal);
}
