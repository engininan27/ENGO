#include "../Source/Engine/Generator.h"
#include "../Source/Engine/MidiWriter.h"
#include "../Source/Engine/Styles.h"
#include <algorithm>
#include <cstdio>
#include <set>

int main(int argc, char** argv)
{
    using namespace engo;
    int failures = 0, checked = 0;
    auto check = [&] (bool ok, const char* what) { if (! ok) { ++failures; std::printf("FAIL: %s\n", what); } };

    for (int g = 0; g < (int) genres().size(); ++g)
        for (int md = 0; md < (int) moods().size(); ++md)
        {
            std::set<std::vector<std::uint8_t>> unique;
            for (std::uint32_t seed = 1; seed <= 100; ++seed)
            {
                const auto m = generate(g, md, seed);
                ++checked;
                check(m.notes.size() >= 8, "too few notes");
                double end = 0;
                for (const auto& n : m.notes)
                {
                    const auto& s = moods()[(size_t) md].scale;
                    check(std::find(s.begin(), s.end(), ((n.pitch - m.root) % 12 + 12) % 12) != s.end(), "out of key");
                    check(n.pitch >= 36 && n.pitch <= 100, "register");
                    check(n.velocity >= 1 && n.velocity <= 127, "velocity");
                    check(n.length > 0 && n.start >= end - 1e-9, "overlap");
                    end = n.start + n.length;
                }
                check(end <= kLengthBeats + 1e-9, "too long");
                check(toMidiFile(m) == toMidiFile(generate(g, md, seed)), "not deterministic");
                unique.insert(toMidiFile(m));
            }
            check(unique.size() >= 98, "not enough variety");
        }

    if (argc > 1)
    {
        const auto bytes = toMidiFile(generate(0, 0, 7));
        if (FILE* f = std::fopen(argv[1], "wb")) { std::fwrite(bytes.data(), 1, bytes.size(), f); std::fclose(f); }
    }
    std::printf("%d melodies checked, %d failures\n", checked, failures);
    return failures == 0 ? 0 : 1;
}
