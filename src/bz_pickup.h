// bz_pickup.h - the pickups, preamp and compressor of Bassz. A pickup hears how fast each string moves above its magnets,
// at its own distance from the bridge, so every place has its own hollows; then the coil with the cable (a resonant
// low-pass), the Tone knob, an active preamp and a compressor.
//
// SPDX-License-Identifier: MIT
#pragma once

#include "bz_strings.h"

namespace gz {

struct BassPickup
{
    const char* name;
    float hz, q;                // where the coil and its cable ring, and how sharply
    float neck, bridge;         // distance from the bridge as a part of the open string (bridge = 0: there is only one)
    float two;                  // a second coil this much further away (0 = one coil)
    float split;                // the two high strings are heard this much nearer the bridge
    float level, squash;
};
constexpr int kBassPickups = 8;
inline const BassPickup& bassPickup(int i)
{
    static const BassPickup m[kBassPickups] = {
        { "Split Coil", 3000, 1.5f, 0.172f, 0.000f, 0.000f, 0.027f, 1.00f, 0.16f }, { "Twin Single", 4000, 2.1f, 0.176f, 0.098f, 0.000f, 0.000f, 0.92f, 0.10f },
        { "Big Hum", 4600, 1.5f, 0.140f, 0.000f, 0.030f, 0.000f, 1.00f, 0.12f },   { "Mudbucker", 760, 1.2f, 0.315f, 0.110f, 0.022f, 0.000f, 1.15f, 0.25f },
        { "Toaster", 5600, 2.4f, 0.270f, 0.085f, 0.000f, 0.000f, 0.95f, 0.06f },   { "Soap Bar", 7200, 0.8f, 0.182f, 0.092f, 0.018f, 0.000f, 1.00f, 0.02f },
        { "Lipstick", 6200, 1.2f, 0.225f, 0.070f, 0.000f, 0.000f, 0.80f, 0.04f },  { "Piezo", 9500, 0.7f, 0.000f, 0.000f, 0.000f, 0.000f, 0.60f, 0.00f },
    };
    return m[i < 0 ? 0 : i >= kBassPickups ? kBassPickups - 1 : i];
}
struct BassPickupSet
{
    int type = 0;
    float balance = 0.3f;                                              // 0 the neck pickup .. 1 the bridge one
    float tone = 0.8f, cable = 0.3f, neck = 0.5f, bridge = 0.5f, level = 0.5f, low = 0, high = 0, comp = 0.3f, attack = 0.4f;
    bool flip = false;
};

class BassPickups
{
public:
    void prepare(float fs) { fs_ = fs; reset(); }
    void reset()
    {
        coil_.clear(); pot_.clear(); low_.clear(); high_.clear(); sub_.clear(); key_ = eq_ = -999; dc_ = 0; env_ = 0; gain_ = 1; first_ = true; count_ = 0;
        std::memset(was_, 0, sizeof was_);
    }
    void set(const BassPickupSet& s)
    {
        const BassPickup& m = bassPickup(s.type);
        const float key = s.type * 100.0f + s.tone * 3.7f + s.cable * 41.3f, eq = s.low * 31 + s.high;
        if (key != key_)
        {
            key_ = key;
            const float hz = m.hz * (1.15f - 0.55f * s.cable), t = s.tone;
            coil_.lp(mix(hz * 0.55f, hz, std::min(1.0f, t * 1.6f)), m.q * (0.45f + 0.55f * std::min(1.0f, t * 1.3f)), fs_);
            pot_.lp(260.0f * std::pow(52.0f, t), 0.75f, fs_);
            sub_.hp(26, 0.7, fs_);
        }
        if (eq != eq_) { eq_ = eq; low_.lowShelf(75, s.low, fs_); high_.highShelf(2600, s.high, fs_); }
        piezo_ = m.neck <= 0;
        const float n = m.neck * std::exp2(0.9f * (s.neck - 0.5f)), b = (m.bridge > 0 ? m.bridge : m.neck * 0.62f) * std::exp2(1.2f * (s.bridge - 0.5f));
        const float x = clampf(s.balance, 0, 1);
        // less swing near the bridge, so that pickup is wound hotter; a pickup with one place still gets a second one from Balance
        const float gn = std::sqrt(1 - x) * std::pow(0.17f / n, 0.55f), gb = std::sqrt(x) * std::pow(0.17f / b, 0.55f) * (s.flip ? -1.0f : 1.0f);
        const float two = m.two > 0 ? 0.62f : 1.0f;
        n_ = m.two > 0 ? 4 : 2;
        const float at[4] = { n, b, n + m.two, b + m.two }, g[4] = { gn * two, gb * two, gn * two, gb * two };
        for (int k = 0; k < 4; ++k) { to_[k] = at[k]; amp_[k] = g[k]; if (first_) at_[k] = at[k]; }
        split_ = m.split; squash_ = m.squash; level_ = m.level * dbGain(-14 + 28 * s.level); first_ = false;
        comp_ = s.comp; thr_ = -6 - 26 * s.comp; ratio_ = 1 - 1 / (1.5f + 5.5f * s.comp); make_ = 0.52f * ratio_ * -thr_ * 0.62f;
        att_ = 1 - std::exp(-8.0f / ((0.0008f * std::pow(60.0f, s.attack)) * fs_)); rel_ = 1 - std::exp(-8.0f / (0.17f * fs_));
    }
    float run(const BassStrings& st)
    {
        float s = 0;
        for (int k = 0; k < n_; ++k) at_[k] += 0.0004f * (to_[k] - at_[k]);
        for (int q = 0; q < st.count(); ++q)
        {
            const int i = st.index(q);
            if (piezo_) { s += st.out(i); continue; }
            const bool fresh = st.fresh(i);
            float v = 0;
            for (int k = 0; k < n_; ++k)
            {
                if (amp_[k] == 0) { was_[i][k] = 0; stale_[i][k] = true; continue; }
                const float y = st.at(i, at_[k] - (i > 1 ? split_ : 0));
                if (fresh || stale_[i][k]) { was_[i][k] = y; stale_[i][k] = false; }
                v += amp_[k] * (y - was_[i][k]); was_[i][k] = y;
            }
            s += v * st.loud(i);
        }
        s = std::tanh(s * 0.22f) * 2.0f;                               // the magnet's reach ends: a slap does not go on for ever
        dc_ += 0.0006f * (s - dc_); s -= dc_;
        s += squash_ * s * s * 0.5f;
        s = high_.run(low_.run(sub_.run(pot_.run(coil_.run(s))))) * level_;
        // compressor: decides every eight samples, moves smoothly between
        peak_ = std::max(peak_, std::fabs(s));
        if (++count_ >= 8)
        {
            count_ = 0;
            env_ += (peak_ > env_ ? att_ : rel_) * (peak_ - env_); peak_ = 0;
            const float over = 20 * std::log10(env_ + 1e-5f) - thr_;
            const float to = comp_ < 0.005f ? 1.0f : dbGain((over > 0 ? -ratio_ * over : 0) + make_);
            step_ = (to - gain_) * 0.125f;
        }
        gain_ += step_;
        return s * gain_;
    }
    void flush() { coil_.flush(); pot_.flush(); low_.flush(); high_.flush(); sub_.flush(); }

private:
    float fs_ = 44100, key_ = -999, eq_ = -999, dc_ = 0, squash_ = 0, level_ = 1, split_ = 0;
    float at_[4] = {}, to_[4] = {}, amp_[4] = {}, was_[4][4] = {};
    bool stale_[4][4] = {}, piezo_ = false, first_ = true;
    int n_ = 2, count_ = 0;
    float env_ = 0, peak_ = 0, gain_ = 1, step_ = 0, comp_ = 0, thr_ = 0, ratio_ = 0, make_ = 0, att_ = 0.1f, rel_ = 0.01f;
    Biquad coil_, pot_, low_, high_, sub_;
};

}  // namespace gz
