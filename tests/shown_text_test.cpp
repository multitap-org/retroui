// retro_ui_shown_text: "##" in a shown name must not reach ImGui as an id marker.

#include <cstdio>
#include <cstring>

#include "retro_ui_controls.h"

static int g_failures = 0;

static void check_text(const char* text, size_t out_size, const char* expected)
{
    char out[64];
    std::memset(out, 'x', sizeof(out));
    retro_ui_shown_text(text, out, out_size);
    if (std::strcmp(out, expected) != 0)
    {
        std::printf("FAILED: \"%s\" (room %zu) gave \"%s\", expected \"%s\"\n", text, out_size, out, expected);
        g_failures++;
    }
    if (std::strstr(out, "##") != nullptr)
    {
        std::printf("FAILED: \"%s\" still has \"##\" in \"%s\"\n", text, out);
        g_failures++;
    }
}

int main()
{
    check_text("Pad 1", sizeof(char[64]), "Pad 1");
    check_text("", sizeof(char[64]), "");
    check_text("a#b", sizeof(char[64]), "a#b");
    check_text("report.pdf##.exe", sizeof(char[64]), "report.pdf# #.exe");
    check_text("###item", sizeof(char[64]), "# # #item");
    check_text("a####b", sizeof(char[64]), "a# # # #b");
    check_text("##", sizeof(char[64]), "# #");
    // Cut to the room, never past it, never ending between the space and its '#'.
    check_text("ab##cd", 6, "ab# #");
    check_text("ab##cd", 5, "ab# ");
    check_text("abcdef", 4, "abc");
    char tiny[1] = {'x'};
    retro_ui_shown_text("abc", tiny, 1);
    if (tiny[0] != '\0')
    {
        std::printf("FAILED: room 1 left \"%c\"\n", tiny[0]);
        g_failures++;
    }
    retro_ui_shown_text("abc", tiny, 0);   // no room at all: nothing written, no crash

    if (g_failures == 0)
    {
        std::printf("shown text: all checks passed\n");
        return 0;
    }
    return 1;
}
