#pragma once
#include "PluginProcessor.h"
#include "GeneratedParams.h"
#include <juce_gui_extra/juce_gui_extra.h>
#include <array>
#include <atomic>

class ChromaAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                         private juce::AudioProcessorValueTreeState::Listener,
                                         private juce::Timer
{
public:
    explicit ChromaAudioProcessorEditor (ChromaAudioProcessor&);
    ~ChromaAudioProcessorEditor() override;

    void resized() override;

private:
    void parameterChanged (const juce::String& parameterID, float newValue) override;
    void timerCallback() override;
    juce::var buildFullStateObject() const;

    ChromaAudioProcessor& audioProcessor;
    std::unique_ptr<juce::WebBrowserComponent> webView;
    std::array<std::atomic<bool>, ChromaParams::kNumParams> dirtyFlags {};

    static std::optional<juce::WebBrowserComponent::Resource> serveWebResource (const juce::String& url);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChromaAudioProcessorEditor)
};
