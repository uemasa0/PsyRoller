#include "PluginProcessor.h"
#include "PluginEditor.h"

using APF = juce::AudioParameterFloat;
using NRange = juce::NormalisableRange<float>;

//==============================================================================
namespace
{
juce::AudioParameterFloatAttributes fmt (const char* unit, int decimals = 0, float scale = 1.0f)
{
    juce::String u (unit);
    return juce::AudioParameterFloatAttributes().withStringFromValueFunction (
        [u, decimals, scale] (float v, int) { return juce::String (v * scale, decimals) + (u.isEmpty() ? "" : " " + u); });
}

NRange skewed (float lo, float hi, float centre)
{
    NRange r (lo, hi);
    r.setSkewForCentre (centre);
    return r;
}

struct Preset { const char* name; std::vector<std::pair<const char*, float>> values; };

const std::vector<Preset>& presets()
{
    static const std::vector<Preset> list = {
        { "Init Full-On Roller", {} },
        { "Classic Full-On",     { {"shape",.67f},{"cutoff",150},{"reso",.35f},{"fenvAmt",.6f},{"fD",70},{"aD",150},{"aS",.5f},{"pattern",0},{"gate",.55f},{"drive",8} } },
        { "Prog Offbeat Thump",  { {"pattern",1},{"shape",.4f},{"cutoff",260},{"fenvAmt",.35f},{"fD",160},{"aD",300},{"aS",.7f},{"gate",.8f},{"sub",.5f},{"click",.1f},{"swing",.1f},{"drive",4} } },
        { "Dark Forest Gallop",  { {"pattern",2},{"shape",.85f},{"warp",.3f},{"cutoff",120},{"reso",.55f},{"fenvAmt",.7f},{"fD",45},{"distType",2},{"drive",11},{"volume",-3},{"gate",.45f},{"pitchAmt",24},{"pitchDecay",5} } },
        { "Goa Acid Squelch",    { {"shape",1},{"cutoff",300},{"reso",.8f},{"fenvAmt",.8f},{"fD",120},{"fDrive",.6f},{"gate",.5f},{"distType",3},{"drive",12},{"sub",.15f} } },
        { "Octave Jumper",       { {"pattern",4},{"shape",.67f},{"cutoff",200},{"fenvAmt",.5f},{"fD",80},{"gate",.5f} } },
        { "Triplet Hi-Tech",     { {"pattern",5},{"shape",.9f},{"warp",.5f},{"cutoff",140},{"fenvAmt",.75f},{"fD",35},{"gate",.4f},{"distType",1},{"drive",14} } },
        { "Twisted Bounce",      { {"pattern",7},{"shape",.55f},{"warp",.65f},{"cutoff",170},{"reso",.45f},{"fenvAmt",.6f},{"fD",60},{"distType",2},{"drive",10},{"gate",.5f} } },
        { "Sub Rumble (no roll)",{ {"rollOn",0},{"shape",0},{"sub",.6f},{"cutoff",400},{"fenvAmt",.2f},{"aS",.9f},{"aD",400},{"glide",40},{"drive",4},{"click",.05f},{"pitchAmt",4} } },
    };
    return list;
}
} // namespace

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout PsyRollerProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto add = [&p] (auto* param) { p.emplace_back (param); };
    juce::StringArray patNames;
    for (auto& pat : psy::kPatterns) patNames.add (pat.name);

    // OSC
    add (new APF ({"shape", 1},  "Osc Shape",  NRange (0, 1), 0.67f, fmt ("%", 0, 100)));
    add (new APF ({"warp", 1},   "Osc Warp",   NRange (0, 1), 0.0f,  fmt ("%", 0, 100)));
    add (new juce::AudioParameterInt ({"octave", 1}, "Octave", -2, 1, 0));
    add (new juce::AudioParameterInt ({"semi", 1},   "Semitone", -12, 12, 0));
    add (new APF ({"oscLevel", 1}, "Osc Level", NRange (0, 1), 0.8f, fmt ("%", 0, 100)));
    add (new APF ({"sub", 1},    "Sub Level",  NRange (0, 1), 0.3f, fmt ("%", 0, 100)));
    add (new APF ({"click", 1},  "Click",      NRange (0, 1), 0.15f, fmt ("%", 0, 100)));
    // PITCH ENV
    add (new APF ({"pitchAmt", 1},   "Pitch Env Amt",   NRange (0, 48, 0.1f), 12.0f, fmt ("st", 1)));
    add (new APF ({"pitchDecay", 1}, "Pitch Env Decay", skewed (0.5f, 80, 10), 8.0f, fmt ("ms", 1)));
    // FILTER
    add (new APF ({"cutoff", 1},  "Cutoff",     skewed (20, 18000, 500), 180.0f, fmt ("Hz")));
    add (new APF ({"reso", 1},    "Resonance",  NRange (0, 1), 0.25f, fmt ("%", 0, 100)));
    add (new APF ({"fenvAmt", 1}, "Filter Env Amt", NRange (-1, 1), 0.55f, fmt ("%", 0, 100)));
    add (new APF ({"fDrive", 1},  "Filter Drive", NRange (0, 1), 0.2f, fmt ("%", 0, 100)));
    add (new APF ({"keyTrack", 1},"Key Track",  NRange (0, 1), 0.5f, fmt ("%", 0, 100)));
    // FILTER ENV
    add (new APF ({"fA", 1}, "Filter Attack",  skewed (0.1f, 100, 5), 0.1f, fmt ("ms", 1)));
    add (new APF ({"fD", 1}, "Filter Decay",   skewed (5, 1000, 120), 90.0f, fmt ("ms")));
    add (new APF ({"fS", 1}, "Filter Sustain", NRange (0, 1), 0.0f, fmt ("%", 0, 100)));
    add (new APF ({"fR", 1}, "Filter Release", skewed (5, 1000, 100), 40.0f, fmt ("ms")));
    // AMP ENV
    add (new APF ({"aA", 1}, "Amp Attack",  skewed (0.1f, 100, 5), 0.5f, fmt ("ms", 1)));
    add (new APF ({"aD", 1}, "Amp Decay",   skewed (5, 2000, 200), 180.0f, fmt ("ms")));
    add (new APF ({"aS", 1}, "Amp Sustain", NRange (0, 1), 0.6f, fmt ("%", 0, 100)));
    add (new APF ({"aR", 1}, "Amp Release", skewed (2, 1000, 60), 25.0f, fmt ("ms")));
    // DRIVE
    add (new juce::AudioParameterChoice ({"distType", 1}, "Drive Type", juce::StringArray { "Soft", "Hard", "Fold", "Tube" }, 0));
    add (new APF ({"drive", 1},   "Drive",     NRange (0, 36, 0.1f), 6.0f, fmt ("dB", 1)));
    add (new APF ({"distMix", 1}, "Drive Mix", NRange (0, 1), 1.0f, fmt ("%", 0, 100)));
    // ROLL
    add (new juce::AudioParameterBool   ({"rollOn", 1}, "Roll On", true));
    add (new juce::AudioParameterChoice ({"pattern", 1}, "Roll Pattern", patNames, 0));
    add (new APF ({"gate", 1},  "Gate",  NRange (0.1f, 1.0f), 0.6f, fmt ("%", 0, 100)));
    add (new APF ({"swing", 1}, "Swing", NRange (0, 0.6f), 0.0f, fmt ("%", 0, 100)));
    add (new juce::AudioParameterBool ({"phaseReset", 1}, "Phase Reset", true));
    add (new APF ({"glide", 1}, "Glide", skewed (0, 300, 40), 0.0f, fmt ("ms")));
    // MASTER
    add (new APF ({"lowCut", 1}, "Low Cut", skewed (10, 120, 35), 30.0f, fmt ("Hz")));
    add (new APF ({"volume", 1}, "Volume",  NRange (-36, 6, 0.1f), -6.0f, fmt ("dB", 1)));

    return { p.begin(), p.end() };
}

