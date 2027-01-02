// The side panel (side_panel.h): piccolo's QUICK MENU on every screen.

#include "side_panel.h"

#include <cmath>
#include <cstdio>
#include <cstring>

#include "imgui.h"
#include "imgui_internal.h"   // NavMoveRequestCancel: the arrows are ours (side_panel_move)

#include "pixel_font_imgui.h"   // PIXEL_FONT_UTF8_ARROW_RIGHT, pixel_font_imgui_hold_ring
#include "retro_ui.h"           // retro_ui_tooltip, retro_ui_ease_out
#include "retro_ui_controls.h"  // retro_ui_glyph_tab_*: the strip's look
#include "retro_ui_help_lines.h"
#include "retro_ui_internal.h"

constexpr float HELP_PAD  = 4.0f;   // inside the help bar
constexpr float STRIP_MORE = 9.0f;   // the arrow's row at the strip's edge when there are more tabs
constexpr uint64_t HOLD_SHOWN_AFTER_MS = 150;   // a short press doesn't flash the hold's bar
constexpr float ITEM_TEXT_INSET = SIDE_PANEL_TEXT_INSET;
constexpr float SLIDER_BAR = 6.0f;    // a slider's bar, and the room over and under it
constexpr float SLIDER_PAD = 3.0f;
constexpr float SLIDER_KNOB = 4.0f;
constexpr float STEPPER_ARROW = 20.0f;   // what a tap on a stepper's ◀ or ▶ may miss by

// ---------------------------------------------------------------------------
// The width (no ImGui)

float side_panel_width(float screen_width, float screen_height, bool phone)
{
    if (screen_width <= 0.0f || screen_height <= 0.0f)
    {
        return 0.0f;
    }
    float share = SIDE_PANEL_SHARE_PORTRAIT;
    if (screen_height <= screen_width)
    {
        share = SIDE_PANEL_WIDTH_WANTED / screen_width;
        // A console or TV (a big screen far away): 60 %, as the desktop
        // (Andrés, 2026-12-21: at 70 % too much stays empty).
        float least = phone && !retro_ui_console() ? SIDE_PANEL_SHARE_MIN_PHONE : SIDE_PANEL_SHARE_MIN;
        share = share < least ? least : share;
        share = share > SIDE_PANEL_SHARE_MAX ? SIDE_PANEL_SHARE_MAX : share;
    }
    // (a hair more: 230 / 320 of 320 must be 230, not 229)
    return std::floor(screen_width * share + 0.001f);
}

// ---------------------------------------------------------------------------
// The arrows (no ImGui)

static const SidePanelSpot* find_spot(const SidePanelSpot* spots, uint32_t count, uint32_t id)
{
    for (uint32_t i = 0; id != 0 && i < count; i++)
    {
        if (spots[i].id == id)
        {
            return &spots[i];
        }
    }
    return nullptr;
}

// The list's item to land on: the one before, else its first.
static uint32_t list_landing(const SidePanelSpot* spots, uint32_t count, uint32_t remembered)
{
    const SidePanelSpot* before = find_spot(spots, count, remembered);
    if (before != nullptr && !before->tab)
    {
        return before->id;
    }
    for (uint32_t i = 0; i < count; i++)
    {
        if (!spots[i].tab)
        {
            return spots[i].id;
        }
    }
    return 0;
}

// The tab to land on: the open one.
static uint32_t tab_landing(const SidePanelSpot* spots, uint32_t count)
{
    for (uint32_t i = 0; i < count; i++)
    {
        if (spots[i].tab && spots[i].open)
        {
            return spots[i].id;
        }
    }
    return 0;
}

// On the same row: they share some height.
static bool same_row(const SidePanelSpot* a, const SidePanelSpot* b)
{
    return a->y < b->y + b->height && b->y < a->y + a->height;
}

// The neighbour at the left or right on `from`'s row, 0 when there's none.
static uint32_t neighbour(const SidePanelSpot* spots, uint32_t count, const SidePanelSpot* from, bool right)
{
    const SidePanelSpot* best = nullptr;
    for (uint32_t i = 0; i < count; i++)
    {
        const SidePanelSpot* spot = &spots[i];
        bool beyond = right ? spot->x > from->x : spot->x < from->x;
        if (spot->tab != from->tab || !beyond || !same_row(spot, from))
        {
            continue;
        }
        if (best == nullptr || (right ? spot->x < best->x : spot->x > best->x))
        {
            best = spot;
        }
    }
    return best != nullptr ? best->id : 0;
}

// The nearest row above or below in the same column, and on it the item
// nearest across. 0 at the ends (no wrapping).
static uint32_t next_row(const SidePanelSpot* spots, uint32_t count, const SidePanelSpot* from, bool down)
{
    const SidePanelSpot* best = nullptr;
    float best_rows = 0.0f;
    float best_across = 0.0f;
    for (uint32_t i = 0; i < count; i++)
    {
        const SidePanelSpot* spot = &spots[i];
        bool beyond = down ? spot->y > from->y : spot->y < from->y;
        if (spot->tab != from->tab || !beyond || same_row(spot, from))
        {
            continue;
        }
        float rows = std::fabs(spot->y - from->y);
        float across = std::fabs(spot->x + spot->width * 0.5f - from->x - from->width * 0.5f);
        if (best == nullptr || rows < best_rows || (rows == best_rows && across < best_across))
        {
            best = spot;
            best_rows = rows;
            best_across = across;
        }
    }
    return best != nullptr ? best->id : 0;
}

