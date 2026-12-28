// touch_card's layout: as wide as its text between the minimum and the
// screen, as tall as its lines plus the button's room; a title too wide in
// big text in normal text (broken if it must), more lines on a tall screen,
// and text cut with "...".

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "key_text.h"
#include "touch_ui.h"

static int g_failures = 0;

static void check(float got, float expected, const char* what)
{
    if (std::fabs(got - expected) > 0.001f)
    {
        std::printf("FAILED: %s: %.1f, expected %.1f\n", what, static_cast<double>(got), static_cast<double>(expected));
        g_failures++;
    }
}

static void check_true(bool condition, const char* what)
{
    if (!condition)
    {
        std::printf("FAILED: %s\n", what);
        g_failures++;
    }
}

// A fake font: 6 retro pixels a byte in normal text, 12 in big.
static float measure(const void* user, const char* text, TouchText size)
{
    (void)user;
    float per_byte = size == TouchText::big ? 12.0f : 6.0f;
    return per_byte * static_cast<float>(std::strlen(text));
}

static bool ends_with_dots(const char* line)
{
    size_t length = std::strlen(line);
    return length >= 3 && std::strcmp(line + length - 3, "...") == 0;
}

// Every line of the layout fits the widest a line may be.
static bool lines_fit(const TouchCardLayout* layout, float screen_width)
{
    float widest = touch_card_text_width_max(screen_width);
    bool fit = true;
    for (int32_t i = 0; i < layout->title_line_count; i++)
    {
        fit = fit && measure(nullptr, layout->title_lines[i], layout->title_size) <= widest;
    }
    for (int32_t i = 0; i < layout->line_count; i++)
    {
        fit = fit && measure(nullptr, layout->lines[i], TouchText::normal) <= widest;
    }
    return fit;
}

static void test_layout()
{
    const float normal = 8.0f;   // line height 11 with the gap
    TouchCardLayout layout;

    // A short title stays big; the layout as before.
    TouchCard short_card;
    short_card.title = "JOINING";
    short_card.text = "Waiting for the host";
    touch_card_layout(&short_card, 195.0f, 400.0f, normal, measure, nullptr, &layout);
    check_true(layout.title_size == TouchText::big && layout.title_line_count == 1, "a short title is big");
    check(layout.text_top, 28.0f, "a big title: the text where it was");
    check(layout.height, touch_card_height(layout.line_count, 11.0f, false), "the height as touch_card_height");

    // Upright phone: big doesn't fit, normal doesn't either: broken in two.
    TouchCard long_title;
    long_title.title = "SETTINGS COULD NOT BE READ";
    long_title.text = "The file is there but can't be read.";
    long_title.button = "OK";
    touch_card_layout(&long_title, 195.0f, 400.0f, normal, measure, nullptr, &layout);
    check_true(layout.title_size == TouchText::normal, "a long title on a narrow screen: normal text");
    check_true(layout.title_line_count == 2 && std::strcmp(layout.title_lines[1], "READ") == 0,
               "and broken at a space into two lines");
    check_true(!layout.cut, "nothing cut");
    check_true(lines_fit(&layout, 195.0f) && layout.width <= 195.0f - 2.0f * TOUCH_CARD_SCREEN_MARGIN,
               "every line inside the card, the card inside the screen");
    check(layout.text_top, 8.0f + 2.0f * 11.0f + 6.0f, "the text under the title's two lines");
    // The same title on a wide screen: big.
    touch_card_layout(&long_title, 400.0f, 400.0f, normal, measure, nullptr, &layout);
    check_true(layout.title_size == TouchText::big && layout.title_line_count == 1, "a wide screen: big");

    // A long text on a short screen: four lines, the last ends with "...".
    std::string words;
    for (int i = 0; i < 40; i++)
    {
        words += "word ";
    }
    TouchCard long_text;
    long_text.title = "OOPS";
    long_text.text = words.c_str();
    touch_card_layout(&long_text, 195.0f, 120.0f, normal, measure, nullptr, &layout);
    check_true(layout.line_count == TOUCH_CARD_MAX_LINES && layout.cut, "a short screen: the text cut at four lines");
    check_true(ends_with_dots(layout.lines[TOUCH_CARD_MAX_LINES - 1]), "the cut line ends with ...");
    check_true(lines_fit(&layout, 195.0f), "and still fits");
    // A tall screen: more lines, all of it.
    touch_card_layout(&long_text, 195.0f, 400.0f, normal, measure, nullptr, &layout);
    check_true(layout.line_count > TOUCH_CARD_MAX_LINES && !layout.cut, "a tall screen: more lines, nothing cut");
    check_true(!ends_with_dots(layout.lines[layout.line_count - 1]), "no ... when it all fits");
    check_true(layout.height <= 400.0f - 2.0f * TOUCH_CARD_SCREEN_MARGIN, "and the card fits the screen");

    // Words longer than a line: the cut one loses characters for the dots.
    std::string long_words;
    for (int i = 0; i < 6; i++)
    {
        long_words += std::string(30, 'A') + " ";
    }
    TouchCard long_word;
    long_word.title = "X";
    long_word.text = long_words.c_str();
    touch_card_layout(&long_word, 195.0f, 120.0f, normal, measure, nullptr, &layout);
    const char* last = layout.lines[TOUCH_CARD_MAX_LINES - 1];
    check_true(layout.cut && ends_with_dots(last) && measure(nullptr, last, TouchText::normal) <= 147.0f &&
                   std::strlen(last) == 24,
               "one long word cut: as many characters as fit with the dots");

    // A key's name stays whole: never cut at the space inside it (24 bytes a line here).
    char key[24] = {};
    char press[64] = {};
    key_text_mark(key, sizeof(key), "PAGE UP");
    std::snprintf(press, sizeof(press), "PRESS THE BUTTON %s", key);
    TouchCard keyed;
    keyed.title = "X";
    keyed.text = press;
    touch_card_layout(&keyed, 195.0f, 400.0f, normal, measure, nullptr, &layout);
    check_true(layout.line_count == 2 && std::strcmp(layout.lines[1], key) == 0, "a key's name goes whole to the next line");
}

int main()
{
    test_layout();
    // A phone upright: 195 retro pixels across.
    check(touch_card_width(195.0f, 40.0f), 163.0f, "short text on a narrow screen: the screen less its margins");
    check(touch_card_width(400.0f, 40.0f), TOUCH_CARD_MIN_WIDTH, "short text: the minimum width");
    check(touch_card_width(400.0f, 250.0f), 266.0f, "longer text: the text plus its padding");
    check(touch_card_width(400.0f, 900.0f), 368.0f, "text wider than the screen: the screen less its margins");
    check(touch_card_text_width_max(400.0f), 352.0f, "the widest line fits inside the widest card");
    check(touch_card_width(400.0f, touch_card_text_width_max(400.0f)), 368.0f, "the widest line in the widest card");
    check(touch_card_height(1, 11.0f, false), 45.0f, "one line, no button");
    check(touch_card_height(2, 11.0f, true), 82.0f, "two lines and a button");
    if (g_failures != 0)
    {
        return 1;
    }
    std::printf("touch card: all checks passed\n");
    return 0;
}
