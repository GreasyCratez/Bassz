// Bassz and Uprightz: what the player relies on, checked on the real plugin class (no host).
// Names against the tables of the engine, defaults, tuning, silence after loading, grooves on the beat, walking lines that
// stay in range and land on the roots, every factory program, and random use at three sample rates with blocks of 1 to 511.
//     bass_test walk            prints the walking lines
//     bass_test basics | walks 0..3 | programs 0..3 | random 0..2      one part, so that the parts can run side by side (tools/build_all.py)
#include "gz_test_first.h"
using E = mpc::MidiEvent;

struct Tested : PLUGIN { using PLUGIN::player_; using PLUGIN::strings_; };
static Rig<Tested> rig;

static E pedal(int v) { E e; e.size = 3; e.data[0] = 0xB0; e.data[1] = 64; e.data[2] = (uint8_t)v; return e; }
// the KEYS buttons: every key plays, at once, whatever the MPC is doing, and stops when it is let go
template <class R> static void byHand(R& rig, int strings)
{
    char s[240];
    static const char* const names[] = { "PADS", "CHORD", "STRINGS", "NOTES" };
    for (int mode = 1; mode < 4; ++mode)
    {
        int dead = 0, rings = 0, tries = 0; std::string which;
        for (bool running : { false, true })
        {
            rig.open(); rig.p->set(kkeymode, (float)mode); rig.p->set(kcouple, 0); rig.p->set(krelease, 10); rig.run(0.1); rig.playing = running; rig.ppq = 0.13;
            for (int k = 24; k <= 108; ++k)
            {
                rig.block(128, { E::noteOn(0, k, 100) }); const float a = rig.run(0.06); rig.run(0.05);
                rig.block(128, { E::noteOff(0, k) }); rig.run(0.55); const float b = rig.run(0.03);
                ++tries; if (a < 0.012f) { ++dead; which += " " + std::to_string(k); } if (b > 0.25f * a) { ++rings; which += " (" + std::to_string(k) + ")"; }
            }
        }
        std::snprintf(s, sizeof s, "KEYS on %s: all keys 24 to 108 sound within 60 ms and stop (%d of %d silent, %d ring on)", names[mode], dead, tries, rings);
        check(!dead && !rings, s + which.substr(0, 90));
        rig.open(); rig.p->set(kkeymode, (float)mode); rig.block(128);
        rig.block(32, { E::noteOn(0, 55, 100), E::noteOff(0, 55, 20) }); const float a = rig.run(0.2); rig.run(2.5); const float b = rig.run(0.1);
        std::snprintf(s, sizeof s, "KEYS on %s: a key shorter than its stroke still plays and stops (%.3f, then %.4f)", names[mode], a, b); check(a > 0.01f && b < 0.01f, s);
        rig.open(); rig.p->set(kkeymode, (float)mode); rig.block(128);
        rig.block(128, { pedal(127) }); rig.block(128, { E::noteOn(0, 55, 100) }); rig.run(0.1); rig.block(128, { E::noteOff(0, 55) }); rig.run(0.5); const float c = rig.run(0.1);
        rig.block(128, { pedal(0) }); rig.run(1.5); const float d = rig.run(0.1);
        std::snprintf(s, sizeof s, "KEYS on %s: the pedal holds it, and lets it go (%.3f, then %.4f)", names[mode], c, d); check(c > 0.01f && d < 0.3f * c, s);
    }
    rig.open(); rig.p->set(kkeymode, 2); rig.p->set(kcouple, 0); rig.block(128);
    int right = 0; static const int white[6] = { 0, 2, 4, 5, 7, 9 };
    for (int oct = 0; oct < 4; ++oct) for (int i = 0; i < strings; ++i)
    {
        rig.run(1.2); rig.block(128, { E::noteOn(0, 48 + 12 * oct + white[i], 100) }); rig.run(0.03);
        int most = 0; for (int q = 1; q < strings; ++q) if (rig.p->strings_.level(q) > rig.p->strings_.level(most)) most = q;
        const int pc = (((int)std::lround(rig.p->strings_.note(i)) - (int)rig.p->get(kc1r)) % 12 + 12) % 12;
        right += most == i && (gz::typeTones((int)rig.p->get(kc1t)) >> pc & 1); rig.block(128, { E::noteOff(0, 48 + 12 * oct + white[i]) });
    }
    std::snprintf(s, sizeof s, "STRINGS: the white keys are the strings, on notes of the chord (%d of %d)", right, 4 * strings); check(right == 4 * strings, s);
    rig.open(); rig.p->set(kkeymode, 1); rig.p->set(kkeychord, 5); rig.block(128); rig.p->setProgram(5); rig.block(128); rig.block(128);
    check(rig.p->get(kkeymode) == 1 && rig.p->get(kkeychord) == 5, "a program leaves KEYS and its chord alone");
    rig.open(); rig.run(0.1); rig.p->set(kkeychord, 3); rig.block(128); check(rig.p->get(kkeymode) == 1 && rig.p->get(kkeychord) == 3, "choosing a chord for the keys turns CHORD on");
    rig.p->set(kp3, 1); rig.block(128); rig.block(128); check(rig.p->get(kkeychord) == rig.p->get(kc3t) + 1, "with CHORD on, a chord pad on the screen puts its kind on the keys");
    rig.open(); rig.run(0.1); rig.block(128, { E::noteOn(0, 36, 100) }); rig.run(0.5); rig.p->set(kkeymode, 3); rig.run(2.5); const float q = rig.run(0.2);
    rig.block(128, { E::noteOff(0, 36) }); rig.p->set(kkeymode, 0); const float r = rig.run(0.5);
    check(q < 0.01f && r < 0.01f, "another KEYS button ends what the old one held, and it does not come back");
}

