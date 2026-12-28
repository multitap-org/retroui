#include "key_text.h"

#include <cstdio>
#include <cstring>

#include "pixel_font.h"
#include "pixel_font_imgui.h"   // the hold ring's bytes
#include "retro_ui.h"

constexpr char MARK_OPEN = '\x02';   // (control characters: no text or key name has them)
constexpr char MARK_CLOSE = '\x03';
constexpr size_t PART_MAX = 192;     // words or a name; longer than any line drawn

void key_text_mark(char* out, size_t out_size, const char* key)
{
    std::snprintf(out, out_size, "%c%s%c", MARK_OPEN, key, MARK_CLOSE);
}

bool key_text_marked(const char* text)
{
    return std::strchr(text, MARK_OPEN) != nullptr;
}

bool key_text_inside(const char* text, size_t index)
{
    bool inside = false;
    for (size_t i = 0; i < index && text[i] != '\0'; i++)
    {
        inside = text[i] == MARK_OPEN || (inside && text[i] != MARK_CLOSE);
    }
    return inside;
}

enum class Part
{
    words,
    key,    // a key's name
    ring,   // the hold ring
};

// The next part of the line in `part`. False at the end.
static bool next_part(const char** cursor, char* part, Part* kind)
{
    const char* from = *cursor;
    while (*from == MARK_CLOSE)
    {
        from++;
    }
    if (*from == '\0')
    {
        return false;
    }
    size_t length = pixel_font_imgui_ring_bytes(from);
    *kind = length > 0 ? Part::ring : (*from == MARK_OPEN ? Part::key : Part::words);
    from += *kind == Part::key ? 1 : 0;
    if (*kind != Part::ring)
    {
        while (from[length] != '\0' && from[length] != MARK_OPEN && from[length] != MARK_CLOSE &&
               pixel_font_imgui_ring_bytes(from + length) == 0)
        {
            length++;
        }
    }
    std::snprintf(part, PART_MAX, "%.*s", static_cast<int>(length), from);
    *cursor = from + length;
    return true;
}

// The space words take before what follows (with the last letter's gap).
static float advance(const char* words)
{
    int32_t width = 0;
    int32_t height = 0;
    pixel_font_measure(words, 1, &width, &height);
    return width > 0 ? static_cast<float>(width) + 1.0f : 0.0f;
}

static float chip_width(const char* name, const KeyTextChip* chip)
{
    return advance(name) - 1.0f + chip->sides;
}

float key_text_width(const char* text, const KeyTextChip* chip)
{
    char part[PART_MAX];
    Part kind = Part::words;
    float width = 0.0f;
    float gap = 0.0f;   // after the last letter: not part of the line's width
    while (next_part(&text, part, &kind))
    {
        width += kind == Part::key ? chip_width(part, chip) : advance(part);
        gap = kind == Part::key || part[0] == '\0' ? 0.0f : 1.0f;
    }
    return width - gap;
}

void key_text_draw(const char* text, const KeyTextChip* chip, float x, float y, float block, uint32_t color, float fade)
{
    const RetroUiPalette* palette = retro_ui_palette();
    char part[PART_MAX];
    Part kind = Part::words;
    while (next_part(&text, part, &kind))
    {
        if (kind != Part::key)
        {
            uint32_t words = kind == Part::ring ? palette->check : color;
            retro_ui_layer_text(x, y, part, retro_ui_color_with_alpha(words, fade));
            x += advance(part) * block;
            continue;
        }
        float width = chip_width(part, chip) * block;
        retro_ui_layer_lipped_face(x, y - block, width, chip->height * block, chip->lip * block,
                                   retro_ui_color_with_alpha(palette->button_face, fade),
                                   retro_ui_color_with_alpha(retro_ui_color_darker(palette->button_face), fade));
        retro_ui_layer_text(x + chip->left * block, y - chip->label_up * block, part,
                            retro_ui_color_with_alpha(palette->button_text, fade));
        x += width;
    }
}

// --- Several lines -----------------------------------------------------------

bool key_text_next_line(const char** text, const KeyTextChip* chip, float width, char* line, size_t line_size)
{
    const char* from = *text;
    if (*from == '\0')
    {
        return false;
    }
    size_t taken = 0;   // the longest that fits so far, ended at a space
    size_t end = 0;
    for (;; end++)
    {
        bool stop = from[end] == '\0' || from[end] == '\n';
        if (!stop && (from[end] != ' ' || key_text_inside(from, end)))
        {
            continue;
        }
        std::snprintf(line, line_size, "%.*s", static_cast<int>(end), from);
        if (taken > 0 && key_text_width(line, chip) > width)
        {
            break;
        }
        taken = end;
        if (stop)
        {
            break;
        }
    }
    std::snprintf(line, line_size, "%.*s", static_cast<int>(taken), from);
    from += taken;
    *text = *from == '\0' ? from : from + 1;   // (past the space or the '\n')
    return true;
}

float key_text_height(const char* text, const KeyTextChip* chip, float width)
{
    char line[PART_MAX];
    float height = 0.0f;
    while (key_text_next_line(&text, chip, width, line, sizeof(line)))
    {
        height += KEY_TEXT_LINE;
    }
    return height;
}

void key_text_draw_lines(const char* text, const KeyTextChip* chip, float x, float y, float width, float block, uint32_t color)
{
    char line[PART_MAX];
    while (key_text_next_line(&text, chip, width, line, sizeof(line)))
    {
        key_text_draw(line, chip, x, y, block, color, 1.0f);
        y += KEY_TEXT_LINE * block;
    }
}
