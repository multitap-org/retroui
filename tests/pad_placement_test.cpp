// pad_layouts_place: where the touch pad goes around a picture (piccolo's
// on-screen pad and piccoletto's REMOTE PLAY share it).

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
    room.row_width = 100.0f;   // four squares

    room.width = 450.0f;
    room.height = 210.0f;
    PadPlacement side = pad_layouts_place(layouts, room.width, room.height, 4.0f / 3.0f, hud_squares_gap(&place));
    room.frame = &side.frame;
    room.layout = pad_layouts_get(layouts, side.id);
    StatsHudRect row = hud_squares_rect(&place, &room);
    check(near(row.x, 346.0f) && near(row.y, 184.0f), "squares: sideways, the bottom right");

    hud_squares_move(&place, &row, -146.0f, -84.0f, room.width, room.height);
    row = hud_squares_rect(&place, &room);
    check(place.moved[1] && !place.moved[0] && near(row.x, 200.0f) && near(row.y, 100.0f), "squares: moved, only sideways");
    SettingsFile file;
    place.rounding = 0.5f;
    hud_squares_save(&place, &file);
    HudSquaresPlace loaded;
    hud_squares_load(&loaded, &file);
    row = hud_squares_rect(&loaded, &room);
    check(loaded.moved[1] && !loaded.moved[0] && near(row.x, 200.0f) && near(row.y, 100.0f), "squares: kept in the layouts' file");
    check(near(loaded.rounding, 0.5f), "squares: their corners too");
    hud_squares_reset(&place, room.width, room.height);
    check(!place.moved[1], "squares: RESET");

    room.width = 210.0f;
    room.height = 450.0f;
    PadPlacement upright = pad_layouts_place(layouts, room.width, room.height, 4.0f / 3.0f, hud_squares_gap(&place));
    room.frame = &upright.frame;
    room.layout = pad_layouts_get(layouts, upright.id);
    room.pad_below = upright.below;
    room.picture_height = upright.picture_height;
    row = hud_squares_rect(&place, &room);
    check(upright.below && near(row.x, 106.0f) && near(row.y, upright.picture_height + STATS_HUD_SQUARE_MARGIN),
          "squares: upright, a row of their own under the picture");
    check(upright.frame.y >= row.y + row.height, "squares: the pad starts under them");
}

int main()
{
    PadLayouts* layouts = new PadLayouts{};
    pad_layouts_init(layouts);
    test_squares(layouts);

    // A phone on its side (422 x 195 retro pixels): over the picture, at the bottom.
    PadPlacement side = pad_layouts_place(layouts, 422.0f, 195.0f, 4.0f / 3.0f, 4.0f);
    const PadLayout* landscape = pad_layouts_get(layouts, PadLayoutId::remote_overlay_landscape);
    check(side.id == PadLayoutId::remote_overlay_landscape && !side.below, "landscape: the overlay");
    check(side.frame.y + landscape->height * side.frame.dp_scale <= 195.0f + 0.01f &&
              side.frame.y + landscape->height * side.frame.dp_scale >= 194.0f,
          "landscape: down at the bottom");

    // Upright with a 4:3 picture (195 x 422): the pad fits under it.
    PadPlacement upright = pad_layouts_place(layouts, 195.0f, 422.0f, 4.0f / 3.0f, 12.0f);
    check(upright.id == PadLayoutId::remote_below && upright.below, "portrait 4:3: below the picture");
    check(upright.picture_height == 146.0f, "portrait 4:3: the picture keeps 195 / (4/3), whole pixels");
    check(upright.frame.y >= upright.picture_height + 12.0f, "portrait 4:3: under the picture and the gap");
    check(upright.frame.dp_scale >= PAD_MIN_BELOW_SCALE, "portrait 4:3: big enough");

    // Upright with a picture taller than 2:3 (1:2): too little room, over the picture.
    PadPlacement tall = pad_layouts_place(layouts, 195.0f, 422.0f, 0.5f, 4.0f);
    check(tall.id == PadLayoutId::remote_overlay_portrait && !tall.below, "portrait 1:2: the overlay");
    check(tall.picture_height == 422.0f, "portrait 1:2: the picture keeps the screen");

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
    check(pad_layouts_place(layouts, 195.0f, 422.0f, 0.5f, 4.0f).id == PadLayoutId::remote_overlay_portrait,
          "arranged: a tall picture keeps the RetroPad");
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
