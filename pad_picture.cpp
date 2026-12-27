#include "pad_picture.h"

#include "imgui.h"
#include "retro_ui.h"   // the palette's lit and lit_done
#include "retro_ui_context.h"

// Not PadPart: pad_layout.h already has a different struct of that name (one definition rule).
struct PadPicturePart
{
    InputMapControl control;
    float           x0, y0, x1, y1;   // in a 100 x 46 box
};

// The front, as most pads are.
static const PadPicturePart PARTS[] = {
    {InputMapControl::left_trigger, 14, 0, 28, 4},
    {InputMapControl::right_trigger, 72, 0, 86, 4},
    {InputMapControl::left_shoulder, 12, 5, 30, 9},
    {InputMapControl::right_shoulder, 70, 5, 88, 9},
    {InputMapControl::dpad_up, 19, 14, 25, 19},
    {InputMapControl::dpad_down, 19, 25, 25, 30},
    {InputMapControl::dpad_left, 13, 19, 19, 25},
    {InputMapControl::dpad_right, 25, 19, 31, 25},
    {InputMapControl::north, 75, 13, 81, 19},
    {InputMapControl::south, 75, 25, 81, 31},
    {InputMapControl::west, 68, 19, 74, 25},
    {InputMapControl::east, 82, 19, 88, 25},
    {InputMapControl::back, 40, 16, 46, 19},
    {InputMapControl::start, 54, 16, 60, 19},
    {InputMapControl::guide, 47, 22, 53, 26},
    {InputMapControl::left_stick, 32, 30, 40, 38},
    {InputMapControl::right_stick, 60, 30, 68, 38},
};
constexpr size_t PART_COUNT = sizeof(PARTS) / sizeof(PARTS[0]);

// A six-button face (Genesis, Saturn): A B C below, X Y Z above, on the
// positions the RetroPad gives them; the triggers (Saturn's L / R) sit where
// the shoulders are.
static const PadPicturePart SIX_FACE[] = {
    {InputMapControl::west, 66, 23, 72, 29},
    {InputMapControl::south, 74, 23, 80, 29},
    {InputMapControl::east, 82, 23, 88, 29},
    {InputMapControl::left_shoulder, 66, 14, 72, 20},
    {InputMapControl::north, 74, 14, 80, 20},
    {InputMapControl::right_shoulder, 82, 14, 88, 20},
    {InputMapControl::left_trigger, 12, 5, 30, 9},
    {InputMapControl::right_trigger, 70, 5, 88, 9},
};
constexpr size_t SIX_FACE_COUNT = sizeof(SIX_FACE) / sizeof(SIX_FACE[0]);

// The back, seen from behind but upright: left and right swap places (the
// left paddles show on the right), the shoulders and triggers on top.
static const PadPicturePart BACK[] = {
    {InputMapControl::right_trigger, 14, 0, 28, 4},
    {InputMapControl::left_trigger, 72, 0, 86, 4},
    {InputMapControl::right_shoulder, 12, 5, 30, 9},
    {InputMapControl::left_shoulder, 70, 5, 88, 9},
    {InputMapControl::right_paddle1, 22, 16, 30, 26},
    {InputMapControl::right_paddle2, 22, 29, 30, 39},
    {InputMapControl::left_paddle1, 70, 16, 78, 26},
    {InputMapControl::left_paddle2, 70, 29, 78, 39},
};
constexpr size_t BACK_COUNT = sizeof(BACK) / sizeof(BACK[0]);

// The extra shoulders, next to L / R towards the middle.
static const PadPicturePart EXTRA_SHOULDERS[] = {
    {InputMapControl::l4, 32, 5, 42, 9},
    {InputMapControl::r4, 58, 5, 68, 9},
};
constexpr size_t EXTRA_SHOULDER_COUNT = sizeof(EXTRA_SHOULDERS) / sizeof(EXTRA_SHOULDERS[0]);

static bool replaced_by_six_face(InputMapControl control)
{
    for (size_t p = 0; p < SIX_FACE_COUNT; p++)
    {
        if (SIX_FACE[p].control == control)
        {
            return true;
        }
    }
    return false;
}

static void draw_part(ImDrawList* draw_list, ImVec2 origin, float unit, const PadPicturePart* part, ImU32 color)
{
    draw_list->AddRectFilled(ImVec2(origin.x + part->x0 * unit, origin.y + part->y0 * unit),
                             ImVec2(origin.x + part->x1 * unit, origin.y + part->y1 * unit), color);
}

// What a drawing is made of; the shoulders and triggers are outside the body.
struct PadPictureInk
{
    ImU32 body = 0;
    ImU32 part = 0;
    ImU32 shoulder = 0;
};

static ImU32 part_color(const PadPicturePart* drawn, const PadPictureInk* ink)
{
    return drawn->y1 <= 10.0f ? ink->shoulder : ink->part;
}

