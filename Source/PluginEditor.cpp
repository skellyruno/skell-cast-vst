#include "PluginEditor.h"
#include "SkellCastIcon.h"

namespace {
// Final Skellcast skin: midnight black, white labels, signature neon green.
const juce::Colour background {0xff050607};
const juce::Colour panel      {0xff090c0a};
const juce::Colour raised     {0xff101612};
const juce::Colour line       {0xff223127};
const juce::Colour bone       {0xfff6fff8}; // white, not ivory
const juce::Colour boneDim    {0xffc1cbc3}; // white at lower emphasis
const juce::Colour accent     {0xff39ff14}; // Skell Key signature neon
const juce::Colour onInk      {0xff050807};
const juce::Colour offRed     {0xffff5c61};

juce::Font labelFont(float size) {
    return juce::Font(juce::FontOptions(size, juce::Font::bold));
}

// User-supplied emblem; decode once on the UI thread, preserving transparency.
void drawSkullMark(juce::Graphics& g, float x, float y) {
    static const auto icon = [] {
        juce::MemoryOutputStream decoded;
        if (!juce::Base64::convertFromBase64(decoded, skellcast::iconPngBase64))
            return juce::Image{};
        return juce::ImageFileFormat::loadFrom(decoded.getData(), decoded.getDataSize());
    }();
    if (icon.isValid()) {
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImageWithin(icon, static_cast<int>(x), static_cast<int>(y), 29, 29,
                          juce::RectanglePlacement::centred);
    }
}

// Low-profile, host-independent corner grip; it uses the editor's real constrainer.
class SkellCastCorner final : public juce::ResizableCornerComponent {
public:
    using juce::ResizableCornerComponent::ResizableCornerComponent;
    void paint(juce::Graphics& g) override {
        const float w = static_cast<float>(getWidth()), h = static_cast<float>(getHeight());
        g.setColour(accent.withAlpha(isMouseOverOrDragging() ? 0.85f : 0.42f));
        for (float length : {4.0f, 7.0f, 10.0f})
            g.drawLine(w - length - 2.0f, h - 2.0f, w - 2.0f, h - length - 2.0f, 1.0f);
    }
    void mouseEnter(const juce::MouseEvent& e) override {
        juce::ResizableCornerComponent::mouseEnter(e); repaint();
    }
    void mouseExit(const juce::MouseEvent& e) override {
        juce::ResizableCornerComponent::mouseExit(e); repaint();
    }
};

// Flat square cards and short corner details echo the Skell Key UI.
void drawBonePanel(juce::Graphics& g, juce::Rectangle<float> r) {
    g.setColour(panel);
    g.fillRect(r);
    g.setColour(line);
    g.drawRect(r, 1.0f);
    const float arm = 6.0f;
    juce::Path corner;
    corner.startNewSubPath(r.getX(), r.getY() + arm);
    corner.lineTo(r.getX(), r.getY());
    corner.lineTo(r.getX() + arm, r.getY());
    corner.startNewSubPath(r.getRight() - arm, r.getY());
    corner.lineTo(r.getRight(), r.getY());
    corner.lineTo(r.getRight(), r.getY() + arm);
    corner.startNewSubPath(r.getX(), r.getBottom() - arm);
    corner.lineTo(r.getX(), r.getBottom());
    corner.lineTo(r.getX() + arm, r.getBottom());
    corner.startNewSubPath(r.getRight() - arm, r.getBottom());
    corner.lineTo(r.getRight(), r.getBottom());
    corner.lineTo(r.getRight(), r.getBottom() - arm);
    g.setColour(boneDim.withAlpha(0.70f));
    g.strokePath(corner, juce::PathStrokeType(1.1f));
}
} // namespace

SkellCastPowerButton::SkellCastPowerButton() : juce::Button("Share audio") {
    setClickingTogglesState(true);
    setTooltip("Send FL Studio audio to the selected Windows output (ON/OFF)");
}

void SkellCastPowerButton::paintButton(juce::Graphics& g, bool highlighted, bool pressed) {
    const bool active = getToggleState();
    const auto light = active ? accent : offRed;
    const auto bounds = getLocalBounds().toFloat().reduced(0.5f);
    g.setColour(pressed ? raised.darker(0.14f) : (highlighted ? raised.brighter(0.10f) : raised));
    g.fillRect(bounds);
    g.setColour(active ? accent.withAlpha(0.68f) : line);
    g.drawRect(bounds, 1.0f);
    if (active) {
        // A single quiet accent line, not a bright illuminated frame.
        g.setColour(accent);
        g.fillRect(bounds.getX(), bounds.getY(), 2.0f, bounds.getHeight());
        g.setColour(accent.withAlpha(0.13f));
        g.drawRect(bounds.expanded(1.0f), 1.0f);
    }

    const float cx = bounds.getX() + 28.0f;
    const float cy = bounds.getCentreY();
    g.setGradientFill(juce::ColourGradient(
        light.withAlpha(active ? 0.24f : 0.13f), cx, cy,
        light.withAlpha(0.0f), cx + 18.0f, cy + 18.0f, true));
    g.fillEllipse(cx - 18.0f, cy - 18.0f, 36.0f, 36.0f);
    g.setColour(light);
    g.fillEllipse(cx - 7.0f, cy - 7.0f, 14.0f, 14.0f);

    g.setColour(boneDim);
    g.setFont(labelFont(9.5f));
    g.drawText("AUDIO SHARING", 58, 7, getWidth() - 68, 14,
               juce::Justification::centredLeft);
    g.setColour(active ? accent : bone);
    g.setFont(labelFont(24.0f));
    g.drawText(active ? "ON" : "OFF", 58, 22, getWidth() - 68, 32,
               juce::Justification::centredLeft);
}

