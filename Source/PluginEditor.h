#pragma once
#include "PluginProcessor.h"
#include <juce_gui_extra/juce_gui_extra.h>

class ChromaAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit ChromaAudioProcessorEditor (ChromaAudioProcessor&);
    ~ChromaAudioProcessorEditor() override = default;

    void resized() override;

private:
    ChromaAudioProcessor& audioProcessor;
    std::unique_ptr<juce::WebBrowserComponent> webView;

    static std::optional<juce::WebBrowserComponent::Resource> serveWebResource (const juce::String& url);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChromaAudioProcessorEditor)
};
