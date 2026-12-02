#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
class VocalStudioProAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
 explicit VocalStudioProAudioProcessorEditor(VocalStudioProAudioProcessor&);
 void paint(juce::Graphics&) override; void resized() override;
private:
 VocalStudioProAudioProcessor& processor;
 juce::TabbedComponent tabs{juce::TabbedButtonBar::TabsAtTop};
 juce::Component pitchPage,eqPage,fxPage,syncPage;
 juce::Label title,note,bpm,status;
 juce::ComboBox key,scale,division;
 std::array<juce::Slider,8> frequency,gain,q;
 std::array<juce::Label,8> bandLabels;
 juce::Slider revMix,revRoom,revDamp,delayMix,delayFeedback,delayTime;
 juce::ToggleButton revOn{"REVERB ON"},delayOn{"DELAY ON"},syncOn{"SYNC TO HOST"};
 std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliders;
 std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> combos;
 std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttons;
 void timerCallback() override; void style(juce::Slider&);
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VocalStudioProAudioProcessorEditor)
};
