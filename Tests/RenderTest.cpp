// Offline test: renders a few presets through the real processor (with a fake
// host transport at 145 BPM) to a WAV, and saves a PNG of the editor.
#include <JuceHeader.h>
#include "PluginProcessor.h"

struct FakeHead : juce::AudioPlayHead
{
    double ppq = 0.0, bpm = 145.0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setBpm (bpm);
        p.setPpqPosition (ppq);
        p.setIsPlaying (true);
        return p;
    }
};

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File outDir (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
    const double sr = 48000.0;
    const int block = 256;

    PsyRollerProcessor proc;
    FakeHead head;
    proc.setPlayHead (&head);
    proc.setPlayConfigDetails (0, 2, sr, block);
    proc.prepareToPlay (sr, block);

    const int presetsToPlay[] = { 1, 3, 4, 5, 6, 8 };
    const int barsEach = 2;
    const int samplesPerPreset = (int) (barsEach * 4 * 60.0 / head.bpm * sr);
    const int total = samplesPerPreset * (int) std::size (presetsToPlay);

    juce::AudioBuffer<float> out (2, total);
    out.clear();
    juce::AudioBuffer<float> buf (2, block);
    const int notes[] = { 33, 33, 33, 36 };   // A1 A1 A1 C2 (one per half-bar)

    int pos = 0;
    for (int pr : presetsToPlay)
    {
        proc.setCurrentProgram (pr);
        int held = -1;
        for (int s = 0; s < samplesPerPreset; s += block)
        {
            const int n = std::min (block, samplesPerPreset - s);
            juce::MidiBuffer midi;
            const int halfBar = (int) ((s / sr) * head.bpm / 60.0 / 2.0);
            const int want = notes[halfBar % 4];
            if (want != held)
            {
                if (held >= 0) midi.addEvent (juce::MidiMessage::noteOff (1, held), 0);
                midi.addEvent (juce::MidiMessage::noteOn (1, want, (juce::uint8) 110), 0);
                held = want;
            }
            if (s + block >= samplesPerPreset) midi.addEvent (juce::MidiMessage::noteOff (1, held), juce::jmax (0, n - 1));

            buf.setSize (2, n, false, false, true);
            buf.clear();
            proc.processBlock (buf, midi);
            for (int ch = 0; ch < 2; ++ch) out.copyFrom (ch, pos + s, buf, ch, 0, n);
            head.ppq += n / sr * head.bpm / 60.0;
        }

        auto peak = out.getMagnitude (0, pos, samplesPerPreset);
        auto rms  = out.getRMSLevel (0, pos, samplesPerPreset);
        std::printf ("preset %-24s peak %.3f  rms %.3f\n", proc.getProgramName (pr).toRawUTF8(), peak, rms);
        pos += samplesPerPreset;
    }

    bool finite = true;
    for (int i = 0; i < total; ++i) if (! std::isfinite (out.getSample (0, i))) { finite = false; break; }
    std::printf ("all samples finite: %s\n", finite ? "yes" : "NO");

    auto wavFile = outDir.getChildFile ("psyroller_demo.wav");
    wavFile.deleteFile();
    if (auto stream = std::unique_ptr<juce::FileOutputStream> (wavFile.createOutputStream()))
    {
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (stream.get(), sr, 2, 24, {}, 0));
        if (w) { stream.release(); w->writeFromAudioSampleBuffer (out, 0, total); }
    }

    // GUI snapshot
    proc.setCurrentProgram (3);
    proc.uiStep = 2;
    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
    auto png = outDir.getChildFile ("psyroller_gui.png");
    png.deleteFile();
    juce::FileOutputStream ps (png);
    juce::PNGImageFormat().writeImageToStream (img, ps);
    ed.reset();
    std::printf ("wrote %s and %s\n", wavFile.getFullPathName().toRawUTF8(), png.getFullPathName().toRawUTF8());
    return finite ? 0 : 1;
}
