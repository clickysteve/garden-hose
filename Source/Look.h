// Colours, lettering and controls. Flat inks, thick outlines, like a 1970s gardening manual.
#pragma once
#include <JuceHeader.h>

namespace look
{
using C = juce::Colour;
const C ink { 0xff1f2d22 }, cream { 0xfff4e6c3 }, sky { 0xffbfdccf }, hedge { 0xff4f7a43 }, lawn { 0xff86ad55 }, lawnDark { 0xff789f4b },
        red { 0xffd8472b }, mustard { 0xffeaae34 }, water { 0xff3f8fb5 }, shed { 0xff2c4434 }, shedLight { 0xff3a5743 },
        clay { 0xffb4603c }, wood { 0xffcf9b5e }, tape { 0xffa9b0ad };

inline juce::Font font (float size, bool bold = false)
{
   #if JUCE_MAC
    const juce::String face = "Futura";
   #else
    const juce::String face = juce::Font::getDefaultSansSerifFontName();
   #endif
    return juce::Font (juce::FontOptions (face, size, bold ? juce::Font::bold : juce::Font::plain));
}

// Letters drawn as one line each, so they can be made out of hose. Units: 1 high, about 0.7 wide.
inline juce::Path letter (char c)
{
    juce::Path p;
    const auto arc = [&] (float x, float y, float rx, float ry, float a, float b, bool start)
    { p.addCentredArc (x, y, rx, ry, 0, a * juce::MathConstants<float>::pi, b * juce::MathConstants<float>::pi, start); };
    switch (c)
    {
        case 'G': arc (0.36f, 0.5f, 0.36f, 0.5f, 0.25f, -1.5f, true); p.lineTo (0.42f, 0.5f); break;
        case 'A': p.startNewSubPath (0, 1); p.lineTo (0.35f, 0); p.lineTo (0.70f, 1); p.startNewSubPath (0.14f, 0.66f); p.lineTo (0.56f, 0.66f); break;
        case 'R': p.startNewSubPath (0, 1); p.lineTo (0, 0); p.lineTo (0.32f, 0); arc (0.32f, 0.27f, 0.28f, 0.27f, 0, 1, false); p.lineTo (0, 0.54f); p.startNewSubPath (0.3f, 0.54f); p.lineTo (0.62f, 1); break;
        case 'D': p.startNewSubPath (0, 0); p.lineTo (0.2f, 0); arc (0.2f, 0.5f, 0.46f, 0.5f, 0, 1, false); p.lineTo (0, 1); p.closeSubPath(); break;
        case 'E': p.startNewSubPath (0.52f, 0); p.lineTo (0, 0); p.lineTo (0, 1); p.lineTo (0.54f, 1); p.startNewSubPath (0, 0.5f); p.lineTo (0.42f, 0.5f); break;
        case 'N': p.startNewSubPath (0, 1); p.lineTo (0, 0); p.lineTo (0.62f, 1); p.lineTo (0.62f, 0); break;
        case 'H': p.startNewSubPath (0, 0); p.lineTo (0, 1); p.startNewSubPath (0.6f, 0); p.lineTo (0.6f, 1); p.startNewSubPath (0, 0.5f); p.lineTo (0.6f, 0.5f); break;
        case 'O': p.addEllipse (0, 0, 0.8f, 1); break;
        case 'S': arc (0.3f, 0.26f, 0.28f, 0.26f, 0.35f, -1.0f, true); arc (0.3f, 0.76f, 0.3f, 0.24f, 0, 1.4f, false); break;
        default: break;
    }
    return p;
}

inline void drawLogo (juce::Graphics& g, juce::Rectangle<float> area)
{
    const juce::String text = "GARDEN HOSE";
    const float size = area.getHeight();
    juce::Path all;
    float x = area.getX();
    for (int i = 0; i < text.length(); ++i)
    {
        if (text[i] == ' ') { x += size * 0.5f; continue; }
        auto l = letter ((char) text[i]).createPathWithRoundedCorners (0.16f);
        const float w = l.getBounds().getRight();
        all.addPath (l, juce::AffineTransform::scale (size).translated (x, area.getY()));
        x += (w + 0.34f) * size;
    }
    const auto round = [] (float w) { return juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); };
    g.setColour (ink);                       g.strokePath (all, round (size * 0.29f));
    g.setColour (juce::Colour (0xff3f9a4d)); g.strokePath (all, round (size * 0.19f));
    g.setColour (mustard);                   g.strokePath (all, round (size * 0.045f));
}