static double pitch(const std::vector<float>& x, double rate, double about)   // autocorrelation peak, interpolated
{
    const int N = 24000; const int off = (int)(0.35 * rate);
    auto ac = [&](int lag) { double s = 0; for (int i = 0; i < N; ++i) s += (double)x[off + i] * x[off + i + lag]; return s; };
    const int many = std::max(1, (int)(0.09 * about));
    const int c = (int)(many * rate / about); int best = c; double top = -1e18;
    for (int k = (int)(c * 0.975); k <= (int)(c * 1.025) + 1; ++k) { const double v = ac(k); if (v > top) { top = v; best = k; } }
    const double a = ac(best - 1), b = top, d = ac(best + 1);
    return many * rate / (best + 0.5 * (a - d) / (a - 2 * b + d));
}
static void plain()                                                    // every knob at its default
{
    for (int i = 0; i < Count; ++i) if (i < kSound && !(i >= kp1 && i <= kplatex)) rig.p->set(i, rig.p->param(i).def);
    rig.block(128);
}
template <class F> static void names(int id, int count, const char* what, F f)
{
    const auto c = rig.p->param(id).choices;
    bool ok = (int)c.size() == count; std::string bad;
    for (int i = 0; i < count && ok; ++i) if (c[(size_t)i] != f(i)) { ok = false; bad = c[(size_t)i] + " / " + f(i); }
    check(ok, std::string("panel and engine agree on ") + what + (bad.empty() ? "" : ": " + bad));
}
static const char* kNoteNames[12] = { "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B" };

static std::vector<std::pair<double, int>> line(int key, double beats)      // what the bass plays: (beat, note)
{
    std::vector<std::pair<double, int>> out;
    rig.playing = true; rig.ppq = 0; rig.block(64, { E::noteOn(0, key, 100) });
    int n = rig.p->player_.struck; if (n) out.push_back({ 0, rig.p->player_.struckNote });
    n = rig.p->player_.struck;
    while (rig.ppq < beats)
    {
        const double at = rig.ppq; rig.block(64);
        if (rig.p->player_.struck != n) { n = rig.p->player_.struck; out.push_back({ at, rig.p->player_.struckNote }); }
    }
    return out;
}

