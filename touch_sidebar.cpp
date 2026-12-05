// A sidebar from the right edge (touch_sidebar.h): piccolo's ☰ sidebar on its
// phone HOME (windows/mobile_home's draw_sidebar), sliding in like
// piccoletto's quick menu (Andrés chose the slide for both).

#include "touch_sidebar.h"

#include <cmath>

#include "pixel_font_imgui.h"   // PIXEL_FONT_UTF8_ARROW_LEFT, _RIGHT
#include "touch_header.h"

constexpr float SIDEBAR_TITLE_INSET = 4.0f;   // the title, past the header's margin (as the screen's)
constexpr float SIDEBAR_BACK_NUDGE  = 2.0f;   // ◀ a little left of the margin, its glyph lines up with the title
constexpr float SIDEBAR_TOP_GAP     = 4.0f;   // under the header, above the content

void touch_sidebar_open(TouchSidebar* sidebar, uint64_t now_ms)
{
    sidebar->opened_ms = now_ms;
}

float touch_sidebar_width(const TouchSidebar* sidebar, float screen_width, float screen_height)
{
    bool landscape = screen_width > screen_height;
    return std::floor(screen_width * (landscape ? sidebar->share_landscape : sidebar->share_portrait));
}

float touch_sidebar_x(float screen_width, float sidebar_width, float eased)
{
    return std::floor(screen_width - sidebar_width * eased);
}

bool touch_sidebar_begin(const TouchUi* ui, const char* id, const TouchSidebar* sidebar, uint64_t now_ms, float* x,
                         float* width)
{
    touch_ui_begin_overlay(ui, id);
    float screen_width = touch_ui_width(ui);
    float screen_height = touch_ui_height(ui);
    float eased = retro_ui_ease_out(now_ms, sidebar->opened_ms, TOUCH_SIDEBAR_SLIDE_MS);
    *width = touch_sidebar_width(sidebar, screen_width, screen_height);
    *x = touch_sidebar_x(screen_width, *width, eased);

    // The rest of the screen, dimmed as it comes: a tap there closes it.
    bool held = false;
    bool outside = touch_ui_area(ui, "##sidebar_outside", 0.0f, 0.0f, *x, screen_height, &held, TouchNav::taps_only);
    touch_ui_rect(ui, 0.0f, 0.0f, *x, screen_height, retro_ui_color_with_alpha(TOUCH_SIDEBAR_DIM, eased));
    touch_ui_rect(ui, *x, 0.0f, *width, screen_height, ui->palette.background);
    return outside;
}

void touch_sidebar_end()
{
    touch_ui_end_screen();
}

TouchSidebarTap touch_sidebar_header(const TouchUi* ui, float x, float width, const char* title, bool back,
                                     TouchSidebarClose close)
{
    TouchSidebarTap tap = TouchSidebarTap::none;
    float header_y = touch_header_y(ui);
    float title_x = x + TOUCH_HEADER_MARGIN + SIDEBAR_TITLE_INSET;
    if (back)
    {
        if (touch_ui_button(ui, "##sidebar_back", x + TOUCH_HEADER_MARGIN - SIDEBAR_BACK_NUDGE, header_y, TOUCH_HEADER_ICON,
                            TOUCH_HEADER_ICON, PIXEL_FONT_UTF8_ARROW_LEFT, TouchButton::plain, TouchText::big))
        {
            tap = TouchSidebarTap::back;
        }
        title_x = x + TOUCH_HEADER_MARGIN + TOUCH_HEADER_ICON + SIDEBAR_BACK_NUDGE;
    }
    // The same size as the text (Andrés, 2026-12-02: big titles were too big).
    float title_room = x + width - TOUCH_HEADER_MARGIN - TOUCH_HEADER_ICON - title_x;
    touch_ui_push_clip(ui, title_x, header_y, title_room, TOUCH_HEADER_ICON);
    touch_ui_text(ui, title_x, touch_ui_centered_text_y(ui, header_y, TOUCH_HEADER_ICON, TouchText::normal), title,
                  retro_ui_text_on(ui->palette.panel_face), TouchText::normal);
    touch_ui_pop_clip();
    // › where the screen header's last icon is, once the sidebar is in.
    float close_x = x + width - TOUCH_HEADER_MARGIN - TOUCH_HEADER_ICON;
    if (touch_ui_button(ui, "##sidebar_close", close_x, header_y, TOUCH_HEADER_ICON, TOUCH_HEADER_ICON,
                        close == TouchSidebarClose::cross ? PIXEL_FONT_CLOSE : PIXEL_FONT_UTF8_ARROW_RIGHT, TouchButton::plain,
                        close == TouchSidebarClose::cross ? TouchText::normal : TouchText::big))
    {
        tap = TouchSidebarTap::close;
    }
    return tap;
}

float touch_sidebar_top(const TouchUi* ui)
{
    return touch_header_bottom(ui) + SIDEBAR_TOP_GAP;
}
