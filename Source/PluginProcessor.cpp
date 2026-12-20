#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <algorithm>

static constexpr double kTwoPi = 6.28318530717958647692;

static float wtHarmonic (int bank, int sh, int n) noexcept
{
    if (bank == 0)
    {
        switch (sh)
        {
            case 0: return n == 1 ? 1.0f : 0.0f;
            case 1: return (n % 2) ? ((n % 4 == 1 ? 1.0f : -1.0f) / float (n * n)) : 0.0f;
            case 2: return 1.0f / float (n);
            case 3: return (n % 2) ? (1.0f / float (n)) : 0.0f;
            case 4: return std::sin (n * 3.14159265f * 0.25f) / float (n);
            case 5: return std::exp (-std::pow ((n - 3.0f) / 2.0f, 2.0f))
                         + 0.6f * std::exp (-std::pow ((n - 8.0f) / 3.0f, 2.0f))
                         + 0.3f * std::exp (-std::pow ((n - 14.0f) / 4.0f, 2.0f));
            case 6: return (n % 3 == 0 ? 1.0f : 0.3f) / float (n);
            default: return (n == 1 || n == 2 || n == 4 || n == 8) ? (1.0f / float (n)) : 0.0f;
        }
    }
    switch (sh)
    {
        case 0: return n == 1 ? 1.0f : (n == 2 ? 0.5f : 0.0f);
        case 1: return std::exp (-std::pow ((n - 5.0f) / 2.5f, 2.0f))
                     + 0.5f * std::exp (-std::pow ((n - 11.0f) / 3.0f, 2.0f));
        case 2: return (n % 2) ? (1.0f / float (n * n)) : (0.4f / float (n));
        case 3: return std::sin (n * 3.14159265f * 0.4f) / float (n);
        case 4: return (n <= 6 ? 1.0f / float (n) : 0.0f) * (n % 2 ? 1.0f : 0.6f);
        case 5: return std::exp (-std::pow ((n - 2.0f) / 1.5f, 2.0f))
                     + 0.7f * std::exp (-std::pow ((n - 6.0f) / 2.0f, 2.0f))
                     + 0.4f * std::exp (-std::pow ((n - 10.0f) / 2.5f, 2.0f));
        case 6: return (n % 4 == 1 ? 1.0f : 0.2f) / float (n);
        default: return std::exp (-std::pow ((n - 8.0f) / 4.0f, 2.0f));
    }
}

void ChromaAudioProcessor::buildWavetables()
{
    for (int b = 0; b < 2; ++b)
    {
        for (int sh = 0; sh < kNumShapes; ++sh)
        {
            auto& arr = wtTables[(size_t) b][(size_t) sh];
            float mx = 0.0001f;
            for (int x = 0; x < kTableSize; ++x)
            {
                float sum = 0.0f;
                for (int n = 1; n <= 48; ++n)
                {
                    const float a = wtHarmonic (b, sh, n);
                    if (a != 0.0f)
                        sum += a * std::sin ((float) (kTwoPi * n * x / double (kTableSize)));
                }
                arr[(size_t) x] = sum;
                mx = std::max (mx, std::abs (sum));
            }
            for (int x = 0; x < kTableSize; ++x)
                arr[(size_t) x] = (arr[(size_t) x] / mx) * 0.9f;
            arr[(size_t) kTableSize] = arr[0];
        }
    }
}

float ChromaAudioProcessor::readWavetable (int bank, float pos, double phase) const noexcept
{
    const float p = juce::jlimit (0.0f, 1.0f, pos) * float (kNumShapes - 1);
    const int i0 = juce::jlimit (0, kNumShapes - 1, (int) p);
    const int i1 = std::min (kNumShapes - 1, i0 + 1);
    const float fr = p - float (i0);

    const double ph = phase - std::floor (phase);
    const double idx = ph * double (kTableSize);
    const int s0 = juce::jlimit (0, kTableSize - 1, (int) idx);
    const float sf = float (idx - double (s0));

    const auto& t0 = wtTables[(size_t) bank][(size_t) i0];
    const auto& t1 = wtTables[(size_t) bank][(size_t) i1];
    const float a0 = t0[(size_t) s0] + (t0[(size_t) (s0 + 1)] - t0[(size_t) s0]) * sf;
    const float a1 = t1[(size_t) s0] + (t1[(size_t) (s0 + 1)] - t1[(size_t) s0]) * sf;
    return a0 + (a1 - a0) * fr;
}