//==============================================================================
PsyRollerProcessor::PsyRollerProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
}

bool PsyRollerProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void PsyRollerProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    oversampler = std::make_unique<juce::dsp::Oversampling<float>> (
        1, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
    oversampler->initProcessing ((size_t) samplesPerBlock);
    mono.setSize (1, samplesPerBlock);
    voice.prepare (sampleRate * (double) oversampler->getOversamplingFactor());
    lowCut = {};
    held.clear();
    gateOpen = false;
    lastStep = -1;
}

//==============================================================================
void PsyRollerProcessor::handleMidi (const juce::MidiMessage& m, bool hostPlaying)
{
    if (m.isNoteOn())
    {
        const int note = m.getNoteNumber();
        const bool wasEmpty = held.empty();
        held.erase (std::remove (held.begin(), held.end(), note), held.end());
        held.push_back (note);

        if (rollOn)
        {
            if (wasEmpty && ! hostPlaying) { internalPpq = 0.0; lastStep = -1; }
        }
        else
        {
            if (wasEmpty || ! voice.isActive()) voice.trigger (note, phaseReset);
            else                                 voice.glideTo (note);   // legato
        }
    }
    else if (m.isNoteOff())
    {
        held.erase (std::remove (held.begin(), held.end(), m.getNoteNumber()), held.end());
        if (! rollOn)
        {
            if (held.empty()) voice.release();
            else              voice.glideTo (held.back());
        }
    }
    else if (m.isAllNotesOff() || m.isAllSoundOff())
    {
        held.clear();
        voice.release();
        gateOpen = false;
    }
}