uint32_t side_panel_move(const SidePanelSpot* spots, uint32_t count, uint32_t focused, uint32_t remembered,
                         SidePanelMove move)
{
    if (move == SidePanelMove::none)
    {
        return 0;
    }
    const SidePanelSpot* from = find_spot(spots, count, focused);
    if (from == nullptr)
    {
        return list_landing(spots, count, remembered);   // after the mouse: the first arrow takes the focus
    }
    uint32_t side = 0;
    switch (move)
    {
        case SidePanelMove::up:
            return next_row(spots, count, from, false);
        case SidePanelMove::down:
            return next_row(spots, count, from, true);
        // Left and right: the neighbour on the same row first, in either column
        // (RESUME and RESTART side by side on the phone's HOME); then the
        // other column, from the list's left edge or the tabs' right one.
        case SidePanelMove::left:
            side = neighbour(spots, count, from, false);
            return side != 0 || from->tab ? side : tab_landing(spots, count);
        case SidePanelMove::right:
            side = neighbour(spots, count, from, true);
            return side != 0 || !from->tab ? side : list_landing(spots, count, remembered);
        case SidePanelMove::none:
            break;
    }
    return 0;
}

// ---------------------------------------------------------------------------
// State

void side_panel_open(SidePanel* panel, uint64_t now_ms)
{
    panel->opened_ms = now_ms;
    panel->just_opened = true;
    panel->strip_scroll = 0.0f;
    panel->strip_drag = TouchDrag{};
    panel->focused = 0;
    panel->picked = 0;
    panel->scroll = 0.0f;
    panel->drag = TouchDrag{};
    panel->focus_first = true;
}

void side_panel_open_in_place(SidePanel* panel, uint64_t now_ms)
{
    side_panel_open(panel, now_ms);
    panel->opened_ms = now_ms >= TOUCH_SIDEBAR_SLIDE_MS ? now_ms - TOUCH_SIDEBAR_SLIDE_MS : 0;
}

void side_panel_page(SidePanel* panel)
{
    panel->picked = 0;
    panel->scroll = 0.0f;
    panel->drag = TouchDrag{};
    panel->focus_first = true;
}

// ---------------------------------------------------------------------------
// Drawing

float side_panel_help_bar_height(const TouchUi* ui, float panel_width)
{
    float text_width = panel_width - 2.0f * HELP_PAD - 1.0f;   // edge to edge, right of the border
    float letter = touch_ui_text_width(ui, "0", TouchText::help);
    float columns = letter > 0.0f ? std::fmax(0.0f, std::floor(text_width / letter)) : 0.0f;
    float lines = static_cast<float>(retro_ui_help_line_count(static_cast<uint32_t>(columns)));
    float text_height = lines * touch_ui_text_height(ui, TouchText::help);
    return std::ceil(text_height) + 2.0f * HELP_PAD + 1.0f;   // and the line on its top
}

