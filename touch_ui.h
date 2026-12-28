#pragma once

// The touch UI (piccoletto's screens, the touch pads of piccoletto and
// piccolo): the "retro but modern" look (Andrés, 2026-11-19): flat cards on
// the background, big touch targets, the pixel font and palettes, none of
// piccolo's desktop chrome (menu bar, title bars, bevels).
//
// Everything is laid out in retro pixels (one pixel of the 5x5 font) times
// `scale` window pixels, so edges stay on whole pixels and the font stays
// crisp. Text comes in two sizes: normal (1 retro pixel per font pixel) and
// big (1.5, rounded down to whole window pixels).

#include <cstddef>
#include <cstdint>

#include "retro_ui.h"

#include "retro_ui_font.h"
struct TouchColumns;
struct TouchFingers;

// Where the gamepad's focus is this frame (a button reports itself while
// it has it), so a scrolled list can bring it into view. Reset each frame.
struct TouchFocus
{
    bool  has     = false;
    bool  arrived = false;  // the focus came to it this frame (the keys, the gamepad, a list opening)
    float y       = 0.0f;   // retro pixels
    float height  = 0.0f;
};

// The item `id` at `y`, `height` tall, has the focus: every kind of row
// reports itself with this.
void touch_ui_mark_focus(TouchFocus* focus, uint32_t id, float y, float height);

struct RetroPad;

struct TouchUi
{
    RetroUiFont*        font    = nullptr;
    int32_t        scale   = 1;          // window pixels per retro pixel
    RetroUiPalette palette = {};
    // Every finger, for the pads (touch_fingers.h); nullptr while something
    // covers the screen (the ☰ sheet, a side panel): the pads take none then.
    TouchFingers*  fingers = nullptr;
    // What is held elsewhere (a real gamepad, as a RetroPad): those parts
    // light too; `action_lit` the action button. nullptr: none.
    const RetroPad* lit     = nullptr;
    bool           action_lit = false;
    TouchFocus*    focus   = nullptr;     // nullptr: not tracked
    TouchColumns*  columns = nullptr;     // two columns by keys (touch_columns.h); nullptr: ImGui's own arrows
    // The touch pad's state this frame (pad_layout_draw presses the parts its
    // fingers hold and sets a held stick's axes); nullptr: not collected.
    RetroPad*      pad     = nullptr;
    // The pads' SLIDE GRACE (pad_grace.h): how long a button a finger slid
    // off stays pressed (0: not at all), and this frame's time (ms, any
    // steady clock) to count it by.
    uint32_t       pad_grace_ms = 0;
    uint64_t       now_ms  = 0;
};

// The scale for a window: the short side holds at least 195 retro pixels
// (a phone's 390 dp at 2 dp per retro pixel). At least 1.
int32_t touch_ui_scale_for(float width, float height);

// The fewest retro pixels the short side may hold after UI SIZE: the pages
// and HOME are laid out for 195, and below this their rows and headers stop
// fitting (checked by eye in piccolo's pages, 2026-12-04).
constexpr float TOUCH_UI_MIN_SHORT_SIDE = 150.0f;

// touch_ui_scale_for moved by UI SIZE's whole steps (`offset`: -1, +1, +2),
// never below 1, and never so big that the short side holds fewer than
// TOUCH_UI_MIN_SHORT_SIDE retro pixels (a bigger step stops at the last that
// fits; it never goes below AUTO for that).
int32_t touch_ui_scale_with_offset(float width, float height, int32_t offset);

// The window a desktop build opens for the phone UI (piccoletto, piccolo's
// --mobile): a phone's shape, 2 window pixels per retro pixel, so its short
// side holds the 195 above. 420 x 900 upright, 900 x 420 with `landscape`.
void touch_ui_phone_window_size(bool landscape, int32_t* width, int32_t* height);

// A screen: one undecorated window over the whole display, in the
// palette's background color. Draw with the functions below in between.
// Sizes and positions below are in retro pixels from the screen's top left.
void touch_ui_begin_screen(const TouchUi* ui, const char* id);
void touch_ui_end_screen();