SkellCastDestinationSwitch::SkellCastDestinationSwitch() : juce::Button("Output destination") {
    setClickingTogglesState(true);
    setTooltip("CABLE: VB-CABLE for Discord; SPARE: auto-detected separate Windows output for OBS");
}

void SkellCastDestinationSwitch::paintButton(juce::Graphics& g, bool highlighted, bool pressed) {
    const auto full = getLocalBounds().toFloat().reduced(0.5f);
    const bool spare = getToggleState();
    g.setColour(panel);
    g.fillRect(full);
    g.setColour(line);
    g.drawRect(full, 1.0f);
    const auto middle = full.getCentreX();
    auto choice = spare ? full.withLeft(middle) : full.withRight(middle);
    choice = choice.reduced(2.0f);
    g.setColour(accent.withAlpha(pressed ? 0.85f : (highlighted ? 0.78f : 0.67f)));
    g.fillRect(choice);

    const int half = getWidth() / 2;
    g.setFont(labelFont(11.0f));
    g.setColour(spare ? boneDim : onInk);
    g.drawText("CABLE", 0, 0, half, getHeight(), juce::Justification::centred);
    g.setColour(spare ? onInk : boneDim);
    g.drawText("SPARE", half, 0, getWidth() - half, getHeight(),
               juce::Justification::centred);
}

SkellCastEditor::SkellCastEditor(SkellCastProcessor& p)
    : juce::AudioProcessorEditor(&p), processor_(p) {
    addAndMakeVisible(layout_);
    layout_.setInterceptsMouseClicks(false, true);
    layout_.addAndMakeVisible(powerButton_);
    layout_.addAndMakeVisible(destinationSwitch_);
    sendAttachment_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        p.state, "send", powerButton_);
    destinationAttachment_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        p.state, "desktop", destinationSwitch_);
    setResizable(true, false);
    setResizeLimits(204, 159, 816, 636);
    getConstrainer()->setFixedAspectRatio(272.0 / 212.0);
    corner_ = std::make_unique<SkellCastCorner>(this, getConstrainer());
    addAndMakeVisible(*corner_);
    setSize(245, 191); // 90% of the original logical dimensions, rounded.
    startTimerHz(5);
}

void SkellCastEditor::timerCallback() {
    const int y = juce::roundToInt(getHeight() * (176.0f / 212.0f));
    repaint(0, y, getWidth(), getHeight() - y);
}

void SkellCastEditor::resized() {
    layout_.setBounds(0, 0, 272, 212);
    layout_.setTransform(juce::AffineTransform::scale(getWidth() / 272.0f, getHeight() / 212.0f));
    powerButton_.setBounds(14, 65, 244, 61);
    destinationSwitch_.setBounds(14, 153, 244, 27);
    if (corner_) corner_->setBounds(getWidth() - 15, getHeight() - 15, 15, 15);
}

void SkellCastEditor::paint(juce::Graphics& g) {
    g.fillAll(background);
    g.addTransform(juce::AffineTransform::scale(getWidth() / 272.0f, getHeight() / 212.0f));
    drawBonePanel(g, juce::Rectangle<float>(0, 0, 272, 212).reduced(6.0f));

    drawSkullMark(g, 13.0f, 15.0f);

    // Shape the title as ONE word with natural font spacing.
    // Colour the first five glyphs white and the final four green.
    // No split text boxes, manual gap or extra kerning at the transition.
    juce::GlyphArrangement title;
    title.addLineOfText(labelFont(21.0f), "SKELLCAST", 48.0f, 36.0f);
    for (int i = 0; i < title.getNumGlyphs(); ++i) {
        g.setColour(i < 5 ? bone : accent);
        title.getGlyph(i).draw(g);
    }

    g.setFont(labelFont(9.0f));
    g.setColour(boneDim);
    g.drawText("STREAM / SHARE", 49, 43, 208, 13,
               juce::Justification::centredLeft);

    g.setColour(boneDim);
    g.setFont(labelFont(9.0f));
    g.drawText("OUTPUT", 15, 134, 242, 15, juce::Justification::centredLeft);

    const auto status = processor_.outputDeviceStatus();
    juce::String label("AUTO DETECT");
    juce::Colour colour = boneDim;
    if (powerButton_.getToggleState()) {
        switch (status.state) {
            case DirectCableOutput::DeviceState::Connected:
                label = "AUTO: " + juce::String(status.name.c_str());
                colour = accent;
                break;
            case DirectCableOutput::DeviceState::NotFound:
            case DirectCableOutput::DeviceState::Error:
                label = juce::String(status.name.c_str());
                colour = offRed;
                break;
            case DirectCableOutput::DeviceState::Off:
            case DirectCableOutput::DeviceState::Searching:
                label = "AUTO: DETECTING";
                break;
        }
    }
    g.setColour(colour);
    g.fillEllipse(16.0f, 191.0f, 5.0f, 5.0f);
    g.setFont(labelFont(9.0f));
    g.drawFittedText(label, 28, 185, 224, 17,
                     juce::Justification::centredLeft, 1, 0.65f);
}
