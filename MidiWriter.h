#pragma once
#include "Melody.h"
#include <algorithm>
#include <cmath>

namespace engo
{
// Builds a Standard MIDI File (format 0, 960 ticks per quarter note).
inline std::vector<std::uint8_t> toMidiFile(const Melody& m)
{
    constexpr int ppq = 960;
    struct Event { long tick; std::uint8_t status, d1, d2; };
    std::vector<Event> events;

    for (const auto& n : m.notes)
    {
        const long on = std::lround(n.start * ppq);
        const long off = std::max(on + 1, std::lround((n.start + n.length) * ppq));
        events.push_back({ on, 0x90, (std::uint8_t) n.pitch, (std::uint8_t) n.velocity });
        events.push_back({ off, 0x80, (std::uint8_t) n.pitch, 0 });
    }
    // Note-offs sort before note-ons on the same tick.
    std::stable_sort(events.begin(), events.end(), [] (const Event& a, const Event& b)
                     { return a.tick != b.tick ? a.tick < b.tick : a.status < b.status; });

    std::vector<std::uint8_t> track;
    auto delta = [&track] (long value)
    {
        std::uint8_t bytes[5];
        int count = 0;
        do { bytes[count++] = (std::uint8_t) (value & 0x7f); value >>= 7; } while (value > 0);
        while (count-- > 0) track.push_back((std::uint8_t) (bytes[count] | (count > 0 ? 0x80 : 0)));
    };

    const long tempo = 60000000L / std::max(20, m.bpm);
    track = { 0, 0xff, 0x51, 3, (std::uint8_t) (tempo >> 16), (std::uint8_t) (tempo >> 8), (std::uint8_t) tempo,
              0, 0xff, 0x58, 4, 4, 2, 24, 8 };
    long now = 0;
    for (const auto& e : events)
    {
        delta(e.tick - now);
        now = e.tick;
        track.insert(track.end(), { e.status, e.d1, e.d2 });
    }
    delta(std::max(0L, std::lround(kLengthBeats * ppq) - now));
    track.insert(track.end(), { 0xff, 0x2f, 0 });

    std::vector<std::uint8_t> file { 'M','T','h','d', 0,0,0,6, 0,0, 0,1, ppq >> 8, ppq & 0xff, 'M','T','r','k' };
    for (int shift = 24; shift >= 0; shift -= 8)
        file.push_back((std::uint8_t) (track.size() >> shift));
    file.insert(file.end(), track.begin(), track.end());
    return file;
}
}
