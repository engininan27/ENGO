#include "PluginEditor.h"
#include "../Engine/MidiWriter.h"
#include "../Engine/Styles.h"

EngoEditor::EngoEditor(EngoProcessor& p) : AudioProcessorEditor(&p), processor(p), roll(p)
{
    setLookAndFeel(&look);

    for (const auto& g : engo::genres()) genreBox.addItem(g.name, genreBox.getNumItems() + 1);
    for (const auto& m : engo::moods()) moodBox.addItem(m.name, moodBox.getNumItems() + 1);
    genreBox.onChange = [this] { processor.selectedGenre = genreBox.getSelectedItemIndex(); };
    moodBox.onChange = [this] { processor.selectedMood = moodBox.getSelectedItemIndex(); };

    generateButton.setColour(juce::TextButton::buttonColourId, theme::accent.darker(0.25f));
    generateButton.onClick = [this] { processor.generateNew(genreBox.getSelectedItemIndex(), moodBox.getSelectedItemIndex()); };
    regenerateButton.onClick = [this]
    {
        const auto m = processor.getMelody(); // same settings as the melody on screen
        processor.generateNew(m.genre, m.mood);
    };
    playButton.onClick = [this] { processor.preview = ! processor.preview.load(); };
    undoButton.onClick = [this] { roll.undo(); };
    soundToggle.onClick = [this] { processor.previewSound = soundToggle.getToggleState(); };
    exportButton.onExport = [this] { exportMidi(); };
    exportButton.onDragOut = [this] { dragMidi(); };

    info.setColour(juce::Label::textColourId, theme::muted);
    info.setJustificationType(juce::Justification::centredRight);

    for (auto* c : std::initializer_list<juce::Component*> { &genreBox, &moodBox, &generateButton, &regenerateButton,
                                                             &playButton, &undoButton, &exportButton, &soundToggle, &info, &roll })
        addAndMakeVisible(c);

    setResizable(true, true);
    setResizeLimits(860, 560, 1600, 1000);
    setSize(980, 660);
    refresh();
    startTimerHz(30);
}

EngoEditor::~EngoEditor() { setLookAndFeel(nullptr); }

void EngoEditor::paint(juce::Graphics& g)
{
    g.fillAll(theme::background);
    g.setColour(theme::text);
    g.setFont(theme::font(40.0f, true).withExtraKerningFactor(0.12f));
    g.drawText("ENGO", 24, 14, 220, 42, juce::Justification::centredLeft);
    g.setColour(theme::muted);
    g.setFont(theme::font(12.0f).withExtraKerningFactor(0.25f));
    g.drawText("MELODY GENERATOR", 26, 56, 260, 16, juce::Justification::centredLeft);
    g.setFont(theme::font(12.0f));
    g.drawText("Genre", 24, 88, 200, 16, juce::Justification::centredLeft);
    g.drawText("Mood", 236, 88, 200, 16, juce::Justification::centredLeft);
}

void EngoEditor::resized()
{
    auto area = getLocalBounds().reduced(24, 0);
    info.setBounds(getWidth() - 424, 28, 400, 24);
    genreBox.setBounds(24, 108, 200, 36);
    moodBox.setBounds(236, 108, 200, 36);
    generateButton.setBounds(getWidth() - 374, 108, 200, 36);
    regenerateButton.setBounds(getWidth() - 164, 108, 140, 36);

    area.removeFromTop(164);
    auto footer = area.removeFromBottom(68).withSizeKeepingCentre(getWidth() - 48, 36);
    playButton.setBounds(footer.removeFromLeft(90));
    footer.removeFromLeft(10);
    undoButton.setBounds(footer.removeFromLeft(90));
    footer.removeFromLeft(16);
    soundToggle.setBounds(footer.removeFromLeft(150));
    exportButton.setBounds(footer.removeFromRight(160));
    roll.setBounds(area);
}

void EngoEditor::refresh()
{
    shownRevision = processor.revision.load();
    const auto m = processor.getMelody();
    genreBox.setSelectedItemIndex(processor.selectedGenre.load(), juce::dontSendNotification);
    moodBox.setSelectedItemIndex(processor.selectedMood.load(), juce::dontSendNotification);
    soundToggle.setToggleState(processor.previewSound.load(), juce::dontSendNotification);
    info.setText(m.seed == 0 && m.notes.empty() ? juce::String()
                 : juce::String(m.keyName) + "    " + juce::String(m.bpm) + " BPM suggested    8 bars",
                 juce::dontSendNotification);
    for (auto* b : std::initializer_list<juce::Button*> { &regenerateButton, &playButton, &exportButton })
        b->setEnabled(! m.notes.empty());
    roll.reload();
}

void EngoEditor::timerCallback()
{
    if (processor.revision.load() != shownRevision) refresh();
    const bool playing = processor.preview.load();
    playButton.setButtonText(playing ? "STOP" : "PLAY");
    playButton.setToggleState(playing, juce::dontSendNotification);
    if (processor.getMelody().notes.empty()) processor.preview = false;
    roll.setPlayhead(processor.playheadBeat.load());
}

juce::String EngoEditor::fileName() const
{
    const auto m = processor.getMelody();
    return juce::File::createLegalFileName("ENGO " + juce::String(engo::genres()[(size_t) m.genre].name) + " "
                                           + engo::moods()[(size_t) m.mood].name + " " + juce::String(m.keyName)
                                           + " " + juce::String(m.bpm) + "bpm.mid");
}

void EngoEditor::exportMidi()
{
    const auto bytes = engo::toMidiFile(processor.getMelody());
    const auto start = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile(fileName());
    chooser = std::make_unique<juce::FileChooser>("Export MIDI", start, "*.mid");
    chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                             | juce::FileBrowserComponent::warnAboutOverwriting,
                         [bytes] (const juce::FileChooser& fc)
    {
        const auto file = fc.getResult();
        if (file != juce::File() && ! file.withFileExtension("mid").replaceWithData(bytes.data(), bytes.size()))
            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "Export failed",
                                                   "Could not write the file. Choose another folder.");
    });
}

void EngoEditor::dragMidi()
{
    const auto bytes = engo::toMidiFile(processor.getMelody());
    const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("ENGO");
    folder.createDirectory();
    const auto file = folder.getChildFile(fileName());
    if (file.replaceWithData(bytes.data(), bytes.size()))
        juce::DragAndDropContainer::performExternalDragDropOfFiles({ file.getFullPathName() }, false, this);
}

juce::AudioProcessorEditor* EngoProcessor::createEditor() { return new EngoEditor(*this); }
