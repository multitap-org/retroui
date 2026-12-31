// hud_view's layout: where the state icons and the notification cards go,
// and that nothing overlaps.

#include <cstdio>
#include <cstring>

#include "hud_view.h"
#include "key_text.h"
#include "pixel_font.h"
#include "touch_fingers.h"
#include "test_check.h"

static HudCard two_line_card(const char* chip, uint64_t since_ms)
{
    HudCard card = {};
    std::snprintf(card.chip, sizeof(card.chip), "%s", chip);
    std::snprintf(card.title, sizeof(card.title), "%s", "SN30 PRO");
    std::snprintf(card.key, sizeof(card.key), "%s", "START");
    card.hold = true;   // "o [START] REMAP": the hold ring before the key
    std::snprintf(card.after, sizeof(card.after), "%s", "REMAP");
    card.since_ms = since_ms;
    return card;
}

static bool overlap(HudRect a, HudRect b)
{
    return a.x < b.x + b.width && b.x < a.x + a.width && a.y < b.y + b.height && b.y < a.y + a.height;
}

int main()
{
    pixel_font_init();
    HudStack* stack = new HudStack{};
    HudArea screen = {};
    screen.right = 640.0f;
    screen.top = 0.0f;
    screen.bottom = 344.0f;   // above the status line's row

    // One card: right-aligned, standing on the bottom.
    HudCard first = two_line_card("PORT 1", 1000);
    check(hud_view_add_card(stack, &first), "add a card");
    HudRect only = hud_view_card_rect(stack, &screen, 0);
    check(only.shown, "one card: shown");
    check(only.x + only.width == 640.0f - HUD_VIEW_MARGIN, "one card: at the right margin");
    check(only.y + only.height == 344.0f, "one card: on the bottom");

    // A newer card goes below, the older one is pushed up; added in either order.
    HudCard newer = two_line_card("PORT 2", 2000);
    hud_view_clear(stack);
    hud_view_add_card(stack, &newer);
    hud_view_add_card(stack, &first);
    HudRect bottom = hud_view_card_rect(stack, &screen, 0);
    HudRect above = hud_view_card_rect(stack, &screen, 1);
    check(bottom.y + bottom.height == 344.0f, "two cards: the newest on the bottom");
    check(above.y + above.height + HUD_VIEW_GAP == bottom.y, "two cards: the older one right above, a gap apart");
    check(!overlap(bottom, above), "two cards: no overlap");

    // A held key's line fits the card; a line too wide for it doesn't.
    check(hud_view_card_fits(&first), "fits: o [START] REMAP");
    HudCard wide = first;
    std::snprintf(wide.before, sizeof(wide.before), "%s", "AAAAAAAAAAAA");
    std::snprintf(wide.after, sizeof(wide.after), "%s", "AAAAAAAAAAAAAAAAAAAAAAA");
    check(!hud_view_card_fits(&wide), "fits: a second line too wide");
    HudCard ring_wide = first;   // [START] 41, the ring 7 (5 and its gap): 23 letters (137) fit only without it
    std::snprintf(ring_wide.after, sizeof(ring_wide.after), "%s", "AAAAAAAAAAAAAAAAAAAAAAA");
    HudCard no_ring = ring_wide;
    no_ring.hold = false;
    check(hud_view_card_fits(&no_ring) && !hud_view_card_fits(&ring_wide), "fits: the ring counts");

    // The width is the link cable card's (Andrés, 2026-12-16): its title line
    // and its second line with the longest keyboard key fit, unclipped.
    HudCard link = {};
    std::snprintf(link.chip, sizeof(link.chip), "%s", "GBA 1");
    std::snprintf(link.title, sizeof(link.title), "%s", "REQUESTING LINK CABLE");
    std::snprintf(link.corner, sizeof(link.corner), "%s", "10");
    std::snprintf(link.key, sizeof(link.key), "%s", "RETURN");
    link.hold = true;
    std::snprintf(link.after, sizeof(link.after), "%s", "ACCEPT");
    check(hud_view_card_fits(&link), "fits: GBA 1 REQUESTING LINK CABLE 10 / o [RETURN] ACCEPT");
    HudCard touch = link;   // a finger's line: the ring, then the words
    touch.key[0] = '\0';
    std::snprintf(touch.before, sizeof(touch.before), "%s", "TAP AND HOLD HERE TO ACCEPT");
    touch.after[0] = '\0';
    check(hud_view_card_fits(&touch), "fits: o TAP AND HOLD HERE TO ACCEPT");

    // A narrow screen: the cards narrow to it, never off its left edge.
    HudArea narrow = screen;
    narrow.right = 150.0f;
    HudRect thin = hud_view_card_rect(stack, &narrow, 0);
    check(thin.shown && thin.x == HUD_VIEW_MARGIN && thin.width < HUD_VIEW_CARD_WIDTH, "narrow screen: the card narrows");

    // Its title wraps and ends in "…" for the width it has, and it grows a line for that.
    {
        HudCard name = first;   // [PORT 1] ..., fits one line at the whole width
        std::snprintf(name.title, sizeof(name.title), "%s", "SN30 PRO GAMEPAD");
        char first_line[sizeof(HudCard::title)] = {};
        char second_line[sizeof(HudCard::title) + 4] = {};
        check(hud_view_card_title_lines(&name, first_line, sizeof(first_line), second_line, sizeof(second_line), thin.width) == 2 &&
                  std::strcmp(first_line, "SN30 PRO") == 0 && std::strcmp(second_line, "GAMEPAD") == 0,
              "narrow screen: the title wraps in time");
        HudCard cut = first;
        std::snprintf(cut.title, sizeof(cut.title), "%s", "NEW: 8BITDO ULTIMATE 2.4G WIRELESS CONTROLLER");
        hud_view_card_title_lines(&cut, first_line, sizeof(first_line), second_line, sizeof(second_line), thin.width);
        size_t length = std::strlen(second_line);
        check(length >= 3 && std::strcmp(second_line + length - 3, "\xE2\x80\xA6") == 0, "narrow screen: too long, it ends in an ellipsis");
        HudCard message = {};   // two lines at the whole width, split before the area is known
        hud_view_card_text(&message, "REWIND IS OFF: TURN IT ON IN SETTINGS > GENERAL");
        hud_view_card_title_lines(&message, first_line, sizeof(first_line), second_line, sizeof(second_line), thin.width);
        check(std::strcmp(first_line, "REWIND IS OFF: TURN") == 0 && std::strcmp(second_line, "IT ON IN SETTINGS >") == 0 &&
                  hud_view_card_height(&message, thin.width) > hud_view_card_height(&message),
              "narrow screen: a message is split again, on three lines");
        HudStack* one = new HudStack{};
        hud_view_add_card(one, &name);
        check(hud_view_card_rect(one, &narrow, 0).height == hud_view_card_height(&name, thin.width) &&
                  hud_view_card_rect(one, &narrow, 0).height > hud_view_card_height(&name),
              "narrow screen: the card is a line taller");
        delete one;
    }

    // A finger (or the mouse) held on a card with a press_id holds it; lifted
    // or slid off, it doesn't; one that went down elsewhere never does.
    {
        HudStack* held = new HudStack{};
        HudCard pressable = first;
        pressable.press_id = 7;
        hud_view_add_card(held, &pressable);
        HudRect on = hud_view_card_rect(held, &screen, 0);
        float scale = 2.0f;   // display pixels per retro pixel
        TouchFingers fingers = {};
        fingers.count = 1;
        TouchFinger* finger = &fingers.fingers[0];
        finger->id = 1;
        finger->x = (on.x + 10.0f) * scale;
        finger->y = (on.y + 5.0f) * scale;
        finger->began = true;
        check(hud_view_finger_hold(held, &screen, &fingers, scale) == 7, "finger: down on the card holds it");
        check(finger->owner != nullptr, "finger: the card's (the pads don't take it)");
        finger->began = false;
        check(hud_view_finger_hold(held, &screen, &fingers, scale) == 7, "finger: still down, still held");
        finger->x = (on.x - 20.0f) * scale;
        check(hud_view_finger_hold(held, &screen, &fingers, scale) == 0, "finger: slid off, let go");
        finger->x = (on.x + 10.0f) * scale;
        finger->lifted = true;
        check(hud_view_finger_hold(held, &screen, &fingers, scale) == 0, "finger: lifted, let go");
        TouchFinger elsewhere = {};
        elsewhere.x = 10.0f;
        elsewhere.y = 10.0f;
        elsewhere.began = true;
        fingers.fingers[0] = elsewhere;
        check(hud_view_finger_hold(held, &screen, &fingers, scale) == 0 && fingers.fingers[0].owner == nullptr,
              "finger: down elsewhere, the card doesn't take it");
        fingers.fingers[0].began = false;
        fingers.fingers[0].x = (on.x + 10.0f) * scale;
        fingers.fingers[0].y = (on.y + 5.0f) * scale;
        check(hud_view_finger_hold(held, &screen, &fingers, scale) == 0, "finger: slid onto the card, no hold");
        HudStack* plain = new HudStack{};
        hud_view_add_card(plain, &first);   // no press_id
        fingers.fingers[0] = TouchFinger{};
        fingers.fingers[0].x = (on.x + 10.0f) * scale;
        fingers.fingers[0].y = (on.y + 5.0f) * scale;
        fingers.fingers[0].began = true;
        check(hud_view_finger_hold(plain, &screen, &fingers, scale) == 0 && fingers.fingers[0].owner == nullptr,
              "finger: a card without an action doesn't take it");
        delete plain;
        delete held;
    }

    // One line only: a shorter card.
    HudCard short_card = {};
    std::snprintf(short_card.title, sizeof(short_card.title), "%s", "REWIND: NOTHING RECORDED YET");
    check(hud_view_card_height(&short_card) < hud_view_card_height(&first), "one line: shorter");

    // A long message wraps at a space onto the second line, each part fitting.
    HudCard wrapped = {};
    hud_view_card_text(&wrapped, "REWIND IS OFF: TURN IT ON IN SETTINGS > GENERAL");
    check(std::strcmp(wrapped.title, "REWIND IS OFF: TURN IT ON IN") == 0, "wrap: the first words on the title line");
    check(std::strcmp(wrapped.before, "SETTINGS > GENERAL") == 0, "wrap: the rest on the second line");
    check(hud_view_card_height(&wrapped) == hud_view_card_height(&first), "wrap: a two-line card");
    HudCard fits = {};
    hud_view_card_text(&fits, "PAUSED");
    check(fits.before[0] == '\0', "wrap: a short message stays on one line");

    // A title too wide for its line wraps (Andrés, 2026-12-16), the same on
    // every card: the chip and the corner stay on the first line, the rest of
    // the title gets a line of its own, the action moves to the last.
    {
        char first_line[sizeof(HudCard::title)] = {};
        char second_line[sizeof(HudCard::title) + 4] = {};
        HudCard one = first;   // [PORT 1] SN30 PRO / o [START] REMAP
        std::snprintf(one.corner, sizeof(one.corner), "%s", "5");
        check(hud_view_card_title_lines(&one, first_line, sizeof(first_line), second_line, sizeof(second_line)) == 1,
              "title wrap: a short title, one line");
        check(std::strcmp(first_line, "SN30 PRO") == 0 && second_line[0] == '\0', "title wrap: kept whole");

        HudCard two = one;
        std::snprintf(two.title, sizeof(two.title), "%s", "NEW: 8BITDO ULTIMATE 2.4G WIRELESS CONTROLLER");
        check(hud_view_card_title_lines(&two, first_line, sizeof(first_line), second_line, sizeof(second_line)) == 2,
              "title wrap: a long name, two lines");
        check(std::strcmp(first_line, "NEW: 8BITDO ULTIMATE") == 0, "title wrap: the words that fit beside chip and corner");
        check(std::strcmp(second_line, "2.4G WIRELESS CONTROLLER") == 0, "title wrap: the rest below, whole");
        check(hud_view_card_fits(&two), "title wrap: two lines fit");
        check(hud_view_card_height(&two) > hud_view_card_height(&one), "title wrap: three lines, taller");
        HudCard info = two;   // no action: the title's two lines only
        info.key[0] = '\0';
        info.after[0] = '\0';
        info.hold = false;
        check(hud_view_card_height(&info) == hud_view_card_height(&one), "title wrap: two lines without an action");

        HudCard three = one;
        std::snprintf(three.title, sizeof(three.title), "%s",
                      "NEW: A CONTROLLER WITH A NAME FAR TOO LONG FOR TWO LINES OF THIS CARD");
        check(hud_view_card_title_lines(&three, first_line, sizeof(first_line), second_line, sizeof(second_line)) == 2,
              "title cut: two lines at most");
        size_t length = std::strlen(second_line);
        check(length >= 3 && std::strcmp(second_line + length - 3, "\xE2\x80\xA6") == 0, "title cut: ends in an ellipsis");
        check(!hud_view_card_fits(&three), "title cut: doesn't fit");
        check(hud_view_card_height(&three) == hud_view_card_height(&two), "title cut: still three lines");

        HudCard word = one;   // no space that fits: cut inside the word
        std::snprintf(word.title, sizeof(word.title), "%s", "ABCDEFGHIJKLMNOPQRSTUVWXYZABCDEFGHIJ");
        check(hud_view_card_title_lines(&word, first_line, sizeof(first_line), second_line, sizeof(second_line)) == 2 &&
                  std::strlen(first_line) + std::strlen(second_line) == std::strlen(word.title),
              "title wrap: one long word breaks");

        // Stacked: a three-line card and a two-line one, apart.
        HudStack* tall = new HudStack{};
        two.since_ms = 1;
        one.since_ms = 2;
        hud_view_add_card(tall, &two);
        hud_view_add_card(tall, &one);
        HudRect tall_rect = hud_view_card_rect(tall, &screen, 0);
        HudRect low_rect = hud_view_card_rect(tall, &screen, 1);
        check(tall_rect.height == hud_view_card_height(&two) && tall_rect.y + tall_rect.height + HUD_VIEW_GAP == low_rect.y,
              "title wrap: stacked right above, a gap apart");
        delete tall;
    }

    // A small area: the oldest cards don't fit and aren't shown; the newest is.
    HudArea small = screen;
    small.top = 344.0f - 40.0f;
    HudRect small_bottom = hud_view_card_rect(stack, &small, 0);
    HudRect small_above = hud_view_card_rect(stack, &small, 1);
    check(small_bottom.shown && !small_above.shown, "small area: the newest shown, the oldest not");

    // The area's right edge moves (QUICK MENU up): the cards follow it.
    HudArea left_half = screen;
    left_half.right = 320.0f;
    HudRect moved = hud_view_card_rect(stack, &left_half, 0);
    check(moved.x + moved.width == 320.0f - HUD_VIEW_MARGIN, "the right edge moved: the cards follow");

    // A full stack refuses more.
    hud_view_clear(stack);
    for (uint32_t i = 0; i < HUD_VIEW_MAX_CARDS; i++)
    {
        HudCard card = two_line_card("PORT", i);
        hud_view_add_card(stack, &card);
    }
    HudCard extra = two_line_card("PORT 9", 99);
    check(!hud_view_add_card(stack, &extra), "full: refused");

    // Icons: from the top left, left to right in the order added, apart.
    hud_view_clear(stack);
    check(hud_view_add_icon(stack, HudIcon::pause, ""), "add an icon");
    hud_view_add_icon(stack, HudIcon::fast_forward, "x4");
    hud_view_add_icon(stack, HudIcon::rec, nullptr);
    HudRect pause = hud_view_icon_rect(stack, &screen, 0);
    HudRect ff = hud_view_icon_rect(stack, &screen, 1);
    HudRect rec = hud_view_icon_rect(stack, &screen, 2);
    check(pause.x == HUD_VIEW_MARGIN && pause.y == HUD_VIEW_MARGIN, "icons: the first at the top left corner");
    check(pause.width == HUD_VIEW_ICON && rec.width == HUD_VIEW_ICON, "icons: square without a label");
    check(ff.width > HUD_VIEW_ICON, "icons: wider with a label");
    check(pause.x + pause.width + HUD_VIEW_GAP == ff.x && ff.x + ff.width + HUD_VIEW_GAP == rec.x,
          "icons: left to right, a gap apart");
    HudArea under_panel = screen;
    under_panel.right = 200.0f;   // a panel up from the right: the icons stay at the left
    check(hud_view_icon_rect(stack, &under_panel, 0).x == HUD_VIEW_MARGIN && hud_view_icon_rect(stack, &under_panel, 0).shown,
          "icons: a panel from the right doesn't move them");

    // The menu bar showing: the icons hang below it.
    HudArea below_bar = screen;
    below_bar.top = 13.0f;
    check(hud_view_icon_rect(stack, &below_bar, 0).y == 13.0f + HUD_VIEW_MARGIN, "icons: below the area's top");

    // Icons and cards never meet on a normal screen.
    HudCard card = two_line_card("PORT 1", 5);
    hud_view_add_card(stack, &card);
    check(!overlap(hud_view_icon_rect(stack, &screen, 0), hud_view_card_rect(stack, &screen, 0)), "icons and cards apart");

    // A label cut to fit stops before a UTF-8 character that doesn't fit
    // whole (half of one would draw as an extra box): 14 letters and an "é"
    // into 15 bytes.
    hud_view_clear(stack);
    hud_view_add_icon(stack, HudIcon::pause, "ABCDEFGHIJKLMN\xC3\xA9");
    check(std::strcmp(stack->icons[0].label, "ABCDEFGHIJKLMN") == 0, "a cut label keeps whole characters");
    hud_view_add_icon(stack, HudIcon::pause, "ABCDE\xC3\xA9");
    check(std::strcmp(stack->icons[1].label, "ABCDE\xC3\xA9") == 0, "a label that fits is kept whole");

    // A key named in the words is a chip: wider than its letters, and the
    // line isn't cut inside it.
    char key[16] = {};
    key_text_mark(key, sizeof(key), "PAGE UP");
    char words[96] = {};
    std::snprintf(words, sizeof(words), "PRESS %s TO PLAY", key);
    KeyTextChip chip = {10.0f, 2.0f, 4.0f, 8.0f, 1.0f};
    check(key_text_width("PRESS", &chip) == 29.0f, "key text: no key, the words' width");
    check(key_text_width(words, &chip) == 36.0f + 41.0f + 8.0f + 47.0f, "key text: a chip as wide as its name and its sides");
    check(key_text_inside(words, 11) && !key_text_inside(words, 5) && !key_text_inside(words, 15), "key text: inside the name");
    // Its lines: cut at a space, at '\n', never inside a key; a word too wide alone keeps its line.
    const char* left = "AAAA BB\nCC";
    char line[96] = {};
    check(key_text_next_line(&left, &chip, 30.0f, line, sizeof(line)) && std::strcmp(line, "AAAA") == 0 &&
              key_text_next_line(&left, &chip, 30.0f, line, sizeof(line)) && std::strcmp(line, "BB") == 0 &&
              key_text_next_line(&left, &chip, 30.0f, line, sizeof(line)) && std::strcmp(line, "CC") == 0 &&
              !key_text_next_line(&left, &chip, 30.0f, line, sizeof(line)),
          "key text: its lines");
    check(key_text_height(words, &chip, 60.0f) == 3.0f * KEY_TEXT_LINE, "key text: PAGE UP stays whole on its line");
    HudCard keyed = {};
    std::snprintf(words, sizeof(words), "AAAAAAAAAAAAAAAAAAAAAA %s TO PLAY", key);
    hud_view_card_text(&keyed, words);
    check(std::strcmp(keyed.title, "AAAAAAAAAAAAAAAAAAAAAA") == 0, "a message isn't cut inside a key's name");

    // A message longer than two lines takes three, whole.
    HudCard longer = {};
    hud_view_card_text(&longer, "PICCOLO HAS THE MOUSE. A SECOND MOUSE JOINS WITH A CLICK. PRESS F1 TO LET GO.");
    check(hud_view_card_height(&longer) > hud_view_card_height(&first) && hud_view_card_fits(&longer), "a long message: three lines, whole");

    // A name on a line of its own (NETPLAY's guest with another game).
    HudCard named = {};
    std::snprintf(named.title, sizeof(named.title), "%s", "WANTS TO JOIN");
    std::snprintf(named.key, sizeof(named.key), "%s", "START");
    float without = hud_view_card_height(&named);
    std::snprintf(named.line, sizeof(named.line), "%s", "POKEMON SAPPHIRE");
    check(hud_view_card_height(&named) > without && hud_view_card_fits(&named), "a line of its own: one line taller, whole");
    std::snprintf(named.line, sizeof(named.line), "%s", "A NAME THAT IS MUCH TOO LONG FOR ONE LINE OF ANY CARD THERE IS");
    check(!hud_view_card_fits(&named), "a line of its own too wide: doesn't fit");

    // A row of steps is the card's second line (VOLUME, ZOOM).
    HudCard level = {};
    std::snprintf(level.title, sizeof(level.title), "%s", "VOLUME");
    check(hud_view_card_height(&level) < hud_view_card_height(&first), "a title alone: one line");
    level.steps = 10;
    level.steps_lit = 8;
    check(hud_view_card_height(&level) == hud_view_card_height(&first), "steps: two lines");

    // A card up for a moment.
    float alpha = 0.0f;
    check(!hud_view_timed_alpha(0, 100, &alpha), "timed: never up");
    check(hud_view_timed_alpha(1000, 1000, &alpha) && alpha == 1.0f, "timed: up at once");
    check(hud_view_timed_alpha(1000, 3500, &alpha) && alpha == 1.0f, "timed: whole until it fades");
    check(hud_view_timed_alpha(1000, 3750, &alpha) && alpha == 0.5f, "timed: fading");
    check(!hud_view_timed_alpha(1000, 4000, &alpha), "timed: gone");
    delete stack;
    return test_result("hud view OK");
}
