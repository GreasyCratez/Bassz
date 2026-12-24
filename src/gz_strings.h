// gz_strings.h - the strings of Acousticz and Electricz: a physical model, no samples.
//
// Every string is a digital waveguide (Smith; Jaffe and Smith's extended Karplus-Strong) with
//   * two planes of vibration, tuned a hair apart and dying at different speeds, which is what makes a note bloom and beat;
//   * a linear-phase loss filter in the loop (high partials die first, tuning stays exact), a few all-passes for the
//     stiffness of the wire (upper partials run sharp), a sub-audio high-pass;
//   * a pluck written into the string as the shape a pick or finger really leaves: a corner at the picking position, whose
//     sharpness follows the pick and the force, so picking near the bridge is thin and over the neck is round;
//   * one lossless junction at the bridge, through which the strings pull on each other;
//   * and, for sound design, a curved bridge that shortens the string as it swings (Buzz) and an endless bow (Drone).
// The loop carries the force on the bridge. A guitar body listens to that; a pickup listens to its slope at two places.
//
// SPDX-License-Identifier: MIT
#pragma once

#include "gz_dsp.h"

namespace gz {

struct StringSet
{
    const char* name;
    float ring;                 // seconds for an open string to fall 60 dB
    float bright;               // seconds the 5 kHz partials take
    float stiff;                // all-pass coefficient (negative), wound strings
    float edge;                 // softens the corner of the pluck, ms
    float beat;                 // cents between the two planes
};
constexpr int kStringSets = 8;
inline const StringSet& stringSet(int i)
{
    static const StringSet s[kStringSets] = {
        { "Steel", 11.0f, 1.10f, -0.26f, 0.05f, 0.9f },  { "Bronze", 10.0f, 1.60f, -0.28f, 0.03f, 1.1f },
        { "Silk", 7.0f, 0.62f, -0.12f, 0.16f, 0.8f },    { "Nylon", 5.0f, 0.36f, -0.05f, 0.34f, 1.3f },
        { "Flatwound", 8.0f, 0.42f, -0.22f, 0.14f, 0.6f },{ "Nickel", 13.0f, 0.95f, -0.24f, 0.05f, 0.6f },
        { "Gut", 3.2f, 0.30f, -0.04f, 0.42f, 1.8f },     { "Piano Wire", 20.0f, 2.40f, -0.52f, 0.02f, 1.6f },
    };
    return s[i < 0 ? 0 : i >= kStringSets ? kStringSets - 1 : i];
}

class Strings
{
public:
    static constexpr int kCount = 12;                                  // six, and their twins on a twelve-string
    static constexpr int kLen = 2048;

    struct Feel                                                        // set once a block, applies to the next plucks
    {
        int set = 0;
        float sustain = 0.5f, age = 0.3f, palm = 0, buzz = 0, stiff = 0, drone = 0;
        float bend = 0;                                                // semitones, all strings
        float couple = 0.35f;
    };

    void prepare(float fs)
    {
        fs_ = fs;
        for (auto& s : s_) s.clear();
    }
    void reset() { for (auto& s : s_) s.clear(); }

    void set(const Feel& f) { feel_ = f; }

