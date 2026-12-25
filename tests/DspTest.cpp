// uFEQ: transparency, bell gain at the centre, slopes, mid / side isolation and the curve matching the audio.
#include "Baxandall.h"
#include "FactoryPresets.h"
#include "UfeqDsp.h"
#include <cstdio>
#include <cstring>
#include <vector>
using namespace ufeq;
static int fails = 0;
static void check (bool ok, const char* what, double v = 0) { std::printf ("%s %s (%.4f)\n", ok ? "ok  " : "FAIL", what, v); if (! ok) ++fails; }

static void measure (Equalizer& eq, double f, double ampL, double ampR, double& gl, double& gr)
{
    double il = 0, ir = 0, ol = 0, orr = 0;
    for (int i = 0; i < 48000; ++i)
    {
        const float xl = (float) (ampL * std::sin (2 * pi * f * i / 48000.0)), xr = (float) (ampR * std::sin (2 * pi * f * i / 48000.0));
        float l = xl, r = xr;
        eq.process (l, r);
        if (i > 24000) { il += (double) xl * xl; ir += (double) xr * xr; ol += (double) l * l; orr += (double) r * r; }
    }
    gl = 10 * std::log10 ((ol + 1e-30) / (il + 1e-30)); gr = 10 * std::log10 ((orr + 1e-30) / (ir + 1e-30));
}

