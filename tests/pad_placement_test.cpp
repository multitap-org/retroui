// pad_layouts_place: where the touch pad goes around a picture (piccolo's
// on-screen pad and piccoletto's REMOTE PLAY share it).

#include <cmath>

#include "hud_squares.h"
#include "pad_layouts.h"
#include "test_check.h"

static bool near(float a, float b)
{
    return a - b < 0.51f && b - a < 0.51f;
}

// The row of squares: its own place, and where EDIT LAYOUT leaves it.
static void test_squares(PadLayouts* layouts)
{
    HudSquaresPlace place;
    HudSquaresRoom room;
    room.count = 4;   // and the arrow: 126 wide

    room.width = 450.0f;
    room.height = 210.0f;
    PadPlacement side = pad_layouts_place(layouts, room.width, room.height, 4.0f / 3.0f, hud_squares_gap(&place));
    room.frame = &side.frame;
    room.layout = pad_layouts_get(layouts, side.id);
    StatsHudRect row = hud_squares_rect(&place, &room);
    check(near(row.x, 320.0f) && near(row.y, 184.0f), "squares: sideways, the bottom right");

    hud_squares_move(&place, &row, -120.0f, -84.0f, room.width, room.height);
    row = hud_squares_rect(&place, &room);
    check(place.moved[1] && !place.moved[0] && near(row.x, 200.0f) && near(row.y, 100.0f), "squares: moved, only sideways");
    SettingsFile file;
    hud_squares_save(&place, &file);
    HudSquaresPlace loaded;
    hud_squares_load(&loaded, &file);
    row = hud_squares_rect(&loaded, &room);
    check(loaded.moved[1] && !loaded.moved[0] && near(row.x, 200.0f) && near(row.y, 100.0f), "squares: kept in the layouts' file");
    hud_squares_reset(&place);
    check(!place.moved[1], "squares: RESET");

    room.width = 210.0f;
    room.height = 450.0f;
    PadPlacement upright = pad_layouts_place(layouts, room.width, room.height, 4.0f / 3.0f, hud_squares_gap(&place));
    room.frame = &upright.frame;
    room.layout = pad_layouts_get(layouts, upright.id);
    room.pad_below = upright.below;
    room.picture_height = upright.picture_height;
    row = hud_squares_rect(&place, &room);
    check(upright.below && near(row.x, 80.0f) && near(row.y, upright.picture_height + STATS_HUD_SQUARE_MARGIN),
          "squares: upright, a row of their own under the picture");
    check(upright.frame.y >= row.y + row.height, "squares: the pad starts under them");
}

// The arrow is at the end nearer the edge, and folded only it shows, where it was.
static void test_fold()
{
    HudSquaresPlace place;
    StatsHudRect right = {320.0f, 184.0f, 126.0f, 22.0f};
    StatsHudRect left = {4.0f, 40.0f, 126.0f, 22.0f};
    check(!hud_squares_left(&right, 450.0f) && hud_squares_left(&left, 450.0f), "fold: which edge is nearer");
    check(near(hud_squares_square(&right, 450.0f, 0).x, 320.0f) && near(hud_squares_arrow(&right, 450.0f).x, 424.0f),
          "fold: at the right, the arrow is last");
    check(near(hud_squares_arrow(&left, 450.0f).x, 4.0f) && near(hud_squares_square(&left, 450.0f, 0).x, 30.0f),
          "fold: at the left, first");
    check(near(hud_squares_shown(&place, &right, 450.0f).width, 126.0f), "fold: open, the whole row");
    place.folded = true;
    StatsHudRect shown = hud_squares_shown(&place, &right, 450.0f);
    check(near(shown.x, 424.0f) && near(shown.width, 22.0f), "fold: folded, only the arrow");
}