// Lit (yellow), done (the highlight) or neither; a stick lights for its click and for pushing it.
static bool in_set(const bool* set, InputMapControl control)
{
    if (control == InputMapControl::count)
    {
        return false;
    }
    if (set[static_cast<uint32_t>(control)])
    {
        return true;
    }
    if (control == InputMapControl::left_stick)
    {
        return set[static_cast<uint32_t>(InputMapControl::left_x)] || set[static_cast<uint32_t>(InputMapControl::left_y)];
    }
    if (control == InputMapControl::right_stick)
    {
        return set[static_cast<uint32_t>(InputMapControl::right_x)] || set[static_cast<uint32_t>(InputMapControl::right_y)];
    }
    return false;
}

static bool any_of(const PadPictureLit* set, InputMapControl control)
{
    return in_set(set->lit, control) || in_set(set->done, control);
}

// The drawing at `origin` (its top left, 100 x 46 units) in `ink`.
static void draw_pad_in(ImDrawList* draw_list, ImVec2 origin, const InputLayout* layout, PadView view, const PadPictureLit* set,
                        float unit, const PadPictureInk* ink)
{
    ImU32 body = ink->body;
    ImU32 part = ink->part;
    // The theme's LIT and MAPPED colors (Andrés, 2026-12-05: never a fixed yellow).
    ImU32 light = retro_ui_color_imgui(retro_ui_palette()->lit);
    ImU32 done = retro_ui_color_imgui(retro_ui_palette()->lit_done);
    const bool* lit = set->lit;

    if (view == PadView::back)
    {
        draw_list->AddRectFilled(ImVec2(origin.x + 8.0f * unit, origin.y + 10.0f * unit),
                                 ImVec2(origin.x + 92.0f * unit, origin.y + 44.0f * unit), body);
        for (size_t p = 0; p < BACK_COUNT; p++)
        {
            // The layout's shoulders and triggers (an SNES pad: L / R only), seen
            // from behind; the paddles always (this view is for them).
            InputMapControl control = BACK[p].control;
            bool paddle = control == InputMapControl::left_paddle1 || control == InputMapControl::right_paddle1 ||
                          control == InputMapControl::left_paddle2 || control == InputMapControl::right_paddle2;
            if (!paddle && layout != nullptr && !any_of(set, control) && !input_layout_has(layout, control))
            {
                continue;
            }
            ImU32 color = in_set(lit, control) ? light : (in_set(set->done, control) ? done : part_color(&BACK[p], ink));
            draw_part(draw_list, origin, unit, &BACK[p], color);
        }
        return;
    }

    // The body, and the d-pad's middle.
    draw_list->AddRectFilled(ImVec2(origin.x + 8.0f * unit, origin.y + 10.0f * unit),
                             ImVec2(origin.x + 92.0f * unit, origin.y + 44.0f * unit), body);
    draw_list->AddRectFilled(ImVec2(origin.x + 19.0f * unit, origin.y + 19.0f * unit),
                             ImVec2(origin.x + 25.0f * unit, origin.y + 25.0f * unit), part);
    bool six = layout != nullptr && layout->six_face;
    for (size_t p = 0; p < PART_COUNT; p++)
    {
        // Only what this kind of pad has (a stick: its click or its axes).
        InputMapControl control = PARTS[p].control;
        bool present = layout == nullptr || any_of(set, control) || input_layout_has(layout, control) ||
                       (control == InputMapControl::left_stick && input_layout_has(layout, InputMapControl::left_x)) ||
                       (control == InputMapControl::right_stick && input_layout_has(layout, InputMapControl::right_x));
        if (!present || (six && replaced_by_six_face(control)))
        {
            continue;
        }
        ImU32 color = in_set(lit, control) ? light : (in_set(set->done, control) ? done : part_color(&PARTS[p], ink));
        draw_part(draw_list, origin, unit, &PARTS[p], color);
    }
    for (size_t p = 0; six && p < SIX_FACE_COUNT; p++)
    {
        InputMapControl control = SIX_FACE[p].control;
        if (input_layout_has(layout, control))
        {
            draw_part(draw_list, origin, unit, &SIX_FACE[p],
                      in_set(lit, control) ? light : (in_set(set->done, control) ? done : part_color(&SIX_FACE[p], ink)));
        }
    }
    if (view == PadView::extra_shoulders || any_of(set, InputMapControl::l4) || any_of(set, InputMapControl::r4))
    {
        for (size_t p = 0; p < EXTRA_SHOULDER_COUNT; p++)
        {
            InputMapControl control = EXTRA_SHOULDERS[p].control;
            draw_part(draw_list, origin, unit, &EXTRA_SHOULDERS[p], in_set(lit, control) ? light : (in_set(set->done, control) ? done : part));
        }
    }
    // Which way to push a lit stick: a mark on that side.
    const InputMapControl axes[4] = {InputMapControl::left_x, InputMapControl::left_y, InputMapControl::right_x,
                                     InputMapControl::right_y};
    for (uint32_t a = 0; a < 4; a++)
    {
        uint32_t index = static_cast<uint32_t>(axes[a]);
        if (!lit[index])
        {
            continue;
        }
        bool minus = set->minus[index];
        bool left = a < 2;
        bool x = a == 0 || a == 2;
        float cx = left ? 36.0f : 64.0f;
        float mx = x ? (minus ? cx - 7.0f : cx + 5.0f) : cx - 1.0f;
        float my = x ? 33.0f : (minus ? 27.0f : 39.0f);
        draw_list->AddRectFilled(ImVec2(origin.x + mx * unit, origin.y + my * unit),
                                 ImVec2(origin.x + (mx + 2.0f) * unit, origin.y + (my + 2.0f) * unit), light);
    }
}