bool side_panel_begin(const TouchUi* ui, const char* id, SidePanel* panel, uint64_t now_ms, bool touch,
                      SidePanelFrame* frame)
{
    *frame = SidePanelFrame{};
    if (panel->host)
    {
        // A page is drawn in it, over it: the panel never takes the focus
        // from the page by itself, nor comes in front of it.
        touch_ui_begin_overlay_behind(ui, id);
        if (ImGui::IsWindowAppearing())
        {
            // ... but over what is under them both (HOME): a new window that
            // doesn't come to the front starts behind every other one. The page
            // appears after it this same frame, on top.
            ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());
        }
    }
    else
    {
        touch_ui_begin_overlay(ui, id);
    }
    ImGuiIO& io = ImGui::GetIO();
    bool nav_visible = io.NavVisible;
    if (touch)
    {
        // A phone or a handheld: the finger and the gamepad take turns.
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
        {
            ImGui::SetNavCursorVisible(false);
            nav_visible = false;
        }
    }
    else
    {
        // Opened from a key or a button: the focus shows at once. The mouse
        // moving hides it again (and the help bar with it: tooltips then).
        bool moved = io.MouseDelta.x != 0.0f || io.MouseDelta.y != 0.0f;
        if (panel->focus_first && panel->just_opened)
        {
            ImGui::SetNavCursorVisible(true);
        }
        else if (moved && ImGui::IsMousePosValid())
        {
            ImGui::SetNavCursorVisible(false);
        }
    }
    panel->just_opened = false;
    frame->input = nav_visible ? SidePanelInput::nav : touch ? SidePanelInput::touch : SidePanelInput::mouse;
    if (frame->input == SidePanelInput::nav)
    {
        panel->picked = 0;   // a finger's first tap is forgotten
    }

    float screen_width = touch_ui_width(ui);
    float screen_height = touch_ui_height(ui);
    float eased = retro_ui_ease_out(now_ms, panel->opened_ms, TOUCH_SIDEBAR_SLIDE_MS);
    frame->width = side_panel_width(screen_width, screen_height, touch);
    frame->x = touch_sidebar_x(screen_width, frame->width, eased);
    frame->now_ms = now_ms;
    frame->help_height = side_panel_help_bar_height(ui, frame->width);
    // The guide's line as it was drawn last frame (at UI HELP SIZE, guide_bar.cpp).
    float guide = retro_ui_guide_height() > 0.0f ? retro_ui_guide_height() : SIDE_PANEL_GUIDE;
    frame->guide_height = touch && !panel->touch_guide ? 0.0f : guide;
    if (retro_ui_bottom_reserved() > 0.0f)
    {
        // The screen already ends above the guide (its strip: a console's
        // HOME, the panel's levels): not its row twice (Andrés, 2026-12-21).
        frame->guide_height = 0.0f;
    }
    frame->strip_bottom = screen_height - frame->guide_height;
    frame->list_bottom = frame->strip_bottom - frame->help_height;

    // Back from a page drawn in it: the open tab.
    if (panel->host_leave)
    {
        panel->host_leave = false;
        panel->move_to = tab_landing(panel->spots, panel->spot_count);
        ImGui::SetNavCursorVisible(true);
    }
    // The arrows: ours, from where last frame's items were. With a page in
    // it, only while the panel has the focus (the page's are ImGui's).
    bool ours = true;
    if (panel->host)
    {
        const ImGuiWindow* nav = ImGui::GetCurrentContext()->NavWindow;
        ours = nav == nullptr || nav->RootWindow == ImGui::GetCurrentWindow()->RootWindow;
    }
    panel->slide = 0;
    if (ours)
    {
        ImGui::NavMoveRequestCancel();
        SidePanelMove move = ImGui::IsKeyPressed(ImGuiKey_UpArrow)      ? SidePanelMove::up
                             : ImGui::IsKeyPressed(ImGuiKey_DownArrow)  ? SidePanelMove::down
                             : ImGui::IsKeyPressed(ImGuiKey_LeftArrow)  ? SidePanelMove::left
                             : ImGui::IsKeyPressed(ImGuiKey_RightArrow) ? SidePanelMove::right
                                                                        : SidePanelMove::none;
        if (panel->focused_slider && panel->focused != 0 && panel->picked == 0 &&
            (move == SidePanelMove::left || move == SidePanelMove::right))
        {
            panel->slide = move == SidePanelMove::left ? -1 : 1;
            ImGui::SetNavCursorVisible(true);
        }
        else if (move != SidePanelMove::none)
        {
            panel->move_to = side_panel_move(panel->spots, panel->spot_count, panel->focused, panel->list_focused, move);
            panel->hold_id = 0;
            ImGui::SetNavCursorVisible(true);
        }
    }
    panel->spot_count = 0;
    panel->focused = 0;
    panel->focused_slider = false;

    // The game stays in view beside it (no dimming); a tap there closes it.
    bool held = false;
    bool outside = touch_ui_area(ui, "##side_outside", 0.0f, 0.0f, frame->x, screen_height, &held, TouchNav::taps_only);
    // Its body: the title bar's color, opaque (Andrés, 2026-12-21: the whole
    // sidebar; widgets keep their 80 %), not BACKGROUND: dark, so its white
    // text reads (r2a068 / r2a069).
    touch_ui_rect(ui, frame->x, 0.0f, frame->width, screen_height, retro_ui_panel_backdrop());
    touch_ui_rect(ui, frame->x, 0.0f, 1.0f, screen_height, ui->palette.panel_light);
    return outside;
}

void side_panel_end()
{
    touch_ui_end_screen();
}

TouchSidebarTap side_panel_header(const TouchUi* ui, const SidePanelFrame* frame, const char* title, bool back)
{
    return touch_sidebar_header(ui, frame->x, frame->width, title, back, TouchSidebarClose::cross);
}

float side_panel_top(const TouchUi* ui)
{
    return touch_sidebar_top(ui);
}

float side_panel_list_begin(const TouchUi* ui, SidePanel* panel, SidePanelFrame* frame, float top)
{
    frame->list_top = top;
    frame->focus = TouchFocus{};
    frame->clip_top = top;
    frame->clip_bottom = frame->list_bottom;
    touch_ui_push_clip(ui, frame->x, top, frame->width, frame->list_bottom - top);
    return top - panel->scroll;
}

void side_panel_list_end(const TouchUi* ui, SidePanel* panel, SidePanelFrame* frame, float bottom)
{
    float height = frame->list_bottom - frame->list_top;
    float content = bottom + panel->scroll - frame->list_top + SIDE_PANEL_GAP;
    touch_ui_keep_focus_in_view(&frame->focus, frame->list_top, height, &panel->scroll);
    // A drag on the strip scrolls the strip alone; the right margin is the bar's.
    touch_ui_drag_scroll(ui, &panel->drag, frame->x + frame->strip_width, frame->list_top,
                         frame->width - frame->strip_width - SIDE_PANEL_MARGIN, height, content, &panel->scroll);
    touch_ui_pop_clip();
    // The thin scrollbar in the right margin (a page's the same, Andrés,
    // 2026-12-21): indicator, and held, the list follows it.
    float most = content - height;
    if (most <= 0.0f)
    {
        return;
    }
    float track_x = std::floor(frame->x + frame->width - (SIDE_PANEL_MARGIN + RETRO_UI_THIN_SCROLL) * 0.5f);
    float track_top = frame->list_top + 1.0f;
    float track_height = height - 2.0f;
    RetroUiInternalThumb thumb =
        retro_ui_internal_thumb(track_top, track_height, height, content, panel->scroll, RETRO_UI_THIN_SCROLL_THUMB_LEAST);
    bool held = false;
    touch_ui_area(ui, "##side_thin_bar", frame->x + frame->width - SIDE_PANEL_MARGIN, frame->list_top, SIDE_PANEL_MARGIN, height,
                  &held, TouchNav::taps_only);
    if (held)
    {
        float mouse_y = ImGui::GetIO().MousePos.y / static_cast<float>(ui->scale);
        panel->scroll = retro_ui_internal_thumb_scroll(mouse_y, track_top, track_height, thumb.height, most);
        thumb = retro_ui_internal_thumb(track_top, track_height, height, content, panel->scroll, RETRO_UI_THIN_SCROLL_THUMB_LEAST);
    }
    touch_ui_rect(ui, track_x, track_top, RETRO_UI_THIN_SCROLL, track_height, ui->palette.panel_dark);
    touch_ui_rect(ui, track_x, thumb.top, RETRO_UI_THIN_SCROLL, thumb.height, ui->palette.highlight);
}

