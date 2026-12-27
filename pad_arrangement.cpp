#include "pad_arrangement.h"

#include <cstring>

#include <SDL3/SDL.h>

#include "pixel_font_imgui.h"
#include "retropad.h"

static const char* const FACE_NAMES[static_cast<int32_t>(PadFace::count)] = {"none", "two", "three", "six", "arc", "square", "cross"};

// Where a face's buttons are, in steps from its middle; the middle, the step
// and the buttons' side in dp: [0] upright, [1] sideways.
struct FacePlace
{
    float x;
    float y;
};
struct FaceShape
{
    int32_t   count;
    FacePlace places[PAD_ARRANGED_FACE];
    float     middle_x[2];
    float     middle_y[2];
    float     step_x[2];
    float     step_y[2];
    float     side[2];
};

static const FaceShape FACES[static_cast<int32_t>(PadFace::count)] = {
    {0, {}, {}, {}, {}, {}, {}},
    // two: on a slant (a thumb between them presses both)
    {2, {{-0.5f, 0.5f}, {0.5f, -0.5f}}, {294, 734}, {274, 214}, {92, 88}, {44, 40}, {76, 72}},
    // three: rising to the right
    {3, {{-1, 0.3f}, {0, 0}, {1, -0.3f}}, {286, 734}, {262, 214}, {62, 70}, {62, 70}, {57, 64}},
    // six: two rows of those, the lower one first
    {6, {{-1, 0.62f}, {0, 0.4f}, {1, 0.18f}, {-1, -0.4f}, {0, -0.62f}, {1, -0.84f}}, {286, 734}, {262, 214}, {62, 68}, {62, 68}, {55, 60}},
    // arc: the Neo Geo's four
    {4, {{-1.5f, 0.55f}, {-0.5f, 0.08f}, {0.5f, -0.2f}, {1.5f, -0.3f}}, {284, 722}, {262, 214}, {49, 58}, {49, 58}, {46, 54}},
    // square: the upper row first
    {4, {{-0.5f, -0.5f}, {0.5f, -0.5f}, {-0.5f, 0.5f}, {0.5f, 0.5f}}, {294, 734}, {262, 214}, {76, 74}, {76, 74}, {68, 66}},
    // cross: the d-pad's own 3 x 3 grid, mirrored
    {4, {{0, -1}, {-1, 0}, {1, 0}, {0, 1}}, {294, 734}, {262, 214}, {56, 56}, {56, 56}, {56, 56}},
};

int32_t pad_face_buttons(PadFace face)
{
    return FACES[static_cast<int32_t>(face)].count;
}

// --- The [touch] section ----------------------------------------------------

// The next word of `*text` (moved past it); false: no more.
static bool next_word(const char** text, std::string* word)
{
    while (**text == ' ')
    {
        (*text)++;
    }
    const char* end = *text;
    while (*end != '\0' && *end != ' ')
    {
        end++;
    }
    word->assign(*text, static_cast<size_t>(end - *text));
    *text = end;
    return !word->empty();
}

// "y:A" into a button; without a letter, it has none.
static bool read_button(const std::string* word, PadArrangedButton* button)
{
    size_t colon = word->find(':');
    button->part = retropad_part_for_name(word->substr(0, colon).c_str());
    button->label = colon == std::string::npos ? "" : word->substr(colon + 1);
    return button->part != nullptr;
}

static bool read_buttons(const char* value, PadArrangedButton* buttons, int32_t most)
{
    std::string word;
    int32_t count = 0;
    while (next_word(&value, &word))
    {
        if (count >= most || !read_button(&word, &buttons[count]))
        {
            return false;
        }
        count++;
    }
    return true;
}

