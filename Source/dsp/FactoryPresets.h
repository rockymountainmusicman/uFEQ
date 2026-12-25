#pragma once

// The factory presets (JUCE-free, so the test can read them). Every number is a starting point, and this table is the only
// place to change them.
//
// Where the instrument frequencies come from: the ranges that these published guides agree on.
//   https://izotope.com/en/learn/eq-cheat-sheet
//   https://blog.sonicbids.com/the-ultimate-eq-cheat-sheet-for-every-common-instrument
//   https://producelikeapro.com/blog/eq-cheat-sheet/
// The amounts are kept small on purpose: about 4 dB at most on an instrument, 1.5 dB on a master.
#include "Baxandall.h"
#include "UfeqDsp.h"
#include <vector>

namespace ufeq
{
    struct PresetBand { int type; double freq, gain, q; int slope = 1; int chan = stereo; };   // slope: 0 = 6, 1 = 12, 2 = 18, 3 = 24 dB / octave
    struct FactoryPreset
    {
        const char* name;
        const char* why;                          // one line, shown next to the preset bar
        std::vector<PresetBand> bands;            // band 1, band 2 ...
        baxandall::Settings tone {};              // the Baxandall section comes on when any of these is not 0
        bool master = false;                      // level matched, and on the A / B / C / D buttons in this order
    };