float side_panel_strip_begin(const TouchUi* ui, SidePanel* panel, SidePanelFrame* frame, float top, float width)
{
    frame->in_strip = true;
    frame->strip_width = width;
    // The help bar is in the list's column, right of the strip (Andrés,
    // 2026-12-21): its lines for that width, the list above it.
    frame->help_height = side_panel_help_bar_height(ui, frame->width - width + 1.0f);
    frame->list_bottom = frame->strip_bottom - frame->help_height;
    frame->focus = TouchFocus{};
    frame->clip_top = top;
    frame->clip_bottom = frame->strip_bottom - frame->strip_foot;
    // The strip's background down to the button guide, its foot included.
    touch_ui_rect(ui, frame->x + 1.0f, top, width - 1.0f, frame->strip_bottom - top, ui->palette.field_face);
    touch_ui_push_clip(ui, frame->x + 1.0f, top, width - 1.0f, frame->clip_bottom - top);
    return top - panel->strip_scroll;
}

// More above or below the strip's tabs: a small arrow over that edge.
static void draw_more(const TouchUi* ui, float x, float width, float top, float bottom, bool above, bool below)
{
    const char* arrows[2] = {PIXEL_FONT_UTF8_ARROW_UP, PIXEL_FONT_UTF8_ARROW_DOWN};
    bool more[2] = {above, below};
    for (uint32_t i = 0; i < 2; i++)
    {
        if (!more[i])
        {
            continue;
        }
        float y = i == 0 ? top : bottom - STRIP_MORE;
        touch_ui_rect(ui, x + 1.0f, y, width - 1.0f, STRIP_MORE, ui->palette.field_face);
        float arrow = touch_ui_text_width(ui, arrows[i], TouchText::normal);
        touch_ui_text(ui, std::floor(x + (width - arrow) * 0.5f), touch_ui_centered_text_y(ui, y, STRIP_MORE, TouchText::normal),
                      arrows[i], ui->palette.highlight, TouchText::normal);
    }
}

void side_panel_strip_end(const TouchUi* ui, SidePanel* panel, SidePanelFrame* frame, float width, float bottom)
{
    float top = frame->clip_top;
    float height = frame->clip_bottom - top;
    float content = bottom + panel->strip_scroll - top;
    touch_ui_keep_focus_in_view(&frame->focus, top, height, &panel->strip_scroll);
    touch_ui_drag_scroll(ui, &panel->strip_drag, frame->x, top, width, height, content, &panel->strip_scroll);
    draw_more(ui, frame->x, width, top, frame->clip_bottom, panel->strip_scroll > 0.5f,
              panel->strip_scroll < content - height - 0.5f);
    touch_ui_pop_clip();
    frame->in_strip = false;
}

bool side_panel_host(SidePanel* panel, SidePanelFrame* frame, const char* id, float top)
{
    frame->list_top = top;
    frame->clip_top = top;
    frame->clip_bottom = frame->list_bottom;
    uint32_t own_id = static_cast<uint32_t>(ImGui::GetID(id));
    // One spot for the arrows over the whole place, in the list's column.
    if (panel->spot_count < SIDE_PANEL_SPOTS)
    {
        SidePanelSpot* spot = &panel->spots[panel->spot_count];
        panel->spot_count++;
        float x = frame->x + frame->strip_width;
        *spot = {own_id, false, false, x, top, frame->x + frame->width - x, frame->list_bottom - top};
    }
    bool entered = own_id != 0 && panel->move_to == own_id;
    if (entered)
    {
        panel->move_to = 0;
    }
    return entered;
}

void side_panel_host_leave(SidePanel* panel)
{
    panel->host_leave = true;
}

float side_panel_strip_foot_height(float tab_height, int32_t count)
{
    return retro_ui_strip_foot_height(tab_height, count);
}

float side_panel_strip_foot_begin(const TouchUi* ui, SidePanelFrame* frame, float width)
{
    float block = static_cast<float>(ui->scale);
    float top = frame->strip_bottom - frame->strip_foot;
    frame->in_strip = true;
    frame->focus = TouchFocus{};   // (it never scrolls: nothing to keep in view)
    frame->clip_top = top;
    frame->clip_bottom = frame->strip_bottom;
    retro_ui_strip_foot_line(std::floor((frame->x + 1.0f) * block), std::floor(top * block), std::floor((width - 1.0f) * block),
                             block);
    return top + RETRO_UI_STRIP_FOOT_LINE + RETRO_UI_STRIP_FOOT_PAD;
}

void side_panel_strip_foot_end(SidePanelFrame* frame)
{
    frame->in_strip = false;
}

