// Extracted unchanged from Djenty Donkey 1.0.0 tests/dsp_test.cpp (AGPLv3).
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include "dsp/Amp5150.h"
#include "dsp/Filters.h"
using namespace vamp;

static bool faultRecoveryTests(double rate, int section)
{
    std::printf ("\n== fault recovery: one bad sample at 0.4 s (RED gain 5, master 6, %.1f kHz, section %d) ==\n",rate/1000.,section);
    const int n = (int) (rate * 1.0), at = (int) (rate * 0.4);

    auto dry = [&] (int i)
    {
        const double t = i / rate, env = std::exp (-12.0 * std::fmod (t, 0.125));
        return 0.3 * env * (std::sin (2 * kPi * 82.4 * t) + std::sin (2 * kPi * 123.5 * t)) / 2.0;
    };

    // where = 0: bad sample into the preamp input, 1: into the power amp input, 2: the input sample replaced
    // by the previous one (a lost sample can't be recovered: this is the best any fault handling can do)
    // mode: Preamp5150 channel (RED and BLUE: each the whole preamp as one circuit)
    bool injectionOkay=true;
    auto render = [&] (int where, double bad, long long* failures = nullptr, int mode = Preamp5150::Red)
    {
        Preamp5150 pre;
        PowerAmp5150 pa;
#ifdef DYSTORATOR_TEST_ECO
        pre.setEcoMode(true);pa.setEcoMode(true);
#endif
        pre.prepare (rate);
        pre.setMode (mode);
        pre.setControls (0.5, 0.5, 0.5, 0.6, 0.6);
        pa.setControls (0.5, 0.5);
        pa.prepare (rate);
        pa.statFailures = 0;
        std::vector<double> y ((size_t) n);
        for (int i = 0; i < n; ++i)
        {
            const bool hit = i == at && where >= 0;
            // solve reported bad once (retry) / twice (hold): 5 / 6 power amp,
            // 7 / 8 the channel's preamp circuit
            if (hit && (where == 5 || where == 6)) pa.testFaults = where - 4;
            if (hit && (where == 7 || where == 8)) (mode == Preamp5150::Red ? pre.lead : pre.blue).injectTestFaults(section, where - 6);
            // 9 / 10: the channel's preamp / the power amp ends a solve unconverged and 300 V off (must be caught);
            // 11 / 12: the preamp / power amp fails for 2 ms (twice the hold time: back to the idle point)
            if (hit && where == 9) (mode == Preamp5150::Red ? pre.lead : pre.blue).injectTestCorruption(section, 1);
            if (hit && where == 10) pa.testCorrupt = 1;
            if (hit && where == 11) (mode == Preamp5150::Red ? pre.lead : pre.blue).injectTestFaults(section, (int) (4e-3 * rate));
            if (hit && where == 12) pa.testFaults = (int) (4e-3 * rate);
            double v = pre.process (hit && where == 0 ? bad : hit && where == 2 ? dry (i - 1) : dry (i));
            y[(size_t) i] = pa.process (hit && where == 1 ? bad : v);
        }
        if (where==7||where==8||where==9||where==11)
            injectionOkay &= (mode==Preamp5150::Red?pre.lead:pre.blue).testInjectionConsumed(section);
        if (failures) *failures = pa.statFailures + pre.lead.failures() + pre.blue.failures();
        return y;
    };

    const std::vector<double> refs[2] = { render (-1, 0.0, nullptr, Preamp5150::Red), render (-1, 0.0, nullptr, Preamp5150::Blue) };
    const auto& ref = refs[0];
    double refPeak = 0.0;
    for (double v : ref) refPeak = std::max (refPeak, std::abs (v));

    // audio-band deviation from the clean render of the same channel: max and the time it stays above 1% of the
    // clean (RED) peak
    struct Dev { bool finite; double raw, band, ms; };
    auto deviation = [&] (const std::vector<double>& y, int mode = Preamp5150::Red)
    {
        const auto& ref = refs[mode == Preamp5150::Red ? 0 : 1];
        Biquad lp1, lp2;
        lp1.set (Biquad::Type::lowPass, rate, 20000.0, 0.5412);
        lp2.set (Biquad::Type::lowPass, rate, 20000.0, 1.3066);
        Dev r { true, 0.0, 0.0, 0.0 };
        int last = at;
        for (int i = 0; i < n; ++i)
        {
            if (! std::isfinite (y[(size_t) i])) { r.finite = false; continue; }
            const double e = y[(size_t) i] - ref[(size_t) i];
            const double d = std::abs ((double) lp2.process (lp1.process ((float) e)));
            r.raw = std::max (r.raw, std::abs (e));
            r.band = std::max (r.band, d);
            if (d > 0.01 * refPeak) last = i;
        }
        r.ms = (last - at) * 1000.0 / rate;
        return r;
    };
    const Dev best[2] = { deviation (render (2, 0.0, nullptr, Preamp5150::Red), Preamp5150::Red),
                          deviation (render (2, 0.0, nullptr, Preamp5150::Blue), Preamp5150::Blue) };

    bool ok = true;
    constexpr int R = Preamp5150::Red, B = Preamp5150::Blue;
    struct Case { const char* name; int where; double bad; int mode; };
    const Case cases[] = {
        { "NaN  -> power amp",            1, std::nan (""), R },
        { "+inf -> power amp",            1, HUGE_VAL,      R },
        { "NaN  -> preamp (RED)",         0, std::nan (""), R },
        { "+inf -> preamp (RED)",         0, HUGE_VAL,      R },
        { "NaN  -> preamp (BLUE)",        0, std::nan (""), B },
        { "RED preamp fails, retry",      7, 0.0,           R },
        { "BLUE preamp fails, retry",     7, 0.0,           B },
        { "power amp fails, retry",       5, 0.0,           R },
        { "RED preamp unconverged, 300 V off", 9, 0.0,      R },
        { "BLUE preamp unconverged, 300 V", 9, 0.0,         B },
        { "power amp unconverged, 300 V", 10, 0.0,          R },
    };
    std::printf ("clean render: peak %.1f V at the speaker (RED)\n", refPeak);
    // Deviation in the audio band (4th-order Butterworth low-pass at 20 kHz, what the downsampler keeps).
    // Pass: finite, no worse than the lost-sample floor (+10% / 0.1 V), back within 1% of the peak after 1 ms.
    std::printf ("%-28s %7s %12s %14s %15s %7s\n", "case", "finite", "raw max (V)", "<20k max (V)", "<20k > 1% (ms)", "result");
    for (int m : { R, B })
    {
        const Dev& f = best[m == R ? 0 : 1];
        std::printf ("%-28s %7s %12.2f %14.2f %15.2f %7s\n", m == R ? "(floor: input held, RED)" : "(floor: input held, BLUE)",
                     "yes", f.raw, f.band, f.ms, "");
    }
    for (const auto& c : cases)
    {
        const Dev& f = best[c.mode == R ? 0 : 1];
        const Dev r = deviation (render (c.where, c.bad, nullptr, c.mode), c.mode);
        const bool pass = r.finite && r.band < 1.1 * f.band + 0.1 && r.ms < 1.0;
        ok = ok && pass;
        std::printf ("%-28s %7s %12.2f %14.2f %15.2f %7s\n", c.name, r.finite ? "yes" : "NO", r.raw, r.band, r.ms, pass ? "PASS" : "FAIL");
    }
    // Last resort when the retry fails as well: the sample is dropped (states held). Worse than the floor (it
    // upsets the trapezoidal companions), so only finiteness and recovery within 1 ms are required.
    const Case holds[] = { { "RED preamp fails twice, hold", 8, 0.0, R },
                           { "BLUE preamp fails twice, hold", 8, 0.0, B }, { "power amp twice, hold", 6, 0.0, R } };
    for (const auto& c : holds)
    {
        const Dev r = deviation (render (c.where, c.bad, nullptr, c.mode), c.mode);
        const bool pass = r.finite && r.ms < 1.0;
        ok = ok && pass;
        std::printf ("%-24s %7s %12.2f %14.2f %15.2f %7s\n", c.name, r.finite ? "yes" : "NO", r.raw, r.band, r.ms, pass ? "PASS" : "FAIL");
    }
    // Persistent fault (2 ms of failing solves, twice the hold time): the circuit goes back to its idle point, a
    // dropout that has to rebuild (cathode / coupling caps). Required: finite, never louder than 1.2x the clean peak,
    // and back within 1% of the clean peak within 500 ms.
    const Case persistent[] = { { "RED preamp fails 2 ms", 11, 0.0, R }, { "BLUE preamp fails 2 ms", 11, 0.0, B },
                                { "power amp fails 2 ms", 12, 0.0, R } };
    for (const auto& c : persistent)
    {
        const auto y = render (c.where, c.bad, nullptr, c.mode);
        const Dev r = deviation (y, c.mode);
        double peak = 0.0;
        for (double v : y) peak = std::max (peak, std::abs (v));
        const bool pass = r.finite && peak < 1.2 * refPeak && r.ms < 500.0;
        ok = ok && pass;
        std::printf ("%-24s %7s %12.2f %14.2f %15.2f %7s   (peak %.1f V)\n", c.name, r.finite ? "yes" : "NO", r.raw, r.band, r.ms,
                     pass ? "PASS" : "FAIL", peak);
    }

    // Absurd but finite input: a 1 kV spike and 2 s of a 100 V sine at the guitar jack. Large deviations are
    // legitimate here (the circuit really is overdriven); the output must stay finite and physically bounded
    // (the speaker cannot exceed what the output stage can deliver from B+), with no Newton failures.
    std::printf ("\n== extreme input: 1 kV spike, 100 V sine (stays finite and bounded) ==\n");
    {
        long long fails = 0;
        const auto y = render (0, 1000.0, &fails);
        double peak = 0.0; bool finite = true;
        for (double v : y) { finite = finite && std::isfinite (v); peak = std::max (peak, std::abs (v)); }
        const bool pass = finite && peak < 100.0 && fails == 0;
        ok = ok && pass;
        std::printf ("1 kV spike:   finite %s, speaker peak %.1f V, %lld Newton failures  %s\n",
                     finite ? "yes" : "NO", peak, fails, pass ? "PASS" : "FAIL");
    }
    {
        Preamp5150 pre;
        PowerAmp5150 pa;
#ifdef DYSTORATOR_TEST_ECO
        pre.setEcoMode(true);pa.setEcoMode(true);
#endif
        pre.prepare (rate);
        pre.setControls (1.0, 0.5, 0.5, 0.6, 1.0);
        pa.setControls (1.0, 1.0);
        pa.prepare (rate);
        pa.statFailures = 0;
        double peak = 0.0; bool finite = true;
        for (int i = 0; i < (int) (rate * 2.0); ++i)
        {
            const double y = processAmp5150 (pre, pa, 100.0 * std::sin (2 * kPi * 110.0 * i / rate), 1.0);
            finite = finite && std::isfinite (y);
            peak = std::max (peak, std::abs (y));
        }
        const bool pass = finite && peak < 100.0 && pa.statFailures + pre.lead.failures() + pre.blue.failures() == 0;
        ok = ok && pass;
        std::printf ("100 V sine:   finite %s, speaker peak %.1f V, %lld Newton failures  %s\n",
                     finite ? "yes" : "NO", peak, pa.statFailures + pre.lead.failures() + pre.blue.failures(), pass ? "PASS" : "FAIL");
    }
    return ok && injectionOkay;
}

int main()
{
#ifdef DYSTORATOR_TEST_ECO
    // Exercise every actual split section at Draft and the old reference
    // test rate. The injection must be consumed by the running solver.
    bool ok = true;
    for (double rate : {88200.0,352800.0}) for (int section = 0; section < 3; ++section)
        ok = faultRecoveryTests(rate, section) && ok;
    return ok ? 0 : 1;
#else
    return faultRecoveryTests(352800.0, 0) ? 0 : 1;
#endif
}