void PsyRollerProcessor::runSequencer (double ppq)
{
    if (held.empty())
    {
        if (gateOpen) { voice.release(); gateOpen = false; }
        lastStep = -1;
        uiStep = -1;
        return;
    }

    const auto& pat = psy::kPatterns[patIdx];
    const double stepLen  = 1.0 / pat.stepsPerBeat;
    const double pairLen  = 2.0 * stepLen;
    const double pair     = std::floor (ppq / pairLen);
    const double local    = ppq - pair * pairLen;
    const double boundary = stepLen * (1.0 + swing);   // swing delays every 2nd step
    const bool   odd      = local >= boundary;
    const long long step  = (long long) pair * 2 + (odd ? 1 : 0);
    const double stepStart   = pair * pairLen + (odd ? boundary : 0.0);
    const double thisStepLen = odd ? pairLen - boundary : boundary;

    if (step != lastStep)
    {
        lastStep = step;
        const int idx = (int) (((step % pat.length) + pat.length) % pat.length);
        uiStep = idx;
        const char c = pat.steps[idx];

        if (c != '-')
        {
            voice.trigger (held.back() + (c == 'o' ? 12 : 0), phaseReset);
            gateOpen = true;
            gateOffPpq = stepStart + gate * thisStepLen;
        }
        else if (gateOpen)
        {
            voice.release();
            gateOpen = false;
        }
    }

    if (gateOpen && ppq >= gateOffPpq)
    {
        voice.release();
        gateOpen = false;
    }
}