bool side_panel_glyph_tab(const TouchUi* ui, SidePanel* panel, SidePanelFrame* frame, const char* id, float x, float y,
                          float width, float height, UiIcon glyph, const SidePanelItem* item)
{
    float block = static_cast<float>(ui->scale);
    float left = std::floor(x * block);
    float top = std::floor(y * block);
    float wide = std::floor(width * block);
    float tall = std::floor(height * block);
    retro_ui_glyph_tab_back(left, top, wide, tall, block, item->open_tab);
    SidePanelItem tab = *item;
    tab.label = "";
    tab.style = TouchButton::plain;   // no face: the strip is the background
    tab.first_tap_acts = true;        // a tab does nothing to the game
    bool acts = side_panel_item(ui, panel, frame, id, x, y, width, height, &tab);
    retro_ui_glyph_tab_glyph(left, top, wide, tall, block, glyph, item->open_tab, item->enabled);
    return acts;
}

// Where a stepper's two arrows are: ◀ from *left, ▶ from *right, STEPPER_ARROW wide each. Two digits always
// fit between them, so they don't move as it counts.
static void stepper_arrows(const TouchUi* ui, float x, float width, const char* value, float* left, float* right)
{
    float shown = touch_ui_text_width(ui, value, TouchText::normal);
    float room = touch_ui_text_width(ui, "00", TouchText::normal);
    *right = x + width - STEPPER_ARROW;
    *left = *right - std::ceil(shown > room ? shown : room) - STEPPER_ARROW;
}

static void draw_stepper(const TouchUi* ui, float x, float width, float text_y, const SidePanelItem* item, uint32_t text,
                         uint32_t value_text)
{
    float left = 0.0f;
    float right = 0.0f;
    stepper_arrows(ui, x, width, item->value, &left, &right);
    float arrow = touch_ui_text_width(ui, PIXEL_FONT_UTF8_ARROW_LEFT, TouchText::normal);
    float inset = std::floor((STEPPER_ARROW - arrow) * 0.5f);
    touch_ui_text(ui, left + inset, text_y, PIXEL_FONT_UTF8_ARROW_LEFT, text, TouchText::normal);
    touch_ui_text(ui, right + inset, text_y, PIXEL_FONT_UTF8_ARROW_RIGHT, text, TouchText::normal);
    float middle = left + STEPPER_ARROW;
    float value = touch_ui_text_width(ui, item->value, TouchText::normal);
    touch_ui_text(ui, std::floor(middle + (right - middle - value) * 0.5f), text_y, item->value, value_text, TouchText::normal);
}

