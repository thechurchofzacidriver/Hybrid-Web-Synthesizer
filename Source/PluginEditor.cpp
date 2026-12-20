#include "PluginEditor.h"
#include "BinaryData.h"

namespace
{
std::vector<std::byte> toBytes (const char* data, int size)
{
    std::vector<std::byte> out ((size_t) size);
    std::memcpy (out.data(), data, (size_t) size);
    return out;
}
}

std::optional<juce::WebBrowserComponent::Resource> ChromaAudioProcessorEditor::serveWebResource (const juce::String& url)
{
    const auto path = url == "/" ? juce::String ("/index.html") : url;
    if (path == "/index.html")
        return juce::WebBrowserComponent::Resource { toBytes (BinaryData::index_html, BinaryData::index_htmlSize), "text/html; charset=utf-8" };
    if (path == "/manifest.json")
        return juce::WebBrowserComponent::Resource { toBytes (BinaryData::manifest_json, BinaryData::manifest_jsonSize), "application/json" };
    if (path == "/sw.js")
        return juce::WebBrowserComponent::Resource { toBytes (BinaryData::sw_js, BinaryData::sw_jsSize), "application/javascript" };
    return std::nullopt;
}

ChromaAudioProcessorEditor::ChromaAudioProcessorEditor (ChromaAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    auto opts = juce::WebBrowserComponent::Options {}
        .withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
        .withWinWebView2Options (juce::WebBrowserComponent::Options::WinWebView2 {}.withUserDataFolder (
            juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("CHROMA_WebView2")))
        .withNativeIntegrationEnabled()
        .withResourceProvider ([] (const auto& url) { return serveWebResource (url); })
        .withNativeFunction ("noteOn", [this] (const auto& args, auto complete) {
            if (args.size() >= 2)
                audioProcessor.queueNoteOn ((int) args[0], (float) args[1]);
            complete ({});
        })
        .withNativeFunction ("noteOff", [this] (const auto& args, auto complete) {
            if (args.size() >= 1)
                audioProcessor.queueNoteOff ((int) args[0]);
            complete ({});
        })
        .withNativeFunction ("setParam", [this] (const auto& args, auto complete) {
            if (args.size() >= 2)
            {
                const juce::String id = args[0].toString();
                if (auto* param = audioProcessor.apvts.getParameter (id))
                    param->setValueNotifyingHost (param->convertTo0to1 ((float) args[1]));
            }
            complete ({});
        })
        .withNativeFunction ("setTuning", [this] (const auto& args, auto complete) {
            if (args.size() == 1 && args[0].isArray() && args[0].getArray()->size() == 128)
            {
                std::array<float, 128> tbl {};
                for (int i = 0; i < 128; ++i)
                    tbl[(size_t) i] = (float) (*args[0].getArray())[i];
                audioProcessor.setTuningTable (tbl);
            }
            else
            {
                audioProcessor.clearTuningTable();
            }
            complete ({});
        });

    webView = std::make_unique<juce::WebBrowserComponent> (opts);
    addAndMakeVisible (*webView);
    webView->goToURL (juce::WebBrowserComponent::getResourceProviderRoot());

    setSize (1220, 820);
    setResizable (true, true);
    setResizeLimits (860, 600, 1920, 1200);
}

void ChromaAudioProcessorEditor::resized()
{
    if (webView != nullptr)
        webView->setBounds (getLocalBounds());
}
