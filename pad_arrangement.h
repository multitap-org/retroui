#pragma once

// The touch pad of one controller: only its buttons, where it has them, bigger
// than in the whole RetroPad's layouts (Andrés, 2026-11-27 and 2026-12-26;
// mockup: piccolo-agents docs/mockups/pad-styles). It is described in the
// [touch] section of the controller's layout file (layouts/<Maker>/<model>.cfg):
// which buttons, the letter each has and the RetroPad button the cores read it
// from, so a core that moves them needs another file, not another program.
//
//   [touch]
//   face = six               the buttons' places: two, three, six, arc (four), square, cross
//   buttons = y:A b:B a:C l:X x:Y r:Z     RetroPad button : its letter, in the places' order
//                            (two, three, arc: left to right; six: the lower row, then the
//                            upper one; square: the upper row, then the lower one; cross:
//                            top, left, right, bottom)
//   left = l2:L2 l:L1        the shoulders, the top one first (up to 2)
//   right = r2:R2 r:R1
//   middle = select:MODE start:START      the row at the bottom (up to 3)
//   dpad2 = left r2 l2 l r   a second d-pad, on that side over what is there: its up, down, left, right
//   keypad = y:1 x:2 ...     12 keys in two rows of six; lx and ly push the left stick
//   sticks = yes
//   edits = snes             EDIT LAYOUT's changes are kept in the layouts' file as
//                            <this>_below and <this>_overlay_landscape (none: the model's name)

#include <cstdint>
#include <string>

#include "pad_layout.h"

enum class PadFace
{
    none,
    two,
    three,
    six,
    arc,
    square,
    cross,
    count,
};

// A button of it: the part it is ("##a"; nullptr: none) and its letter.
struct PadArrangedButton
{
    const char* part = nullptr;
    std::string label;
};

constexpr int32_t PAD_ARRANGED_FACE = 6;
constexpr int32_t PAD_ARRANGED_SHOULDERS = 2;
constexpr int32_t PAD_ARRANGED_MIDDLE = 3;
constexpr int32_t PAD_ARRANGED_KEYS = 12;

enum class PadSecondDpad
{
    none,
    left,
    right,
};

struct PadArrangement
{
    std::string       edits;
    PadFace           face = PadFace::none;   // none: there is no arrangement
    PadArrangedButton buttons[PAD_ARRANGED_FACE];
    PadArrangedButton left[PAD_ARRANGED_SHOULDERS];
    PadArrangedButton right[PAD_ARRANGED_SHOULDERS];
    PadArrangedButton middle[PAD_ARRANGED_MIDDLE];
    PadArrangedButton keypad[PAD_ARRANGED_KEYS];
    PadSecondDpad     second = PadSecondDpad::none;
    PadArrangedButton second_dpad[4];         // up, down, left, right
    bool              sticks = false;
};

int32_t pad_face_buttons(PadFace face);   // how many it has

// A row of the [touch] section; false (logged): not one of the above, or a button there isn't.
bool pad_arrangement_set(PadArrangement* arrangement, const char* key, const char* value);

// Its parts, upright under the picture (390 x 420 dp) or sideways over it
// (844 x 390): how many. Their ids and labels point into `arrangement`.
int32_t pad_arrangement_parts(const PadArrangement* arrangement, bool sideways, PadPart parts[PAD_MAX_PARTS]);

// The letters by RetroPad button, for the whole RetroPad's layouts (a tall
// picture has no room for the arrangement): into `style`, pointing there too.
void pad_arrangement_style(const PadArrangement* arrangement, PadStyle* style);