// The same in the theme's colors, the body and its parts at `alpha` (the lit
// part always solid).
static void draw_pad(ImDrawList* draw_list, ImVec2 origin, const InputLayout* layout, PadView view, const PadPictureLit* set,
                     float unit, float alpha)
{
    PadPictureInk ink;
    ink.body = retro_ui_color_imgui(retro_ui_color_with_alpha(retro_ui_palette()->button_face, alpha));   // (not a button: no idle face)
    ink.part = ImGui::GetColorU32(ImGuiCol_FrameBg, alpha);
    ink.shoulder = g_retro_ui.pad_on_dark ? ink.body : ink.part;
    draw_pad_in(draw_list, origin, layout, view, set, unit, &ink);
}

void pad_picture_lit_add(PadPictureLit* set, InputMapControl control, bool minus)
{
    if (control != InputMapControl::count)
    {
        set->lit[static_cast<uint32_t>(control)] = true;
        set->minus[static_cast<uint32_t>(control)] = minus;
    }
}

void pad_picture_done_add(PadPictureLit* set, InputMapControl control)
{
    if (control != InputMapControl::count)
    {
        set->done[static_cast<uint32_t>(control)] = true;
    }
}

// --- Consoles ----------------------------------------------------------------

// The consoles played on their own screen, and two controllers too unlike a pad
// (Andrés, 2026-12-27; mockup: piccolo-agents docs/mockups/handheld-pictures).
// A layout names its own ("picture = gb"). Square corners, as every drawing.
enum class ConsoleInk
{
    body,
    plain,      // in the parts' color, never lit: a screen, a d-pad's middle, a speaker
    part,       // a button
    shoulder,   // a button outside the body, in its color
};

struct ConsoleRect
{
    ConsoleInk     ink;
    PadPicturePart part;   // body and plain: no control
};

// A Game Boy: as tall as an Advance is wide, as the real ones.
static const ConsoleRect GB_RECTS[] = {
    {ConsoleInk::body, {InputMapControl::count, 24, 0, 76, 84}},
    {ConsoleInk::plain, {InputMapControl::count, 32, 8, 68, 40}},
    {ConsoleInk::plain, {InputMapControl::count, 34, 53, 38, 57}},
    {ConsoleInk::plain, {InputMapControl::count, 60, 72, 62, 79}},
    {ConsoleInk::plain, {InputMapControl::count, 64, 70, 66, 77}},
    {ConsoleInk::plain, {InputMapControl::count, 68, 68, 70, 75}},
    {ConsoleInk::part, {InputMapControl::dpad_up, 34, 47, 38, 53}},
    {ConsoleInk::part, {InputMapControl::dpad_down, 34, 57, 38, 63}},
    {ConsoleInk::part, {InputMapControl::dpad_left, 28, 53, 34, 57}},
    {ConsoleInk::part, {InputMapControl::dpad_right, 38, 53, 44, 57}},
    {ConsoleInk::part, {InputMapControl::south, 52, 57, 59, 64}},
    {ConsoleInk::part, {InputMapControl::east, 63, 51, 70, 58}},
    {ConsoleInk::part, {InputMapControl::back, 34, 71, 42, 74}},
    {ConsoleInk::part, {InputMapControl::start, 46, 71, 54, 74}},
};

// A Game Boy Advance.
static const ConsoleRect GBA_RECTS[] = {
    {ConsoleInk::body, {InputMapControl::count, 8, 5, 92, 43}},
    {ConsoleInk::plain, {InputMapControl::count, 33, 9, 67, 32}},
    {ConsoleInk::plain, {InputMapControl::count, 18, 17, 22, 21}},
    {ConsoleInk::plain, {InputMapControl::count, 72, 30, 74, 37}},
    {ConsoleInk::plain, {InputMapControl::count, 76, 30, 78, 37}},
    {ConsoleInk::plain, {InputMapControl::count, 80, 30, 82, 37}},
    {ConsoleInk::shoulder, {InputMapControl::left_shoulder, 12, 1, 30, 4}},
    {ConsoleInk::shoulder, {InputMapControl::right_shoulder, 70, 1, 88, 4}},
    {ConsoleInk::part, {InputMapControl::dpad_up, 18, 12, 22, 17}},
    {ConsoleInk::part, {InputMapControl::dpad_down, 18, 21, 22, 26}},
    {ConsoleInk::part, {InputMapControl::dpad_left, 13, 17, 18, 21}},
    {ConsoleInk::part, {InputMapControl::dpad_right, 22, 17, 27, 21}},
    {ConsoleInk::part, {InputMapControl::south, 73, 18, 79, 24}},
    {ConsoleInk::part, {InputMapControl::east, 82, 14, 88, 20}},
    {ConsoleInk::part, {InputMapControl::start, 17, 30, 23, 32}},
    {ConsoleInk::part, {InputMapControl::back, 17, 35, 23, 37}},
};

