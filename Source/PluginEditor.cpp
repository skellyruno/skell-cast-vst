#include "PluginEditor.h"
#include "SkellCastIcon.h"

namespace {
// Final Skellcast skin: midnight black, white labels, signature neon green.
const juce::Colour background {0xff040505};
const juce::Colour raised     {0xff1a1e1b};
const juce::Colour line       {0xff2c342e};
const juce::Colour bone       {0xfff6fff8}; // white, not ivory
const juce::Colour boneDim    {0xffc1cbc3}; // white at lower emphasis
const juce::Colour accent     {0xff39ff14}; // Skell Key signature neon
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
        auto im = juce::ImageFileFormat::loadFrom(decoded.getData(), decoded.getDataSize());
        if (!im.isValid()) return im;
        im = im.convertedToFormat(juce::Image::ARGB);
        for (int y = 0; y < im.getHeight(); ++y)
            for (int x = 0; x < im.getWidth(); ++x) {
                const auto c = im.getPixelAt(x, y);
                if (c.getAlpha() != 0)
                    im.setPixelAt(x, y, juce::Colour(c.getRed(), static_cast<juce::uint8>(juce::jmin(255, juce::roundToInt(c.getGreen() * 1.12f + 8.0f))), c.getBlue(), c.getAlpha()));
            }
        return im;
    }();
    if (icon.isValid()) {
        const juce::Graphics::ScopedSaveState save(g);
        g.setOpacity(1.0f);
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
        g.addTransform(juce::AffineTransform::scale(getWidth() / 15.0f, getHeight() / 15.0f));
        constexpr float w = 15.0f, h = 15.0f;
        g.setColour(accent.withAlpha(isMouseOverOrDragging() ? 0.85f : 0.28f));
        for (float length : {3.0f, 6.0f})
            g.drawLine(w - length - 7.0f, h - 7.0f, w - 7.0f, h - length - 7.0f, 1.0f);
    }
    void mouseEnter(const juce::MouseEvent& e) override {
        juce::ResizableCornerComponent::mouseEnter(e); repaint();
    }
    void mouseExit(const juce::MouseEvent& e) override {
        juce::ResizableCornerComponent::mouseExit(e); repaint();
    }
};

// Cache the subtle graphite grain once, off the audio thread.
const juce::Image& chassisGrain() {
    static const auto image = [] {
        juce::Image im(juce::Image::ARGB, 260, 200, true);
        juce::Random rng(0x534b454c4cLL);
        for (int y = 0; y < im.getHeight(); ++y)
            for (int x = 0; x < im.getWidth(); ++x)
                im.setPixelAt(x, y, juce::Colours::white.withAlpha(static_cast<float>(rng.nextInt(9)) / 255.0f));
        return im;
    }();
    return image;
}

void drawBonePanel(juce::Graphics& g, juce::Rectangle<float> r) {
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff141715), r.getX(), r.getY(), background, r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle(r, 4.0f);
    {
        const juce::Graphics::ScopedSaveState save(g);
        juce::Path mask; mask.addRoundedRectangle(r, 4.0f);
        g.reduceClipRegion(mask);
        g.setOpacity(0.48f);
        g.drawImage(chassisGrain(), r);
    }
    g.setColour(line);
    g.drawRoundedRectangle(r.reduced(0.5f), 4.0f, 1.0f);
    g.setColour(juce::Colours::white.withAlpha(0.055f));
    g.drawHorizontalLine(juce::roundToInt(r.getY()+2.0f), r.getX()+5.0f, r.getRight()-5.0f);
}

void recessedWell(juce::Graphics& g, juce::Rectangle<float> r, float radius) {
    g.setColour(juce::Colours::black.withAlpha(0.8f));
    g.fillRoundedRectangle(r, radius);
    g.setColour(line);
    g.drawRoundedRectangle(r.reduced(0.5f), radius, 1.0f);
    g.setColour(juce::Colours::white.withAlpha(0.06f));
    g.drawHorizontalLine(juce::roundToInt(r.getBottom()-1.0f), r.getX()+radius, r.getRight()-radius);
}
} // namespace