class Look : public juce::LookAndFeel_V4
{
public:
    Look()
    {
        setColour (juce::ComboBox::backgroundColourId, cream);
        setColour (juce::ComboBox::textColourId, ink);
        setColour (juce::PopupMenu::backgroundColourId, cream);
        setColour (juce::PopupMenu::textColourId, ink);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, red);
        setColour (juce::PopupMenu::highlightedTextColourId, cream);
        setColour (juce::TooltipWindow::backgroundColourId, cream);
        setColour (juce::TooltipWindow::textColourId, ink);
        setColour (juce::TooltipWindow::outlineColourId, ink);
        setColour (juce::Slider::textBoxTextColourId, cream);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxHighlightColourId, red);
        setColour (juce::TextEditor::backgroundColourId, ink);
        setColour (juce::TextEditor::textColourId, cream);
        setColour (juce::TextEditor::focusedOutlineColourId, mustard);
        setColour (juce::CaretComponent::caretColourId, mustard);
    }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return font (15); }
    juce::Font getPopupMenuFont() override { return font (15); }
    juce::Font getLabelFont (juce::Label&) override { return font (13); }

    // An outside tap: five-lobed wheel, with a painted mark where it points.
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float from, float to, juce::Slider& s) override
    {
        const auto area = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (3);
        const auto c = area.getCentre();
        const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f, angle = from + pos * (to - from);
        const bool on = s.isMouseOverOrDragging() || s.hasKeyboardFocus (true);

        juce::Path track, value;
        track.addCentredArc (c.x, c.y, r - 1, r - 1, 0, from, to, true);
        const bool centred = s.getMinimum() < 0 && s.getName() != "Sun";
        const float zero = centred ? from + (float) s.valueToProportionOfLength (0) * (to - from) : from;
        value.addCentredArc (c.x, c.y, r - 1, r - 1, 0, zero, angle, true);
        g.setColour (ink.withAlpha (0.6f)); g.strokePath (track, juce::PathStrokeType (4));
        g.setColour (mustard);              g.strokePath (value, juce::PathStrokeType (4));

        juce::Path wheel;
        const float outer = r - 6;
        for (int i = 0; i <= 60; ++i)
        {
            const float a = angle + (float) i / 60 * juce::MathConstants<float>::twoPi;
            const float d = outer * (0.87f + 0.13f * std::cos ((a - angle) * 5));
            const auto p = c.getPointOnCircumference (d, a);
            if (i == 0) wheel.startNewSubPath (p); else wheel.lineTo (p);
        }
        wheel.closeSubPath();
        g.setColour (on ? red.brighter (0.15f) : red); g.fillPath (wheel);
        g.setColour (ink);  g.strokePath (wheel, juce::PathStrokeType (2));
        g.setColour (mustard); g.fillEllipse (juce::Rectangle<float> (outer * 0.55f, outer * 0.55f).withCentre (c));
        g.setColour (ink);     g.drawEllipse (juce::Rectangle<float> (outer * 0.55f, outer * 0.55f).withCentre (c), 1.5f);
        g.setColour (cream);
        g.drawLine ({ c.getPointOnCircumference (outer * 0.45f, angle), c.getPointOnCircumference (outer * 0.92f, angle) }, 3.5f);
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& b) override
    {
        const auto r = juce::Rectangle<int> (w, h).toFloat().reduced (1);
        g.setColour (b.isMouseOver (true) || b.hasKeyboardFocus (true) ? juce::Colours::white : cream); g.fillRoundedRectangle (r, 3);
        g.setColour (ink); g.drawRoundedRectangle (r, 3, 1.5f);
        juce::Path t; const float cx = (float) w - 13, cy = (float) h * 0.5f;
        t.addTriangle (cx - 4.5f, cy - 2.5f, cx + 4.5f, cy - 2.5f, cx, cy + 4);
        g.setColour (red); g.fillPath (t);
    }
    void positionComboBoxText (juce::ComboBox& b, juce::Label& l) override
    {
        l.setBounds (4, 1, b.getWidth() - 26, b.getHeight() - 2); l.setFont (getComboBoxFont (b));
    }
    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        const auto r = b.getLocalBounds().toFloat().reduced (1);
        g.setColour (down || b.getToggleState() ? mustard : over ? juce::Colours::white : cream); g.fillRoundedRectangle (r, 3);
        g.setColour (ink); g.drawRoundedRectangle (r, 3, 1.5f);
    }
    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
    {
        g.setColour (ink); g.setFont (font (14, true));
        g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (4), juce::Justification::centred, 2);
    }
    juce::Rectangle<int> getTooltipBounds (const juce::String& text, juce::Point<int> at, juce::Rectangle<int> parent) override
    {
        const auto l = tip (text);
        const int w = (int) l.getWidth() + 18, h = (int) l.getHeight() + 14;
        return juce::Rectangle<int> (at.x > parent.getCentreX() ? at.x - w - 12 : at.x + 20, at.y > parent.getCentreY() ? at.y - h - 6 : at.y + 14, w, h).constrainedWithin (parent);
    }
    void drawTooltip (juce::Graphics& g, const juce::String& text, int w, int h) override
    {
        g.fillAll (cream); g.setColour (ink); g.drawRect (0, 0, w, h, 2);
        tip (text).draw (g, juce::Rectangle<int> (w, h).toFloat().reduced (9, 7));
    }
private:
    static juce::TextLayout tip (const juce::String& text)
    {
        juce::AttributedString s; s.setWordWrap (juce::AttributedString::byWord); s.append (text, font (14), ink);
        juce::TextLayout l; l.createLayout (s, 270); return l;
    }
};
} // namespace look