    // pos 0..0.5: where along the string; edge: 0 soft finger .. 1 hard pick; scrape: pick noise; keep: how much of the old
    // swing survives the pick; mute: 0 rings, 1 is a dead string
    void pluck(int i, float note, float vel, float pos, float edge, float scrape, float mute)
    {
        Str& s = s_[i];
        const StringSet& set = stringSet(feel_.set);
        s.note = note; s.t60 = -1; s.mute = mute; s.on = true;
        s.hammer = 0;
        aim(s, i, true);
        const int n = std::min(kLen - 8, (int)s.dA);
        const float v = 0.12f + 0.88f * vel * vel;
        const float T = fs_ / midiHz(note);
        pos = clampf(pos, 0.03f, 0.5f);
        const int wide = std::max(2, (int)(pos * T));
        const float ms = set.edge + 0.95f * (1 - edge) * (1 - edge) + 0.22f * (1 - vel) * (1 - vel);
        const int rise = std::max(1, std::min(wide, (int)(ms * 0.001f * fs_)));
        const float amp = v * 0.75f / std::sqrt(4 * pos * (1 - pos) + 0.12f) * (mute > 0.5f ? 0.7f : 1.0f);
        const float keep = 0.30f;
        const float grit = scrape * (0.05f + 0.16f * vel);
        const float cA = 0.92f, cB = 0.40f + 0.12f * rng_.bi();                      // the pick pushes mostly across, partly along the top
        float hiss = 0;
        for (int k = 0; k < n; ++k)
        {
            float e;
            if (k < rise) { const float u = (float)k / rise; e = u * u * (3 - 2 * u); }
            else if (k < wide) e = 1;
            else if (k < wide + rise) { const float u = 1 - (float)(k - wide) / rise; e = u * u * (3 - 2 * u); }
            else e = 0;
            e = (e - pos) * amp;
            if (grit > 0)
            {
                const float w = rng_.bi(); hiss += 0.5f * (w - hiss);
                e += (w - hiss) * grit * v * (k < wide + rise ? 1.0f : 0.35f);
            }
            const int a = (s.w + 1 + k - n) & (kLen - 1);
            s.a[a] = keep * s.a[a] + cA * e;
            s.b[a] = keep * s.b[a] + cB * e;
        }
        s.level = std::max(s.level, amp);
    }
    // a hammer-on or pull-off: the string keeps swinging at its new length, with a small knock
    void fret(int i, float note, float knock)
    {
        Str& s = s_[i];
        s.note = note; s.t60 = -1; s.mute = 0; s.on = true;
        aim(s, i, false);
        s.hammer = knock;
    }
    void damp(int i, float seconds) { if (s_[i].on) { s_[i].t60 = seconds; } }
    bool sounding(int i) const { return s_[i].on; }
    float level(int i) const { return s_[i].on ? s_[i].level : 0; }
    float note(int i) const { return s_[i].note; }
    float t60(int i) const { return s_[i].t60; }