// The item's face, lip, label, detail and marks (touch_ui_button's look).
// `hold`: how far a held item's hold is (0..1; the ring before its label).
static void draw_item(const TouchUi* ui, float x, float y, float width, float height, const SidePanelItem* item,
                      bool pressed, bool picked, float hold)
{
    const RetroUiPalette* palette = &ui->palette;
    // A button at rest: the theme's second button color (r2a071); pressed, its face.
    bool idle = item->face == 0 && !pressed;
    uint32_t face = item->face != 0 ? item->face : (pressed ? palette->button_face : palette->button_idle);
    uint32_t text = !item->enabled ? palette->text_disabled : retro_ui_rest_text(palette, !idle);
    bool lip = true;
    if (item->style == TouchButton::primary)
    {
        face = palette->highlight;
        text = item->enabled ? palette->text_highlight : palette->text_disabled;
    }
    else if (item->style == TouchButton::ghost || item->style == TouchButton::plain)
    {
        lip = false;
        text = item->enabled ? palette->text : palette->text_disabled;
    }
    if (!item->enabled && item->face == 0 && item->style != TouchButton::ghost && item->style != TouchButton::plain)
    {
        face = palette->field_face;   // greyed: flat, the field's color
        lip = false;
    }
    float face_top = y;
    float face_height = height;
    touch_ui_button_face(ui, x, y, width, height, item->style, face, lip, pressed, &face_top, &face_height);

    bool under = item->value != nullptr && !item->value_beside && !item->slider && !item->stepper;
    float label_height = under ? std::floor(face_height * 0.5f) : face_height;
    float text_y = touch_ui_centered_text_y(ui, face_top, label_height, TouchText::normal);
    float right = x + width - ITEM_TEXT_INSET;
    if (item->opens)
    {
        float arrow = touch_ui_text_width(ui, PIXEL_FONT_UTF8_ARROW_RIGHT, TouchText::normal);
        right -= arrow;
        touch_ui_text(ui, right, text_y, PIXEL_FONT_UTF8_ARROW_RIGHT, text, TouchText::normal);
        right -= ITEM_TEXT_INSET * 0.5f;
    }
    if (item->detail != nullptr && item->detail[0] != '\0')
    {
        float detail = touch_ui_text_width(ui, item->detail, TouchText::normal);
        right -= detail;
        touch_ui_text(ui, right, text_y, item->detail, palette->text_disabled, TouchText::normal);
        right -= ITEM_TEXT_INSET * 0.5f;
    }
    if (item->value != nullptr && item->value_beside)
    {
        // Right aligned; a long one is cut, keeping its start (the label has its place first).
        float arrow = touch_ui_text_width(ui, PIXEL_FONT_UTF8_ARROW_DOWN, TouchText::normal);
        right -= arrow;
        touch_ui_text(ui, right, text_y, PIXEL_FONT_UTF8_ARROW_DOWN, text, TouchText::normal);
        right -= ITEM_TEXT_INSET * 0.5f;
        float left = x + ITEM_TEXT_INSET + touch_ui_text_width(ui, item->label, TouchText::normal) + ITEM_TEXT_INSET;
        float value_width = touch_ui_text_width(ui, item->value, TouchText::normal);
        float value_x = right - value_width > left ? right - value_width : left;
        touch_ui_push_clip(ui, left, y, right - left, height);
        touch_ui_text(ui, value_x, text_y, item->value, item->enabled ? retro_ui_text_on(face) : text, TouchText::normal);
        touch_ui_pop_clip();
        right = left - ITEM_TEXT_INSET * 0.5f;
    }
    if (item->stepper)
    {
        draw_stepper(ui, x, width, text_y, item, text, item->enabled ? retro_ui_text_on(face) : text);
    }
    if (under)
    {
        float value_y = touch_ui_centered_text_y(ui, face_top + label_height, face_height - label_height, TouchText::normal);
        float arrow = touch_ui_text_width(ui, PIXEL_FONT_UTF8_ARROW_DOWN, TouchText::normal);
        touch_ui_text(ui, right - arrow, value_y, PIXEL_FONT_UTF8_ARROW_DOWN, text, TouchText::normal);
        touch_ui_push_clip(ui, x, y, right - arrow - ITEM_TEXT_INSET * 0.5f - x, height);
        float value_x = x + ITEM_TEXT_INSET;
        if (item->layers != nullptr)
        {
            float block = static_cast<float>(ui->scale);
            float square_y = value_y + std::floor((touch_ui_text_height(ui, TouchText::normal) - RETRO_UI_LAYER_SQUARE) * 0.5f);
            for (int i = 0; i < 3; i++)
            {
                ImVec2 at(std::floor(value_x * block), std::floor(square_y * block));
                retro_ui_internal_layer_square(ImGui::GetWindowDrawList(), at, block, i, item->layers[i], item->enabled);
                value_x += RETRO_UI_LAYER_SQUARE + RETRO_UI_LAYER_SQUARE_GAP;
            }
        }
        touch_ui_text(ui, value_x, value_y, item->value, item->enabled ? retro_ui_text_on(face) : text,
                      TouchText::normal);
        touch_ui_pop_clip();
    }
    if (item->slider)
    {
        // The value at the right; the bar along the bottom, the part up to the value lit.
        label_height = face_height - SLIDER_BAR - 2.0f * SLIDER_PAD;
        text_y = touch_ui_centered_text_y(ui, face_top, label_height, TouchText::normal);
        float value_width = touch_ui_text_width(ui, item->value, TouchText::normal);
        right -= value_width;
        touch_ui_text(ui, right, text_y, item->value, item->enabled ? retro_ui_text_on(face) : text, TouchText::normal);
        right -= ITEM_TEXT_INSET;
        if (height > SIDE_PANEL_SLIDER_ROW)
        {
            // The name in lines.
            float name_width = right - x - ITEM_TEXT_INSET;
            float name_height = touch_ui_text_wrapped_height(ui, name_width, item->label, TouchText::normal);
            float name_y = std::floor(face_top + (label_height - name_height) * 0.5f);
            touch_ui_push_clip(ui, x, y, right - x, label_height);
            touch_ui_text_wrapped(ui, x + ITEM_TEXT_INSET, name_y, name_width, item->label, text, TouchText::normal);
            touch_ui_pop_clip();
        }
        float bar_x = x + ITEM_TEXT_INSET;
        float bar_width = width - 2.0f * ITEM_TEXT_INSET;
        float bar_y = face_top + face_height - SLIDER_BAR - SLIDER_PAD;
        touch_ui_rect(ui, bar_x, bar_y, bar_width, SLIDER_BAR, palette->field_face);
        touch_ui_rect(ui, bar_x + std::floor((bar_width - SLIDER_KNOB) * item->fraction), bar_y, SLIDER_KNOB, SLIDER_BAR,
                      item->enabled ? palette->highlight : palette->text_disabled);
    }
    // An item that acts when held: its ring before the label, filling while held (every held action's
    // sign), in the accent color (Andrés, 2026-12-17).
    const char* label = item->label;
    char with_ring[256] = {};
    char ring[8] = {};
    if (item->hold_ms > 0 && item->hold_ring)
    {
        pixel_font_imgui_hold_ring(hold, ring);
        std::snprintf(with_ring, sizeof(with_ring), "%s %s", ring, item->label);
        label = with_ring;
        std::snprintf(ring + std::strlen(ring), sizeof(ring) - std::strlen(ring), " ");   // the ring and its space
    }
    uint32_t under_ring = item->style == TouchButton::ghost || item->style == TouchButton::plain ? retro_ui_panel_backdrop() : face;
    // The label: centered when asked (half of a pair, a slot number), at the left otherwise.
    float label_width = touch_ui_text_width(ui, label, TouchText::normal);
    float label_x = item->centered ? std::floor(x + (width - label_width) * 0.5f) : x + ITEM_TEXT_INSET;
    // A short centered label (a slot number on a phone) has the item's whole width.
    float label_right = item->centered ? x + width : right + ITEM_TEXT_INSET * 0.5f;
    if (!item->slider || height <= SIDE_PANEL_SLIDER_ROW)
    {
        touch_ui_push_clip(ui, x, y, label_right - x, height);
        if (ring[0] != '\0')
        {
            touch_ui_text(ui, label_x, text_y, ring, item->enabled ? retro_ui_ring_on(under_ring) : text, TouchText::normal);
            touch_ui_text(ui, label_x + touch_ui_text_width(ui, ring, TouchText::normal), text_y, item->label, text,
                          TouchText::normal);
        }
        else
        {
            touch_ui_text(ui, label_x, text_y, label, text, TouchText::normal);
        }
        touch_ui_pop_clip();
    }

    if (item->chosen)
    {
        touch_ui_outline(ui, x, y, width, height, 1.0f, palette->text_highlight);
    }
    if (picked)
    {
        touch_ui_outline(ui, x, y, width, height, 2.0f, palette->edge);   // the focus: the theme's edge (r2a066 / r2a070)
    }
}

