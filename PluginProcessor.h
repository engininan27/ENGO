#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine/Melody.h"
#include <array>
#include <atomic>

class EngoProcessor final : public juce::AudioProcessor
{
public:
    EngoProcessor();

    const juce::String getName() const override { return "ENGO Melody Generator"; }
    void prepareToPlay(double sampleRate, int blockSize) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    double getTailLengthSeconds() const override { return 0.2; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    engo::Melody getMelody() const;
    void setMelody(const engo::Melody&);
    void generateNew(int genre, int mood);

    std::atomic<int> revision { 0 };          // bumps when the melody changes
    std::atomic<bool> preview { false };      // PLAY button, used when the host is stopped
    std::atomic<bool> previewSound { true };  // built-in audition synth
    std::atomic<int> selectedGenre { 0 }, selectedMood { 0 };
    std::atomic<double> playheadBeat { -1.0 };

private:
    mutable juce::SpinLock lock;
    engo::Melody melody;

    struct Voice { double phase = 0; float level = 0, gain = 0; bool held = false; };
    std::array<Voice, 128> voices {};
    std::array<double, 128> playing {};       // start beat of the sounding note, -1 if off
    double rate = 44100.0, previewBeat = 0.0;
};