    // once every kTick samples
    void tick(int n)
    {
        any_ = 0;
        for (int i = 0; i < kCount; ++i)
        {
            Str& s = s_[i];
            if (!s.on) continue;
            aim(s, i, false);
            s.stepA = (s.dTo - s.dA) / (float)n;
            if (s.level < 1.5e-5f && feel_.drone <= 0) { s.clear(); continue; }
            s.peak *= 0.5f;
            live_[any_++] = i;
        }
        couple_ = any_ > 1 ? 0.010f * feel_.couple : 0;
    }
    // one sample: afterwards out(i) is the force on the bridge
    void run()
    {
        float sum = 0;
        for (int q = 0; q < any_; ++q)
        {
            Str& s = s_[live_[q]];
            s.dA += s.stepA;
            const float swing = s.a[(s.w + 2 - (int)s.dA) & (kLen - 1)];
            const float d = s.dA - s.buzz * (swing > 0 ? swing : 0.0f);
            float x = read(s.a, s.w, d), y = read(s.b, s.w, d + s.off);
            // stiffness
            if (s.ap != 0)
                for (int k = 0; k < 3; ++k)
                {
                    const float u = x - s.ap * s.zA[k]; const float o = s.ap * u + s.zA[k]; s.zA[k] = u; x = o;
                    const float r = y - s.ap * s.zB[k]; const float p = s.ap * r + s.zB[k]; s.zB[k] = r; y = p;
                }
            // losses: h1 h0 h1, one sample of delay whatever the setting
            const float fa = s.h0 * s.xA1 + s.h1 * (x + s.xA2); s.xA2 = s.xA1; s.xA1 = x;
            const float fb = s.g0 * s.xB1 + s.g1 * (y + s.xB2); s.xB2 = s.xB1; s.xB1 = y;
            s.dcA += dc_ * (fa - s.dcA); s.dcB += dc_ * (fb - s.dcB);
            s.fA = fa - s.dcA; s.fB = fb - s.dcB;
            sum += s.fA;
        }
        const float pull = couple_ * sum;
        for (int q = 0; q < any_; ++q)
        {
            Str& s = s_[live_[q]];
            const float f = clampf(s.fA - pull + s.kick, -6, 6);
            s.kick = 0;
            s.w = (s.w + 1) & (kLen - 1);
            s.a[s.w] = f; s.b[s.w] = s.fB;
            s.out = f + 0.55f * s.fB;
            const float r = std::fabs(s.out);
            if (r > s.peak) s.peak = r;
        }
    }
    int count() const { return any_; }
    int index(int q) const { return live_[q]; }
    float out(int i) const { return s_[i].out; }
    float before(int i, float samples) const                          // what the bridge felt a moment ago
    {
        const Str& s = s_[i];
        const float p = clampf(samples, 0, (float)(kLen - 4));
        const int k = (int)p; const float t = p - (float)k;
        const float a = s.a[(s.w - k) & (kLen - 1)] + 0.55f * s.b[(s.w - k) & (kLen - 1)];
        const float b = s.a[(s.w - k - 1) & (kLen - 1)] + 0.55f * s.b[(s.w - k - 1) & (kLen - 1)];
        return a + t * (b - a);
    }
    void levels() { for (int q = 0; q < any_; ++q) { Str& s = s_[live_[q]]; s.level = std::max(s.peak, s.level * 0.96f); } }

private:
    struct Str
    {
        float a[kLen], b[kLen];
        int w = 0;
        bool on = false;
        float note = 40, dA = 100, dTo = 100, stepA = 0, off = 0, buzz = 0;
        float h0 = 1, h1 = 0, g0 = 1, g1 = 0, ap = 0, h0To = 1, h1To = 0, g0To = 1, g1To = 0;
        float zA[3], zB[3], xA1, xA2, xB1, xB2, dcA, dcB, fA, fB, out, kick, level, peak, hammer, t60, mute;
        float key = -1;
        void clear()
        {
            std::memset(a, 0, sizeof a); std::memset(b, 0, sizeof b);
            on = false; key = -1;
            for (int k = 0; k < 3; ++k) zA[k] = zB[k] = 0;
            xA1 = xA2 = xB1 = xB2 = dcA = dcB = fA = fB = out = kick = level = peak = hammer = 0; t60 = -1; mute = 0;
            h1 = g1 = 0; h0 = g0 = 1;
        }
    };

