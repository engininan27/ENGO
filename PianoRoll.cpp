#include "PianoRoll.h"
#include <algorithm>
#include <cmath>

PianoRoll::PianoRoll(EngoProcessor& p) : processor(p)
{
    setWantsKeyboardFocus(true);
    reload();
}

void PianoRoll::reload()
{
    melody = processor.getMelody();
    if (selected >= (int) melody.notes.size()) selected = -1;
    if (melody.seed != shownSeed) // new melody: centre it and reset undo
    {
        selected = -1;
        shownSeed = melody.seed;
        history.clear();
        if (! melody.notes.empty())
        {
            int low = 127, high = 0;
            for (const auto& n : melody.notes) { low = std::min(low, n.pitch); high = std::max(high, n.pitch); }
            top = juce::jlimit(rows - 1, 127, (low + high) / 2 + rows / 2);
        }
    }
    repaint();
}

void PianoRoll::setPlayhead(double beat)
{
    if (beat != playhead) { playhead = beat; repaint(); }
}

juce::Rectangle<float> PianoRoll::noteBounds(const engo::Note& n) const
{
    return { keyWidth + (float) n.start * beatWidth(), rulerHeight + (float) (top - n.pitch) * rowHeight(),
             (float) n.length * beatWidth(), rowHeight() };
}

int PianoRoll::noteAt(juce::Point<float> point) const
{
    if (point.x < keyWidth || point.y < rulerHeight) return -1;
    for (int i = (int) melody.notes.size(); --i >= 0;)
        if (noteBounds(melody.notes[(size_t) i]).contains(point))
            return i;
    return -1;
}

void PianoRoll::paint(juce::Graphics& g)
{
    static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    g.fillAll(theme::surface);
    const float h = rowHeight(), w = beatWidth();

    for (int i = 0; i < rows; ++i)
    {
        const int pitch = top - i;
        const float y = rulerHeight + (float) i * h;
        const bool black = juce::MidiMessage::isMidiNoteBlack(pitch);
        g.setColour(black ? theme::background : theme::surface);
        g.fillRect((float) keyWidth, y, (float) getWidth() - keyWidth, h);
        g.setColour(black ? theme::background : theme::raised);
        g.fillRect(0.0f, y, (float) keyWidth, h);
        g.setColour(theme::line.withAlpha(0.5f));
        g.fillRect(0.0f, y + h - 1.0f, (float) getWidth(), 1.0f);
        g.setColour(pitch % 12 == 0 ? theme::text : theme::muted);
        g.setFont(theme::font(juce::jmin(11.0f, h)));
        g.drawText(juce::String(names[pitch % 12]) + juce::String(pitch / 12), // C5 = 60, as in FL Studio
                   juce::Rectangle<float>(0.0f, y, keyWidth - 6.0f, h), juce::Justification::centredRight);
    }

    for (int s = 0; s <= engo::kBars * 16; ++s)
    {
        const float x = keyWidth + (float) s * 0.25f * w;
        g.setColour(s % 16 == 0 ? theme::muted.withAlpha(0.45f) : theme::line.withAlpha(s % 4 == 0 ? 1.0f : 0.4f));
        g.fillRect(x, (float) rulerHeight, 1.0f, (float) getHeight() - rulerHeight);
    }

    g.setColour(theme::muted);
    g.setFont(theme::font(11.0f));
    for (int bar = 0; bar < engo::kBars; ++bar)
        g.drawText(juce::String(bar + 1), juce::Rectangle<float>(keyWidth + bar * 4 * w + 4, 0, 30, rulerHeight),
                   juce::Justification::centredLeft);

    {
        juce::Graphics::ScopedSaveState state(g);
        g.reduceClipRegion(keyWidth, rulerHeight, getWidth() - keyWidth, getHeight() - rulerHeight);
        for (int i = 0; i < (int) melody.notes.size(); ++i)
        {
            const auto r = noteBounds(melody.notes[(size_t) i]).reduced(0.5f, 1.0f);
            g.setColour(i == selected ? theme::text : theme::accent);
            g.fillRoundedRectangle(r, 2.0f);
        }
    }

    if (playhead >= 0)
    {
        g.setColour(theme::text.withAlpha(0.7f));
        g.fillRect(keyWidth + (float) playhead * w, 0.0f, 1.0f, (float) getHeight());
    }
    if (melody.notes.empty())
    {
        g.setColour(theme::muted);
        g.setFont(theme::font(15.0f));
        g.drawText("Pick a genre and mood, then press GENERATE", getLocalBounds(), juce::Justification::centred);
    }
}

