#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace theme
{
const juce::Colour background { 0xff121214 }, surface { 0xff1a1a1d }, raised { 0xff232327 },
                   line { 0xff2c2c31 }, text { 0xfff4f4f5 }, muted { 0xff8b8b93 }, accent { 0xff8f7ac8 };

inline juce::Font font(float size, bool bold = false)
{
    return juce::Font(juce::FontOptions(size, bold ? juce::Font::bold : juce::Font::plain));
}

struct LookAndFeel : juce::LookAndFeel_V4
{
    LookAndFeel()
    {
        setColour(juce::ComboBox::backgroundColourId, surface);
        setColour(juce::ComboBox::outlineColourId, line);
        setColour(juce::ComboBox::textColourId, text);
        setColour(juce::ComboBox::arrowColourId, muted);
        setColour(juce::PopupMenu::backgroundColourId, raised);
        setColour(juce::PopupMenu::textColourId, text);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, accent.withAlpha(0.35f));
        setColour(juce::TextButton::buttonColourId, raised);
        setColour(juce::TextButton::buttonOnColourId, accent.withAlpha(0.4f));
        setColour(juce::TextButton::textColourOffId, text);
        setColour(juce::TextButton::textColourOnId, text);
        setColour(juce::ToggleButton::textColourId, muted);
        setColour(juce::ToggleButton::tickColourId, accent);
    }
};
}