    static float read(const float* b, int w, float d)                  // four-point, at the sample about to be written minus d
    {
        const float p = d - 1;
        const int k = (int)p; const float t = p - (float)k;
        const float xm = b[(w - k + 1) & (kLen - 1)], x0 = b[(w - k) & (kLen - 1)], x1 = b[(w - k - 1) & (kLen - 1)], x2 = b[(w - k - 2) & (kLen - 1)];
        const float c1 = 0.5f * (x1 - xm), c2 = xm - 2.5f * x0 + 2 * x1 - 0.5f * x2, c3 = 0.5f * (x2 - xm) + 1.5f * (x0 - x1);
        return ((c3 * t + c2) * t + c1) * t + x0;
    }
    // where the string should be: length, losses, stiffness
    void aim(Str& s, int i, bool now)
    {
        const StringSet& set = stringSet(feel_.set);
        const float note = s.note + feel_.bend;
        // skip the arithmetic while nothing moves
        const float key = note * 131 + s.t60 * 17 + s.mute * 977 + feel_.set * 3001.0f + feel_.sustain * 41 + feel_.age * 53 + feel_.palm * 71
                        + feel_.stiff * 97 + feel_.buzz * 113;
        if (key != s.key)
        {
            s.key = key;
            const float hz = clampf(midiHz(note), 24.0f, 2400.0f), T = fs_ / hz, w = kTau / T;
            const int k = i % 6;
            // wound strings are stiff and long-ringing, plain ones less so
            const float wound = clampf(1.15f - 0.22f * k, 0.15f, 1.0f);
            float ring = set.ring * std::pow(12.0f, feel_.sustain - 0.5f) * (0.55f + 0.45f * wound) * std::pow(110.0f / hz, 0.42f);
            float high = set.bright * std::pow(5.0f, feel_.sustain - 0.5f) * std::pow(10.0f, 0.35f - 1.15f * feel_.age) * std::pow(220.0f / hz, 0.18f);
            const float hush = std::max(feel_.palm, s.mute);
            if (hush > 0) { ring = std::exp(mix(std::log(ring), std::log(s.mute > feel_.palm ? 0.045f : 0.34f), std::sqrt(hush))); high = std::exp(mix(std::log(high), std::log(0.018f), std::sqrt(hush))); }
            if (s.t60 > 0) { ring = std::min(ring, s.t60); high = std::min(high, s.t60 * 0.5f); }
            high = std::min(high, ring);
            auto loss = [&](float r, float h, float& c0, float& c1) {
                const float g = std::exp(-6.9078f * T / (fs_ * r)), gh = std::exp(-6.9078f * T / (fs_ * h));
                const float q = 1 - std::cos(kTau * 5000 / fs_);
                c1 = clampf((g - gh) / (2 * q), 0, 0.245f * g); c0 = g - 2 * c1;
                // keep the fundamental's own decay as asked: give back what the filter takes from it
                const float at = c0 + 2 * c1 * std::cos(w), fix = std::min(g / at, (1.0f - 2e-6f) / (c0 + 2 * c1));
                c0 *= fix; c1 *= fix; };
            loss(ring, high, s.h0To, s.h1To);
            loss(ring * 0.62f, high * 0.7f, s.g0To, s.g1To);           // the other plane loses more
            s.ap = clampf(set.stiff * wound - 0.62f * feel_.stiff, -0.86f, 0);
            const float disp = s.ap == 0 ? 0 : 3 * (1 - 2 * std::atan2(s.ap * std::sin(w), 1 + s.ap * std::cos(w)) / w);
            const float hp = 1.0f;
            dc_ = kTau * hp / fs_;
            const float lead = 0.35f * std::atan(hp / hz) / w;         // the high-pass runs the fundamental a little early: share it out
            s.dTo = clampf(T - 1 - disp + lead, 3.2f, (float)kLen - 8);
            s.off = T * (std::exp2(set.beat / 1200.0f) - 1) * (k & 1 ? 1.0f : -1.0f);
            s.buzz = feel_.buzz * feel_.buzz * T * 0.030f;
        }
        if (now) { s.dA = s.dTo; s.h0 = s.h0To; s.h1 = s.h1To; s.g0 = s.g0To; s.g1 = s.g1To; return; }
        const float k = 0.22f;
        s.h0 += k * (s.h0To - s.h0); s.h1 += k * (s.h1To - s.h1); s.g0 += k * (s.g0To - s.g0); s.g1 += k * (s.g1To - s.g1);
        if (feel_.drone > 0 && s.t60 < 0 && s.mute < 0.5f)             // an endless bow: feed the string what it lost, up to a level
        {
            const float want = 0.10f + 0.25f * feel_.drone, over = 1 - s.level / want;
            const float g = 1 + clampf(over, -0.5f, 1) * 0.0045f * feel_.drone * clampf(110.0f / midiHz(s.note), 0.25f, 1.6f);
            s.h0 = g - 2 * s.h1To;
            if (s.level < 0.004f) s.kick = 0.02f * rng_.bi();
        }
        if (s.hammer > 0) { s.kick += s.hammer * 0.35f; s.hammer = 0; }
    }

    float fs_ = 44100, dc_ = 0.0005f, couple_ = 0;
    int any_ = 0, live_[kCount] = {};
    Feel feel_;
    Rng rng_;
    Str s_[kCount];
};

}  // namespace gz
