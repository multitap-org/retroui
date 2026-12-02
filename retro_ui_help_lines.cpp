// The help bar's text in two lines. No ImGui (tests/help_lines_test.cpp). The
// bar itself is retro_ui_help_bar.cpp.

#include "retro_ui_help_lines.h"

#include <cstdio>
#include <cstring>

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

void retro_ui_help_lines(const char* text, uint32_t columns, char* first, char* second, size_t size)
{
    first[0] = '\0';
    second[0] = '\0';
    if (columns == 0)
    {
        return;
    }
    size_t end = line_end(text, columns);
    copy_bytes(first, size, text, end);
    const char* rest = text + end;
    while (*rest == ' ')
    {
        rest++;
    }
    size_t all = std::strlen(rest);
    if (bytes_of(rest, columns) == all)
    {
        copy_bytes(second, size, rest, all);
        return;
    }
    // Too long: cut at a word, with "…" in the last place.
    size_t cut = columns > 1 ? line_end(rest, columns - 1) : 0;
    while (cut > 0 && rest[cut - 1] == ' ')
    {
        cut--;
    }
    std::snprintf(second, size, "%.*s\xE2\x80\xA6", static_cast<int>(cut), rest);
}