// A Game Gear.
static const ConsoleRect GG_RECTS[] = {
    {ConsoleInk::body, {InputMapControl::count, 6, 3, 94, 49}},
    {ConsoleInk::plain, {InputMapControl::count, 32, 10, 68, 38}},
    {ConsoleInk::plain, {InputMapControl::count, 17, 23, 21, 27}},
    {ConsoleInk::plain, {InputMapControl::count, 45, 42, 47, 46}},
    {ConsoleInk::plain, {InputMapControl::count, 49, 42, 51, 46}},
    {ConsoleInk::plain, {InputMapControl::count, 53, 42, 55, 46}},
    {ConsoleInk::part, {InputMapControl::dpad_up, 17, 17, 21, 23}},
    {ConsoleInk::part, {InputMapControl::dpad_down, 17, 27, 21, 33}},
    {ConsoleInk::part, {InputMapControl::dpad_left, 11, 23, 17, 27}},
    {ConsoleInk::part, {InputMapControl::dpad_right, 21, 23, 27, 27}},
    {ConsoleInk::part, {InputMapControl::south, 73, 24, 79, 30}},
    {ConsoleInk::part, {InputMapControl::east, 82, 20, 88, 26}},
    {ConsoleInk::part, {InputMapControl::start, 80, 11, 87, 13}},
};

// An Atari Lynx: B and A twice, for either hand; OPTION 1, PAUSE and OPTION 2 by the screen.
static const ConsoleRect LYNX_RECTS[] = {
    {ConsoleInk::body, {InputMapControl::count, 4, 5, 96, 45}},
    {ConsoleInk::plain, {InputMapControl::count, 31, 12, 67, 35}},
    {ConsoleInk::plain, {InputMapControl::count, 16, 23, 20, 27}},
    {ConsoleInk::part, {InputMapControl::dpad_up, 16, 17, 20, 23}},
    {ConsoleInk::part, {InputMapControl::dpad_down, 16, 27, 20, 33}},
    {ConsoleInk::part, {InputMapControl::dpad_left, 10, 23, 16, 27}},
    {ConsoleInk::part, {InputMapControl::dpad_right, 20, 23, 26, 27}},
    {ConsoleInk::part, {InputMapControl::south, 77, 11, 82, 16}},
    {ConsoleInk::part, {InputMapControl::east, 86, 13, 91, 18}},
    {ConsoleInk::part, {InputMapControl::south, 77, 34, 82, 39}},
    {ConsoleInk::part, {InputMapControl::east, 86, 32, 91, 37}},
    {ConsoleInk::part, {InputMapControl::left_shoulder, 71, 14, 74, 18}},
    {ConsoleInk::part, {InputMapControl::start, 71, 22, 74, 26}},
    {ConsoleInk::part, {InputMapControl::right_shoulder, 71, 30, 74, 34}},
};

// A Neo Geo Pocket Color: a stick with its click, A, B and OPTION.
static const ConsoleRect NGP_RECTS[] = {
    {ConsoleInk::body, {InputMapControl::count, 10, 4, 90, 49}},
    {ConsoleInk::plain, {InputMapControl::count, 34, 10, 66, 40}},
    {ConsoleInk::plain, {InputMapControl::count, 19, 22, 25, 28}},
    {ConsoleInk::part, {InputMapControl::dpad_up, 19, 18, 25, 21}},
    {ConsoleInk::part, {InputMapControl::dpad_down, 19, 29, 25, 32}},
    {ConsoleInk::part, {InputMapControl::dpad_left, 15, 22, 18, 28}},
    {ConsoleInk::part, {InputMapControl::dpad_right, 26, 22, 29, 28}},
    {ConsoleInk::part, {InputMapControl::south, 72, 24, 78, 30}},
    {ConsoleInk::part, {InputMapControl::east, 81, 20, 87, 26}},
    {ConsoleInk::part, {InputMapControl::start, 74, 37, 82, 39}},
};

// A WonderSwan Color: the X buttons (the d-pad) and, over them, the Y ones, where Beetle WonderSwan has them.
static const ConsoleRect WS_RECTS[] = {
    {ConsoleInk::body, {InputMapControl::count, 10, 3, 90, 47}},
    {ConsoleInk::plain, {InputMapControl::count, 33, 11, 67, 33}},
    {ConsoleInk::plain, {InputMapControl::count, 58, 38, 60, 42}},
    {ConsoleInk::plain, {InputMapControl::count, 62, 38, 64, 42}},
    {ConsoleInk::plain, {InputMapControl::count, 66, 38, 68, 42}},
    {ConsoleInk::part, {InputMapControl::dpad_up, 19, 28, 23, 32}},
    {ConsoleInk::part, {InputMapControl::dpad_down, 19, 36, 23, 40}},
    {ConsoleInk::part, {InputMapControl::dpad_left, 15, 32, 19, 36}},
    {ConsoleInk::part, {InputMapControl::dpad_right, 23, 32, 27, 36}},
    {ConsoleInk::part, {InputMapControl::right_trigger, 19, 9, 23, 13}},
    {ConsoleInk::part, {InputMapControl::left_trigger, 19, 17, 23, 21}},
    {ConsoleInk::part, {InputMapControl::left_shoulder, 15, 13, 19, 17}},
    {ConsoleInk::part, {InputMapControl::right_shoulder, 23, 13, 27, 17}},
    {ConsoleInk::part, {InputMapControl::east, 81, 22, 87, 28}},
    {ConsoleInk::part, {InputMapControl::south, 73, 27, 79, 33}},
    {ConsoleInk::part, {InputMapControl::start, 43, 39, 50, 41}},
};