static bool set_value(PadArrangement* arrangement, const char* key, const char* value)
{
    if (std::strcmp(key, "face") == 0)
    {
        for (int32_t f = 1; f < static_cast<int32_t>(PadFace::count); f++)
        {
            if (std::strcmp(value, FACE_NAMES[f]) == 0)
            {
                arrangement->face = static_cast<PadFace>(f);
                return true;
            }
        }
        return false;
    }
    if (std::strcmp(key, "buttons") == 0)
    {
        return read_buttons(value, arrangement->buttons, PAD_ARRANGED_FACE);
    }
    if (std::strcmp(key, "left") == 0)
    {
        return read_buttons(value, arrangement->left, PAD_ARRANGED_SHOULDERS);
    }
    if (std::strcmp(key, "right") == 0)
    {
        return read_buttons(value, arrangement->right, PAD_ARRANGED_SHOULDERS);
    }
    if (std::strcmp(key, "middle") == 0)
    {
        return read_buttons(value, arrangement->middle, PAD_ARRANGED_MIDDLE);
    }
    if (std::strcmp(key, "keypad") == 0)
    {
        return read_buttons(value, arrangement->keypad, PAD_ARRANGED_KEYS);
    }
    if (std::strcmp(key, "dpad2") == 0)
    {
        static const char* const ARROWS[4] = {PIXEL_FONT_UTF8_ARROW_UP, PIXEL_FONT_UTF8_ARROW_DOWN, PIXEL_FONT_UTF8_ARROW_LEFT,
                                              PIXEL_FONT_UTF8_ARROW_RIGHT};
        std::string side;
        if (!next_word(&value, &side) || (side != "left" && side != "right") || !read_buttons(value, arrangement->second_dpad, 4) ||
            arrangement->second_dpad[3].part == nullptr)
        {
            return false;
        }
        for (int32_t d = 0; d < 4; d++)
        {
            arrangement->second_dpad[d].label = ARROWS[d];
        }
        arrangement->second = side == "left" ? PadSecondDpad::left : PadSecondDpad::right;
        return true;
    }
    if (std::strcmp(key, "sticks") == 0)
    {
        arrangement->sticks = std::strcmp(value, "yes") == 0;
        return true;
    }
    if (std::strcmp(key, "edits") == 0)
    {
        arrangement->edits = value;
        return true;
    }
    return false;
}

bool pad_arrangement_set(PadArrangement* arrangement, const char* key, const char* value)
{
    if (!set_value(arrangement, key, value))
    {
        SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "touch pad %s: %s = %s isn't understood", arrangement->edits.c_str(), key, value);
        return false;
    }
    return true;
}

// --- The parts --------------------------------------------------------------

struct PartList
{
    PadPart* parts;
    int32_t  count;
};

static void add_part(PartList* list, const char* id, const char* label, float x, float y, float width, float height, PadGroup group,
                     TouchText size, PadPartKind kind)
{
    if (list->count < PAD_MAX_PARTS)
    {
        list->parts[list->count] = PadPart{id, label, x, y, width, height, kind, size, group};
        list->count++;
    }
}

static void add_button(PartList* list, const PadArrangedButton* button, float x, float y, float width, float height, PadGroup group,
                       TouchText size)
{
    if (button->part != nullptr)
    {
        add_part(list, button->part, button->label.c_str(), x, y, width, height, group, size, PadPartKind::button);
    }
}

// Five squares `arm` wide around (x, y); the middle one has no button.
static void add_dpad(PartList* list, const PadArrangedButton arrows[4], const char* middle, float x, float y, float arm, PadGroup group)
{
    static const FacePlace WAYS[4] = {{0, -1}, {0, 1}, {-1, 0}, {1, 0}};
    float left = x - arm * 0.5f;
    float top = y - arm * 0.5f;
    add_part(list, middle, "", left, top, arm, arm, group, TouchText::normal, PadPartKind::button);
    for (int32_t d = 0; d < 4; d++)
    {
        add_button(list, &arrows[d], left + WAYS[d].x * arm, top + WAYS[d].y * arm, arm, arm, group, TouchText::normal);
    }
}

// The big letters where they fit: 12 retro pixels each (two dp a retro pixel).
static TouchText face_text(const std::string* label, float side)
{
    size_t letters = 0;
    for (size_t i = 0; i < label->size(); i++)
    {
        letters += (static_cast<unsigned char>((*label)[i]) & 0xC0u) != 0x80u ? 1u : 0u;
    }
    return static_cast<float>(letters) * 12.0f <= side * 0.5f - 2.0f ? TouchText::big : TouchText::normal;
}