// An overlay (a sheet over a screen): a transparent window over the whole
// display, above the screen, so the screen behind takes no taps while it's
// up. Close with touch_ui_end_screen().
void touch_ui_begin_overlay(const TouchUi* ui, const char* id);
// The same without coming to the front: a question over it stays over it.
void touch_ui_begin_overlay_covered(const TouchUi* ui, const char* id);
// The same, kept behind what is drawn over it even when it takes the focus
// (a side panel with a page drawn in it: the page stays over the panel).
void touch_ui_begin_overlay_behind(const TouchUi* ui, const char* id);

// The screen's size in retro pixels (its height less retro_ui_bottom_reserved).
float touch_ui_width(const TouchUi* ui);
float touch_ui_height(const TouchUi* ui);

enum class TouchText
{
    normal,
    big,
    smaller,   // one whole step under normal, never below 2x: 3x -> 2x, 4x -> 3x; 2x and 1x stay
    help,      // the help lines, at UI HELP SIZE (retro_ui_help_scale)
};

// Text with its top left at (x, y). Returns its width in retro pixels.
float touch_ui_text(const TouchUi* ui, float x, float y, const char* text, uint32_t argb, TouchText size);   // (a key marked with key_text_mark: a chip)
float touch_ui_text_width(const TouchUi* ui, const char* text, TouchText size);
// The same text at a size of its own: `pixel` window pixels to the font's pixel
// (a pad button's label that has to fit in it).
void touch_ui_text_pixels(const TouchUi* ui, float x, float y, const char* text, uint32_t argb, float pixel);
// The line's height in retro pixels.
float touch_ui_text_height(const TouchUi* ui, TouchText size);

// The size to give ImGui::PushFont for an ImGui widget (a text field) so its
// text matches touch_ui_text's: ImGui scales pushed fonts by the style's
// font scales (frontends-common sets the DPI one to the display's scale).
float touch_ui_imgui_font_size(const TouchUi* ui, TouchText size);

// `text` in at most `width`: cut with "…" when it's wider.
void touch_ui_text_fit(const TouchUi* ui, float x, float y, float width, const char* text, uint32_t argb, TouchText size);

// Text broken at spaces into lines no wider than `width`, its top left at
// (x, y). Returns its height in retro pixels; _height measures it alone.
float touch_ui_text_wrapped(const TouchUi* ui, float x, float y, float width, const char* text, uint32_t argb,
                            TouchText size);
float touch_ui_text_wrapped_height(const TouchUi* ui, float width, const char* text, TouchText size);

// The next button or area takes the keyboard's and gamepad's focus (a list that
// just opened: its first entry).
void touch_ui_focus_next();
// (Without starting to type in it: retro_ui_focus_next.)

// A filled rectangle.
void touch_ui_rect(const TouchUi* ui, float x, float y, float width, float height, uint32_t argb);

// A filled rectangle with the theme's rounded corners (corner_radius; square
// when 0): for what is a button, a card or a chip. Backdrops, bars and title
// bars use touch_ui_rect and stay square.
void touch_ui_face(const TouchUi* ui, float x, float y, float width, float height, uint32_t argb);

// The same with a darker band `lip` retro pixels tall at the bottom (a raised button).
void touch_ui_lipped_face(const TouchUi* ui, float x, float y, float width, float height, float lip, uint32_t face,
                          uint32_t lip_color);

// A texture (the toolkit's id, e.g. VideoTexture::ui_texture) stretched over
// the rectangle, [0, u_max] x [0, v_max] of it, sampled bilinear: with a
// texture already scaled up by a whole number with nearest, sharp bilinear.
void touch_ui_image_smooth(const TouchUi* ui, uint64_t texture, float x, float y, float width, float height,
                           float u_max, float v_max);

enum class TouchButton
{
    normal,    // the button face
    primary,   // the highlight color: the screen's main action
    ghost,     // only an outline
    card,      // a card you can tap (a row in a list): no lip
    plain,     // only the label (an icon in a header)
    field,     // a pad part's colors (on a pad's body): no lip
};