//==============================================================================
void PsyRollerProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (mono.getNumSamples() < n) mono.setSize (1, n, false, false, true);

    // ---- parameters
    psy::VoiceParams vp;
    vp.shape        = param ("shape");
    vp.warp         = param ("warp");
    vp.pitchOffset  = param ("octave") * 12.0f + param ("semi");
    vp.oscLevel     = param ("oscLevel");
    vp.sub          = param ("sub");
    vp.click        = param ("click");
    vp.pitchAmt     = param ("pitchAmt");
    vp.pitchDecaySec= param ("pitchDecay") * 0.001f;
    vp.cutoff       = param ("cutoff");
    vp.reso         = param ("reso");
    vp.envAmt       = param ("fenvAmt");
    vp.filterDrive  = param ("fDrive");
    vp.keyTrack     = param ("keyTrack");
    vp.distType     = (int) param ("distType");
    vp.driveGain    = juce::Decibels::decibelsToGain (param ("drive"));
    vp.distMix      = param ("distMix");
    vp.glideSec     = param ("glide") * 0.001f;
    voice.setParams (vp);
    voice.fenv.set (param ("fA") * 0.001f, param ("fD") * 0.001f, param ("fS"), param ("fR") * 0.001f);
    voice.amp.set  (param ("aA") * 0.001f, param ("aD") * 0.001f, param ("aS"), param ("aR") * 0.001f);

    rollOn     = param ("rollOn") > 0.5f;
    patIdx     = juce::jlimit (0, psy::kNumPatterns - 1, (int) param ("pattern"));
    gate       = param ("gate");
    swing      = param ("swing");
    phaseReset = param ("phaseReset") > 0.5f;
    const float lowCutHz = param ("lowCut");
    const float outGain  = juce::Decibels::decibelsToGain (param ("volume"));

    if (rollOn != rollWasOn)  // switching modes: stop whatever is sounding
    {
        voice.release();
        gateOpen = false;
        lastStep = -1;
        uiStep = -1;
        rollWasOn = rollOn;
    }
    if (! rollOn) uiStep = -1;

    // ---- host transport
    bool playing = false;
    double ppqStart = 0.0, bpm = 145.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto q = pos->getPpqPosition()) { ppqStart = *q; playing = pos->getIsPlaying(); }
        }
    const double beatsPerSample = bpm / 60.0 / sr;

    // ---- render (voice runs at 4x)
    juce::dsp::AudioBlock<float> monoBlock (mono.getArrayOfWritePointers(), 1, (size_t) n);
    monoBlock.clear();
    auto up = oversampler->processSamplesUp (monoBlock);
    float* u = up.getChannelPointer (0);
    const int factor = (int) oversampler->getOversamplingFactor();

    auto it = midi.cbegin();
    for (int i = 0; i < n; ++i)
    {
        while (it != midi.cend() && (*it).samplePosition <= i)
        {
            handleMidi ((*it).getMessage(), playing);
            ++it;
        }

        if (rollOn)
        {
            runSequencer (playing ? ppqStart + i * beatsPerSample : internalPpq);
            if (! playing && ! held.empty()) internalPpq += beatsPerSample;
        }

        for (int k = 0; k < factor; ++k)
            u[i * factor + k] = voice.render();
    }

    oversampler->processSamplesDown (monoBlock);

    // ---- output stage
    float* m = mono.getWritePointer (0);
    for (int i = 0; i < n; ++i)
        m[i] = lowCut.process (m[i], lowCutHz, sr) * outGain;

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        buffer.copyFrom (ch, 0, mono, 0, 0, n);
}

//==============================================================================
int PsyRollerProcessor::getNumPrograms() { return (int) presets().size(); }

const juce::String PsyRollerProcessor::getProgramName (int index)
{
    return juce::isPositiveAndBelow (index, (int) presets().size()) ? presets()[(size_t) index].name : "";
}

void PsyRollerProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) presets().size())) return;
    currentProgram = index;

    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            rp->setValueNotifyingHost (rp->getDefaultValue());

    for (auto& [id, v] : presets()[(size_t) index].values)
        if (auto* rp = apvts.getParameter (id))
            rp->setValueNotifyingHost (rp->convertTo0to1 (v));
}

void PsyRollerProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void PsyRollerProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentProgram = tree.getProperty ("program", 0);
            apvts.replaceState (tree);
        }
}

juce::AudioProcessorEditor* PsyRollerProcessor::createEditor() { return new PsyRollerEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PsyRollerProcessor(); }