bool side_panel_item(const TouchUi* ui, SidePanel* panel, SidePanelFrame* frame, const char* id, float x, float y,
                     float width, float height, const SidePanelItem* item)
{
    uint32_t own_id = static_cast<uint32_t>(ImGui::GetID(id));
    if (panel->move_to == own_id && own_id != 0)
    {
        ImGui::SetKeyboardFocusHere();
        panel->move_to = 0;
    }
    if (panel->focus_first && item->focus_now)
    {
        ImGui::SetKeyboardFocusHere();
        panel->focus_first = false;
    }
    bool held = false;
    bool tapped = touch_ui_area(ui, id, x, y, width, height, &held, TouchNav::reachable);
    uint32_t item_id = static_cast<uint32_t>(ImGui::GetItemID());
    bool focused = ImGui::IsItemFocused();
    bool hovered = ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled);
    if (panel->spot_count < SIDE_PANEL_SPOTS)
    {
        SidePanelSpot* spot = &panel->spots[panel->spot_count];
        panel->spot_count++;
        *spot = {item_id, frame->in_strip, item->open_tab, x, y, width, height};
    }
    if (focused)
    {
        panel->focused = item_id;
        panel->focused_slider = item->slider || item->stepper;
        if (!frame->in_strip)
        {
            panel->list_focused = item_id;
        }
        touch_ui_mark_focus(&frame->focus, item_id, y, height);
        frame->focus.has = frame->input != SidePanelInput::mouse;   // the mouse scrolls freely
    }

    bool acts = false;
    bool picked = false;
    if (frame->input == SidePanelInput::touch)
    {
        if (tapped)
        {
            if (item->first_tap_acts || panel->picked == item_id)
            {
                acts = true;
                panel->picked = 0;
            }
            else
            {
                panel->picked = item_id;   // a first tap: picked, the help bar explains it
            }
        }
        picked = panel->picked == item_id;
        if (picked)
        {
            frame->picked_drawn = true;
            frame->help_name = item->name != nullptr ? item->name : item->label;
            frame->help_text = item->help;
            frame->help_why = !item->enabled;
        }
    }
    else
    {
        acts = tapped;
        if (frame->input == SidePanelInput::nav && focused)
        {
            frame->help_name = item->name != nullptr ? item->name : item->label;
            frame->help_text = item->help;
            frame->help_why = !item->enabled;
        }
        else if (frame->input == SidePanelInput::mouse && hovered && item->help != nullptr)
        {
            if (item->name != nullptr)
            {
                char tip[512];   // a glyph's tooltip names it first
                std::snprintf(tip, sizeof(tip), "%s: %s", item->name, item->help);
                retro_ui_tooltip(tip);
            }
            else
            {
                retro_ui_tooltip(item->help);
            }
        }
    }
    bool cut = y < frame->clip_top - 0.5f || y + height > frame->clip_bottom + 0.5f;
    bool halves = !frame->whole_rows || frame->in_strip || frame->input != SidePanelInput::nav;
    bool shown = halves || !cut || focused;
    frame->item_active = held;
    frame->item_focused = focused;
    frame->held = false;
    float hold = 0.0f;
    if (item->hold_ms > 0 && item->enabled)
    {
        // Held with A / Enter: from its press on this item, until let go or
        // the focus moves.
        bool key = ImGui::IsKeyDown(ImGuiKey_Space) || ImGui::IsKeyDown(ImGuiKey_Enter) ||
                   ImGui::IsKeyDown(ImGuiKey_KeypadEnter);
        // ...or, where it asks for it, a finger or the mouse kept down on it.
        bool pointer = item->hold_pointer && held && !key;
        if (!held && panel->hold_spent == item_id)
        {
            panel->hold_spent = 0;
        }
        if ((tapped && key && focused) || (pointer && panel->hold_id != item_id && panel->hold_spent != item_id))
        {
            panel->hold_id = item_id;
            panel->hold_since_ms = frame->now_ms;
        }
        else if (panel->hold_id == item_id && !(key && focused) && !pointer)
        {
            panel->hold_id = 0;
        }
        if (panel->hold_id == item_id)
        {
            uint64_t elapsed = frame->now_ms - panel->hold_since_ms;
            if (elapsed >= item->hold_ms)
            {
                frame->held = true;
                panel->hold_id = 0;   // once a hold
                panel->hold_spent = pointer ? item_id : 0;
            }
            else if (elapsed >= HOLD_SHOWN_AFTER_MS)
            {
                hold = static_cast<float>(elapsed) / static_cast<float>(item->hold_ms);   // its ring fills
            }
        }
    }
    if (shown)
    {
        // Drawn after the hold's state: its ring shows how far it is.
        draw_item(ui, x, y, width, height, item, held && item->enabled, picked, hold);
        if (!item->hold_ring && hold > 0.0f)
        {
            touch_ui_rect(ui, x, y + height - TOUCH_UI_BUTTON_LIP, std::floor(width * hold), TOUCH_UI_BUTTON_LIP, ui->palette.text_highlight);
        }
    }
    return acts && item->enabled;
}