// The lip under a normal or primary button's face, retro pixels, and its shade.
constexpr float    TOUCH_UI_BUTTON_LIP = 2.0f;
constexpr uint32_t TOUCH_UI_LIP_SHADE  = 0x48000000u;
// A button's face, `face` colored (the caller's rule), as its style draws it:
// on its lip (`lip`); pressed, it moves down by the lip's height and the lip is
// gone: pushed in. Where the face is comes back, for the label.
void touch_ui_button_face(const TouchUi* ui, float x, float y, float width, float height, TouchButton style, uint32_t face,
                          bool lip, bool pressed, float* face_top, float* face_height);

// A button you can tap: the label centered (or, for `card`, at the left).
// Normal and primary buttons have a lip at the bottom that goes away while
// pressed. True when tapped. `id` must be unique on the screen.
bool touch_ui_button(const TouchUi* ui, const char* id, float x, float y, float width, float height,
                     const char* label, TouchButton style, TouchText size);

// Whether gamepad navigation can reach a touch area (buttons always can):
// a backdrop that only catches taps (outside a sheet, a scroll area) can't.
enum class TouchNav
{
    reachable,
    taps_only,
};

// A touch area with nothing drawn (the caller draws it): true when tapped,
// *held while a finger (the mouse) is on it.
bool touch_ui_area(const TouchUi* ui, const char* id, float x, float y, float width, float height, bool* held,
                   TouchNav nav);

// A text field that looks like a row: its label over the text (the hint, dim,
// while it's empty). `buffer` is edited in place.
void touch_ui_field(const TouchUi* ui, const char* id, float x, float y, float width, float height, const char* label,
                    const char* hint, char* buffer, size_t buffer_size);

// A light the height of a letter at (x, y + 2): online green, or `argb`.
constexpr float TOUCH_UI_LAMP = 5.0f;
constexpr uint32_t TOUCH_UI_LAMP_ONLINE = 0xFF3AD15Au;
void touch_ui_lamp(const TouchUi* ui, float x, float y, uint32_t argb);

// A palette indicator before a theme's name, as the desktop's theme lists
// draw it (retro_ui_palette_swatches' colors, `count` of them): chips as tall
// as a letter of `size`, from (x, y) at the letters' top. Returns their width.
float touch_ui_swatches(const TouchUi* ui, float x, float y, const uint32_t* colors, uint32_t count, TouchText size);

// Where text of `size` goes to look centered in a box `height` tall at `y`.
float touch_ui_centered_text_y(const TouchUi* ui, float y, float height, TouchText size);

// The gap between the buttons of touch_ui_choices and touch_ui_stepper.
constexpr float TOUCH_UI_GAP = 4.0f;

// A row of buttons, one per choice, filling `width`; the current one is
// primary (highlighted). Returns the tapped choice, or -1. The buttons' ids
// are their index under `id` (ImGui's id stack).
int32_t touch_ui_choices(const TouchUi* ui, const char* id, const char* const* names, int32_t count, int32_t current,
                         float x, float y, float width, float height);

// What a stepper walks (Andrés, 2026-12-18): a number gets - / +, a list of
// choices (a shader, a pacing...) gets ◀ / ▶.
enum class TouchStep
{
    number,
    list,
};

// [-] value [+] (or [◀] value [▶]): square buttons `height` wide at both
// ends, the value centered in a field taking the rest of the row (cut with
// "…" when it's wider). Returns -1, +1 or 0.
int32_t touch_ui_stepper(const TouchUi* ui, const char* id, const char* value, float x, float y, float width,
                         float height, TouchStep kind = TouchStep::number);

// A slider over the whole width: a track filled up to `*value` (0..1) with
// `text` centered on it; a finger (or the mouse) on it sets the value where
// it is, dragging follows. True when the value changed this frame. With a
// `name` the track holds both, the name at the left and `text` at the right,
// on a fainter fill.
bool touch_ui_slider(const TouchUi* ui, const char* id, float* value, const char* text, float x, float y, float width,
                     float height, const char* name = nullptr);