juce::AudioProcessorValueTreeState::ParameterLayout ChromaAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("master", "Master Volume", 0.0f, 1.0f, 0.78f));

    // Engine A: 6-Operator FM
    p.push_back (std::make_unique<juce::AudioParameterInt> ("algo", "FM Algorithm", 1, 12, 1));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("engALevel", "Engine A Level", 0.0f, 1.0f, 0.85f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("fmIndex", "FM Index", 0.0f, 1.0f, 0.35f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("fmFeedback", "FM Feedback", 0.0f, 1.0f, 0.12f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("fmRatio", "FM Ratio Scale", 0.5f, 4.0f, 1.0f));

    // Engine B: Off / Modal / Wavetable / Analog
    p.push_back (std::make_unique<juce::AudioParameterChoice> ("engBType", "Engine B Mode",
        juce::StringArray { "OFF", "MODAL", "WAVETABLE", "ANALOG" }, 2));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("engBLevel", "Engine B Level", 0.0f, 1.0f, 0.55f));

    // Modal Resonator
    p.push_back (std::make_unique<juce::AudioParameterChoice> ("modalExc", "Modal Exciter",
        juce::StringArray { "STRIKE", "BOW", "AIR" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("modalDecay", "Modal Decay", 0.1f, 4.0f, 1.4f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("modalGeo", "Modal Geometry", 0.0f, 1.0f, 0.3f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("modalDamp", "Modal Damping", 0.0f, 1.0f, 0.4f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("modalBright", "Modal Brightness", 0.0f, 1.0f, 0.6f));

    // Wavetable
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("wtPos", "WT Position", 0.0f, 1.0f, 0.2f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("wtMorph", "WT Morph A/B", 0.0f, 1.0f, 0.3f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("wtFold", "WT Wavefold", 0.0f, 1.0f, 0.15f));

    // Virtual Analog
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("vaPwm", "VA PWM", 0.05f, 0.95f, 0.3f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("subLevel", "Sub Level", 0.0f, 1.0f, 0.18f));

    // Filter + Envelope
    p.push_back (std::make_unique<juce::AudioParameterChoice> ("filterType", "Filter Type",
        juce::StringArray { "LP", "BP", "HP" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("cutoff", "Filter Cutoff",
        juce::NormalisableRange<float> (30.0f, 18000.0f, 0.1f, 0.3f), 3200.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("reso", "Filter Resonance", 0.5f, 12.0f, 1.2f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("drive", "Filter Drive", 0.0f, 1.0f, 0.15f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("attack", "Attack", 0.001f, 2.0f, 0.008f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("release", "Release", 0.01f, 3.0f, 0.35f));

    // Stereo Tape Delay
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("delayMix", "Delay Mix", 0.0f, 1.0f, 0.2f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("delayTime", "Delay Time", 0.05f, 0.8f, 0.28f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> ("delayFb", "Delay Feedback", 0.0f, 0.85f, 0.32f));

    return { p.begin(), p.end() };
}

ChromaAudioProcessor::ChromaAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "CHROMA_PARAMS", createParameterLayout())
{
    buildWavetables();
    for (int i = 0; i < 128; ++i)
        tuningTable[(size_t) i] = 440.0f * std::pow (2.0f, (i - 69) / 12.0f);
}

void ChromaAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 1 };
    for (auto& v : voices)
    {
        v.filter.prepare (spec);
        v.filter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        v.filter.reset();
    }
    const size_t maxDelay = (size_t) std::ceil (sampleRate * 1.0) + 16;
    delayL.assign (maxDelay, 0.0f);
    delayR.assign (maxDelay, 0.0f);
    delayWrite = 0;
}

void ChromaAudioProcessor::releaseResources() {}

bool ChromaAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void ChromaAudioProcessor::setTuningTable (const std::array<float, 128>& table)
{
    tuningTable = table;
    hasCustomTuning.store (true);
}

void ChromaAudioProcessor::clearTuningTable() { hasCustomTuning.store (false); }

void ChromaAudioProcessor::queueNoteOn (int note, float velocity)
{
    const juce::ScopedLock sl (uiMidiLock);
    uiMidiQueue.addEvent (juce::MidiMessage::noteOn (1, juce::jlimit (0, 127, note), velocity), 0);
}

void ChromaAudioProcessor::queueNoteOff (int note)
{
    const juce::ScopedLock sl (uiMidiLock);
    uiMidiQueue.addEvent (juce::MidiMessage::noteOff (1, juce::jlimit (0, 127, note)), 0);
}

float ChromaAudioProcessor::noteToFreq (int note) const noexcept
{
    const int n = juce::jlimit (0, 127, note);
    const float base = hasCustomTuning.load()
        ? tuningTable[(size_t) n]
        : 440.0f * std::pow (2.0f, (n - 69) / 12.0f);
    return base * std::pow (2.0f, pitchBendSemis / 12.0f);
}

void ChromaAudioProcessor::triggerNote (int note, float velocity)
{
    Voice* target = nullptr;
    for (auto& v : voices)
        if (! v.active) { target = &v; break; }
    if (target == nullptr)
    {
        target = &voices[0];
        for (auto& v : voices)
            if (v.age < target->age) target = &v;
    }
    target->active = true;
    target->releasing = false;
    target->note = note;
    target->velocity = juce::jlimit (0.05f, 1.0f, velocity);
    target->age = ++voiceCounter;
    target->fmEnv = 1.0f;
    target->wtPhase = 0.0;
    target->vaPhase = 0.0;
    target->subPhase = 0.0;
    target->modalBurst = 1.0f;
    target->modalExcLp = 0.0f;
    for (auto& op : target->ops) { op.phase = 0.0; op.out = 0.0f; op.prevOut = 0.0f; }
    for (auto& pt : target->partials) { pt.y1 = 0.0f; pt.y2 = 0.0f; }
    target->filter.reset();
}

void ChromaAudioProcessor::releaseNote (int note)
{
    for (auto& v : voices)
        if (v.active && ! v.releasing && v.note == note)
            v.releasing = true;
}

float ChromaAudioProcessor::evalFM6 (Voice& v, int algo, float freq, float fmIndex, float fb, float ratioScale, float modEnv) noexcept
{
    static constexpr std::array<float, 6> kBaseRatios { 1.0f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f };
    const float idx = fmIndex * 3.8f * (0.25f + 0.75f * modEnv);

    auto runOp = [&] (int i, float phaseMod) noexcept -> float
    {
        const double inc = (freq * kBaseRatios[(size_t) i] * (i == 0 ? 1.0f : ratioScale)) / sr;
        v.ops[(size_t) i].phase += inc;
        v.ops[(size_t) i].phase -= std::floor (v.ops[(size_t) i].phase);
        const float y = std::sin ((float) (kTwoPi * v.ops[(size_t) i].phase) + phaseMod);
        v.ops[(size_t) i].prevOut = v.ops[(size_t) i].out;
        v.ops[(size_t) i].out = y;
        return y;
    };

    const float fbMod = fb * 2.4f * v.ops[5].prevOut;
    float o6 = 0, o5 = 0, o4 = 0, o3 = 0, o2 = 0, o1 = 0;

    switch (juce::jlimit (1, 12, algo))
    {
        case 1: // 2OP
            o2 = runOp (1, fb * 2.2f * v.ops[1].prevOut) * idx;
            return runOp (0, o2);
        case 2: // 3STK
            o3 = runOp (2, fb * 2.0f * v.ops[2].prevOut) * idx;
            o2 = runOp (1, o3) * idx;
            return runOp (0, o2);
        case 3: // 4STK
            o4 = runOp (3, fb * 2.0f * v.ops[3].prevOut) * idx;
            o3 = runOp (2, o4) * idx * 0.85f;
            o2 = runOp (1, o3) * idx;
            return runOp (0, o2);
        case 4: // 6STK
            o6 = runOp (5, fbMod) * idx * 0.6f;
            o5 = runOp (4, o6) * idx * 0.7f;
            o4 = runOp (3, o5) * idx * 0.75f;
            o3 = runOp (2, o4) * idx * 0.85f;
            o2 = runOp (1, o3) * idx;
            return runOp (0, o2);
        case 5: // 2x2 parallel pairs
            o2 = runOp (1, fb * 2.0f * v.ops[1].prevOut) * idx;
            o1 = runOp (0, o2);
            o4 = runOp (3, 0.0f) * idx;
            o3 = runOp (2, o4);
            return 0.5f * (o1 + o3);
        case 6: // 3x2 parallel pairs
            o2 = runOp (1, fb * 1.8f * v.ops[1].prevOut) * idx; o1 = runOp (0, o2);
            o4 = runOp (3, 0.0f) * idx;                        o3 = runOp (2, o4);
            o6 = runOp (5, fbMod) * idx;                       o5 = runOp (4, o6);
            return (o1 + o3 + o5) * 0.34f;
        case 7: // 2+4
            o2 = runOp (1, 0.0f) * idx; o1 = runOp (0, o2);
            o6 = runOp (5, fbMod) * idx * 0.7f;
            o5 = runOp (4, o6) * idx * 0.8f;
            o4 = runOp (3, o5) * idx;
            o3 = runOp (2, o4);
            return 0.5f * (o1 + o3);
        case 8: // 2MOD -> 1
            o2 = runOp (1, 0.0f) * idx * 0.7f;
            o3 = runOp (2, fb * 1.8f * v.ops[2].prevOut) * idx * 0.7f;
            return runOp (0, o2 + o3);
        case 9: // 3MOD -> 1
            o2 = runOp (1, 0.0f) * idx * 0.55f;
            o3 = runOp (2, 0.0f) * idx * 0.55f;
            o4 = runOp (3, fb * 1.8f * v.ops[3].prevOut) * idx * 0.55f;
            return runOp (0, o2 + o3 + o4);
        case 10: // FORK
            o4 = runOp (3, fb * 1.8f * v.ops[3].prevOut) * idx;
            o2 = runOp (1, o4) * idx;
            o3 = runOp (2, o4) * idx;
            o1 = runOp (0, o2 + o3);
            return o1;
        case 11: // ADD6 additive organ
            return (runOp (0, fb * 0.4f * v.ops[0].prevOut)
                  + runOp (1, 0.0f) * 0.7f
                  + runOp (2, 0.0f) * 0.5f
                  + runOp (3, 0.0f) * 0.35f
                  + runOp (4, 0.0f) * 0.25f
                  + runOp (5, 0.0f) * 0.18f) * 0.33f;
        default: // 12 DUAL
            o3 = runOp (2, fb * 1.8f * v.ops[2].prevOut) * idx;
            o2 = runOp (1, o3) * idx;
            o1 = runOp (0, o2);
            o6 = runOp (5, fbMod) * idx;
            o5 = runOp (4, o6) * idx;
            o4 = runOp (3, o5);
            return 0.5f * (o1 + o4);
    }
}

float ChromaAudioProcessor::evalModal (Voice& v, float freq, int excType, float decay, float geo, float damp, float bright) noexcept
{
    static constexpr std::array<float, kNumPartials> kHarm { 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f };
    static constexpr std::array<float, kNumPartials> kBell { 1.0f, 2.756f, 5.404f, 8.933f, 13.34f, 18.64f, 24.8f, 31.8f };

    float exc = 0.0f;
    if (excType == 0) // STRIKE
    {
        if (v.modalBurst > 0.002f)
        {
            exc = nextNoise() * v.modalBurst * 0.85f;
            v.modalBurst *= std::exp (-1.0f / (0.0045f * (float) sr));
        }
    }
    else if (excType == 1) // BOW
    {
        exc = nextNoise() * 0.06f * v.ebEnv;
    }
    else // AIR
    {
        const float n = nextNoise();
        v.modalExcLp += (n - v.modalExcLp) * (0.08f + bright * 0.35f);
        exc = v.modalExcLp * 0.14f * v.ebEnv;
    }

    float sum = 0.0f;
    const float nyq = (float) sr * 0.45f;
    for (int i = 0; i < kNumPartials; ++i)
    {
        const float ratio = kHarm[(size_t) i] + (kBell[(size_t) i] - kHarm[(size_t) i]) * geo;
        const float pf = freq * ratio;
        if (pf >= nyq) continue;

        const float dTime = std::max (0.05f, decay / (1.0f + float (i) * damp * 1.35f));
        const float r = std::exp (-3.0f / (dTime * (float) sr));
        const float omega = (float) (kTwoPi * pf / sr);
        const float a1 = -2.0f * r * std::cos (omega);
        const float a2 = r * r;

        auto& pt = v.partials[(size_t) i];
        const float y = exc - a1 * pt.y1 - a2 * pt.y2;
        pt.y2 = pt.y1;
        pt.y1 = y;

        const float gain = std::pow (1.0f / float (i + 1), 1.4f - bright * 0.9f);
        sum += y * gain;
    }
    return sum * 0.35f;
}

float ChromaAudioProcessor::evalWavetable (Voice& v, float freq, float pos, float morph, float fold) noexcept
{
    v.wtPhase += freq / sr;
    v.wtPhase -= std::floor (v.wtPhase);
    const float a = readWavetable (0, pos, v.wtPhase);
    const float b = readWavetable (1, pos, v.wtPhase);
    float y = a + (b - a) * morph;
    if (fold > 0.001f)
    {
        const float g = 1.0f + fold * 3.0f;
        float x = y * g;
        x = std::fmod (x + 1.0f, 4.0f);
        if (x < 0.0f) x += 4.0f;
        y = std::abs (x - 2.0f) - 1.0f;
    }
    return y;
}

float ChromaAudioProcessor::evalAnalog (Voice& v, float freq, float pwm, float subLevel) noexcept
{
    const double dt = freq / sr;
    v.vaPhase += dt;
    v.vaPhase -= std::floor (v.vaPhase);
    v.subPhase += dt * 0.5;
    v.subPhase -= std::floor (v.subPhase);

    auto polyBlep = [dt] (double t) noexcept -> double
    {
        if (t < dt) { t /= dt; return t + t - t * t - 1.0; }
        if (t > 1.0 - dt) { t = (t - 1.0) / dt; return t * t + t + t + 1.0; }
        return 0.0;
    };

    double saw = 2.0 * v.vaPhase - 1.0 - polyBlep (v.vaPhase);
    double sq = (v.vaPhase < pwm ? 1.0 : -1.0) + polyBlep (v.vaPhase) - polyBlep (std::fmod (v.vaPhase + 1.0 - pwm, 1.0));
    float sub = std::sin ((float) (kTwoPi * v.subPhase)) * subLevel;
    return float (saw * 0.45 + sq * 0.35 + sub);
}

void ChromaAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    {
        const juce::ScopedLock sl (uiMidiLock);
        if (! uiMidiQueue.isEmpty())
        {
            midiMessages.addEvents (uiMidiQueue, 0, buffer.getNumSamples(), 0);
            uiMidiQueue.clear();
        }
    }

    for (const auto meta : midiMessages)
    {
        const auto msg = meta.getMessage();
        if (msg.isNoteOn())        triggerNote (msg.getNoteNumber(), msg.getFloatVelocity());
        else if (msg.isNoteOff())  releaseNote (msg.getNoteNumber());
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
            for (auto& v : voices) v.releasing = true;
        else if (msg.isPitchWheel())
            pitchBendSemis = ((msg.getPitchWheelValue() - 8192) / 8192.0f) * 2.0f;
    }

    const float master    = *apvts.getRawParameterValue ("master");
    const int algo        = (int) *apvts.getRawParameterValue ("algo");
    const float engALvl   = *apvts.getRawParameterValue ("engALevel");
    const float fmIndex   = *apvts.getRawParameterValue ("fmIndex");
    const float fmFb      = *apvts.getRawParameterValue ("fmFeedback");
    const float fmRatio   = *apvts.getRawParameterValue ("fmRatio");

    const int engBType    = (int) *apvts.getRawParameterValue ("engBType");
    const float engBLvl   = *apvts.getRawParameterValue ("engBLevel");
    const int modalExc    = (int) *apvts.getRawParameterValue ("modalExc");
    const float mDecay    = *apvts.getRawParameterValue ("modalDecay");
    const float mGeo      = *apvts.getRawParameterValue ("modalGeo");
    const float mDamp     = *apvts.getRawParameterValue ("modalDamp");
    const float mBright   = *apvts.getRawParameterValue ("modalBright");

    const float wtPos     = *apvts.getRawParameterValue ("wtPos");
    const float wtMorph   = *apvts.getRawParameterValue ("wtMorph");
    const float wtFold    = *apvts.getRawParameterValue ("wtFold");
    const float vaPwm     = *apvts.getRawParameterValue ("vaPwm");
    const float subLvl    = *apvts.getRawParameterValue ("subLevel");

    const int filtTypeIdx = (int) *apvts.getRawParameterValue ("filterType");
    const float cutoff    = *apvts.getRawParameterValue ("cutoff");
    const float reso      = *apvts.getRawParameterValue ("reso");
    const float drive     = *apvts.getRawParameterValue ("drive");
    const float attack    = std::max (0.001f, apvts.getRawParameterValue ("attack")->load());
    const float release   = std::max (0.01f, apvts.getRawParameterValue ("release")->load());

    const float dMix      = *apvts.getRawParameterValue ("delayMix");
    const float dTime     = *apvts.getRawParameterValue ("delayTime");
    const float dFb       = *apvts.getRawParameterValue ("delayFb");

    const auto fType = filtTypeIdx == 1 ? juce::dsp::StateVariableTPTFilterType::bandpass
                     : filtTypeIdx == 2 ? juce::dsp::StateVariableTPTFilterType::highpass
                                        : juce::dsp::StateVariableTPTFilterType::lowpass;

    const float attInc = (float) (1.0 / (attack * sr));
    const float relMul = std::exp (-4.5f / (float) (release * sr));
    const float modMul = std::exp (-5.0f / (float) (0.38 * sr));
    const float driveGain = 1.0f + drive * 4.0f;
    const int dBufSize = (int) delayL.size();
    const int dSamples = juce::jlimit (1, dBufSize - 1, (int) (dTime * sr));

    for (auto& v : voices)
    {
        if (! v.active) continue;
        v.filter.setType (fType);
        v.filter.setCutoffFrequency (cutoff);
        v.filter.setResonance (reso);
    }

    auto* outL = buffer.getWritePointer (0);
    auto* outR = buffer.getWritePointer (1);

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        float sumL = 0.0f, sumR = 0.0f;
        for (auto& v : voices)
        {
            if (! v.active) continue;
            if (! v.releasing) v.ebEnv = std::min (1.0f, v.ebEnv + attInc);
            else
            {
                v.ebEnv *= relMul;
                if (v.ebEnv < 0.0005f) { v.active = false; v.ebEnv = 0.0f; continue; }
            }
            v.fmEnv *= modMul;

            const float freq = noteToFreq (v.note);
            float sigA = engALvl > 0.001f ? evalFM6 (v, algo, freq, fmIndex, fmFb, fmRatio, v.fmEnv) * engALvl : 0.0f;
            float sigB = 0.0f;
            if (engBLvl > 0.001f)
            {
                if (engBType == 1)      sigB = evalModal (v, freq, modalExc, mDecay, mGeo, mDamp, mBright) * engBLvl;
                else if (engBType == 2) sigB = evalWavetable (v, freq, wtPos, wtMorph, wtFold) * engBLvl;
                else if (engBType == 3) sigB = evalAnalog (v, freq, vaPwm, subLvl) * engBLvl;
            }

            float s = std::tanh ((sigA + sigB) * driveGain) * v.ebEnv * v.velocity * 0.22f;
            s = v.filter.processSample (0, s);

            const float pan = juce::jlimit (-1.0f, 1.0f, (v.note - 60) / 36.0f) * 0.35f;
            sumL += s * (0.707f - pan * 0.25f);
            sumR += s * (0.707f + pan * 0.25f);
        }

        int readIdx = delayWrite - dSamples;
        if (readIdx < 0) readIdx += dBufSize;
        const float dl = delayL[(size_t) readIdx];
        const float dr = delayR[(size_t) readIdx];
        delayL[(size_t) delayWrite] = sumL + dr * dFb;
        delayR[(size_t) delayWrite] = sumR + dl * dFb;
        if (++delayWrite >= dBufSize) delayWrite = 0;

        outL[i] = std::tanh ((sumL + dl * dMix) * master);
        outR[i] = std::tanh ((sumR + dr * dMix) * master);
    }
}

void ChromaAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void ChromaAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* ChromaAudioProcessor::createEditor()
{
    return new ChromaAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ChromaAudioProcessor();
}
