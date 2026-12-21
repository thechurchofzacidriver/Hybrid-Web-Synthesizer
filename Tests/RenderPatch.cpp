#include "../Source/PluginProcessor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
#include <iostream>

int main (int argc, char* argv[])
{
    const juce::String outPath = argc > 1 ? juce::String (argv[1]) : juce::String ("cpp_render.wav");
    constexpr double sampleRate = 44100.0;
    constexpr int blockSize = 512;
    constexpr int totalSeconds = 2;
    constexpr int totalSamples = (int) (sampleRate * totalSeconds);

    ChromaAudioProcessor proc;
    proc.prepareToPlay (sampleRate, blockSize);

    juce::AudioBuffer<float> full (2, totalSamples);
    full.clear();

    juce::AudioBuffer<float> block (2, blockSize);
    juce::MidiBuffer midi;

    for (int pos = 0; pos < totalSamples; pos += blockSize)
    {
        const int n = std::min (blockSize, totalSamples - pos);
        block.setSize (2, n, false, false, true);
        block.clear();
        midi.clear();

        if (pos == 0)
            midi.addEvent (juce::MidiMessage::noteOn (1, 60, (float) 0.85f), 0);
        if (pos <= (int) sampleRate && pos + n > (int) sampleRate)
            midi.addEvent (juce::MidiMessage::noteOff (1, 60), (int) sampleRate - pos);

        proc.processBlock (block, midi);

        full.copyFrom (0, pos, block, 0, 0, n);
        full.copyFrom (1, pos, block, 1, 0, n);
    }

    juce::File outFile (outPath);
    outFile.deleteFile();
    std::unique_ptr<juce::FileOutputStream> stream (outFile.createOutputStream());
    if (stream == nullptr)
    {
        std::cerr << "Failed to open output file: " << outPath << "\n";
        return 1;
    }

    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> writer (wav.createWriterFor (stream.get(), sampleRate, 2, 16, {}, 0));
    if (writer == nullptr)
    {
        std::cerr << "Failed to create WAV writer\n";
        return 1;
    }
    stream.release();
    writer->writeFromAudioSampleBuffer (full, 0, totalSamples);
    std::cout << "Rendered " << totalSamples << " stereo samples to " << outPath << "\n";
    return 0;
}
