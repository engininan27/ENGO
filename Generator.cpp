#include "Generator.h"
#include "Styles.h"
#include <algorithm>
#include <cmath>
#include <random>

namespace engo
{
namespace
{
struct Slot { int step, length; };

struct Rng
{
    std::mt19937 engine;
    int below(int n) { return (int) (engine() % (std::uint32_t) n); }
    bool chance(double p) { return engine() / 4294967296.0 < p; }
};

std::vector<Slot> parse(const char* cell)
{
    std::vector<Slot> out;
    for (int i = 0; i < 16; ++i)
    {
        if (cell[i] == 'x') out.push_back({ i, 1 });
        else if (cell[i] == '-' && ! out.empty()) ++out.back().length;
    }
    return out;
}

// A "degree" counts scale steps from the root; 7 degrees = one octave.
int degreeToPitch(const Mood& mood, int base, int degree)
{
    const int octave = (int) std::floor(degree / 7.0);
    return base + 12 * octave + mood.scale[(size_t) (degree - 7 * octave)];
}

int nearestChordTone(int degree, int chord, bool colour)
{
    for (int distance = 0; distance < 7; ++distance)
        for (int candidate : { degree - distance, degree + distance })
        {
            const int interval = (((candidate - chord) % 7) + 7) % 7;
            if (interval == 0 || interval == 2 || interval == 4 || (colour && (interval == 6 || interval == 1)))
                return candidate;
        }
    return degree;
}
}

Melody generate(int genreIndex, int moodIndex, std::uint32_t seed)
{
    genreIndex = std::clamp(genreIndex, 0, (int) genres().size() - 1);
    moodIndex = std::clamp(moodIndex, 0, (int) moods().size() - 1);
    const Genre& genre = genres()[(size_t) genreIndex];
    const Mood& mood = moods()[(size_t) moodIndex];
    Rng rng { std::mt19937 (seed) };

    Melody m;
    m.genre = genreIndex;
    m.mood = moodIndex;
    m.seed = seed;
    m.bpm = genre.bpm;
    m.root = rng.below(12);

    static const char* keys[] = { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };
    static const char* scales[] = { "minor", "Phrygian", "harmonic minor", "minor",
                                    "major", "Lydian", "major", "Phrygian dominant" };
    m.keyName = std::string (keys[m.root]) + " " + scales[moodIndex % 8];

    // Put the tonic within half an octave of the preferred register.
    const int target = genre.centre + mood.octaveShift;
    int base = 60 + m.root;
    while (base > target + 5) base -= 12;
    while (base < target - 6) base += 12;

    const auto& progression = mood.progressions[(size_t) rng.below((int) mood.progressions.size())];

    // Two different rhythm cells: A carries the motif, B is the contrast.
    const int cellCount = (int) genre.cells.size();
    const int a = rng.below(cellCount);
    const int b = (a + 1 + rng.below(cellCount - 1)) % cellCount;
    const auto rhythmA = parse(genre.cells[(size_t) a]);
    const auto rhythmB = parse(genre.cells[(size_t) b]);

    int previous = nearestChordTone(rng.below(5), progression[0], false);
    int lastLeap = 0;

    auto writeBar = [&] (const std::vector<Slot>& rhythm, int chord)
    {
        std::vector<int> degrees;
        for (const auto& slot : rhythm)
        {
            const bool strong = slot.step % 4 == 0 || slot.length >= 4;
            int degree = previous;

            if (lastLeap != 0) // answer a leap with a step the other way
                degree += lastLeap > 0 ? -1 : 1;
            else if (! rng.chance(genre.repeatPitch))
            {
                const int direction = previous > 5 ? -1 : previous < -3 ? 1 : (rng.chance(.5) ? 1 : -1);
                degree += direction * (rng.chance(genre.leapChance) ? 2 + rng.below(3) : 1);
            }

            if (strong)
                degree = nearestChordTone(degree, chord, rng.chance(mood.colourChance));

            degree = std::clamp(degree, -5, 9);
            lastLeap = std::abs(degree - previous) > 2 ? degree - previous : 0;
            previous = degree;
            degrees.push_back(degree);
        }
        return degrees;
    };

    const auto motif1 = writeBar(rhythmA, progression[0]);
    const auto motif2 = writeBar(rhythmB, progression[1]);

    // Eight bars: statement, varied answer, restatement, cadence.
    for (int bar = 0; bar < kBars; ++bar)
    {
        const int chord = progression[(size_t) (bar % 4)];
        const bool useB = bar % 2 == 1;
        const auto& rhythm = useB ? rhythmB : rhythmA;
        auto degrees = useB ? motif2 : motif1;

        if (bar >= 2)
        {
            for (size_t i = 0; i < degrees.size(); ++i)
                if (rhythm[i].step % 8 == 0 || rhythm[i].length >= 4)
                    degrees[i] = nearestChordTone(degrees[i], chord, false);

            const bool vary = bar == 3 || bar == 6 || bar == 7;
            if (vary) // keep the head of the motif, rewrite its tail
            {
                const size_t half = degrees.size() / 2;
                previous = degrees[half > 0 ? half - 1 : 0];
                lastLeap = 0;
                const auto fresh = writeBar(rhythm, chord);
                std::copy(fresh.begin() + (std::ptrdiff_t) half, fresh.end(), degrees.begin() + (std::ptrdiff_t) half);
            }
        }

        for (size_t i = 0; i < rhythm.size(); ++i)
        {
            int degree = degrees[i];
            double length = rhythm[i].length * .25;
            const double start = bar * 4.0 + rhythm[i].step * .25;
            const bool last = bar == kBars - 1 && i == rhythm.size() - 1;

            if (last) // resolve to the tonic and let it ring
            {
                degree = degree > 3 ? 7 : 0;
                length = kLengthBeats - start;
            }

            const int pitch = degreeToPitch(mood, base, degree);
            const int accent = rhythm[i].step % 4 == 0 ? 8 : -6;
            const int velocity = std::clamp(mood.velocity + accent + rng.below(9) - 4, 1, 127);
            const double sounding = std::max(.125, length * std::min(1.0, genre.gate * mood.gateScale));

            if (! last && length >= .5 && rng.chance(genre.rollChance))
            {
                m.notes.push_back({ pitch, start, .25, velocity });
                m.notes.push_back({ pitch, start + .25, std::max(.125, sounding - .25), velocity - std::min(velocity - 1, 18) });
            }
            else
                m.notes.push_back({ pitch, start, sounding, velocity });
        }
    }
    return m;
}
}
