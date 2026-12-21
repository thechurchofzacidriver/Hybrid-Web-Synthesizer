#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <vector>

class ChromaAudioProcessor final : public juce::AudioProcessor
{
public:
    ChromaAudioProcessor();
    ~ChromaAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "CHROMA Hybrid Synth"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Microtonal tuning bridge (128-entry Hz table updated from WebView .scl loader)
    void setTuningTable (const std::array<float, 128>& table);
    void clearTuningTable();

    // Note injection from WebView virtual keyboard / MPE Ribbon
    void queueNoteOn (int note, float velocity);
    void queueNoteOff (int note);
    // Drum kit trigger from WebView UI (0=kick, 1=snare, 2=clap, 3=chat, 4=ohat)
    void queueDrum (int drumId, float velocity);

private:
    static constexpr int kMaxVoices = 16;
    static constexpr int kTableSize = 1024;
    static constexpr int kNumShapes = 8;
    static constexpr int kNumPartials = 8;

    struct FMOp
    {
        double phase = 0.0;
        float env = 0.0f;
        float out = 0.0f;
        float prevOut = 0.0f;
    };

    struct ModalPartial
    {
        float y1 = 0.0f;
        float y2 = 0.0f;
    };

    struct Voice
    {
        bool active = false;
        bool releasing = false;
        int note = 60;
        float velocity = 0.0f;
        uint64_t age = 0;

        // Per-voice glide / portamento
        float logFreq = 0.0f;
        float targetLogFreq = 0.0f;

        // Engine A: 6-Operator FM
        std::array<FMOp, 6> ops;
        float fmEnv = 0.0f;

        // Engine B: Wavetable & Virtual Analog (dual-osc unison for stereo width)
        double wtPhase = 0.0;
        double wtPhase2 = 0.0;
        double vaPhase = 0.0;
        double vaPhase2 = 0.0;
        double subPhase = 0.0;
        float ebEnv = 0.0f;
        float ebSide = 0.0f;

        // Engine B: 8-Partial Modal Physical Resonator
        std::array<ModalPartial, kNumPartials> partials;
        float modalBurst = 0.0f;
        float modalExcLp = 0.0f;

        // Per-voice SVF filter
        juce::dsp::StateVariableTPTFilter<float> filter;
    };

    void buildWavetables();
    float readWavetable (int bank, float pos, double phase) const noexcept;
    float evalLFO (int wave, double phase) const noexcept;
    float evalFM6 (Voice& v, int algo, float freq, float fmIndex, float fb, float ratioScale, float modEnv) noexcept;
    float evalModal (Voice& v, float freq, int excType, float decay, float geo, float damp, float bright) noexcept;
    float evalWavetable (Voice& v, float freq, float pos, float morph, float fold, float detuneCents) noexcept;
    float evalAnalog (Voice& v, float freq, float pwm, float subLevel, float detuneCents) noexcept;
    void triggerDrum (int drumId, float velocity) noexcept;
    float renderDrums (float drumLevel) noexcept;

    float noteToFreq (int note) const noexcept;
    void triggerNote (int note, float velocity);
    void releaseNote (int note);

    std::array<Voice, kMaxVoices> voices;
    uint64_t voiceCounter = 0;
    double sr = 44100.0;
    float pitchBendSemis = 0.0f;
    float lastLogFreq = 0.0f;
    bool hasLastNote = false;
    double lfo1Phase = 0.0;
    bool lfo1RetrigPending = false;
    uint32_t noiseSeed = 0x12345678u;

    inline float nextNoise() noexcept
    {
        noiseSeed = noiseSeed * 1664525u + 1013904223u;
        return ((float) (noiseSeed >> 8) / 8388608.0f) - 1.0f;
    }

    // Dual-bank 8-shape wavetables (matched to CHROMA web Engine B)
    std::array<std::array<std::array<float, kTableSize + 1>, kNumShapes>, 2> wtTables {};

    // Microtonal tuning table
    std::atomic<bool> hasCustomTuning { false };
    std::array<float, 128> tuningTable {};

    // Thread-safe MIDI queue from WebView UI
    juce::CriticalSection uiMidiLock;
    juce::MidiBuffer uiMidiQueue;

    // 5-voice synthesized drum kit (matched to CHROMA web drums)
    struct DrumVoice
    {
        bool active = false;
        int type = 0; // 0=kick, 1=snare, 2=clap, 3=chat, 4=ohat
        float time = 0.0f;
        float amp = 0.0f;
        float vel = 1.0f;
        double phase = 0.0;
        float filtState = 0.0f;
        float filtState2 = 0.0f;
    };
    static constexpr int kMaxDrums = 8;
    std::array<DrumVoice, kMaxDrums> drumVoices;

    // Master FX: Stereo Chorus -> Ping-Pong Tape Delay -> Stereo Reverb
    juce::dsp::Chorus<float> chorus;
    juce::dsp::Reverb reverb;
    std::vector<float> delayL, delayR;
    int delayWrite = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChromaAudioProcessor)
};
