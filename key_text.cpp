#include "key_text.h"

#include <cstdio>
#include <cstring>

#include "pixel_font.h"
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

// The next part of the line in `part`: words, or a key's name (`*key`).
// False at the end.
static bool next_part(const char** cursor, char* part, bool* key)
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
    *key = *from == MARK_OPEN;
    from += *key ? 1 : 0;
    size_t length = 0;
    while (from[length] != '\0' && from[length] != MARK_OPEN && from[length] != MARK_CLOSE)
    {
        length++;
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
    bool key = false;
    float width = 0.0f;
    float gap = 0.0f;   // after the last letter: not part of the line's width
    while (next_part(&text, part, &key))
    {
        width += key ? chip_width(part, chip) : advance(part);
        gap = key || part[0] == '\0' ? 0.0f : 1.0f;
    }
    return width - gap;
}

void key_text_draw(const char* text, const KeyTextChip* chip, float x, float y, float block, uint32_t color, float fade)
{
    const RetroUiPalette* palette = retro_ui_palette();
    char part[PART_MAX];
    bool key = false;
    while (next_part(&text, part, &key))
    {
        if (!key)
        {
            retro_ui_layer_text(x, y, part, retro_ui_color_with_alpha(color, fade));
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