// The Virtual Boy's controller: a d-pad for each thumb, the right one where Beetle VB has it.
static const ConsoleRect VB_RECTS[] = {
    {ConsoleInk::body, {InputMapControl::count, 8, 8, 92, 34}},
    {ConsoleInk::body, {InputMapControl::count, 8, 34, 28, 58}},
    {ConsoleInk::body, {InputMapControl::count, 72, 34, 92, 58}},
    {ConsoleInk::body, {InputMapControl::count, 40, 34, 60, 42}},
    {ConsoleInk::plain, {InputMapControl::count, 18, 17, 22, 21}},
    {ConsoleInk::plain, {InputMapControl::count, 78, 17, 82, 21}},
    {ConsoleInk::shoulder, {InputMapControl::left_shoulder, 12, 3, 30, 7}},
    {ConsoleInk::shoulder, {InputMapControl::right_shoulder, 70, 3, 88, 7}},
    {ConsoleInk::part, {InputMapControl::dpad_up, 18, 12, 22, 17}},
    {ConsoleInk::part, {InputMapControl::dpad_down, 18, 21, 22, 26}},
    {ConsoleInk::part, {InputMapControl::dpad_left, 13, 17, 18, 21}},
    {ConsoleInk::part, {InputMapControl::dpad_right, 22, 17, 27, 21}},
    {ConsoleInk::part, {InputMapControl::left_trigger, 78, 12, 82, 17}},
    {ConsoleInk::part, {InputMapControl::left_stick, 78, 21, 82, 26}},
    {ConsoleInk::part, {InputMapControl::right_trigger, 73, 17, 78, 21}},
    {ConsoleInk::part, {InputMapControl::right_stick, 82, 17, 87, 21}},
    {ConsoleInk::part, {InputMapControl::back, 33, 24, 38, 28}},
    {ConsoleInk::part, {InputMapControl::start, 41, 20, 46, 24}},
    {ConsoleInk::part, {InputMapControl::south, 54, 23, 60, 29}},
    {ConsoleInk::part, {InputMapControl::east, 63, 15, 69, 21}},
};

// The Gravis GamePad, for MS-DOS: its left end rises and its right one drops
// (Andrés, 2026-12-27, a photo of one), four buttons, no SELECT or START.
static const ConsoleRect GRAVIS_RECTS[] = {
    {ConsoleInk::body, {InputMapControl::count, 8, 0, 38, 36}},
    {ConsoleInk::body, {InputMapControl::count, 38, 5, 62, 36}},
    {ConsoleInk::body, {InputMapControl::count, 62, 5, 92, 41}},
    {ConsoleInk::plain, {InputMapControl::count, 21, 16, 25, 20}},
    {ConsoleInk::part, {InputMapControl::dpad_up, 21, 9, 25, 16}},
    {ConsoleInk::part, {InputMapControl::dpad_down, 21, 20, 25, 27}},
    {ConsoleInk::part, {InputMapControl::dpad_left, 14, 16, 21, 20}},
    {ConsoleInk::part, {InputMapControl::dpad_right, 25, 16, 32, 20}},
    {ConsoleInk::part, {InputMapControl::north, 73, 10, 80, 17}},
    {ConsoleInk::part, {InputMapControl::west, 64, 19, 71, 26}},
    {ConsoleInk::part, {InputMapControl::east, 82, 19, 89, 26}},
    {ConsoleInk::part, {InputMapControl::south, 73, 28, 80, 35}},
};

struct ConsolePicture
{
    const char*        name;     // a layout's `picture`
    float              height;   // units
    const ConsoleRect* rects;    // drawn in order
    size_t             count;
};

static const ConsolePicture CONSOLES[] = {
    {"gb", 84.0f, GB_RECTS, sizeof(GB_RECTS) / sizeof(GB_RECTS[0])},
    {"gba", 43.0f, GBA_RECTS, sizeof(GBA_RECTS) / sizeof(GBA_RECTS[0])},
    {"gg", 49.0f, GG_RECTS, sizeof(GG_RECTS) / sizeof(GG_RECTS[0])},
    {"lynx", 45.0f, LYNX_RECTS, sizeof(LYNX_RECTS) / sizeof(LYNX_RECTS[0])},
    {"ngp", 49.0f, NGP_RECTS, sizeof(NGP_RECTS) / sizeof(NGP_RECTS[0])},
    {"ws", 47.0f, WS_RECTS, sizeof(WS_RECTS) / sizeof(WS_RECTS[0])},
    {"vb", 58.0f, VB_RECTS, sizeof(VB_RECTS) / sizeof(VB_RECTS[0])},
    {"gravis", 41.0f, GRAVIS_RECTS, sizeof(GRAVIS_RECTS) / sizeof(GRAVIS_RECTS[0])},
};

