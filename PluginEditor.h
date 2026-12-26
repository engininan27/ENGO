#pragma once
#include "PianoRoll.h"

// Click to save a .mid file, or drag straight into FL Studio.
class ExportButton final : public juce::TextButton
{
public:
    std::function<void()> onDragOut;
    using juce::TextButton::TextButton;
    void mouseDown(const juce::MouseEvent& e) override { dragged = false; juce::TextButton::mouseDown(e); }
    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (! dragged && isEnabled() && e.getDistanceFromDragStart() > 8 && onDragOut)
        {
            dragged = true;
            onDragOut();
        }
    }
    void clicked() override { if (! dragged && onExport) onExport(); }
    std::function<void()> onExport;

private:
    bool dragged = false;
};

class EngoEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit EngoEditor(EngoProcessor&);
    ~EngoEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void refresh();
    void exportMidi();
    void dragMidi();
    juce::String fileName() const;

    EngoProcessor& processor;
    theme::LookAndFeel look;
    juce::ComboBox genreBox, moodBox;
    juce::TextButton generateButton { "GENERATE" }, regenerateButton { "REGENERATE" },
                     playButton { "PLAY" }, undoButton { "UNDO" };
    ExportButton exportButton { "EXPORT MIDI" };
    juce::ToggleButton soundToggle { "Preview sound" };
    juce::Label info;
    PianoRoll roll;
    std::unique_ptr<juce::FileChooser> chooser;
    int shownRevision = -1;
};