SkellCastAnimatedButton::SkellCastAnimatedButton(const juce::String& name) : juce::Button(name) {}

void SkellCastAnimatedButton::buttonStateChanged() {
    const float next = getToggleState() ? 1.0f : 0.0f;
    if (next == target_) return;
    target_ = next;
    if (!isShowing()) {
        position_ = target_;
        stopTimer();
    } else {
        beganAt_ = juce::Time::getMillisecondCounterHiRes();
        start_ = position_;
        startTimerHz(60);
    }
    repaint();
}

void SkellCastAnimatedButton::timerCallback() {
    const float t = juce::jlimit(0.0f, 1.0f, static_cast<float>((juce::Time::getMillisecondCounterHiRes() - beganAt_) / 140.0));
    position_ = start_ + (target_ - start_) * t * t * (3.0f - 2.0f * t);
    if (t >= 1.0f || !isShowing()) {
        position_ = target_;
        stopTimer();
    }
    repaint();
}

SkellCastPowerButton::SkellCastPowerButton() : SkellCastAnimatedButton("Share audio") {
    setClickingTogglesState(true);
    setTooltip("Send FL Studio audio to the selected Windows output (ON/OFF)");
}

void SkellCastPowerButton::paintButton(juce::Graphics& g, bool highlighted, bool pressed) {
    const bool active = getToggleState();
    const auto light = offRed.interpolatedWith(accent, visualPosition());
    const auto bounds = getLocalBounds().toFloat().reduced(0.5f);
    recessedWell(g, bounds, 4.0f);
    const auto face = bounds.reduced(2.0f);
    const auto top = pressed ? raised.darker(0.3f) : raised.brighter(highlighted ? 0.28f : 0.10f);
    g.setGradientFill(juce::ColourGradient(top, face.getX(), face.getY(), juce::Colour(0xff0a0d0b), face.getX(), face.getBottom(), false));
    g.fillRoundedRectangle(face, 3.0f);
    g.setColour(juce::Colours::white.withAlpha(0.095f));
    g.drawRoundedRectangle(face, 3.0f, 0.7f);
    g.setColour(light.withAlpha(0.20f + visualPosition() * 0.62f));
    g.fillRoundedRectangle(face.getX()+1.0f, face.getY()+8.0f, 1.6f, face.getHeight()-16.0f, 0.7f);

    const float cx = bounds.getX()+28.0f, cy = bounds.getCentreY();
    const auto bezel = juce::Rectangle<float>(22.0f,22.0f).withCentre({cx,cy});
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff050605), cx, bezel.getY(), juce::Colour(0xff3c443e), cx, bezel.getBottom(), false));
    g.fillEllipse(bezel);
    g.setColour(juce::Colour(0xff020302));
    g.fillEllipse(bezel.reduced(2.2f));
    g.setGradientFill(juce::ColourGradient(light.withAlpha(0.14f + visualPosition()*0.16f), cx, cy, light.withAlpha(0.0f), cx+20.0f, cy, true));
    g.fillEllipse(cx-20.0f,cy-20.0f,40.0f,40.0f);
    const auto lens = bezel.reduced(4.4f);
    auto gradient = juce::ColourGradient(light.brighter(0.34f), cx-2.5f, cy-3.5f, light.darker(0.43f), cx+4.0f, cy+6.0f, false);
    gradient.addColour(0.46, light);
    g.setGradientFill(gradient);
    g.fillEllipse(lens);
    g.setColour(juce::Colours::white.withAlpha(0.38f));
    g.fillEllipse(cx-3.4f,cy-4.2f,5.1f,2.4f);
    g.setColour(light.withAlpha(0.8f));
    g.drawEllipse(lens, 0.65f);

    g.setColour(boneDim);
    g.setFont(labelFont(9.0f));
    g.drawText("AUDIO SHARING", 58, 8, getWidth() - 68, 14,
               juce::Justification::centredLeft);
    g.setColour(active ? accent : bone);
    g.setFont(labelFont(24.0f));
    g.drawText(active ? "ON" : "OFF", 58, 22, getWidth() - 68, 32,
               juce::Justification::centredLeft);
}