int main(int argc, char** argv)
{
    char s[240];
    const std::string part = argc > 1 ? argv[1] : "all"; const int slice = argc > 2 ? std::atoi(argv[2]) : -1;
    auto on = [&part](const char* w) { return part == "all" || part == w; };
    auto end = [] { std::printf(failures ? "%d FAILED\n" : "all passed\n", failures); return (int)(failures != 0); };
    if (on("hand"))
    {
        byHand(rig, 4);
        int bad = 0, tries = 0, few = 0; std::string which;                // CHORD: the key at the bottom, only notes of its chord above it, in reach of a hand
        for (int tun = 0; tun < gz::kBassTunings; ++tun) for (int type = 0; type < gz::kTypes; ++type) 
        {
            rig.open(); rig.p->set(ktuning, (float)tun); rig.p->set(kkeymode, 1); rig.p->set(kkeychord, (float)(type + 1)); rig.p->set(khold, 0); rig.block(128);
            for (int key = 30; key <= 90; key += 1 + (tun > 0) * 2)
            {
                rig.block(256, { E::noteOn(0, key, 100) }); for (int k = 0; k < 8; ++k) rig.block(256);
                int low = 999, lo = 99, hi = 0, n = 0; bool in = true;
                for (int i = 0; i < 4; ++i) if (rig.p->player_.fret(i) >= 0)
                {
                    const int f = rig.p->player_.fret(i), note = rig.p->player_.open(i) + f;
                    ++n; low = std::min(low, note); in = in && (gz::typeTones(type) >> ((((note - key) % 12) + 12) % 12) & 1); if (f) { lo = std::min(lo, f); hi = std::max(hi, f); }
                }
                ++tries; few += n < 2;
                if (!in || !n || (low - key) % 12 || hi - lo > 8) { ++bad; if (which.size() < 80) which += " " + std::to_string(tun) + "/" + std::to_string(type) + "/" + std::to_string(key); }
                rig.block(256, { E::noteOff(0, key) });
            }
        }
        std::snprintf(s, sizeof s, "CHORD: every key has its own chord with the key at the bottom (%d of %d wrong, %d of one note)", bad, tries, few); check(!bad && few < tries / 8, s + which);
    }
    if (on("basics")) {
    rig.open(); rig.p->set(0, rig.p->get(0));
    check(rig.run(3) < 1e-5f, "silent after loading");
    check(rig.p->wrongDefault().empty(), "defaults agree with the default groove and changes " + rig.p->wrongDefault());

    names(kstrings, gz::kBassSets, "strings", [](int i) { return std::string(gz::bassSet(i).name); });
    names(ktuning, gz::kBassTunings, "tunings", [](int i) { return std::string(gz::bassTuning(i).name); });
    names(kprog, gz::kBassSongs, "changes", [](int i) { return std::string(gz::bassSong(i).name); });
    names(kgroove, kGrooveCount, "grooves", [](int i) { return std::string(kGrooves[i].name); });
#ifdef IS_BASSZ
    names(kamp, gz::kAmps, "amps", [](int i) { return std::string(gz::ampModel(i).name); });
    names(kcab, gz::kCabs, "cabinets", [](int i) { return std::string(gz::cabModel(i).name); });
    names(kpickup, gz::kBassPickups, "pickups", [](int i) { return std::string(gz::bassPickup(i).name); });
#else
    names(kbody, gz::kBodies, "bodies", [](int i) { return std::string(gz::bodyModel(i).name); });
    names(kera, gz::kEras, "eras", [](int i) { return std::string(gz::eraModel(i).name); });
#endif

    }
    if (part == "walk")
    {
        for (int style = 0; style < 8; ++style) for (int take : { 1, 2 })
        {
            rig.open(); plain(); rig.p->set(kplay, 2); rig.p->set(ksong, 1); rig.p->set(kprog, 6); rig.block(128); rig.block(128);
            rig.p->set(kwstyle, (float)style); rig.p->set(kwtake, (float)take); rig.p->set(khuman, 0); rig.p->set(klay, 0); rig.bpm = 140;
            std::printf("%-10s take %d: ", rig.p->param(kwstyle).choices[(size_t)style].c_str(), take);
            double bar = 0;
            for (auto& n : line(36, 16)) { while (n.first >= bar + 3.95) { bar += 4; std::printf("| "); } std::printf("%s%d", kNoteNames[n.second % 12], n.second / 12 - 1); const double f = n.first - std::floor(n.first + 0.03); std::printf(f > 0.06 ? "' " : " "); }
            std::printf("\n");
        }
        return 0;
    }

    if (on("basics")) {
    // pitch: plucked and, where there is one, bowed
    double worst = 0; [[maybe_unused]] double bowed = 0;
    for (int note : { 40, 45, 50, 55, 59, 62, 67 })
    {
        auto cents = [&](int hand) {
            rig.open(); plain();
            rig.p->set(kplay, 0); rig.p->set(khand, (float)hand); rig.p->set(khuman, 0); rig.p->set(ktune, 0); rig.p->set(kcouple, 0); rig.p->set(koctave, -1);
            rig.block(128); rig.block(128, { E::noteOn(0, note, 80) }); rig.run(1.6);
            const double hz = 440 * std::pow(2.0, (note - 12 - 69) / 12.0);
            return 1200 * std::log2(pitch(rig.l, rig.rate, hz) / hz); };
        double c = cents(0);
        if (std::getenv("SHOW")) std::printf("     note %d %+.2f\n", note - 12, c);
        if (std::fabs(c) > std::fabs(worst)) worst = c;
#ifndef IS_BASSZ
        c = cents(2);
        if (std::getenv("SHOW")) std::printf("     bowed %d %+.2f\n", note - 12, c);
        if (std::fabs(c) > std::fabs(bowed)) bowed = c;
#endif
    }
    std::snprintf(s, sizeof s, "plucked notes in tune, E1 to G3 (furthest %+.1f cents)", worst); check(std::fabs(worst) < 6, s);
#ifndef IS_BASSZ
    std::snprintf(s, sizeof s, "bowed notes in tune (furthest %+.1f cents)", bowed); check(std::fabs(bowed) < 12, s);
#endif

    // a groove stands on the song's grid, whatever the block size
    for (int block : { 32, 128, 500 })
    {
        rig.open(); plain(); rig.p->set(kplay, 1); rig.p->set(khuman, 0); rig.p->set(klay, 0); rig.p->set(kswing, 0); rig.block(64);
        for (int i = 0; i < 16; ++i) { rig.p->set(kn01 + i, i % 4 ? 9.f : 4.f); rig.p->set(kt01 + i, 1); if (i % 3 == 2) rig.block(64); }
        rig.block(64); rig.playing = true; rig.ppq = 3.9; rig.bpm = 97;
        int seen = 0, count = rig.p->player_.struck; double off = 0; bool down = false;
        while (rig.ppq < 8.4)
        {
            const double p0 = rig.ppq, len = block * rig.bpm / (60 * rig.rate);
            if (!down) { rig.block(block, { E::noteOn(0, 36, 100) }); down = true; count = std::max(count, rig.p->player_.struck); continue; } else rig.block(block);
            if (rig.p->player_.struck != count) { count = rig.p->player_.struck; const double b = std::round(p0 + len / 2); ++seen; off = std::max(off, std::max(p0 - b, b - p0 - len) * 60000 / rig.bpm); }
        }
        std::snprintf(s, sizeof s, "groove notes land on the beat, blocks of %d (%d found, furthest %.1f ms)", block, seen, off); check(seen == 5 && off < 3, s);
    }

    }
    // walking: roots under the changes, inside the range, never the same bar twice running, the same take twice alike
    if (on("walks")) for (int style = 0; style < 8; ++style)
    {
        if (slice >= 0 && style % 4 != slice) continue;
        int roots = 0, bars = 0, wide = 0, jumps = 0, notes = 0; bool same = true;
        for (int take = 1; take <= 32; ++take)
        {
            std::vector<std::pair<double, int>> first;
            for (int again = 0; again < (take < 4 ? 2 : 1); ++again)
            {
                rig.open(); plain(); rig.p->set(kplay, 2); rig.p->set(ksong, 1); rig.p->set(kprog, 6); rig.block(128); rig.block(128);
                rig.p->set(kwstyle, (float)style); rig.p->set(kwtake, (float)take); rig.p->set(khuman, 0); rig.p->set(klay, 0); rig.bpm = 180;
                auto l = line(36, 16);
                if (again) { same = same && l.size() == first.size(); for (size_t i = 0; same && i < l.size(); ++i) same = l[i].second == first[i].second; continue; }
                first = l;
                for (int bar = 0; bar < 4; ++bar)
                {
                    const int root = (int)rig.p->get(kc1r + 2 * ((int)rig.p->get(kl01 + bar))); ++bars;
                    for (auto& n : l) if (n.first > bar * 4 - 1.05 && n.first < bar * 4 + 1.1 && n.second % 12 == root) { ++roots; break; }
                }
                for (size_t i = 0; i < l.size(); ++i) { ++notes; wide += l[i].second < 28 || l[i].second > 28 + 32; if (i) jumps += std::abs(l[i].second - l[i - 1].second) > 12; }
            }
        }
        std::snprintf(s, sizeof s, "%s: %.0f%% of the changes on the root, %.1f notes a bar, %d out of range, %d leaps over an octave", rig.p->param(kwstyle).choices[(size_t)style].c_str(), 100.0 * roots / bars, (double)notes / bars, wide, jumps);
        check(same && wide == 0 && roots > bars * 0.85 && jumps < notes / 20, s);
    }

    if (on("basics")) {
    // the screen
    rig.open(); plain(); rig.block(128); rig.p->set(kp3, 1); check(rig.run(1) > 0.02f, "a chord pad on the screen plays");
    rig.open(); plain(); rig.block(128); rig.p->set(kplate, 0.6f); rig.block(128); rig.p->set(kplatex, 0.4f); check(rig.run(1) > 0.01f, "a finger on the drawn neck plays");
    {                                                                  // it plays the string that is drawn under it, and the fret (tools/bz_geom.py)
        int right = 0, tries = 0;
        for (int k = 0; k < 4; ++k) for (float off : { -0.11f, 0.0f, 0.11f }) for (int fret : { 3, 9 })
        {
            const float y = (42 + 140 * k) / 504.0f + off;
            if (y < 0 || y > 1) continue;
            rig.open(); plain(); rig.p->set(kcouple, 0); rig.block(128); rig.run(2.2);     // the picture keeps still for two seconds after a load
            rig.p->set(kplate, 1 - y);
            rig.p->set(kplatex, 0.052f + 0.913f * (1 - std::pow(2.0f, -(fret + (rig.p->get(kfretless) > 0.5f ? 0.25f : -0.3f)) / 12))); rig.block(128); rig.run(0.3);
            int moving = 0; for (int i = 0; i < 4; ++i) moving += rig.p->get(kv4 + i) > 0;
            right += moving == 1 && rig.p->get(kv4 + k) > 0 && (int)rig.p->get(kd4 + k) == fret + 1; ++tries;
        }
        char t[120]; std::snprintf(t, sizeof t, "a touch plays the string and the fret under it (%d of %d)", right, tries); check(right == tries, t);
    }
    rig.open(); plain(); rig.block(128);
    std::vector<float> before; for (int i = 0; i < 16; ++i) before.push_back(rig.p->get(kn01 + i));
    rig.p->set(kgroove, 5); rig.block(128); rig.block(128);
    bool moved = false; for (int i = 0; i < 16; ++i) moved |= rig.p->get(kn01 + i) != before[(size_t)i];
    check(moved, "the Groove knob writes the grid");
    rig.p->set(kn02, 2); rig.block(128); check(rig.p->get(kn02) == 2, "one step stays as it was set");
    { const float root = rig.p->get(kc1r); const int key = (int)rig.p->get(kkey); rig.p->set(kkey, (float)((key + 7) % 12)); rig.block(128); check((int)(rig.p->get(kc1r) - root + 12) % 12 == 7, "Key moves the chords"); }

    }
#ifdef IS_BASSZ
    if (on("basics")) {
    // the groove switch: off, a key is one note and nothing else, in every kind of Play; programs leave it alone
    auto struck = [&](float play, float song, float sw, bool screen) {
        rig.open(); plain(); rig.p->set(kplay, play); rig.p->set(ksong, song); rig.p->set(kgrooveon, sw); rig.block(128); rig.block(128);
        rig.playing = true; rig.ppq = 0;
        const int n = rig.p->player_.struck;
        if (screen) rig.p->set(kp1, 1); else if (song < 2) rig.block(128, { E::noteOn(0, 36, 100) });
        rig.run(4); return rig.p->player_.struck - n; };
    check(struck(1, 0, 1, false) > 8 && struck(2, 0, 1, false) > 4 && struck(1, 2, 1, false) > 8, "switch on: a held key starts the groove or the walk, Auto starts by itself");
    check(struck(1, 0, 0, false) == 1 && struck(2, 1, 0, false) == 1, "switch off: a held key is one note");
    check(struck(1, 2, 0, false) == 0, "switch off: Song on Auto stays silent");
    check(struck(1, 0, 0, true) == 1, "switch off: a chord pad on the screen is one note");
    bool right = true;
    for (int key = 36; key < 60; ++key)
    {
        rig.open(); plain(); rig.p->set(kgrooveon, 0); rig.p->set(koctave, 0); rig.block(128);
        rig.block(128, { E::noteOn(0, key, 100) }); rig.run(0.05); right = right && rig.p->player_.struckNote == key;
    }
    check(right, "switch off: every key plays its own note");
    rig.open(); plain(); rig.p->set(kgrooveon, 0); rig.block(128); rig.p->setProgram(5); rig.block(128); rig.block(128);
    check(rig.p->get(kgrooveon) == 0 && rig.p->get(kplay) == 1, "a program leaves the switch alone");
    rig.open(); plain(); rig.p->set(khold, 1); rig.block(128); rig.block(128, { E::noteOn(0, 36, 100) }); rig.block(128, { E::noteOff(0, 36) }); rig.run(1);
    { const bool kept = rig.p->player_.playing(); rig.p->set(kgrooveon, 0); rig.block(128); rig.run(6); const float quiet = rig.run(1);
      rig.p->set(kgrooveon, 1); rig.block(128); check(kept && quiet < 0.02f && rig.run(1) < 0.02f, "switching off ends a groove on Hold, and it does not come back by itself"); }
    rig.open(); plain(); rig.p->set(kplay, 0); rig.p->set(kgrooveon, 0); rig.block(128); rig.block(128); rig.p->set(kgrooveon, 1); rig.block(128);
    check(rig.p->get(kplay) == 1, "switching on turns Play from Notes to Groove");
    }
#endif
    // every program: sounds, stays inside, stops after the key is released, sits in the middle
    if (on("programs")) {
    rig.open();
    int bad = 0; float loudest = 0; double slowest = 0, balance = 0; std::string which, heavy;
    for (int n = 0; n < rig.p->numPrograms(); ++n)
    {
        if (slice >= 0 && n % 4 != slice) continue;
        rig.open(44100, n); rig.playing = true; rig.spent = rig.seconds = 0;
        const int key = rig.p->get(kplay) < 0.5f ? 45 : 36;
        rig.block(128, { E::noteOn(0, key, 100) });
        const float a = rig.run(2.5);
        double x = 1e-12, y = 1e-12; for (size_t i = 0; i < rig.l.size(); ++i) { x += rig.l[i] * rig.l[i]; y += rig.r[i] * rig.r[i]; }
        balance = std::max(balance, std::fabs(10 * std::log10(x / y)));
        if (rig.spent / rig.seconds > slowest) { slowest = rig.spent / rig.seconds; heavy = rig.p->programName(n); }
        rig.block(128, { E::noteOff(0, key) }); rig.playing = false; rig.run(9); const float tail = rig.run(1);
        if (a < 0.03f || !rig.finite || rig.top > 1 || tail > 0.02f) { ++bad; which += std::string(" ") + rig.p->programName(n) + (tail > 0.02f ? "(rings on)" : ""); }
        loudest = std::max(loudest, rig.top);
    }
    std::snprintf(s, sizeof s, "%d programs play, stay in range and end (loudest %.2f)%s", rig.p->numPrograms(), loudest, which.c_str()); check(!bad, s);
    std::snprintf(s, sizeof s, "left and right agree within %.1f dB", balance); check(balance < 7, s);
    std::printf("     heaviest program %s: %.2f %% of one core of this computer\n", heavy.c_str(), 100 * slowest);

    }
    // anything at all, at any block size
    unsigned seed = 1; auto rnd = [&seed] { seed = seed * 1664525u + 1013904223u; return (seed >> 8) / 16777216.0f; };
    if (on("random")) for (int which = 0; which < 3; ++which)
    {
        if (slice >= 0 && which != slice) continue;
        const double sr = which == 0 ? 44100 : which == 1 ? 48000 : 96000;
        rig.open(sr); rig.inside = 0; rig.playing = true;
        for (int k = 0; k < 3000; ++k)
        {
            if (k % 3 == 0) { const int i = (int)(rnd() * kSound); const auto& q = rig.p->param(i); float v = q.min + rnd() * (q.max - q.min); if (q.kind != mpc::Param::Kind::Float) v = std::round(v); rig.p->set(i, v); }
            if (k % 200 == 199) rig.ppq = rnd() * 64;
            if (k % 40 == 39) rig.p->set(rnd() < 0.7f ? kkeymode : kkeychord, std::floor(rnd() * 4));
            if (k % 50 == 49) rig.block(16, { pedal(rnd() < 0.5f ? 0 : 127) });
            if (k % 333 == 332) rig.p->setProgram((int)(rnd() * rig.p->numPrograms()));
            const int n = 1 + (int)(rnd() * 510), note = 24 + (int)(rnd() * 72);
            if (rnd() < 0.3f) rig.block(n, { E::noteOn(0, note, 1 + (int)(rnd() * 126)) });
            else if (rnd() < 0.4f) rig.block(n, { E::noteOff(0, note) });
            else rig.block(n);
        }
        std::snprintf(s, sizeof s, "random use at %.0f Hz (peak %.2f)", sr, rig.top); check(rig.finite && rig.top <= 1, s);
        std::snprintf(s, sizeof s, "process() allocates nothing (%ld)", rig.inside); check(!rig.inside, s);
    }
    return end();
}