// The console a layout is drawn as, or nullptr (a pad).
static const ConsolePicture* console_of(const InputLayout* layout)
{
    for (size_t i = 0; layout != nullptr && !layout->picture.empty() && i < sizeof(CONSOLES) / sizeof(CONSOLES[0]); i++)
    {
        if (layout->picture == CONSOLES[i].name)
        {
            return &CONSOLES[i];
        }
    }
    return nullptr;
}

float pad_picture_height(const InputLayout* layout)
{
    const ConsolePicture* console = console_of(layout);
    return console != nullptr ? console->height : PAD_PICTURE_HEIGHT;
}

static void draw_console(ImDrawList* draw_list, ImVec2 origin, const ConsolePicture* console, const PadPictureLit* set, float unit,
                         ImU32 body, ImU32 part)
{
    ImU32 light = retro_ui_color_imgui(retro_ui_palette()->lit);
    ImU32 done = retro_ui_color_imgui(retro_ui_palette()->lit_done);
    for (size_t i = 0; i < console->count; i++)
    {
        const ConsoleRect* rect = &console->rects[i];
        bool in_body_color = rect->ink == ConsoleInk::body || rect->ink == ConsoleInk::shoulder;
        ImU32 idle = in_body_color ? body : part;
        InputMapControl control = rect->part.control;
        draw_part(draw_list, origin, unit, &rect->part, in_set(set->lit, control) ? light : (in_set(set->done, control) ? done : idle));
    }
}

// One lit part as a set (the single-lit calls).
static PadPictureLit one(InputMapControl lit, bool minus)
{
    PadPictureLit set;
    pad_picture_lit_add(&set, lit, minus);
    return set;
}

void pad_picture_draw_view(const InputLayout* layout, PadView view, InputMapControl lit, bool minus, float unit)
{
    ImVec2 origin = ImGui::GetCursorScreenPos();
    float width = ImGui::GetContentRegionAvail().x;
    origin.x += static_cast<float>(static_cast<int>((width - 100.0f * unit) * 0.5f));
    PadPictureLit set = one(lit, minus);
    draw_pad(ImGui::GetWindowDrawList(), origin, layout, view, &set, unit, 1.0f);
    ImGui::Dummy(ImVec2(width, 46.0f * unit));
}

void pad_picture_draw_on_dark(const InputLayout* layout, PadView view, InputMapControl lit, bool minus, float unit, float width)
{
    ImVec2 origin = ImGui::GetCursorScreenPos();
    origin.x += static_cast<float>(static_cast<int>((width - 100.0f * unit) * 0.5f));
    g_retro_ui.pad_on_dark = true;
    PadPictureLit set = one(lit, minus);
    draw_pad(ImGui::GetWindowDrawList(), origin, layout, view, &set, unit, 1.0f);
    g_retro_ui.pad_on_dark = false;
    ImGui::Dummy(ImVec2(width, 46.0f * unit));
}

// A paddle lit shows the pad from behind; L4 / R4, the extra shoulders.
static PadView view_for(InputMapControl lit)
{
    bool paddle = lit == InputMapControl::right_paddle1 || lit == InputMapControl::left_paddle1 || lit == InputMapControl::right_paddle2 ||
                  lit == InputMapControl::left_paddle2;
    return paddle ? PadView::back : PadView::front;
}

void pad_picture_draw_floating(const InputLayout* layout, InputMapControl lit, bool minus, float unit)
{
    const ImGuiIO& io = ImGui::GetIO();
    float margin = 4.0f * unit;
    ImVec2 origin(static_cast<float>(static_cast<int>(io.DisplaySize.x - 100.0f * unit - margin)),
                  static_cast<float>(static_cast<int>(io.DisplaySize.y - 46.0f * unit - margin)));
    PadPictureLit set = one(lit, minus);
    draw_pad(ImGui::GetForegroundDrawList(), origin, layout, view_for(lit), &set, unit, 0.8f);
}

void pad_picture_draw_on_dark_set(const InputLayout* layout, PadView view, const PadPictureLit* set, float unit, float width)
{
    ImVec2 origin = ImGui::GetCursorScreenPos();
    origin.x += static_cast<float>(static_cast<int>((width - 100.0f * unit) * 0.5f));
    const ConsolePicture* console = console_of(layout);
    if (console != nullptr)
    {
        draw_console(ImGui::GetWindowDrawList(), origin, console, set, unit, retro_ui_color_imgui(retro_ui_palette()->button_face),
                     ImGui::GetColorU32(ImGuiCol_FrameBg));
        ImGui::Dummy(ImVec2(width, console->height * unit));
        return;
    }
    g_retro_ui.pad_on_dark = true;
    draw_pad(ImGui::GetWindowDrawList(), origin, layout, view, set, unit, 1.0f);
    g_retro_ui.pad_on_dark = false;
    ImGui::Dummy(ImVec2(width, 46.0f * unit));
}

