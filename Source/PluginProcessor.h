#pragma once
#include <JuceHeader.h>
#include <array>
#include <vector>

class VocalStudioProAudioProcessor final : public juce::AudioProcessor
{
public:
    VocalStudioProAudioProcessor();
    ~VocalStudioProAudioProcessor() override = default;
    void prepareToPlay(double, int) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    float getHostBpm() const noexcept { return hostBpm.load(); }
    int getDetectedNote() const noexcept { return detectedNote.load(); }
    int getTargetNote() const noexcept { return targetNote.load(); }
    float getPitchConfidence() const noexcept { return pitchConfidence.load(); }
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    static constexpr int bands = 8;
    using Filter = juce::dsp::IIR::Filter<float>;
    std::array<std::array<Filter, bands>, 2> filters;
    juce::dsp::Reverb reverb;
    juce::dsp::Reverb::Parameters reverbParams;
    std::array<std::vector<float>, 2> delayLines;
    std::array<int, 2> delayWrite {0, 0};
    std::vector<float> pitchBuffer;
    int pitchWrite = 0;
    double sampleRate = 44100.0;
    int maxDelay = 1;
    std::atomic<float> hostBpm {120.0f};
    std::atomic<int> detectedNote {-1}, targetNote {-1};
    std::atomic<float> pitchConfidence {0.0f};
    void updateFilters();
    void analysePitch(const juce::AudioBuffer<float>&);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VocalStudioProAudioProcessor)
};
