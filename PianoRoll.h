#pragma once
#include "Theme.h"
#include "../PluginProcessor.h"

class PianoRoll final : public juce::Component
{
public:
    explicit PianoRoll(EngoProcessor&);
    void reload();                 // pull the melody from the processor
    void setPlayhead(double beat);
    void undo();

    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseMove(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyPressed(const juce::KeyPress&) override;

private:
    static constexpr int keyWidth = 46, rulerHeight = 20, rows = 30;

    juce::Rectangle<float> noteBounds(const engo::Note&) const;
    int noteAt(juce::Point<float>) const;
    float beatWidth() const { return (float) (getWidth() - keyWidth) / (float) engo::kLengthBeats; }
    float rowHeight() const { return (float) (getHeight() - rulerHeight) / (float) rows; }
    void remember();
    void commit();
    void erase(int index);

    EngoProcessor& processor;
    engo::Melody melody;
    std::vector<std::vector<engo::Note>> history;
    engo::Note original;
    int selected = -1, top = 86;
    bool resizing = false, changed = false;
    double playhead = -1.0;
    std::uint32_t shownSeed = 0;
};