// A card in the middle of the screen (piccoletto's REMOTE PLAY cards:
// JOINING, WATCHING, COULDN'T JOIN): a big title, a text broken at spaces
// into dim lines, and an optional button at the bottom right. As wide as its
// text, at least TOUCH_CARD_MIN_WIDTH, never wider than the screen less
// TOUCH_CARD_SCREEN_MARGIN on each side. A title too wide for that in big
// text is drawn in normal text, broken into at most TOUCH_CARD_TITLE_MAX_LINES
// lines if it must. The text gets TOUCH_CARD_MAX_LINES lines, more (up to
// TOUCH_CARD_LINES_LIMIT) while the screen is tall enough for them; text cut
// there ends with "...". How long it stays up is the caller's (it draws it
// while it should show).
constexpr float    TOUCH_CARD_MIN_WIDTH = 220.0f;
constexpr float    TOUCH_CARD_SCREEN_MARGIN = 16.0f;
constexpr int32_t  TOUCH_CARD_MAX_LINES = 4;         // the text's lines on any screen
constexpr int32_t  TOUCH_CARD_LINES_LIMIT = 12;      // the most on a tall one
constexpr int32_t  TOUCH_CARD_TITLE_MAX_LINES = 2;   // a title in normal text
constexpr uint32_t TOUCH_CARD_LINE_BYTES = 160;

struct TouchCard
{
    const char* title = "";
    const char* text = "";
    const char* button = nullptr;   // its label ("OK"); nullptr: no button
};

// Draws it inside a screen; true when its button was tapped. `id` must be
// unique on the screen (the button's).
bool touch_card(const TouchUi* ui, const char* id, const TouchCard* card);

// The card's size in retro pixels, for a screen `screen_width` wide, whose
// widest line (title or text) is `content_width`, with `line_count` text
// lines `line_height` apart (touch_card's layout; no ImGui).
float touch_card_width(float screen_width, float content_width);
float touch_card_height(int32_t line_count, float line_height, bool has_button);
// The widest a text line may be on a screen `screen_width` wide.
float touch_card_text_width_max(float screen_width);

// How wide `text` is in `size`, in retro pixels (touch_ui_text_width for
// touch_card; tests give their own).
typedef float (*TouchCardMeasure)(const void* user, const char* text, TouchText size);

// Where everything of a card goes (touch_card's layout, without ImGui).
struct TouchCardLayout
{
    TouchText title_size = TouchText::big;   // normal when big doesn't fit
    int32_t   title_line_count = 0;
    char      title_lines[TOUCH_CARD_TITLE_MAX_LINES][TOUCH_CARD_LINE_BYTES] = {};
    int32_t   line_count = 0;
    char      lines[TOUCH_CARD_LINES_LIMIT][TOUCH_CARD_LINE_BYTES] = {};
    bool      cut = false;        // the text (or title) didn't all fit: its last line ends with "..."
    float     line_height = 0.0f;   // a normal line and its gap
    float     text_top = 0.0f;      // where the text starts under the card's top
    float     width = 0.0f;
    float     height = 0.0f;
};

// Lays `card` out for a screen `screen_width` x `screen_height` (retro
// pixels) whose normal text is `normal_height` tall, measuring text with
// `measure(user, ...)`.
void touch_card_layout(const TouchCard* card, float screen_width, float screen_height, float normal_height,
                       TouchCardMeasure measure, const void* user, TouchCardLayout* layout);

// A rectangle's edge, `thickness` retro pixels inside it (a picked row, a
// group in EDIT LAYOUT); rounded like touch_ui_face with the theme's radius.
void touch_ui_outline(const TouchUi* ui, float x, float y, float width, float height, float thickness, uint32_t argb);

// Only what's inside (x, y, width, height) is drawn and takes taps until the
// pop (a scrolling list under a fixed header).
void touch_ui_push_clip(const TouchUi* ui, float x, float y, float width, float height);
void touch_ui_pop_clip();
