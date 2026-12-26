#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace engo
{
constexpr int kBars = 8;
constexpr double kLengthBeats = kBars * 4.0;

struct Note
{
    int pitch = 60;
    double start = 0.0;   // beats (quarter notes)
    double length = 1.0;  // beats
    int velocity = 100;
};

struct Melody
{
    int genre = 0, mood = 0, root = 0; // root: 0 = C ... 11 = B
    int bpm = 140;
    std::uint32_t seed = 0;
    std::string keyName;
    std::vector<Note> notes;
};
}