static void add_face(PartList* list, const PadArrangement* arrangement, bool sideways)
{
    const FaceShape* shape = &FACES[static_cast<int32_t>(arrangement->face)];
    int32_t way = sideways ? 1 : 0;
    // With sticks under them, the d-pad's size and height; under a second d-pad, a little lower.
    float middle_y = arrangement->sticks ? (sideways ? 188.0f : 190.0f) : shape->middle_y[way];
    middle_y += arrangement->second == PadSecondDpad::right ? (sideways ? 20.0f : 24.0f) : 0.0f;
    float scale = arrangement->sticks ? 48.0f / shape->side[way] : 1.0f;
    float side = shape->side[way] * scale;
    for (int32_t b = 0; b < shape->count; b++)
    {
        const PadArrangedButton* button = &arrangement->buttons[b];
        add_button(list, button, shape->middle_x[way] + shape->places[b].x * shape->step_x[way] * scale - side * 0.5f,
                   middle_y + shape->places[b].y * shape->step_y[way] * scale - side * 0.5f, side, side, PadGroup::face,
                   face_text(&button->label, side));
    }
}

static void add_shoulders(PartList* list, const PadArrangement* arrangement, bool sideways)
{
    for (int32_t s = 0; s < 2; s++)
    {
        const PadArrangedButton* buttons = s == 0 ? arrangement->left : arrangement->right;
        PadGroup group = s == 0 ? PadGroup::left_shoulders : PadGroup::right_shoulders;
        bool one = buttons[1].part == nullptr;
        for (int32_t i = 0; i < PAD_ARRANGED_SHOULDERS; i++)
        {
            float down = static_cast<float>(i) * 34.0f;
            if (sideways)
            {
                add_button(list, &buttons[i], s == 0 ? 16.0f : 688.0f, 12.0f + down, 140.0f, one ? 40.0f : 30.0f, group, TouchText::normal);
                continue;
            }
            float top = arrangement->second != PadSecondDpad::none ? 24.0f : arrangement->sticks ? 4.0f : one ? 112.0f : 100.0f;
            add_button(list, &buttons[i], s == 0 ? 16.0f : 254.0f, top + down, 120.0f, one ? 36.0f : 30.0f, group, TouchText::normal);
        }
    }
}

// The row at the bottom: two of them leave room between them, three stand together.
static void add_middle(PartList* list, const PadArrangement* arrangement, bool sideways)
{
    constexpr float WIDTH = 76.0f;
    int32_t count = 0;
    while (count < PAD_ARRANGED_MIDDLE && arrangement->middle[count].part != nullptr)
    {
        count++;
    }
    float gap = count > 2 ? 16.0f : sideways ? 56.0f : 48.0f;
    float whole = static_cast<float>(count) * WIDTH + static_cast<float>(count - 1) * gap;
    float left = (sideways ? 422.0f : 195.0f) - whole * 0.5f;
    for (int32_t i = 0; i < count; i++)
    {
        add_button(list, &arrangement->middle[i], left + static_cast<float>(i) * (WIDTH + gap), sideways ? 350.0f : 376.0f, WIDTH,
                   sideways ? 36.0f : 32.0f, PadGroup::center, TouchText::normal);
    }
}

static void add_keypad(PartList* list, const PadArrangement* arrangement, bool sideways)
{
    constexpr int32_t COLUMNS = PAD_ARRANGED_KEYS / 2;
    for (int32_t k = 0; k < PAD_ARRANGED_KEYS; k++)
    {
        float column = static_cast<float>(k % COLUMNS);
        float row = static_cast<float>(k / COLUMNS);
        float x = sideways ? 292.0f + column * 44.0f : 24.0f + column * 58.0f;
        float y = sideways ? 304.0f + row * 40.0f : 14.0f + row * 46.0f;
        add_button(list, &arrangement->keypad[k], x, y, sideways ? 40.0f : 52.0f, sideways ? 36.0f : 40.0f, PadGroup::keypad,
                   TouchText::normal);
    }
}

