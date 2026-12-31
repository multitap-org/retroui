#pragma once

// EDIT LAYOUT: drag any group of the pad (d-pad, buttons, a stick...), a loose
// button or the frontend's squares to move them; two fingers anywhere pinch the
// picked one's size (nothing moves meanwhile). With SNAP a group's moves keep to
// an 8 dp grid, and a button or the squares line up with what they are let go
// near (pad_align.h).
//
// Its menu (Andrés, 2026-12-26; piccolo-agents docs/mockups/edit-layout):
//
//   +- EDIT LAYOUT --------------- [^] +   +- [<] D-PAD ------------------- [^] +
//   | [GLOBAL] [CORE] [FOLDER] [GAME]  |   | CURRENT ELEMENT                    |
//   | [ELEMENTS] [RESET] [DONE]        |   | SIZE 100%, ROUNDING 0%             |
//   | [PIXEL] [SMOOTH]                 |   | COMMON                             |
//   | BACKGROUND 100%                  |   | FILL, BORDER, LABELS               |
//   | SNAP                        [ #] |   | [DELETE]                           |
//   +----------------------------------+   +------------------------------------+
//
//   - The first page is there while nothing is picked; what is picked has its own
//     in its place, until [<] or a tap where there is nothing.
//   - The gamepad's groups share FILL, BORDER and LABELS, and each has its SIZE
//     and ROUNDING. The added buttons and menus and the squares share all five.
//   - ELEMENTS adds buttons, menus and mouse areas, new or kept before, and shows or hides the
//     groups the pad's style has.
//   - RESET, held, asks the frontend to drop the scope's layout; DONE leaves
//     (the frontend saves).
//   - Dragged by its title it stays there; until then it goes where it covers
//     least of what is edited, never on the picked one if it can, and stays
//     there until something else is picked, the page changes or something was
//     moved. It is away while something is dragged or pinched, and its arrow
//     leaves only the title.
//
// What a button plays and a menu's entries are the frontend's window's to
// change (PadEditorRequest).

#include <cstdint>

#include "pad_extras_view.h"
#include "pad_layout.h"
#include "touch_ui.h"

// The editor's words, from the frontend (its language); English until it
// sets them. groups[]: each PadGroup's name.
struct PadEditorText
{
    const char* title      = "EDIT LAYOUT";
    const char* elements   = "ELEMENTS";
    const char* reset      = "RESET";
    const char* done       = "DONE";
    const char* pixel      = "PIXEL";
    const char* smooth     = "SMOOTH";
    const char* background = "BACKGROUND";
    const char* snap       = "SNAP";
    const char* current    = "CURRENT ELEMENT";   // over what is only the picked one's
    const char* common     = "COMMON";            // over what it shares
    const char* size       = "SIZE";
    const char* rounding   = "ROUNDING";
    const char* fill       = "FILL";
    const char* border     = "BORDER";
    const char* labels     = "LABELS";
    const char* change     = "EDIT";
    const char* remove     = "DELETE";
    const char* add        = "ADD";
    const char* add_button = "+ BUTTON";
    const char* add_menu   = "+ MENU";
    const char* add_area   = "+ MOUSE";
    const char* kept       = "GLOBAL ELEMENTS";
    const char* show       = "SHOW ON THE GAMEPAD";
    const char* area       = "MOUSE AREA";
    const char* block      = "MENU ROW";          // the frontend's block (PadEditorBlock)
    const char* groups[PAD_GROUP_COUNT] = {"L SHOULDERS", "R SHOULDERS", "D-PAD",      "BUTTONS",
                                           "SELECT / START", "LEFT STICK", "RIGHT STICK", "SECOND D-PAD", "KEYPAD"};
};

// Something of the frontend's that moves too (its squares): drawn by it,
// outlined and dragged here. Its look is PadEditor::buttons.
struct PadEditorBlock
{
    PadExtraRect rect;            // retro pixels
    float        dx = 0.0f;       // dragged this much this frame, window pixels
    float        dy = 0.0f;
};

// Whose layout is being edited (piccolo's SCOPE): one of its row's.
struct PadEditorScope
{
    const char* name  = "";
    uint32_t    color = 0;       // the theme's for its overrides; 0: it has none (GLOBAL)
    bool        own   = false;   // it has a layout of its own: `color` along the bottom
};
constexpr uint32_t PAD_EDITOR_SCOPES = 4;

enum class PadEditorRequest
{
    none,
    add_button,
    add_menu,
    add_area,
    add_kept,   // one the frontend keeps apart from the layouts: its window lists them
    change,   // the picked one (PadEditor::picked)
    reset,    // RESET, held: the scope's layout goes (the frontend's to do)
};

enum class PadEditorPage
{
    main,
    elements,
};

struct PadEditor
{
    bool          active = false;
    PadEditorPage page   = PadEditorPage::main;   // what the menu shows with nothing picked
    // What is picked: a group of the pad, an extra or the block; none of them at first.
    bool          group_picked = false;
    PadGroup      selected     = PadGroup::dpad;
    int32_t       picked       = -1;      // an extra's index
    bool          block_picked = false;
    bool          snap         = true;
    // The menu: collapsed to its title, and where it was dragged ([0] upright, [1] sideways).
    bool          collapsed    = false;
    bool          moved[2]     = {};
    float         menu_x[2]    = {};
    float         menu_y[2]    = {};
    float         reset_held   = 0.0f;    // seconds
    bool          pinching       = false;
    float         pinch_distance = 0.0f;  // between the two fingers when the pinch began
    float         pinch_scale    = 1.0f;  // the picked one's size then
    bool          dragging       = false; // something was moving last frame: no menu
    bool          moved_press    = false; // the fingers down pinched or slid: no tap until all are up
    // The end of the screen the menu is at until it is dragged, and what it was
    // chosen for: another one chooses again (never while its controls are used).
    bool          menu_low       = false;
    int32_t       menu_side      = -1;    // of moved[]; -1: not chosen yet
    uint32_t      menu_picked    = 0;     // what is picked, among what is edited
    PadEditorPage menu_page      = PadEditorPage::main;
    // The frontend's, set every frame: the gamepad's look (never nullptr) with
    // its groups' corners (PadLayouts::rounding), and the look of the added
    // buttons and the block. The menu changes them; the flags say so (the
    // frontend keeps them and clears the flags).
    PadLook*        look            = nullptr;
    float*          rounding        = nullptr;
    bool            look_changed    = false;
    PadButtonsLook* buttons         = nullptr;
    bool            buttons_changed = false;
    PadEditorText   text;
    // The frontend's loose buttons; nullptr: it has none to edit.
    PadExtras*                        extras = nullptr;
    const std::vector<PadExtraFaces>* faces = nullptr;
    const PadGlyphs*                  glyphs = nullptr;
    PadEditorBlock*                   block = nullptr;   // nullptr: none
    PadEditorScope                    scopes[PAD_EDITOR_SCOPES];
    uint32_t                          scope_count = 0;   // 0: no SCOPE row
    uint32_t                          scope = 0;         // the one edited
    // This frame's.
    PadEditorRequest request = PadEditorRequest::none;
    int32_t          scope_picked = -1;
};

// A new edit: nothing picked; the menu stays where it was, and SNAP as it was.
void pad_editor_open(PadEditor* editor);
// Nothing picked, the menu's first page.
void pad_editor_unpick(PadEditor* editor);

// Draws the layout being edited instead of playing it. True when DONE was tapped.
bool pad_editor_draw(PadEditor* editor, const TouchUi* ui, const PadFrame* frame, PadLayout* layout);