// A filled rectangle in the 100 x 46 box.
static void mouse_rect(ImDrawList* draw_list, ImVec2 origin, float unit, float x0, float y0, float x1, float y1, ImU32 color)
{
    draw_list->AddRectFilled(ImVec2(origin.x + x0 * unit, origin.y + y0 * unit), ImVec2(origin.x + x1 * unit, origin.y + y1 * unit), color);
}

static ImU32 mouse_color(bool lit, bool done, ImU32 light, ImU32 done_color, ImU32 idle)
{
    return lit ? light : (done ? done_color : idle);
}

void pad_picture_draw_mouse_on_dark(const PadPictureMouseLit* lit, float unit, float width)
{
    ImVec2 origin = ImGui::GetCursorScreenPos();
    origin.x += static_cast<float>(static_cast<int>((width - 100.0f * unit) * 0.5f));
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImU32 body = retro_ui_color_imgui(retro_ui_palette()->button_face);
    ImU32 part = ImGui::GetColorU32(ImGuiCol_FrameBg);
    ImU32 light = retro_ui_color_imgui(retro_ui_palette()->lit);
    ImU32 done = retro_ui_color_imgui(retro_ui_palette()->lit_done);

    // The cable, in the body's color (on the dark the part color can't be seen):
    // up from the body's top middle, then to the right.
    mouse_rect(draw_list, origin, unit, 49.0f, 1.0f, 51.0f, 6.0f, body);
    mouse_rect(draw_list, origin, unit, 49.0f, 1.0f, 70.0f, 3.0f, body);
    // The body, 36 x 40.
    mouse_rect(draw_list, origin, unit, 32.0f, 5.0f, 68.0f, 45.0f, body);
    // The buttons, with the body's color showing between them as the split.
    mouse_rect(draw_list, origin, unit, 32.0f, 5.0f, 49.0f, 22.0f,
               mouse_color(lit->left_lit, lit->left_done, light, done, part));
    mouse_rect(draw_list, origin, unit, 51.0f, 5.0f, 68.0f, 22.0f,
               mouse_color(lit->right_lit, lit->right_done, light, done, part));
    // Movement: a cross on the lower body.
    ImU32 move = mouse_color(lit->move_lit, lit->move_done, light, done, part);
    mouse_rect(draw_list, origin, unit, 43.0f, 32.0f, 57.0f, 34.0f, move);
    mouse_rect(draw_list, origin, unit, 49.0f, 26.0f, 51.0f, 40.0f, move);
    ImGui::Dummy(ImVec2(width, 46.0f * unit));
}

// The DS's buttons, in its 100 x 63 box.
static const PadPicturePart DS_PARTS[] = {
    {InputMapControl::dpad_up, 23, 36, 28, 41},
    {InputMapControl::dpad_down, 23, 46, 28, 51},
    {InputMapControl::dpad_left, 18, 41, 23, 46},
    {InputMapControl::dpad_right, 28, 41, 33, 46},
    {InputMapControl::north, 72, 35, 77, 40},
    {InputMapControl::south, 72, 47, 77, 52},
    {InputMapControl::west, 66, 41, 71, 46},
    {InputMapControl::east, 78, 41, 83, 46},
    {InputMapControl::back, 67, 55, 73, 58},
    {InputMapControl::start, 76, 55, 82, 58},
};
constexpr size_t DS_PART_COUNT = sizeof(DS_PARTS) / sizeof(DS_PARTS[0]);

// L and R, out of the body: in its color (the parts' can't be seen on the dark).
static const PadPicturePart DS_SHOULDERS[] = {
    {InputMapControl::left_shoulder, 15, 27, 25, 31},
    {InputMapControl::right_shoulder, 75, 27, 85, 31},
};
constexpr size_t DS_SHOULDER_COUNT = sizeof(DS_SHOULDERS) / sizeof(DS_SHOULDERS[0]);

// A part of the DS that isn't a button: lit when any of its controls is.
static ImU32 ds_part_color(const PadPictureLit* set, const InputMapControl* controls, size_t count, ImU32 idle)
{
    bool lit = false;
    bool done = false;
    for (size_t i = 0; i < count; i++)
    {
        uint32_t control = static_cast<uint32_t>(controls[i]);   // (this one alone: a stick's click isn't its axes)
        lit = lit || set->lit[control];
        done = done || set->done[control];
    }
    const RetroUiPalette* palette = retro_ui_palette();
    return lit ? retro_ui_color_imgui(palette->lit) : (done ? retro_ui_color_imgui(palette->lit_done) : idle);
}

static void box_rect(ImDrawList* draw_list, ImVec2 origin, float unit, float x0, float y0, float x1, float y1, ImU32 color)
{
    PadPicturePart part = {InputMapControl::count, x0, y0, x1, y1};
    draw_part(draw_list, origin, unit, &part, color);
}

