#pragma once
#include <array>
#include <vector>

namespace engo
{
// Rhythm cells are one bar of 16th steps: 'x' = note onset, '-' = hold, '.' = rest.
struct Genre
{
    const char* name;
    int bpm;
    std::vector<const char*> cells;
    double leapChance;  // probability of a skip instead of a step
    double gate;        // fraction of each note that sounds
    int centre;         // preferred MIDI register
    double repeatPitch; // probability of restating the previous pitch
    double rollChance;  // probability of splitting a note into a roll
};

struct Mood
{
    const char* name;
    std::vector<int> scale;                       // semitones above the root
    std::vector<std::array<int, 4>> progressions; // chord roots as scale degrees
    int octaveShift;                              // semitones
    double gateScale;
    int velocity;
    double colourChance;                          // chance of a 7th/9th on strong beats
};

// To add a genre or mood, append one entry here. The UI picks it up automatically.
inline const std::vector<Genre>& genres()
{
    static const std::vector<Genre> g {
        { "Trap", 140, { "x--.x--.x---x-x-", "x---..x-x---....", "x-.x-.x-x---x-..", "x-------x--.x--." }, .25, .90, 72, .20, .04 },
        { "Drill", 142, { "x--x--x-x--x--x-", "x--x--x...x-x---", "x-----x--x--x-..", "..x--x--x--x--x-" }, .30, .92, 70, .18, .03 },
        { "R&B", 92, { "x---.x-x-----x--", "..x-x-x---x-----", "x-----x-x--x----", "x--x----..x-x-x-" }, .20, .98, 67, .10, .00 },
        { "Detroit", 100, { "x.x..x.xx.x..x..", "x..x..x.x.x.x...", "xx..x.x..xx...x.", "x.x.x..x..x.x.x." }, .35, .60, 64, .35, .02 },
        { "Afro Trap", 108, { "x..x..x...x.x...", "x..x..x.x..x..x.", "..x..x..x..xx...", "x.x..x..x.x..x.." }, .22, .72, 70, .25, .00 },
        { "Boom Bap", 90, { "x---x-x-...x-x--", "x-.x..x-x---x...", "..x-x-..x-x-x---", "x-----x.x.x-----" }, .28, .85, 65, .22, .00 },
        { "PluggnB", 150, { "x-x-x---x-x-----", "x--x--x-x-x-x---", "..x-x-x-x---x-x-", "x-x---x-x-x---.." }, .30, .95, 76, .15, .06 },
        { "Rage", 150, { "x.x.x.x.x.x.x.x.", "x-x-x-xxx-x-x-x-", "x..x..x.x..x..x.", "x-x-..x-x-x-..x-" }, .40, .65, 74, .45, .08 },
        { "Jersey Club", 138, { "x...x...x..x..x.", "x..x..x.x..x..x.", "x.x.x...x..x..x.", "x...x..x..x.x.x." }, .28, .55, 72, .35, .00 },
        { "Cloud Rap", 130, { "x-------x---x---", "x-----x-----x---", "..x-----x-------", "x---x---x-------" }, .22, 1.0, 76, .12, .00 }
    };
    return g;
}

inline const std::vector<Mood>& moods()
{
    static const std::vector<Mood> m {
        { "Emotional",   { 0, 2, 3, 5, 7, 8, 10 }, { { 0, 5, 2, 6 }, { 0, 3, 5, 4 } },  0, 1.05,  92, .20 },
        { "Aggressive",  { 0, 1, 3, 5, 7, 8, 10 }, { { 0, 0, 1, 0 }, { 0, 1, 0, 6 } }, -5,  .75, 115, .05 },
        { "Dark",        { 0, 2, 3, 5, 7, 8, 11 }, { { 0, 0, 5, 4 }, { 0, 3, 0, 4 } }, -5,  .95, 100, .10 },
        { "Melancholic", { 0, 2, 3, 5, 7, 8, 10 }, { { 0, 6, 5, 4 }, { 3, 0, 5, 6 } },  0, 1.10,  84, .25 },
        { "Happy",       { 0, 2, 4, 5, 7, 9, 11 }, { { 0, 4, 5, 3 }, { 0, 3, 4, 3 } },  2,  .80, 105, .10 },
        { "Dreamy",      { 0, 2, 4, 6, 7, 9, 11 }, { { 0, 1, 0, 1 }, { 0, 4, 1, 0 } },  5, 1.15,  78, .40 },
        { "Romantic",    { 0, 2, 4, 5, 7, 9, 11 }, { { 1, 4, 0, 5 }, { 3, 2, 1, 0 } },  0, 1.10,  88, .35 },
        { "Mysterious",  { 0, 1, 4, 5, 7, 8, 10 }, { { 0, 1, 0, 6 }, { 0, 3, 1, 0 } }, -2,  .95,  90, .15 }
    };
    return m;
}
}
