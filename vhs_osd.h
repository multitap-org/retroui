#pragma once

// The words of the VHS look (Andrés, 2026-12-18; piccolo-agents
// docs/mockups/vhs-tracking): what a video recorder writes on the picture while
// the signal comes and goes or the tape runs. Always sharp, over the picture
// and its shaders: the picture's own part is frontends-common's
// vhs_effect.h. White with a black shadow, in the
// pixel font under every theme: they are the recorder's, not the UI's.
//
//   ▶ PLAY                        SIGNAL [WEAK]
//                                 PING 1733 MS
//
//   RECONNECTING 54         [      |          ]
//
// The caller gives the words (each app has its own languages).

#include <cstddef>
#include <cstdint>

#include "retro_ui.h"
#include "vhs_effect.h"

struct VhsOsd
{
    // The picture it goes on, in window pixels; the text's size follows it.
    float x      = 0.0f;
    float y      = 0.0f;
    float width  = 0.0f;
    float height = 0.0f;
    float alpha  = 0.0f;   // 0..1; 0 = nothing drawn

    // UTF-8, "" = not there.
    char top_left[64]     = {};
    char top_right[2][64] = {};
    char bottom_left[64]  = {};

    // The tracking bar at the bottom right: this much of the picture's width
    // at most (it leaves room for the text), its marker 0..1. 0 = no bar.
    float bar_width = 0.0f;
    float marker    = 0.5f;
};

constexpr float VHS_OSD_BAR = 0.42f;
constexpr float VHS_OSD_BAR_SHORT = 0.32f;   // beside a longer text (RECONNECTING and its seconds)

// The words, in the app's language (the arrows are added here).
struct VhsOsdWords
{
    const char* play         = "PLAY";
    const char* pause        = "PAUSE";
    const char* rewind       = "REWIND";
    const char* fast_forward = "FAST FORWARD";
    const char* slow_motion  = "SLOW MOTION";
    const char* connecting   = "CONNECTING";
    const char* signal_back  = "SIGNAL BACK";
    const char* reconnecting = "RECONNECTING";
    const char* weak_signal  = "SIGNAL [WEAK]";
    const char* ping         = "PING";
};

// What is really measured, for the modes that say it.
struct VhsOsdFacts
{
    uint32_t ping_ms      = 0;      // RECONNECTING: since the other side's last word, then its real ping
    uint32_t seconds_left = 0;      // RECONNECTING; 0 = not written
    float    seconds      = 0.0f;   // REWIND: gone back; FAST FORWARD: gone ahead
};

// The words and the bar of what plays (the rectangle is the caller's). With
// nothing playing: nothing drawn.
void vhs_osd_fill(VhsOsd* osd, const VhsEffect* effect, const VhsOsdWords* words, const VhsOsdFacts* facts);

// "-0:13", "+12:05", "-1:02:33": a time gone back (negative) or ahead.
void vhs_osd_time(int64_t seconds, bool back, char* text, size_t size);

// Into the current window or layer.
void vhs_osd_draw(const VhsOsd* osd, RetroUiFont* pixel_font);
