#include "PluginProcessor.h"
#include "PluginEditor.h"

using APF = juce::AudioParameterFloat;

namespace
{
    juce::StringArray names (int n, const char* (*f) (int)) { juce::StringArray a; for (int i = 0; i < n; ++i) a.add (f (i)); return a; }
    juce::StringArray slopeNames() { juce::StringArray a; for (int i = 0; i < ufeq::kNumSlopes; ++i) a.add (juce::String (ufeq::slopeDb (i)) + " dB/oct"); return a; }
    juce::String hzText (float v) { return v >= 1000.0f ? juce::String (v / 1000.0f, v >= 10000.0f ? 1 : 2) + " k" : juce::String (v, v < 100.0f ? 1 : 0); }
}

juce::AudioProcessorValueTreeState::ParameterLayout UfeqProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int i = 0; i < ufeq::kNumBands; ++i)
    {
        const juce::String n = "Band " + juce::String (i + 1) + " ";
        l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { pid (i, "on"), 1 }, n + "On", false));
        l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { pid (i, "type"), 1 }, n + "Type", names (ufeq::kNumTypes, ufeq::typeName), 0));
        l.add (std::make_unique<APF> (juce::ParameterID { pid (i, "freq"), 1 }, n + "Freq", juce::NormalisableRange<float> (10.f, 22000.f, 0.01f, 0.25f),
                                      (float) ufeq::defaultFreq (i), juce::AudioParameterFloatAttributes()
                                          .withStringFromValueFunction ([] (float v, int) { return hzText (v); })
                                          .withValueFromStringFunction ([] (const juce::String& t)
                                          { const auto s = t.toLowerCase(); return (float) (s.retainCharacters ("0123456789.").getDoubleValue() * (s.containsChar ('k') ? 1000.0 : 1.0)); })));
        l.add (std::make_unique<APF> (juce::ParameterID { pid (i, "gain"), 1 }, n + "Gain", juce::NormalisableRange<float> (-30.f, 30.f, 0.01f), 0.f,
                                      juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2); })));
        l.add (std::make_unique<APF> (juce::ParameterID { pid (i, "q"), 1 }, n + "Q", juce::NormalisableRange<float> (0.1f, 40.f, 0.001f, 0.3f), 1.f,
                                      juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 3); })));
        l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { pid (i, "slope"), 1 }, n + "Slope", slopeNames(), 1));
        l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { pid (i, "chan"), 1 }, n + "Channel", names (ufeq::kNumChannels, ufeq::channelName), 0));
    }
    l.add (std::make_unique<APF> (juce::ParameterID { "output", 1 }, "Output", juce::NormalisableRange<float> (-24.f, 24.f, 0.01f), 0.f,
                                  juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2); })));
    // After "output", with version hint 2: parameters that came later go last, so hosts keep the automation of older sessions.
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "baxon", 2 }, "Baxandall On", false));
    for (auto [id, name] : { std::pair<const char*, const char*> { "baxbass", "Baxandall Bass" }, { "baxmid", "Baxandall Middle" }, { "baxtreble", "Baxandall Treble" } })
        l.add (std::make_unique<APF> (juce::ParameterID { id, 2 }, name, juce::NormalisableRange<float> ((float) -baxandall::kMaxDb, (float) baxandall::kMaxDb, 0.01f), 0.f,
                                      juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2); })));
    return l;
}

UfeqProcessor::UfeqProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
}

bool UfeqProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono()) && in == out;
}

ufeq::Band UfeqProcessor::readBand (int i) const
{
    auto v = [this, i] (const char* w) { return (double) apvts.getRawParameterValue (pid (i, w))->load(); };
    ufeq::Band b;
    b.on = v ("on") > 0.5;
    b.type = (int) v ("type");
    b.freq = v ("freq");
    b.gainDb = v ("gain");
    b.q = v ("q");
    b.slope = (int) v ("slope");
    b.channel = (int) v ("chan");
    return b;
}

baxandall::Settings UfeqProcessor::readTone() const
{
    if (apvts.getRawParameterValue ("baxon")->load() < 0.5f) return {};
    auto v = [this] (const char* id) { const double d = apvts.getRawParameterValue (id)->load(); return std::abs (d) < 0.005 ? 0.0 : d; };
    return { v ("baxbass"), v ("baxmid"), v ("baxtreble") };
}

void UfeqProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    eq.prepare (sampleRate);
    for (int i = 0; i < ufeq::kNumBands; ++i) eq.setBand (i, readBand (i));
    eq.doneUpdating();
    tone.prepare (sampleRate, readTone());
    glidePos = 0;
    outSm.reset (sampleRate, 0.03);
    outSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("output")->load()));
}

void UfeqProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples(), nch = buffer.getNumChannels();
    if (n == 0 || nch == 0) return;
    for (int i = 0; i < ufeq::kNumBands; ++i) eq.setTarget (i, readBand (i));
    tone.setTarget (readTone());
    outSm.setTargetValue (juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("output")->load()));

    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getWritePointer (nch > 1 ? 1 : 0);
    for (int i = 0; i < n; ++i)
    {
        if (glidePos++ % ufeq::Equalizer::kGlideStep == 0)   // frequency, gain and Q glide, no zipper
        {
            eq.glide (ufeq::Equalizer::kGlideStep);
            tone.glide (ufeq::Equalizer::kGlideStep);
        }
        float a = l[i], b = nch > 1 ? r[i] : l[i];
        eq.process (a, b);
        tone.process (a, b);
        const float g = outSm.getNextValue();
        l[i] = a * g;
        if (nch > 1) r[i] = b * g;
    }
}

//==============================================================================
int UfeqProcessor::getNumPresets() const { return (int) ufeq::factoryPresets().size(); }

juce::String UfeqProcessor::getPresetName (int index) const
{
    const auto& t = ufeq::factoryPresets();
    return juce::isPositiveAndBelow (index, (int) t.size()) ? juce::String (t[(size_t) index].name) : juce::String();
}

juce::String UfeqProcessor::getPresetNote() const
{
    const auto& t = ufeq::factoryPresets();
    return juce::isPositiveAndBelow (currentPreset, (int) t.size()) ? juce::String (t[(size_t) currentPreset].why) : juce::String();
}

void UfeqProcessor::applyPreset (int index)
{
    const auto& t = ufeq::factoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) t.size())) return;
    const auto& preset = t[(size_t) index];

    // Each parameter is set once, straight to its new value, so a band that stays on glides there instead of blinking off.
    auto set = [this] (const juce::String& id, double v)
    {
        if (auto* p = apvts.getParameter (id))
            if (const float n = p->convertTo0to1 ((float) v); ! juce::exactlyEqual (n, p->getValue())) p->setValueNotifyingHost (n);
    };
    for (int i = 0; i < ufeq::kNumBands; ++i)
    {
        ufeq::Band b;
        b.freq = ufeq::defaultFreq (i);
        if (i < (int) preset.bands.size()) b = ufeq::presetBand (preset.bands[(size_t) i]);
        set (pid (i, "type"), b.type);
        set (pid (i, "freq"), b.freq);
        set (pid (i, "gain"), b.gainDb);
        set (pid (i, "q"), b.q);
        set (pid (i, "chan"), b.channel);
        set (pid (i, "slope"), b.slope);
        set (pid (i, "on"), b.on ? 1.0 : 0.0);
    }
    set ("baxbass", preset.tone.bassDb);
    set ("baxmid", preset.tone.midDb);
    set ("baxtreble", preset.tone.trebleDb);
    set ("baxon", preset.tone == baxandall::Settings {} ? 0.0 : 1.0);

    // Output stays where the user put it, plus the level match of a master preset. The match is remembered in the session, so
    // the next preset takes it off again.
    const juce::Identifier matchId ("levelMatch");
    const double oldMatch = (double) apvts.state.getProperty (matchId, 0.0);
    const double newMatch = preset.master ? -ufeq::loudnessChangeDb (preset) : 0.0;
    if (! juce::exactlyEqual (oldMatch, newMatch))
    {
        set ("output", (double) apvts.getRawParameterValue ("output")->load() - oldMatch + newMatch);
        apvts.state.setProperty (matchId, newMatch, nullptr);
    }
    currentPreset = index;
}

int UfeqProcessor::masterPreset (int button)
{
    const auto& t = ufeq::factoryPresets();
    for (int i = 0; i < (int) t.size(); ++i)
        if (t[(size_t) i].master && button-- == 0) return i;
    return -1;
}

void UfeqProcessor::toggleMaster (int button)
{
    const int index = masterPreset (button);
    if (index < 0) return;
    const auto& t = ufeq::factoryPresets();
    const bool onMaster = currentPreset >= 0 && t[(size_t) currentPreset].master;
    if (index == currentPreset && ! beforeMaster.isEmpty())
    {
        const auto back = beforeMaster;
        setStateInformation (back.getData(), (int) back.getSize());
        return;
    }
    if (! onMaster) { beforeMaster.reset(); getStateInformation (beforeMaster); }
    applyPreset (index);
}

juce::AudioProcessorEditor* UfeqProcessor::createEditor() { return new UfeqEditor (*this); }

void UfeqProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void UfeqProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            // A session from before a parameter existed doesn't mention it, and replaceState would then leave it as it is now.
            // Give it its default, so an old session or preset always sounds the way it was saved.
            auto state = juce::ValueTree::fromXml (*xml);
            for (auto* prm : getParameters())
                if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (prm); p != nullptr && ! state.getChildWithProperty ("id", p->paramID).isValid())
                    state.appendChild (juce::ValueTree ("PARAM", { { "id", p->paramID }, { "value", p->convertFrom0to1 (p->getDefaultValue()) } }), nullptr);
            apvts.replaceState (state);
            currentPreset = -1;
            beforeMaster.reset();
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new UfeqProcessor(); }