    inline const std::vector<FactoryPreset>& factoryPresets()
    {
        constexpr double flat = 0.7071;
        // The master takes all use the same five bands with the same types, so switching between them glides and does not click.
        static const std::vector<FactoryPreset> t {
            { "Flat (all off)", "Every band off: the sound passes through untouched.", {} },

            { "Vocal: Lead", "Rumble out, less boom at 240 Hz, then presence and air so the words sit on top.",
              { { highPass, 90, 0, flat, 2 }, { bell, 240, -2.5, 1.2 }, { bell, 5000, 2, 0.8 }, { highShelf, 11000, 2, 0.7 } } },
            { "Vocal: Low voice", "A lower high pass keeps the chest; the cut at 200 Hz clears the boom.",
              { { highPass, 75, 0, flat, 2 }, { bell, 200, -3, 1.2 }, { bell, 3500, 2.5, 0.8 }, { highShelf, 11000, 2, 0.7 } } },
            { "Vocal: High voice", "A higher high pass is safe here, and a small dip at 3 kHz stops it getting sharp.",
              { { highPass, 120, 0, flat, 2 }, { bell, 300, -2, 1.2 }, { bell, 3000, -1, 1.5 }, { highShelf, 11000, 2, 0.7 } } },
            { "Vocal: Backing", "Thinner, and dipped at 3 kHz where the lead lives, with air so it still shimmers.",
              { { highPass, 160, 0, flat, 2 }, { bell, 300, -3, 1.0 }, { bell, 3000, -2, 1.0 }, { highShelf, 10000, 2.5, 0.7 } } },

            { "Drums: Kick", "Thump at 60 Hz, the cardboard at 400 Hz cut, beater click at 4 kHz.",
              { { highPass, 30, 0, flat, 2 }, { bell, 60, 3, 1.2 }, { bell, 400, -4, 1.2 }, { bell, 4000, 3, 1.0 } } },
            { "Drums: Snare", "Kick bleed out, body at 200 Hz, less box at 400 Hz, crack at 5 kHz.",
              { { highPass, 85, 0, flat, 2 }, { bell, 200, 2, 1.2 }, { bell, 400, -2.5, 1.8 }, { bell, 5000, 2.5, 0.9 } } },
            { "Drums: Toms", "Keeps the weight at 100 Hz, clears the mud at 400 Hz, brings the stick up at 5 kHz.",
              { { highPass, 55, 0, flat, 2 }, { bell, 100, 2, 1.2 }, { bell, 400, -4, 1.0 }, { bell, 5000, 3, 1.0 } } },
            { "Drums: Overheads", "The close mics own the low end, so this keeps the cymbals and softens 4 kHz.",
              { { highPass, 150, 0, flat, 1 }, { bell, 300, -2, 1.0 }, { bell, 4000, -1.5, 1.2 }, { highShelf, 10000, 1.5, 0.7 } } },
            { "Drums: Hi-hat", "Nothing useful sits below 300 Hz; the dip at 5 kHz takes the edge off.",
              { { highPass, 300, 0, flat, 1 }, { bell, 5000, -1.5, 1.2 }, { highShelf, 10000, 1.5, 0.7 } } },

            { "Bass: Full", "Solid at 80 Hz, clear of the guitars at 300 Hz, notes easy to hear at 800 Hz.",
              { { highPass, 35, 0, flat, 2 }, { bell, 80, 2, 0.9 }, { bell, 300, -3, 1.0 }, { bell, 800, 2, 1.0 } } },
            { "Bass: Around the kick", "Steps back at 60 Hz so the kick has it, and carries its own weight at 120 Hz.",
              { { highPass, 40, 0, flat, 2 }, { bell, 60, -2.5, 1.4 }, { bell, 120, 2, 1.2 }, { bell, 300, -2, 1.0 }, { bell, 900, 2, 1.0 } } },

            { "Guitar: Rhythm", "Leaves the lows to bass and kick, less tub at 250 Hz, a dip at 3.5 kHz for the vocal.",
              { { highPass, 100, 0, flat, 1 }, { bell, 250, -2.5, 1.0 }, { bell, 3500, -1.5, 1.0 }, { lowPass, 10000, 0, flat, 1 } } },
            { "Guitar: Lead", "Out of the bass's way, then forward at 2 kHz where a solo speaks.",
              { { highPass, 110, 0, flat, 1 }, { bell, 300, -1.5, 1.0 }, { analogBell, 2000, 2.5, 0.9 }, { lowPass, 11000, 0, flat, 1 } } },
            { "Guitar: Clean", "Lows out, less thickness at 200 Hz, and a gentle Baxandall lift on top for sparkle.",
              { { highPass, 90, 0, flat, 1 }, { bell, 200, -2, 1.0 } }, { 0, 0, 3 } },
            { "Guitar: Heavy", "A steep high pass keeps palm mutes tight; the low pass takes the fizz off.",
              { { highPass, 90, 0, flat, 3 }, { bell, 300, -2.5, 1.0 }, { bell, 4000, -1.5, 1.4 }, { lowPass, 8500, 0, flat, 1 } } },
            { "Guitar: Acoustic in a band", "Thinned at 200 Hz so it works like percussion, with the strings up at 10 kHz.",
              { { highPass, 100, 0, flat, 2 }, { bell, 200, -3, 1.0 }, { bell, 3000, 1, 0.9 }, { highShelf, 10000, 2, 0.7 } } },
            { "Guitar: Acoustic solo", "Keeps the body, tames boom at 180 Hz and the pick at 2 kHz.",
              { { highPass, 65, 0, flat, 1 }, { bell, 180, -1.5, 1.2 }, { bell, 2000, -1, 1.2 }, { highShelf, 9000, 1.5, 0.7 } } },

            { "Keys: Piano in a band", "Makes room for the bass, clears the mud at 300 Hz, presence at 4 kHz.",
              { { highPass, 80, 0, flat, 1 }, { bell, 300, -2.5, 0.9 }, { bell, 4000, 1.5, 0.8 } } },
            { "Keys: Organ", "High pass away from the bass guitar, less chub at 400 Hz, bite at 2.5 kHz.",
              { { highPass, 100, 0, flat, 1 }, { bell, 400, -2, 1.0 }, { bell, 2500, 1.5, 0.9 } } },
            { "Keys: Synth pad", "Pads fill every gap, so lows and 500 Hz come down and the top stays soft.",
              { { highPass, 150, 0, flat, 1 }, { bell, 500, -2.5, 0.8 }, { bell, 3000, -1, 0.8 } } },

            { "Strings", "Clears the mud at 300 Hz and eases the scratch at 8 kHz.",
              { { highPass, 100, 0, flat, 1 }, { bell, 300, -2, 0.9 }, { bell, 8000, -1.5, 1.2 } } },
            { "Horns: Brass", "Less honk at 600 Hz, shine at 5 kHz.",
              { { highPass, 130, 0, flat, 1 }, { bell, 600, -2.5, 1.2 }, { bell, 5000, 1.5, 0.8 } } },
            { "Horns: Sax", "Less woof at 350 Hz and squawk at 1.5 kHz, breath left alone.",
              { { highPass, 100, 0, flat, 1 }, { bell, 350, -2, 1.2 }, { bell, 1500, -1.5, 1.2 } } },
            { "Reverb and delay return", "Echoes without lows or fizz stay behind the singer instead of clouding the mix.",
              { { highPass, 400, 0, flat, 1 }, { bell, 2000, -1.5, 0.8 }, { lowPass, 7000, 0, flat, 1 } } },

            { "Master A: Warm", "A little more weight and low mids, a little less top.",
              { { highPass, 20, 0, flat, 1 }, { lowShelf, 110, 0.8, 0.7 }, { bell, 220, 0.6, 0.6 }, { bell, 3500, -0.4, 0.6 }, { highShelf, 9000, -0.8, 0.7 } }, {}, true },
            { "Master B: Open", "Low mids eased, presence and air lifted.",
              { { highPass, 20, 0, flat, 1 }, { lowShelf, 110, 0, 0.7 }, { bell, 300, -0.8, 0.6 }, { bell, 3500, 0.4, 0.6 }, { highShelf, 12000, 1.5, 0.7 } }, {}, true },
            { "Master C: Tight low end", "Deep rumble out, 60 Hz firm, the bloom at 200 Hz pulled in.",
              { { highPass, 30, 0, flat, 1 }, { lowShelf, 80, 0.8, 0.7 }, { bell, 200, -1.2, 0.7 }, { bell, 3500, 0.3, 0.6 }, { highShelf, 12000, 0.3, 0.7 } }, {}, true },
            { "Master D: Vintage", "Baxandall bass and treble up, middle just back, and the very top softened.",
              { { highPass, 20, 0, flat, 1 }, { lowShelf, 110, 0, 0.7 }, { bell, 300, 0, 0.6 }, { bell, 3500, 0, 0.6 }, { highShelf, 16000, -1.0, 0.7 } }, { 1.5, -0.5, 1.5 }, true },

            { "Mix bus: Wide", "Lows stay in the middle, the sides get the air.",
              { { highPass, 30, 0, flat, 3, mid }, { highPass, 150, 0, flat, 1, side }, { bell, 3000, 1, 0.7, 1, mid }, { highShelf, 9000, 2, 0.7, 1, side } } },
            { "Tool: Kill side lows", "Nothing below 200 Hz in the sides, so the low end is mono.", { { highPass, 200, 0, flat, 3, side } } },
            { "Tool: Tilt brighter", "One seesaw around 1 kHz: lows down, highs up.", { { tilt, 1000, 3, 0.7 } } },
        };
        return t;
    }

