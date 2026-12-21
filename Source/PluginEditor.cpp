#include "PluginEditor.h"
#include "BinaryData.h"
#include <cmath>

namespace
{
std::vector<std::byte> toBytes (const char* data, int size)
{
    std::vector<std::byte> out ((size_t) size);
    std::memcpy (out.data(), data, (size_t) size);
    return out;
}

int findParamIndex (const juce::String& id) noexcept
{
    for (size_t i = 0; i < ChromaParams::kNumParams; ++i)
        if (id == ChromaParams::kParamIds[i])
            return (int) i;
    return -1;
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

juce::var ChromaAudioProcessorEditor::buildFullStateObject() const
{
    auto* obj = new juce::DynamicObject();
    for (size_t i = 0; i < ChromaParams::kNumParams; ++i)
    {
        const auto id = juce::String (ChromaParams::kParamIds[i]);
        if (auto* param = audioProcessor.apvts.getParameter (id))
            obj->setProperty (id, param->convertFrom0to1 (param->getValue()));
    }
    return juce::var (obj);
}

ChromaAudioProcessorEditor::ChromaAudioProcessorEditor (ChromaAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    for (auto& f : dirtyFlags)
        f.store (false, std::memory_order_relaxed);

    auto opts = juce::WebBrowserComponent::Options {}
        .withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
        .withWinWebView2Options (juce::WebBrowserComponent::Options::WinWebView2 {}.withUserDataFolder (
            juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("CHROMA_WebView2")))
        .withNativeIntegrationEnabled()
        .withResourceProvider ([] (const auto& url) { return serveWebResource (url); })
        .withNativeFunction ("noteOn", [this] (const auto& args, auto complete) {
            if (args.size() >= 2)
                audioProcessor.queueNoteOn ((int) args[0], juce::jlimit (0.0f, 1.0f, (float) args[1]));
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
                const float val = (float) args[1];
                if (std::isfinite (val))
                {
                    if (auto* param = audioProcessor.apvts.getParameter (id))
                        param->setValueNotifyingHost (param->convertTo0to1 (val));
                }
            }
            complete ({});
        })
        .withNativeFunction ("requestFullState", [this] (const auto&, auto complete) {
            complete (buildFullStateObject());
        })
        .withNativeFunction ("triggerDrum", [this] (const auto& args, auto complete) {
            if (args.size() >= 1)
            {
                const juce::String did = args[0].toString();
                const float vel = args.size() >= 2 ? juce::jlimit (0.0f, 1.0f, (float) args[1]) : 0.8f;
                const int idx = did == "kick" ? 0 : (did == "snare" ? 1 : (did == "clap" ? 2 : (did == "chat" ? 3 : (did == "ohat" ? 4 : -1))));
                if (idx >= 0) audioProcessor.queueDrum (idx, vel);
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

    for (size_t i = 0; i < ChromaParams::kNumParams; ++i)
        audioProcessor.apvts.addParameterListener (ChromaParams::kParamIds[i], this);

    startTimerHz (30);

    setSize (1220, 820);
    setResizable (true, true);
    setResizeLimits (860, 600, 1920, 1200);
}

ChromaAudioProcessorEditor::~ChromaAudioProcessorEditor()
{
    stopTimer();
    for (size_t i = 0; i < ChromaParams::kNumParams; ++i)
        audioProcessor.apvts.removeParameterListener (ChromaParams::kParamIds[i], this);
}

void ChromaAudioProcessorEditor::parameterChanged (const juce::String& parameterID, float)
{
    const int idx = findParamIndex (parameterID);
    if (idx >= 0)
        dirtyFlags[(size_t) idx].store (true, std::memory_order_relaxed);
}

void ChromaAudioProcessorEditor::timerCallback()
{
    if (webView == nullptr)
        return;

    juce::DynamicObject::Ptr updates = nullptr;
    for (size_t i = 0; i < ChromaParams::kNumParams; ++i)
    {
        if (dirtyFlags[i].exchange (false, std::memory_order_relaxed))
        {
            const auto id = juce::String (ChromaParams::kParamIds[i]);
            if (auto* param = audioProcessor.apvts.getParameter (id))
            {
                if (updates == nullptr)
                    updates = new juce::DynamicObject();
                updates->setProperty (id, param->convertFrom0to1 (param->getValue()));
            }
        }
    }

    if (updates != nullptr)
        webView->emitEventIfBrowserIsVisible ("chromaParams", juce::var (updates.get()));
}

void ChromaAudioProcessorEditor::resized()
{
    if (webView != nullptr)
        webView->setBounds (getLocalBounds());
}