int main()
{
    PadLayouts* layouts = new PadLayouts{};
    pad_layouts_init(layouts);
    test_squares(layouts);
    test_fold();

    // A phone on its side (422 x 195 retro pixels): over the picture, at the bottom.
    PadPlacement side = pad_layouts_place(layouts, 422.0f, 195.0f, 4.0f / 3.0f, 4.0f);
    const PadLayout* landscape = pad_layouts_get(layouts, PadLayoutId::remote_overlay_landscape);
    check(side.id == PadLayoutId::remote_overlay_landscape && !side.below, "landscape: the overlay");
    check(side.frame.y + landscape->height * side.frame.dp_scale <= 195.0f + 0.01f &&
              side.frame.y + landscape->height * side.frame.dp_scale >= 194.0f,
          "landscape: down at the bottom");

    // Upright with a 4:3 picture (195 x 422): the pad at the bottom, all the room above it the picture's.
    const PadLayout* remote_below = pad_layouts_get(layouts, PadLayoutId::remote_below);
    PadPlacement upright = pad_layouts_place(layouts, 195.0f, 422.0f, 4.0f / 3.0f, 12.0f);
    check(upright.id == PadLayoutId::remote_below && upright.below, "portrait 4:3: below the picture");
    check(upright.picture_height >= 146.0f, "portrait 4:3: at least 195 / (4/3), the picture across the top");
    check(near(upright.picture_height, upright.frame.y - 12.0f), "portrait 4:3: all the room above the pad and the gap");
    check(near(upright.frame.y + remote_below->height * upright.frame.dp_scale, 422.0f), "portrait 4:3: the pad at the bottom");
    check(upright.frame.dp_scale >= PAD_MIN_BELOW_SCALE, "portrait 4:3: big enough");

    // Upright with a picture taller than 2:3 (1:2, a DS's two screens): still
    // under it, the picture fitted into a share of the screen at least.
    PadPlacement tall = pad_layouts_place(layouts, 195.0f, 422.0f, 0.5f, 4.0f);
    check(tall.id == PadLayoutId::remote_below && tall.below, "portrait 1:2: below the picture");
    check(tall.picture_height >= std::floor(422.0f * PAD_BELOW_LEAST_PICTURE), "portrait 1:2: the picture's share");
    check(tall.frame.dp_scale >= PAD_MIN_BELOW_SCALE, "portrait 1:2: big enough");

    // A screen barely taller than wide: no room under the picture, over it.
    PadPlacement square = pad_layouts_place(layouts, 180.0f, 190.0f, 0.5f, 4.0f);
    check(square.id == PadLayoutId::remote_overlay_portrait && !square.below, "nearly square: the overlay");
    check(square.picture_height == 190.0f, "nearly square: the picture keeps the screen");

    // An exactly square one is upright for all of them: the pad, the loose buttons and the squares.
    PadPlacement even = pad_layouts_place(layouts, 200.0f, 200.0f, 4.0f / 3.0f, 4.0f);
    check(even.id == PadLayoutId::remote_overlay_portrait && even.picture_height == 200.0f, "square: the upright overlay");
    PadExtra button;
    button.x[0] = 0.25f;
    button.x[1] = 0.75f;
    PadExtraRect at = pad_extra_rect(&button, 200.0f, 200.0f);
    check(near(at.x + at.width * 0.5f, 50.0f), "square: a loose button's upright place");
    HudSquaresPlace even_place;
    even_place.moved[0] = true;
    even_place.y[0] = 1.0f;
    HudSquaresRoom even_room;
    even_room.width = 200.0f;
    even_room.height = 200.0f;
    even_room.count = 4;
    even_room.frame = &even.frame;
    even_room.layout = pad_layouts_get(layouts, even.id);
    StatsHudRect even_row = hud_squares_rect(&even_place, &even_room);
    check(near(even_row.x, 0.0f) && near(even_row.y, 200.0f - even_row.height), "square: the squares' upright place");
    check(pad_screen_side(201.0f, 200.0f) == 1 && pad_screen_side(200.0f, 201.0f) == 0, "a side for any other shape");

    // A controller's own arrangement, sideways and under the picture; a tall
    // picture keeps the whole RetroPad.
    PadArrangement snes;
    snes.edits = "snes";
    pad_arrangement_set(&snes, "face", "cross");
    pad_arrangement_set(&snes, "buttons", "x:X y:Y a:A b:B");
    SettingsFile none;
    pad_layouts_arrange(layouts, &snes, &none);
    check(pad_layouts_place(layouts, 422.0f, 195.0f, 4.0f / 3.0f, 4.0f).id == PadLayoutId::arranged_overlay_landscape,
          "arranged: sideways");
    PadPlacement below = pad_layouts_place(layouts, 195.0f, 422.0f, 4.0f / 3.0f, 12.0f);
    check(below.id == PadLayoutId::arranged_below && below.below && below.frame.dp_scale == upright.frame.dp_scale,
          "arranged: under the picture, the whole pad's size");
    check(pad_layouts_place(layouts, 195.0f, 422.0f, 0.5f, 4.0f).id == PadLayoutId::arranged_below,
          "arranged: under a tall picture too");
    check(pad_layouts_place(layouts, 180.0f, 190.0f, 0.5f, 4.0f).id == PadLayoutId::remote_overlay_portrait,
          "arranged: the overlay keeps the RetroPad");
    PadArrangement retropad;
    pad_layouts_arrange(layouts, &retropad, &none);
    check(pad_layouts_place(layouts, 422.0f, 195.0f, 4.0f / 3.0f, 4.0f).id == PadLayoutId::remote_overlay_landscape,
          "arranged: the RetroPad again");

    // The default alpha follows the setting unless EDIT LAYOUT set one.
    PadLayout* overlay = pad_layouts_get(layouts, PadLayoutId::remote_overlay_portrait);
    pad_layout_set_default_alpha(overlay, 0.3f);
    check(overlay->alpha == 0.3f && overlay->default_alpha == 0.3f, "alpha: follows the setting");
    overlay->alpha = 0.8f;
    overlay->alpha_set = true;
    pad_layout_set_default_alpha(overlay, 0.4f);
    check(overlay->alpha == 0.8f && overlay->default_alpha == 0.4f, "alpha: EDIT LAYOUT's wins");

    delete layouts;
    return test_result("pad placement OK");
}
