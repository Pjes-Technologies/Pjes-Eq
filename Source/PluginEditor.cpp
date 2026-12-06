#include "PluginEditor.h"
#include <algorithm>
#include <cmath>

namespace
{
constexpr double kPi = 3.14159265358979323846;
constexpr double kMinFreq = 20.0;
constexpr double kMaxFreq = 20000.0;
constexpr double kMinGain = -12.0;
constexpr double kMaxGain = 9.0;

juce::String formatFreqLabel(double hz)
{
    if (hz >= 1000.0)
        return juce::String(hz / 1000.0, 2) + " kHz";
    return juce::String(hz, hz < 100.0 ? 1 : 0) + " Hz";
}

void configureMiniSlider(juce::Slider& s, const juce::String& suffix)
{
    s.setSliderStyle(juce::Slider::LinearHorizontal);
    s.setTextBoxStyle(juce::Slider::TextBoxRight, false, 44, 13);
    if (suffix.isNotEmpty())
        s.setTextValueSuffix(suffix);
    s.setColour(juce::Slider::trackColourId, juce::Colour(0xff3b82f6));
    s.setColour(juce::Slider::backgroundColourId, juce::Colour(0xff111620));
    s.setColour(juce::Slider::thumbColourId, juce::Colour(0xfff8fafc));
    s.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffe2e8f0));
    s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
}
}

void AnalogKnobLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                             float sliderPosProportional, float rotaryStartAngle,
                                             float rotaryEndAngle, juce::Slider&)
{
    const float radius = juce::jmin(width, height) * 0.42f;
    if (radius <= 3.0f)
        return;

    const float centreX = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
    const float centreY = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    if (radius >= 12.0f)
    {
        const int numTicks = 11;
        for (int i = 0; i < numTicks; ++i)
        {
            const float t = static_cast<float>(i) / static_cast<float>(numTicks - 1);
            const float tickAngle = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
            const float innerR = radius + 2.2f;
            const float outerR = radius + 5.0f;
            g.setColour(juce::Colour(0xff64748b));
            g.drawLine(centreX + innerR * std::sin(tickAngle), centreY - innerR * std::cos(tickAngle),
                       centreX + outerR * std::sin(tickAngle), centreY - outerR * std::cos(tickAngle), 1.1f);
        }
    }

    g.setColour(juce::Colour(0xcc000000));
    g.fillEllipse(centreX - radius + 1.5f, centreY - radius + 2.5f, radius * 2.0f, radius * 2.0f);

    if (style == Style::BlueAnalog)
    {
        juce::ColourGradient capGrad(juce::Colour(0xff93c5fd), centreX - radius * 0.4f, centreY - radius * 0.5f,
                                     juce::Colour(0xff1e40af), centreX + radius * 0.5f, centreY + radius * 0.6f, true);
        g.setGradientFill(capGrad);
        g.fillEllipse(centreX - radius, centreY - radius, radius * 2.0f, radius * 2.0f);

        g.setColour(juce::Colour(0xffdbeafe).withAlpha(0.85f));
        g.drawEllipse(centreX - radius + 0.8f, centreY - radius + 0.8f, (radius - 0.8f) * 2.0f, (radius - 0.8f) * 2.0f, 1.3f);

        const float innerR = radius * 0.72f;
        g.setColour(juce::Colour(0xff2563eb));
        g.fillEllipse(centreX - innerR, centreY - innerR, innerR * 2.0f, innerR * 2.0f);

        const float px = centreX + (radius * 0.82f) * std::sin(angle);
        const float py = centreY - (radius * 0.82f) * std::cos(angle);
        g.setColour(juce::Colours::white);
        g.drawLine(centreX, centreY, px, py, radius < 14.0f ? 1.8f : 2.5f);
    }
    else
    {
        juce::ColourGradient rimGrad(juce::Colour(0xffe2e8f0), centreX - radius * 0.5f, centreY - radius * 0.5f,
                                     juce::Colour(0xff475569), centreX + radius * 0.5f, centreY + radius * 0.6f, true);
        g.setGradientFill(rimGrad);
        g.fillEllipse(centreX - radius, centreY - radius, radius * 2.0f, radius * 2.0f);

        const float bodyR = radius * 0.84f;
        juce::ColourGradient bodyGrad(juce::Colour(0xff2d3544), centreX - bodyR * 0.4f, centreY - bodyR * 0.5f,
                                      juce::Colour(0xff0b0e14), centreX + bodyR * 0.5f, centreY + bodyR * 0.6f, true);
        g.setGradientFill(bodyGrad);
        g.fillEllipse(centreX - bodyR, centreY - bodyR, bodyR * 2.0f, bodyR * 2.0f);

        const float innerR = bodyR * 0.72f;
        g.setColour(juce::Colour(0xff131720));
        g.fillEllipse(centreX - innerR, centreY - innerR, innerR * 2.0f, innerR * 2.0f);

        const float lightDist = bodyR * 0.74f;
        const float lx = centreX + lightDist * std::sin(angle);
        const float ly = centreY - lightDist * std::cos(angle);

        g.setColour(juce::Colour(0x5538bdf8));
        g.fillEllipse(lx - 4.5f, ly - 4.5f, 9.0f, 9.0f);
        g.setColour(juce::Colour(0xffff1f5f9));
        g.fillEllipse(lx - 2.4f, ly - 2.4f, 4.8f, 4.8f);
        g.setColour(juce::Colours::white);
        g.fillEllipse(lx - 1.0f, ly - 1.0f, 2.0f, 2.0f);
    }
}

void AnalogButtonLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                                    const juce::Colour&,
                                                    bool shouldDrawButtonAsHighlighted,
                                                    bool shouldDrawButtonAsDown)
{
    auto outer = button.getLocalBounds().toFloat().reduced(0.5f);
    const float cr = 5.0f;
    const bool active = button.getToggleState() || shouldDrawButtonAsDown;

    g.setColour(juce::Colour(0xb0000000));
    g.fillRoundedRectangle(outer.translated(0.0f, 1.5f), cr);

    g.setColour(juce::Colour(0xff06080c));
    g.fillRoundedRectangle(outer, cr);
    g.setColour(juce::Colour(0xff384357));
    g.drawRoundedRectangle(outer, cr, 1.0f);

    auto cap = outer.reduced(1.8f);
    if (!active)
        cap = cap.withTrimmedBottom(1.6f);
    else
        cap = cap.translated(0.0f, 1.2f).withTrimmedBottom(0.6f);

    juce::Colour topCol = active
        ? juce::Colour(0xff2563eb)
        : (shouldDrawButtonAsHighlighted ? juce::Colour(0xff333f54) : juce::Colour(0xff252d3c));
    juce::Colour botCol = active
        ? juce::Colour(0xff1d4ed8)
        : (shouldDrawButtonAsHighlighted ? juce::Colour(0xff1e2634) : juce::Colour(0xff151b26));

    juce::ColourGradient grad(topCol, cap.getX(), cap.getY(), botCol, cap.getX(), cap.getBottom(), false);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(cap, cr - 1.0f);

    g.setColour(active ? juce::Colour(0x88bdbfe) : juce::Colour(0x48ffffff));
    g.drawHorizontalLine(static_cast<int>(cap.getY()) + 1, cap.getX() + 2.5f, cap.getRight() - 2.5f);

    g.setColour(active ? juce::Colour(0xff93c5fd) : juce::Colour(0xff475569));
    g.drawRoundedRectangle(cap, cr - 1.0f, 1.1f);
}

void AnalogButtonLookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& button,
                                             bool, bool shouldDrawButtonAsDown)
{
    auto textArea = button.getLocalBounds();
    if (button.getToggleState() || shouldDrawButtonAsDown)
        textArea = textArea.translated(0, 1);

    const bool hasLed = button.getClickingTogglesState() && textArea.getWidth() >= 48;
    if (hasLed)
        textArea = textArea.withTrimmedLeft(13);

    g.setColour(button.getToggleState() ? juce::Colours::white : juce::Colour(0xfff1f5f9));
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.drawFittedText(button.getButtonText(), textArea, juce::Justification::centred, 1);
}
