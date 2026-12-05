#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

// UI-only animation. Parameters update immediately; timers stop at rest.
class SkellCastAnimatedButton : public juce::Button, private juce::Timer {
public:
    explicit SkellCastAnimatedButton(const juce::String& name);
    float visualPosition() const noexcept { return position_; }
private:
    void buttonStateChanged() override;
    void timerCallback() override;
    float position_ = 0.0f, start_ = 0.0f, target_ = 0.0f;
    double beganAt_ = 0.0;
};

class SkellCastPowerButton final : public SkellCastAnimatedButton {
public:
    SkellCastPowerButton();
    void paintButton(juce::Graphics& g, bool highlighted, bool pressed) override;
};

class SkellCastDestinationSwitch final : public SkellCastAnimatedButton {
public:
    SkellCastDestinationSwitch();
    void paintButton(juce::Graphics& g, bool highlighted, bool pressed) override;
};

class SkellCastEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit SkellCastEditor(SkellCastProcessor&);
    ~SkellCastEditor() override = default;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    SkellCastProcessor& processor_;
    juce::Component layout_;
    std::unique_ptr<juce::ResizableCornerComponent> corner_;
    SkellCastPowerButton powerButton_;
    SkellCastDestinationSwitch destinationSwitch_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> sendAttachment_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> destinationAttachment_;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SkellCastEditor)
};
