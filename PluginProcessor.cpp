#include "PluginProcessor.h"
#include "UI/PluginEditor.h"
#include "Engine/Generator.h"
#include "Engine/Styles.h"
#include <cmath>

EngoProcessor::EngoProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
    playing.fill(-1.0);
}

void EngoProcessor::prepareToPlay(double sampleRate, int)
{
    rate = sampleRate;
    voices.fill({});
    playing.fill(-1.0);
}

bool EngoProcessor::isBusesLayoutSupported(const BusesLayout& layout) const
{
    const auto out = layout.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void EngoProcessor::processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    audio.clear();
    midi.clear();

    bool hostPlaying = false;
    double bpm = 0.0, hostBeat = 0.0;
    if (auto* head = getPlayHead())
        if (auto position = head->getPosition())
        {
            hostPlaying = position->getIsPlaying();
            if (auto v = position->getBpm()) bpm = *v;
            if (auto v = position->getPpqPosition()) hostBeat = *v;
        }

    const juce::SpinLock::ScopedTryLockType guard(lock);
    if (! guard.isLocked())
        return; // the UI is swapping the melody; skip this one block

    if (bpm <= 0.0) bpm = melody.bpm;
    const bool running = hostPlaying || preview.load();
    if (! preview.load() || hostPlaying) previewBeat = 0.0;

    const double beatsPerSample = bpm / (60.0 * rate);
    const double first = hostPlaying ? hostBeat : previewBeat;
    const bool audible = previewSound.load();
    const float attack = (float) (1.0 / (0.005 * rate));
    const float decay = (float) std::exp(-1.0 / (1.2 * rate));
    const float release = (float) std::exp(-1.0 / (0.05 * rate));
    constexpr int step = 16; // note timing resolution in samples

    for (int offset = 0; offset < audio.getNumSamples(); offset += step)
    {
        const int count = juce::jmin(step, audio.getNumSamples() - offset);
        double beat = std::fmod(first + offset * beatsPerSample, engo::kLengthBeats);
        if (beat < 0) beat += engo::kLengthBeats;

        std::array<const engo::Note*, 128> wanted {};
        if (running)
            for (const auto& n : melody.notes)
                if (beat >= n.start && beat < n.start + n.length)
                    wanted[(size_t) n.pitch] = &n;

        for (int p = 0; p < 128; ++p)
        {
            const auto* n = wanted[(size_t) p];
            auto& current = playing[(size_t) p];
            auto& voice = voices[(size_t) p];

            if (current >= 0 && (n == nullptr || n->start != current))
            {
                midi.addEvent(juce::MidiMessage::noteOff(1, p), offset);
                voice.held = false;
                current = -1.0;
            }
            if (n != nullptr && current < 0)
            {
                midi.addEvent(juce::MidiMessage::noteOn(1, p, (juce::uint8) n->velocity), offset);
                current = n->start;
                voice.held = true;
                voice.gain = 0.16f * (float) n->velocity / 127.0f;
            }

            if (! voice.held && voice.level < 0.0001f)
                continue;

            const double increment = juce::MidiMessage::getMidiNoteInHertz(p) / rate;
            for (int s = 0; s < count; ++s)
            {
                if (voice.held && voice.level < voice.gain) voice.level += attack * voice.gain;
                else voice.level *= voice.held ? decay : release;

                voice.phase += increment;
                voice.phase -= std::floor(voice.phase);
                const double w = juce::MathConstants<double>::twoPi * voice.phase;
                if (audible)
                {
                    const float sample = voice.level * (float) (std::sin(w) + 0.25 * std::sin(2 * w) + 0.08 * std::sin(3 * w));
                    for (int ch = 0; ch < audio.getNumChannels(); ++ch)
                        audio.addSample(ch, offset + s, sample);
                }
            }
        }
    }

    const double advance = audio.getNumSamples() * beatsPerSample;
    playheadBeat = running ? std::fmod(juce::jmax(0.0, first), engo::kLengthBeats) : -1.0;
    if (! hostPlaying && preview.load()) previewBeat += advance;
}

engo::Melody EngoProcessor::getMelody() const
{
    const juce::SpinLock::ScopedLockType guard(lock);
    return melody;
}

void EngoProcessor::setMelody(const engo::Melody& next)
{
    engo::Melody copy = next; // allocate outside the lock
    {
        const juce::SpinLock::ScopedLockType guard(lock);
        std::swap(melody, copy);
    }
    ++revision;
}

void EngoProcessor::generateNew(int genre, int mood)
{
    const auto old = getMelody();
    auto seed = (std::uint32_t) juce::Random::getSystemRandom().nextInt();
    if (seed == old.seed) ++seed;
    setMelody(engo::generate(genre, mood, seed));
}

void EngoProcessor::getStateInformation(juce::MemoryBlock& data)
{
    const auto m = getMelody();
    juce::XmlElement xml("ENGO");
    xml.setAttribute("genre", m.genre);
    xml.setAttribute("mood", m.mood);
    xml.setAttribute("selectedGenre", selectedGenre.load());
    xml.setAttribute("selectedMood", selectedMood.load());
    xml.setAttribute("root", m.root);
    xml.setAttribute("bpm", m.bpm);
    xml.setAttribute("seed", juce::String((juce::int64) m.seed));
    xml.setAttribute("key", juce::String(m.keyName));
    xml.setAttribute("sound", previewSound.load());
    for (const auto& n : m.notes)
    {
        auto* e = xml.createNewChildElement("N");
        e->setAttribute("p", n.pitch);
        e->setAttribute("s", n.start);
        e->setAttribute("l", n.length);
        e->setAttribute("v", n.velocity);
    }
    copyXmlToBinary(xml, data);
}

void EngoProcessor::setStateInformation(const void* data, int size)
{
    const auto xml = getXmlFromBinary(data, size);
    if (xml == nullptr || ! xml->hasTagName("ENGO"))
        return;

    const int genreMax = (int) engo::genres().size() - 1, moodMax = (int) engo::moods().size() - 1;
    engo::Melody m;
    m.genre = juce::jlimit(0, genreMax, xml->getIntAttribute("genre"));
    m.mood = juce::jlimit(0, moodMax, xml->getIntAttribute("mood"));
    m.root = xml->getIntAttribute("root");
    m.bpm = xml->getIntAttribute("bpm", 140);
    m.seed = (std::uint32_t) xml->getStringAttribute("seed").getLargeIntValue();
    m.keyName = xml->getStringAttribute("key").toStdString();
    for (auto* e : xml->getChildWithTagNameIterator("N"))
        m.notes.push_back({ juce::jlimit(0, 127, e->getIntAttribute("p")), e->getDoubleAttribute("s"),
                            e->getDoubleAttribute("l"), juce::jlimit(1, 127, e->getIntAttribute("v")) });

    selectedGenre = juce::jlimit(0, genreMax, xml->getIntAttribute("selectedGenre"));
    selectedMood = juce::jlimit(0, moodMax, xml->getIntAttribute("selectedMood"));
    previewSound = xml->getBoolAttribute("sound", true);
    setMelody(m);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new EngoProcessor(); }