int main()
{
    const double fs = 48000.0;
    {
        Equalizer eq; eq.prepare (fs);
        float l = 0.3f, r = -0.2f; eq.process (l, r);
        check (l == 0.3f && r == -0.2f, "all bands off: bit-transparent");
    }
    {
        Band b; b.on = true; b.freq = 1000; b.gainDb = 6; b.q = 1.0;
        Equalizer eq; eq.prepare (fs); eq.setBand (3, b);
        double gl, gr; measure (eq, 1000, 0.2, 0.2, gl, gr);
        check (std::abs (gl - 6.0) < 0.05, "bell +6 dB at its centre", gl);
        check (std::abs (responseDb (eq.bandDesign (3), fs, 1000) - gl) < 0.05, "curve matches the audio");
    }
    {
        Band b; b.on = true; b.type = highPass; b.freq = 1000; b.slope = 3; b.q = 0.7071;   // 24 dB / oct
        const auto d = design (b, fs);
        const double at = responseDb (d, fs, 1000), oct = responseDb (d, fs, 500), two = responseDb (d, fs, 250);
        check (std::abs (at + 3.01) < 0.1, "24 dB/oct high pass: -3 dB at the corner", at);
        check (std::abs ((oct - two) - 24.0) < 1.5, "24 dB/oct high pass: slope per octave", oct - two);
        Band lp = b; lp.type = lowPass; lp.slope = 5;                                       // 48 dB / oct
        lp.freq = 250; check (std::abs (responseDb (design (lp, fs), fs, 1000) - responseDb (design (lp, fs), fs, 2000) - 48.0) < 3.0, "48 dB/oct low pass", responseDb (design (lp, fs), fs, 1000) - responseDb (design (lp, fs), fs, 2000));
        Band one = b; one.slope = 0;
        check (std::abs (responseDb (design (one, fs), fs, 1000) + 3.01) < 0.1, "6 dB/oct: -3 dB at the corner");
    }
    {
        // a side-only cut leaves a mono signal untouched; a mid-only cut leaves a pure side signal untouched
        Band b; b.on = true; b.freq = 800; b.gainDb = -12; b.channel = side;
        Equalizer eq; eq.prepare (fs); eq.setBand (0, b);
        double gl, gr; measure (eq, 800, 0.2, 0.2, gl, gr);
        check (std::abs (gl) < 0.01 && std::abs (gr) < 0.01, "side band: mono untouched", gl);
        Band m = b; m.channel = mid;
        Equalizer e2; e2.prepare (fs); e2.setBand (0, m);
        measure (e2, 800, 0.2, -0.2, gl, gr);
        check (std::abs (gl) < 0.01 && std::abs (gr) < 0.01, "mid band: pure side untouched", gl);
        measure (e2, 800, 0.2, 0.2, gl, gr);
        check (std::abs (gl + 12.0) < 0.1, "mid band cuts the mono signal", gl);
        Band lb = b; lb.channel = left;
        Equalizer e3; e3.prepare (fs); e3.setBand (0, lb);
        measure (e3, 800, 0.2, 0.2, gl, gr);
        check (std::abs (gl + 12.0) < 0.1 && std::abs (gr) < 0.01, "left band only touches the left", gr);
    }
    {
        Band t; t.on = true; t.type = tilt; t.freq = 1000; t.gainDb = 6; t.q = 0.7071;
        const auto d = design (t, fs);
        check (responseDb (d, fs, 20000) > 2.5 && responseDb (d, fs, 30) < -2.5 && std::abs (responseDb (d, fs, 1000)) < 0.5, "tilt seesaws around its frequency");
        Band n; n.on = true; n.type = notch; n.freq = 1000; n.q = 4;
        check (responseDb (design (n, fs), fs, 1000) < -60, "notch");
        Band ab; ab.on = true; ab.type = analogBell; ab.freq = 1000; ab.gainDb = 12;
        Band bb = ab; bb.type = bell;
        check (responseDb (design (ab, fs), fs, 1500) < responseDb (design (bb, fs), fs, 1500), "analog bell narrows when pushed");
    }
    {
        // all 32 bands on at once stay stable
        Equalizer eq; eq.prepare (fs);
        for (int i = 0; i < kNumBands; ++i) { Band b; b.on = true; b.type = i % kNumTypes; b.freq = defaultFreq (i); b.gainDb = (i % 2 ? 4 : -4); b.q = 2; b.channel = i % kNumChannels; eq.setBand (i, b); }
        double gl, gr; measure (eq, 440, 0.1, 0.05, gl, gr);
        check (std::isfinite (gl) && std::isfinite (gr), "32 bands of every type and channel: stable", gl);
    }
    // automating frequency, gain and Q: they glide, so the filters stay stable (jumping the coefficients every
    // 64 samples used to blow up by hundreds of dB) and arrive exactly at the target
    {
        Equalizer eq; eq.prepare (fs);
        unsigned s = 1;
        auto u = [&s] { s = s * 1664525u + 1013904223u; return (double) (s >> 8) / 16777216.0; };
        Band sw[kNumBands];
        for (int i = 0; i < kNumBands; ++i) { sw[i].on = u() > 0.5; sw[i].type = std::min (kNumTypes - 1, (int) (u() * kNumTypes)); sw[i].slope = std::min (3, (int) (u() * 4)); sw[i].channel = std::min (kNumChannels - 1, (int) (u() * kNumChannels)); sw[i].freq = defaultFreq (i); eq.setBand (i, sw[i]); }
        eq.doneUpdating();
        double peak = 0;
        for (int blk = 0; blk < 1500; ++blk)
        {
            for (int i = 0; i < kNumBands; ++i)
            {
                Band b = sw[i];
                b.freq = 10 + 21990 * std::pow (u(), 4.0); b.gainDb = -30 + 60 * u(); b.q = 0.1 + 39.9 * std::pow (u(), 1 / 0.3);
                eq.setTarget (i, b);
            }
            for (int n = 0; n < 64; ++n)
            {
                if (n % Equalizer::kGlideStep == 0) eq.glide (Equalizer::kGlideStep);
                float l = (float) (0.2 * (u() - 0.5)), r = l;
                eq.process (l, r);
                peak = std::max (peak, (double) std::max (std::abs (l), std::abs (r)));
            }
        }
        check (std::isfinite (peak) && peak < 100.0, "knob automation every 64 samples stays bounded (peak)", peak);

        Band b; b.on = true; b.type = bell; b.freq = 1000; b.gainDb = 0; b.q = 1;
        Equalizer g; g.prepare (fs); g.setBand (0, b); g.doneUpdating();
        Band t = b; t.freq = 4000; t.gainDb = 12; t.q = 4;
        g.setTarget (0, t);
        for (int n = 0; n < (int) (fs * 0.3); n += Equalizer::kGlideStep) g.glide (Equalizer::kGlideStep);
        Equalizer ref; ref.prepare (fs); ref.setBand (0, t);
        double gl1, gr1, gl2, gr2;
        measure (g, 4000, 0.1, 0.1, gl1, gr1); measure (ref, 4000, 0.1, 0.1, gl2, gr2);
        check (std::abs (gl1 - gl2) < 1e-6, "a glide ends exactly on the target (+12 dB at 4 kHz)", gl1);
    }
    // the Baxandall section
    {
        using namespace baxandall;
        for (double rate : { 44100.0, 48000.0, 96000.0 })
        {
            const auto b = baxandall::design ({ 12, 0, 0 }, rate), m = baxandall::design ({ 0, 12, 0 }, rate), t = baxandall::design ({ 0, 0, 12 }, rate);
            check (std::abs (baxandall::responseDb (b, rate, 5) - 12) < 0.1 && std::abs (baxandall::responseDb (b, rate, kBassHz) - 6) < 0.1
                       && std::abs (baxandall::responseDb (b, rate, 5000)) < 0.2, "Baxandall bass: +12 dB at the bottom, half at its corner, none on top", rate);
            check (std::abs (baxandall::responseDb (t, rate, rate * 0.499) - 12) < 0.1 && std::abs (baxandall::responseDb (t, rate, kTrebleHz) - 6) < 0.1
                       && std::abs (baxandall::responseDb (t, rate, 100)) < 0.2, "Baxandall treble: the same, mirrored", rate);
            check (std::abs (baxandall::responseDb (m, rate, kMidHz) - 12) < 0.01, "Baxandall middle: +12 dB at its centre", rate);
        }
        double worst = 0, steepest = 0;
        const auto up = baxandall::design ({ 9, -5, 4 }, fs), down = baxandall::design ({ -9, 5, -4 }, fs), full = baxandall::design ({ 12, 0, 0 }, fs);
        for (double f = 20; f < 20000; f *= 1.05)
        {
            worst = std::max (worst, std::abs (baxandall::responseDb (up, fs, f) + baxandall::responseDb (down, fs, f)));
            steepest = std::max (steepest, std::abs (baxandall::responseDb (full, fs, f) - baxandall::responseDb (full, fs, f * 2)));
        }
        check (worst < 1e-6, "Baxandall: boost and cut mirror each other", worst);
        check (steepest < 6.0, "Baxandall: always under 6 dB per octave", steepest);

        ToneControl tc; tc.prepare (fs, { 6, -3, 4 });
        double in = 0, out = 0;
        for (int i = 0; i < 48000; ++i)
        {
            const float x = (float) (0.2 * std::sin (2 * ufeq::pi * 100 * i / fs)); float l = x, r = x;
            tc.process (l, r);
            if (i >= 24000) { in += (double) x * x; out += (double) r * r; }
        }
        const double got = 10 * std::log10 (out / in), want = baxandall::responseDb (baxandall::design ({ 6, -3, 4 }, fs), fs, 100);
        check (std::abs (got - want) < 0.01, "Baxandall: the curve matches the audio", got);

        // switched off: the largest step stays that of the sound itself, and soon it is bit-transparent again
        double prev = 0, jump = 0; bool same = true;
        tc.prepare (fs, { 12, 12, 12 });
        for (int i = 0; i < 48000; ++i)
        {
            if (i == 12000) tc.setTarget ({});
            if (i % 16 == 0) tc.glide (16);
            const float x = (float) (0.2 * std::sin (2 * ufeq::pi * 100 * i / fs)); float l = x, r = x;
            tc.process (l, r);
            if (i > 12000 - 480) jump = std::max (jump, std::abs (l - prev));
            prev = l;
            if (i > 36000) same = same && l == x && r == x;
        }
        check (jump < 1.05 * 0.2 * 4 * std::sin (2 * ufeq::pi * 100 / fs), "Baxandall: no click when it is switched off (largest step)", jump);
        check (same && tc.isIdle(), "Baxandall off: bit-transparent");
    }
    // the factory presets
    {
        bool sane = true, sameShape = true; int masters = 0; double most = 0, off = 0;
        const FactoryPreset* first = nullptr;
        for (const auto& p : factoryPresets())
        {
            sane = sane && p.bands.size() <= (size_t) kNumBands && std::strlen (p.why) > 10 && std::strlen (p.why) < 95;
            for (const auto& b : p.bands)
            {
                sane = sane && b.freq >= 20 && b.freq <= 16000 && std::abs (b.gain) <= 4.0 && b.q >= 0.5 && b.q <= 3;
                if (p.master) most = std::max (most, std::abs (b.gain));
            }
            if (! p.master) continue;
            ++masters;
            most = std::max ({ most, std::abs (p.tone.bassDb), std::abs (p.tone.midDb), std::abs (p.tone.trebleDb) });
            off = std::max (off, std::abs (loudnessChangeDb (p)));
            if (first == nullptr) first = &p;
            sameShape = sameShape && p.bands.size() == first->bands.size();
            for (size_t i = 0; sameShape && i < p.bands.size(); ++i)
                sameShape = p.bands[i].type == first->bands[i].type && p.bands[i].slope == first->bands[i].slope && p.bands[i].chan == first->bands[i].chan;
        }
        check (sane, "presets: every value in a sensible range, each with its reason", (double) factoryPresets().size());
        check (masters == 4 && most <= 1.5, "master presets: four, and no move over 1.5 dB", most);
        check (sameShape, "master presets: the same band types, so switching glides");
        check (off < 1.5, "master presets: small level match", off);
    }
    std::printf (fails == 0 ? "All uFEQ checks passed\n" : "Some uFEQ checks failed\n");
    return fails == 0 ? 0 : 1;
}