void PianoRoll::remember()
{
    history.push_back(melody.notes);
    if (history.size() > 50) history.erase(history.begin());
}

void PianoRoll::commit() { processor.setMelody(melody); repaint(); }

void PianoRoll::erase(int index)
{
    remember();
    melody.notes.erase(melody.notes.begin() + index);
    selected = -1;
    commit();
}

void PianoRoll::undo()
{
    if (history.empty()) return;
    melody.notes = history.back();
    history.pop_back();
    selected = -1;
    commit();
}

void PianoRoll::mouseDown(const juce::MouseEvent& e)
{
    grabKeyboardFocus();
    selected = noteAt(e.position);
    changed = false;
    if (selected >= 0)
    {
        if (e.mods.isPopupMenu()) { erase(selected); return; }
        original = melody.notes[(size_t) selected];
        resizing = e.position.x > noteBounds(original).getRight() - 7.0f;
    }
    repaint();
}

void PianoRoll::mouseDrag(const juce::MouseEvent& e)
{
    if (selected < 0 || e.mouseWasClicked()) return;
    if (! changed) { remember(); changed = true; }

    auto& n = melody.notes[(size_t) selected];
    const double grid = e.mods.isAltDown() ? 1.0 / 240.0 : 0.25;
    const double delta = std::round(e.getDistanceFromDragStartX() / beatWidth() / grid) * grid;

    if (resizing)
        n.length = juce::jlimit(std::min(grid, engo::kLengthBeats - n.start), engo::kLengthBeats - n.start,
                                original.length + delta);
    else
    {
        n.start = juce::jlimit(0.0, engo::kLengthBeats - n.length, original.start + delta);
        n.pitch = juce::jlimit(0, 127, original.pitch - juce::roundToInt(e.getDistanceFromDragStartY() / rowHeight()));
    }
    repaint();
}

void PianoRoll::mouseUp(const juce::MouseEvent&)
{
    if (changed) commit();
    changed = false;
}

void PianoRoll::mouseMove(const juce::MouseEvent& e)
{
    const int i = noteAt(e.position);
    setMouseCursor(i < 0 ? juce::MouseCursor::NormalCursor
                   : e.position.x > noteBounds(melody.notes[(size_t) i]).getRight() - 7.0f
                         ? juce::MouseCursor::LeftRightResizeCursor
                         : juce::MouseCursor::DraggingHandCursor);
}

void PianoRoll::mouseDoubleClick(const juce::MouseEvent& e)
{
    if (e.position.x < keyWidth || e.position.y < rulerHeight || e.mods.isPopupMenu()) return;
    const int hit = noteAt(e.position);
    if (hit >= 0) { erase(hit); return; }

    remember();
    const double start = juce::jlimit(0.0, engo::kLengthBeats - 0.25,
                                      std::floor((e.position.x - keyWidth) / beatWidth() * 4.0) / 4.0);
    const int pitch = juce::jlimit(0, 127, top - (int) ((e.position.y - rulerHeight) / rowHeight()));
    melody.notes.push_back({ pitch, start, std::min(0.5, engo::kLengthBeats - start), 100 });
    selected = (int) melody.notes.size() - 1;
    commit();
}

void PianoRoll::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    if (wheel.deltaY == 0.0f) return;
    top = juce::jlimit(rows - 1, 127, top + (wheel.deltaY > 0 ? 2 : -2));
    repaint();
}

bool PianoRoll::keyPressed(const juce::KeyPress& key)
{
    if ((key == juce::KeyPress::deleteKey || key == juce::KeyPress::backspaceKey) && selected >= 0)
    {
        erase(selected);
        return true;
    }
    if (key == juce::KeyPress('z', juce::ModifierKeys::commandModifier, 0)) { undo(); return true; }
    return false;
}
