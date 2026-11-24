// Renders the faceplate in every finish to PNG files (used for the user guide).
// Build with -DWORKHORSE_SNAPSHOT=ON, run: workhorse_snapshot <output folder> [scale]
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File out (argc > 1 ? juce::File::getCurrentWorkingDirectory().getChildFile (argv[1])
                                   : juce::File::getCurrentWorkingDirectory());
    const float scale = argc > 2 ? (float) std::atof (argv[2]) : 2.0f;
    out.createDirectory();

    // Quick end-to-end audio check through the real processor (oversampling, latency, mono)
    for (int chans : { 2, 1 })
    {
        WorkhorseProcessor proc;
        if (chans == 1)
        {
            juce::AudioProcessor::BusesLayout l;
            l.inputBuses.add (juce::AudioChannelSet::mono());
            l.outputBuses.add (juce::AudioChannelSet::mono());
            proc.setBusesLayout (l);
        }
        proc.setPlayConfigDetails (chans, chans, 48000.0, 512);
        proc.prepareToPlay (48000.0, 512);
        juce::AudioBuffer<float> buf (chans, 512);
        juce::MidiBuffer midi;
        double inSq = 0, outSq = 0; float grMax = 0; long n = 0;
        for (int blk = 0; blk < 200; ++blk)
        {
            for (int c = 0; c < chans; ++c)
                for (int i = 0; i < 512; ++i)
                    buf.setSample (c, i, 0.5f * std::sin (2.0 * juce::MathConstants<double>::pi * 1000.0 * (blk * 512 + i) / 48000.0));
            if (blk > 100) for (int i = 0; i < 512; ++i) inSq += buf.getSample (0, i) * buf.getSample (0, i);
            proc.processBlock (buf, midi);
            if (blk > 100) { for (int i = 0; i < 512; ++i) outSq += buf.getSample (0, i) * buf.getSample (0, i); n += 512; }
            grMax = std::max (grMax, proc.grDb[0].exchange (0.0f));
        }
        std::printf ("audio check (%d ch): latency %d samples, in %.1f dB, out %.1f dB, GR %.1f dB\n", chans,
                     proc.getLatencySamples(), 10 * std::log10 (inSq / n), 10 * std::log10 (outSq / n), grMax);
    }

    struct Shot { Finish finish; const char* file; int character; bool link; bool power; float gr1, gr2; };
    const Shot shots[] {
        { Finish::Silver,     "silver.png",      0, true,  true,  6.5f, 6.0f },
        { Finish::Olive,      "olive.png",       1, false, true,  4.0f, 3.2f },
        { Finish::AgedCopper, "aged-copper.png", 3, true,  true, 13.0f, 13.0f },
        { Finish::Silver,     "power-off.png",   0, false, false, 0.0f, 0.0f },
    };

    for (const auto& s : shots)
    {
        WorkhorseProcessor proc;
        auto set = [&] (const juce::String& id, float plain)
        {
            if (auto* p = proc.apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (plain));
        };
        set (ids::character, (float) s.character);
        set (ids::link, s.link ? 1.0f : 0.0f);
        set (ids::power, s.power ? 1.0f : 0.0f);
        set (ids::threshold[0], 6.2f); set (ids::threshold[1], 6.2f);
        set (ids::input[0], 4.0f);     set (ids::input[1], 4.0f);
        set (ids::timeConst[0], 1.0f); set (ids::timeConst[1], 1.0f);

        std::unique_ptr<WorkhorseEditor> ed (dynamic_cast<WorkhorseEditor*> (proc.createEditor()));
        ed->getPanel().setFinish (s.finish, false);
        ed->getPanel().tick();
        ed->getPanel().setPreviewGr (s.gr1, s.gr2);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, scale);
        juce::File f = out.getChildFile (s.file);
        f.deleteFile();
        juce::FileOutputStream os (f);
        juce::PNGImageFormat png;
        png.writeImageToStream (img, os);
        std::printf ("wrote %s (%d x %d)\n", f.getFullPathName().toRawUTF8(), img.getWidth(), img.getHeight());
    }
    return 0;
}