// The DS at `origin` (its top left, 100 x 63 units).
static void draw_ds(ImDrawList* draw_list, ImVec2 origin, const PadPictureLit* set, float unit, ImU32 body, ImU32 part)
{
    ImU32 light = retro_ui_color_imgui(retro_ui_palette()->lit);
    ImU32 done = retro_ui_color_imgui(retro_ui_palette()->lit_done);

    const InputMapControl lid[1] = {InputMapControl::left_trigger};
    const InputMapControl microphone[1] = {InputMapControl::left_stick};
    const InputMapControl top_screen[1] = {InputMapControl::right_stick};
    const InputMapControl touch_screen[4] = {InputMapControl::right_stick, InputMapControl::right_x, InputMapControl::right_y,
                                             InputMapControl::right_trigger};

    // The lid with the top screen and its two speakers; the hinge with the
    // microphone; the lower half; slot 2's cartridge with its light sensor.
    box_rect(draw_list, origin, unit, 15.0f, 0.0f, 85.0f, 26.0f, ds_part_color(set, lid, 1, body));
    box_rect(draw_list, origin, unit, 36.0f, 2.5f, 64.0f, 23.5f, ds_part_color(set, top_screen, 1, part));
    for (uint32_t d = 0; d < 4; d++)
    {
        float dx = (d % 2) == 0 ? 0.0f : 4.0f;
        float dy = d < 2 ? 0.0f : 4.0f;
        box_rect(draw_list, origin, unit, 22.0f + dx, 10.0f + dy, 24.0f + dx, 12.0f + dy, part);
        box_rect(draw_list, origin, unit, 72.0f + dx, 10.0f + dy, 74.0f + dx, 12.0f + dy, part);
    }
    box_rect(draw_list, origin, unit, 27.0f, 26.0f, 73.0f, 32.0f, body);
    box_rect(draw_list, origin, unit, 45.0f, 27.5f, 55.0f, 30.5f, ds_part_color(set, microphone, 1, part));
    box_rect(draw_list, origin, unit, 15.0f, 32.0f, 85.0f, 60.0f, body);
    box_rect(draw_list, origin, unit, 38.0f, 60.0f, 62.0f, 63.0f, body);
    box_rect(draw_list, origin, unit, 46.0f, 60.5f, 54.0f, 62.0f, part);

    box_rect(draw_list, origin, unit, 36.0f, 35.5f, 64.0f, 56.5f, ds_part_color(set, touch_screen, 4, part));
    box_rect(draw_list, origin, unit, 23.0f, 41.0f, 28.0f, 46.0f, part);   // the D-pad's middle
    for (size_t p = 0; p < DS_PART_COUNT; p++)
    {
        InputMapControl control = DS_PARTS[p].control;
        draw_part(draw_list, origin, unit, &DS_PARTS[p], in_set(set->lit, control) ? light : (in_set(set->done, control) ? done : part));
    }
    for (size_t p = 0; p < DS_SHOULDER_COUNT; p++)
    {
        InputMapControl control = DS_SHOULDERS[p].control;
        draw_part(draw_list, origin, unit, &DS_SHOULDERS[p],
                  in_set(set->lit, control) ? light : (in_set(set->done, control) ? done : body));
    }
}

void pad_picture_draw_ds_on_dark(const PadPictureLit* set, float unit, float width)
{
    ImVec2 origin = ImGui::GetCursorScreenPos();
    origin.x += static_cast<float>(static_cast<int>((width - 100.0f * unit) * 0.5f));
    draw_ds(ImGui::GetWindowDrawList(), origin, set, unit, retro_ui_color_imgui(retro_ui_palette()->button_face),
            ImGui::GetColorU32(ImGuiCol_FrameBg));
    ImGui::Dummy(ImVec2(width, PAD_PICTURE_DS_HEIGHT * unit));
}

void pad_picture_draw_on_card(const InputLayout* layout, float unit)
{
    const RetroUiPalette* palette = retro_ui_palette();
    PadPictureInk ink;
    ink.body = retro_ui_color_imgui(palette->text_disabled);
    ink.part = retro_ui_color_imgui(palette->field_face);
    ink.shoulder = ink.body;
    PadPictureLit none;
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 origin = ImGui::GetCursorScreenPos();
    const ConsolePicture* console = console_of(layout);
    if (console != nullptr)
    {
        draw_console(draw_list, origin, console, &none, unit, ink.body, ink.part);
    }
    else
    {
        draw_pad_in(draw_list, origin, layout, PadView::front, &none, unit, &ink);
    }
    ImGui::Dummy(ImVec2(100.0f * unit, pad_picture_height(layout) * unit));
}

void pad_picture_draw_ds_on_card(float unit)
{
    const RetroUiPalette* palette = retro_ui_palette();
    PadPictureLit none;
    draw_ds(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos(), &none, unit, retro_ui_color_imgui(palette->text_disabled),
            retro_ui_color_imgui(palette->field_face));
    ImGui::Dummy(ImVec2(100.0f * unit, PAD_PICTURE_DS_HEIGHT * unit));
}