SkellCastDestinationSwitch::SkellCastDestinationSwitch() : SkellCastAnimatedButton("Output destination") {
    setClickingTogglesState(true);
    setTooltip("CABLE: VB-CABLE for Discord; SPARE: auto-detected separate Windows output for OBS");
}

void SkellCastDestinationSwitch::paintButton(juce::Graphics& g, bool highlighted, bool pressed) {
    const auto full = getLocalBounds().toFloat().reduced(0.5f);
    const bool spare = getToggleState();
    recessedWell(g, full, 3.0f);
    const auto track = full.reduced(2.5f);
    const float halfWidth = track.getWidth() * 0.5f;
    const auto choice = juce::Rectangle<float>(halfWidth-1.5f, track.getHeight())
        .withPosition(track.getX()+visualPosition()*(halfWidth+1.5f), track.getY());
    const auto cap = pressed ? juce::Colour(0xff203322) : juce::Colour(highlighted ? 0xff304333 : 0xff29372b);
    g.setGradientFill(juce::ColourGradient(cap, choice.getX(), choice.getY(), juce::Colour(0xff111d13), choice.getX(), choice.getBottom(), false));
    g.fillRoundedRectangle(choice, 2.0f);
    g.setColour(accent.withAlpha(0.29f));
    g.drawRoundedRectangle(choice.reduced(0.4f), 2.0f, 0.8f);
    g.setColour(accent.withAlpha(0.88f));
    g.fillRoundedRectangle(choice.getX()+8.0f, choice.getBottom()-2.2f, choice.getWidth()-16.0f, 1.1f, 0.5f);
    // Text follows the parameter immediately; the slide is purely visual.
    const int half = getWidth() / 2;
    g.setFont(labelFont(10.5f));
    g.setColour(spare ? boneDim : accent);
    g.drawText("CABLE", 0, 0, half, getHeight()-1, juce::Justification::centred);
    g.setColour(spare ? accent : boneDim);
    g.drawText("SPARE", half, 0, getWidth()-half, getHeight()-1, juce::Justification::centred);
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
    const int grip = juce::jmax(15, juce::roundToInt(getWidth() * (15.0f / 245.0f)));
    if (corner_) corner_->setBounds(getWidth() - grip, getHeight() - grip, grip, grip);
}

void SkellCastEditor::paint(juce::Graphics& g) {
    g.fillAll(background);
    g.addTransform(juce::AffineTransform::scale(getWidth() / 272.0f, getHeight() / 212.0f));
    drawBonePanel(g, juce::Rectangle<float>(0, 0, 272, 212).reduced(6.0f));

    drawSkullMark(g, 14.0f, 15.0f);

    // Shape the title as ONE word with natural font spacing.
    // Colour the first five glyphs white and the final four green.
    // No split text boxes, manual gap or extra kerning at the transition.
    juce::GlyphArrangement title;
    title.addLineOfText(labelFont(20.5f), "SKELLCAST", 48.0f, 36.0f);
    for (int i = 0; i < title.getNumGlyphs(); ++i) {
        g.setColour(i < 5 ? bone : accent);
        title.getGlyph(i).draw(g);
    }

    g.setFont(labelFont(8.5f));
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
    g.setColour(line.withAlpha(0.65f));
    g.drawHorizontalLine(183, 15.0f, 257.0f);
    g.setColour(colour);
    g.fillEllipse(16.0f, 191.0f, 5.0f, 5.0f);
    g.setFont(labelFont(9.0f));
    g.drawFittedText(label, 28, 185, 224, 17,
                     juce::Justification::centredLeft, 1, 0.65f);
}