int32_t pad_arrangement_parts(const PadArrangement* arrangement, bool sideways, PadPart parts[PAD_MAX_PARTS])
{
    if (arrangement->face == PadFace::none)
    {
        return 0;
    }
    static const PadArrangedButton DPAD[4] = {{"##up", PIXEL_FONT_UTF8_ARROW_UP},
                                              {"##down", PIXEL_FONT_UTF8_ARROW_DOWN},
                                              {"##left", PIXEL_FONT_UTF8_ARROW_LEFT},
                                              {"##right", PIXEL_FONT_UTF8_ARROW_RIGHT}};
    PartList list = {parts, 0};
    bool under = arrangement->second == PadSecondDpad::left;   // the d-pad has the second one over it
    float arm = arrangement->sticks ? 48.0f : under ? 52.0f : 56.0f;
    float across = sideways ? 110.0f : 96.0f;
    float down = arrangement->sticks ? (sideways ? 188.0f : 190.0f) : sideways ? (under ? 258.0f : 214.0f) : 262.0f;
    add_dpad(&list, DPAD, "##dpad_center", across, down, arm, PadGroup::dpad);
    if (under)
    {
        add_dpad(&list, arrangement->second_dpad, "##dpad2_center", across, sideways ? 78.0f : 60.0f, 36.0f, PadGroup::second_dpad);
    }
    if (arrangement->second == PadSecondDpad::right)
    {
        add_dpad(&list, arrangement->second_dpad, "##dpad2_center", sideways ? 686.0f : 250.0f, sideways ? 118.0f : 128.0f, 36.0f,
                 PadGroup::second_dpad);
    }
    add_face(&list, arrangement, sideways);
    add_shoulders(&list, arrangement, sideways);
    add_middle(&list, arrangement, sideways);
    add_keypad(&list, arrangement, sideways);
    if (arrangement->sticks)
    {
        float side = sideways ? 80.0f : 84.0f;
        float top = sideways ? 256.0f : 284.0f;
        add_part(&list, "##lstick", "", sideways ? 230.0f : 54.0f, top, side, side, PadGroup::left_stick, TouchText::normal, PadPartKind::stick);
        add_part(&list, "##rstick", "", sideways ? 534.0f : 252.0f, top, side, side, PadGroup::right_stick, TouchText::normal, PadPartKind::stick);
    }
    return list.count;
}

// --- On the whole RetroPad --------------------------------------------------

static void style_labels(const PadArrangedButton* buttons, int32_t count, PadStyle* style)
{
    for (int32_t i = 0; i < count; i++)
    {
        RetroPadButton button = RetroPadButton::b;
        if (buttons[i].part != nullptr && retropad_button_for_part(buttons[i].part, &button))
        {
            style->labels[static_cast<int32_t>(button)] = buttons[i].label.c_str();
        }
    }
}

void pad_arrangement_style(const PadArrangement* arrangement, PadStyle* style)
{
    *style = PadStyle{};
    style->sticks = arrangement->sticks;
    static const RetroPadButton ARROWS[4] = {RetroPadButton::up, RetroPadButton::down, RetroPadButton::left, RetroPadButton::right};
    for (int32_t d = 0; d < 4; d++)
    {
        style->labels[static_cast<int32_t>(ARROWS[d])] = "";   // (the parts' own arrows)
    }
    style_labels(arrangement->buttons, PAD_ARRANGED_FACE, style);
    style_labels(arrangement->left, PAD_ARRANGED_SHOULDERS, style);
    style_labels(arrangement->right, PAD_ARRANGED_SHOULDERS, style);
    style_labels(arrangement->middle, PAD_ARRANGED_MIDDLE, style);
    style_labels(arrangement->keypad, PAD_ARRANGED_KEYS, style);
    style_labels(arrangement->second_dpad, 4, style);
}