float side_panel_slider_height(const TouchUi* ui, float width, const char* label, const char* value)
{
    float room = width - 3.0f * ITEM_TEXT_INSET - touch_ui_text_width(ui, value, TouchText::normal);
    float lines = touch_ui_text_wrapped_height(ui, room, label, TouchText::normal);
    float more = lines - touch_ui_text_height(ui, TouchText::normal);
    return SIDE_PANEL_SLIDER_ROW + (more > 0.5f ? std::ceil(more) : 0.0f);
}

bool side_panel_slider(const TouchUi* ui, SidePanel* panel, SidePanelFrame* frame, const char* id, float x, float y,
                       float width, SidePanelItem* item, float* fraction, int32_t* steps)
{
    *steps = 0;
    *fraction = item->fraction;
    item->slider = true;
    float height = side_panel_slider_height(ui, width, item->label, item->value);
    side_panel_item(ui, panel, frame, id, x, y, width, height, item);
    if (!item->enabled)
    {
        return false;
    }
    if (frame->item_focused && panel->slide != 0)
    {
        *steps = panel->slide;
        panel->slide = 0;
        return true;
    }
    // Dragged from its bar (a press on the name only picks it).
    const ImGuiIO& io = ImGui::GetIO();
    float scale = static_cast<float>(ui->scale);
    float bar_top = y + height - TOUCH_UI_BUTTON_LIP - SLIDER_BAR - 2.0f * SLIDER_PAD;
    if (!frame->item_active || !ImGui::IsMouseDown(ImGuiMouseButton_Left) ||
        io.MouseClickedPos[0].y / scale < bar_top)
    {
        return false;
    }
    float bar_width = width - 2.0f * ITEM_TEXT_INSET - SLIDER_KNOB;
    float at = (io.MousePos.x / scale - x - ITEM_TEXT_INSET - SLIDER_KNOB * 0.5f) / bar_width;
    *fraction = at < 0.0f ? 0.0f : at > 1.0f ? 1.0f : at;
    return *fraction != item->fraction;
}

int32_t side_panel_stepper(const TouchUi* ui, SidePanel* panel, SidePanelFrame* frame, const char* id, float x, float y,
                           float width, SidePanelItem* item)
{
    item->stepper = true;
    item->first_tap_acts = true;   // (its arrows do, below; elsewhere it's only picked)
    bool tapped = side_panel_item(ui, panel, frame, id, x, y, width, SIDE_PANEL_ROW, item);
    if (item->enabled && frame->item_focused && panel->slide != 0)
    {
        int32_t step = panel->slide;
        panel->slide = 0;
        return step;
    }
    if (!tapped || !ImGui::IsMouseReleased(ImGuiMouseButton_Left))
    {
        return 0;   // (A or Enter: nothing to open)
    }
    if (frame->input == SidePanelInput::touch)
    {
        panel->picked = static_cast<uint32_t>(ImGui::GetItemID());
        frame->picked_drawn = true;   // the help bar explains it
    }
    float left = 0.0f;
    float right = 0.0f;
    stepper_arrows(ui, x, width, item->value, &left, &right);
    float at = ImGui::GetIO().MousePos.x / static_cast<float>(ui->scale);
    if (at >= right)
    {
        return 1;
    }
    return at >= left && at < left + STEPPER_ARROW ? -1 : 0;
}

bool side_panel_last_held(const SidePanelFrame* frame)
{
    return frame->held;
}

void side_panel_help_bar_draw(const TouchUi* ui, float x, float y, float width, float height, const char* name,
                              const char* help, bool why, bool line_left)
{
    float block = static_cast<float>(ui->scale);
    RetroUiInternalHelpBar bar;
    bar.min = ImVec2(std::floor(x * block), std::floor(y * block));
    bar.max = ImVec2(std::floor((x + width) * block), std::floor((y + height) * block));
    bar.block = block;
    bar.line_left = line_left;
    if (name != nullptr)   // (else its space stays empty)
    {
        bar.name = name;   // (a page's row may have no name: its help alone)
        bar.text = help != nullptr ? help : "";
        bar.why = why;
    }
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    draw_list->PushClipRect(bar.min, bar.max, true);
    retro_ui_internal_help_bar_draw(draw_list, retro_ui_internal_font(ui->font), &bar);
    draw_list->PopClipRect();
}

void side_panel_help_bar(const TouchUi* ui, SidePanel* panel, SidePanelFrame* frame)
{
    if (frame->input == SidePanelInput::touch && !frame->picked_drawn)
    {
        panel->picked = 0;   // the picked item isn't on this page any more
    }
    const RetroUiPalette* palette = &ui->palette;
    // The button guide's row (B6) under the strip and the list, edge to edge.
    if (frame->guide_height > 0.0f)
    {
        touch_ui_rect(ui, frame->x + 1.0f, frame->strip_bottom, frame->width - 1.0f, frame->guide_height, palette->panel_dark);
    }
    // The bar: the list's column, right of the strip (or of the border).
    float x = frame->x + (frame->strip_width > 1.0f ? frame->strip_width : 1.0f);
    float width = frame->x + frame->width - x;
    side_panel_help_bar_draw(ui, x, frame->list_bottom, width, frame->help_height, frame->help_name, frame->help_text, frame->help_why,
                             frame->strip_width > 1.0f);   // a line between it and the strip
    panel->move_to = 0;   // its item isn't drawn any more
}
