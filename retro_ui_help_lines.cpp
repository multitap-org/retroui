// The help bar's text in lines. No ImGui (tests/help_lines_test.cpp). The
// bar itself is retro_ui_help_bar.cpp.

#include "retro_ui_help_lines.h"

#include <cstdio>
#include <cstring>

constexpr uint32_t LONGEST_HELP = 130;   // letters, its name and what wrapping loses included
constexpr uint32_t LINES_LEAST = 2;

uint32_t retro_ui_help_line_count(uint32_t columns)
{
    if (columns == 0)
    {
        return LINES_LEAST;
    }
    uint32_t lines = (LONGEST_HELP + columns - 1) / columns;
    lines = lines < LINES_LEAST ? LINES_LEAST : lines;
    return lines < RETRO_UI_HELP_LINES_MAX ? lines : RETRO_UI_HELP_LINES_MAX;
}

static bool starts_character(char byte)
{
    return (static_cast<unsigned char>(byte) & 0xC0u) != 0x80u;   // not the rest of a UTF-8 character
}

// The bytes of the first `columns` characters of `text`.
static size_t bytes_of(const char* text, uint32_t columns)
{
    size_t at = 0;
    uint32_t count = 0;
    while (text[at] != '\0')
    {
        if (starts_character(text[at]))
        {
            if (count == columns)
            {
                break;
            }
            count++;
        }
        at++;
    }
    return at;
}

// Where the line ends (bytes): everything that fits, up to the last space
// before a word that doesn't; a word longer than a line is broken.
static size_t line_end(const char* text, uint32_t columns)
{
    size_t fits = bytes_of(text, columns);
    if (text[fits] == '\0' || text[fits] == ' ')
    {
        return fits;
    }
    for (size_t i = fits; i > 0; i--)
    {
        if (text[i - 1] == ' ')
        {
            return i - 1;
        }
    }
    return fits;
}

static void copy_bytes(char* out, size_t out_size, const char* text, size_t length)
{
    std::snprintf(out, out_size, "%.*s", static_cast<int>(length), text);
}

uint32_t retro_ui_help_lines(const char* text, uint32_t columns, uint32_t max_lines,
                             char lines[RETRO_UI_HELP_LINES_MAX][RETRO_UI_HELP_LINE_BYTES])
{
    for (uint32_t i = 0; i < RETRO_UI_HELP_LINES_MAX; i++)
    {
        lines[i][0] = '\0';
    }
    uint32_t most = max_lines < RETRO_UI_HELP_LINES_MAX ? max_lines : RETRO_UI_HELP_LINES_MAX;
    if (columns == 0)
    {
        return 0;
    }
    uint32_t count = 0;
    const char* rest = text;
    while (count < most && *rest != '\0')
    {
        bool last = count + 1 == most;
        size_t all = std::strlen(rest);
        if (bytes_of(rest, columns) == all)
        {
            copy_bytes(lines[count], RETRO_UI_HELP_LINE_BYTES, rest, all);
            return count + 1;
        }
        if (last)
        {
            // Too long: cut at a word, with "…" in the last place.
            size_t cut = columns > 1 ? line_end(rest, columns - 1) : 0;
            while (cut > 0 && rest[cut - 1] == ' ')
            {
                cut--;
            }
            std::snprintf(lines[count], RETRO_UI_HELP_LINE_BYTES, "%.*s\xE2\x80\xA6", static_cast<int>(cut), rest);
            return count + 1;
        }
        size_t end = line_end(rest, columns);
        copy_bytes(lines[count], RETRO_UI_HELP_LINE_BYTES, rest, end);
        count++;
        rest += end;
        while (*rest == ' ')
        {
            rest++;
        }
    }
    return count;
}