    inline Band presetBand (const PresetBand& b)
    {
        Band o; o.on = true; o.type = b.type; o.freq = b.freq; o.gainDb = b.gain; o.q = b.q; o.slope = b.slope; o.channel = b.chan;
        return o;
    }

    // How much louder (dB) a preset makes a full mix: pink noise, heard through the K weighting that loudness meters use.
    // The master presets turn the output down by this much, so the comparison is about tone and not about level.
    inline double loudnessChangeDb (const FactoryPreset& p)
    {
        constexpr double fs = 48000.0;
        std::vector<Design> d;
        for (const auto& b : p.bands) if (b.chan == stereo) d.push_back (design (presetBand (b), fs));
        const auto tone = baxandall::design (p.tone, fs);
        // ITU-R BS.1770 at 48 kHz: the head shelf, then the high pass
        const Design k { { { 1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, 0.73248077421585 },
                           { 1.0, -2.0, 1.0, -1.99004745483398, 0.99007225036621 } }, 2 };
        double before = 0, after = 0;
        for (int i = 0; i < 300; ++i)       // equal steps in octaves = pink
        {
            const double f = 20.0 * std::pow (1000.0, i / 299.0);
            double db = baxandall::responseDb (tone, fs, f);
            for (const auto& x : d) db += responseDb (x, fs, f);
            const double w = responseDb (k, fs, f);
            before += std::pow (10.0, w / 10.0);
            after  += std::pow (10.0, (w + db) / 10.0);
        }
        return 10.0 * std::log10 (after / before);
    }
}
