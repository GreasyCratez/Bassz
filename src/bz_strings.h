// bz_strings.h - the strings of Bassz (electric bass) and Uprightz (double bass): a physical model, no samples.
//
// Each string is a digital waveguide that carries DISPLACEMENT, in units of its own sounding length. One circular buffer
// holds the wave that has just left the bridge; a point a fraction p of the string away from the bridge sees the sum of
// the wave going out, f(d), and the one coming back from the nut, -f(N - d). With displacement at hand the string can
// really touch things, which is what a bass is about:
//   * frets or a smooth fingerboard: wherever the string swings below them it is thrown back (conditional reflections,
//     after Rank and Kubin, "A waveguide model for slapbass synthesis", ICASSP 1997). That is the clank of a hard pluck,
//     the crack of a slap and a pop, and, with no frets, the slow "mwah" of a fretless neck;
//   * a finger or pick leaves a pulled corner, softened by how wide and soft it is; a thumb or a stick leaves a speed;
//   * a bow drags the string along until it slips (friction curve after McIntyre, Schumacher and Woodhouse, JASA 1983);
//   * stiffness: four all-passes fitted to f_n = n f_0 sqrt(1 + B n^2) for every note, so thick strings growl;
//   * loss: a one-pole filter solved for two decay times (the note, and its 2 kHz partials);
//   * a hard pluck stretches the string and starts a little sharp; two planes of vibration beat; strings share a bridge.
//
// SPDX-License-Identifier: MIT
#pragma once

#include "gz_dsp.h"

namespace gz {

struct BassSet
{
    const char* name;
    float ring;                 // seconds for an open low string to fall 60 dB
    float high;                 // seconds for its 2 kHz partials
    float stiff;                // B of the open low string, times 1e-4
    float soft;                 // widens every corner, ms
    float beat;                 // cents between the two planes
    float stretch;              // cents sharp at the start of a hard note
    float scrape;               // how rough the winding is under the finger
};
constexpr int kBassSets = 10;
inline const BassSet& bassSet(int i)
{
    static const BassSet s[kBassSets] = {
        { "Roundwound", 12.0f, 1.25f, 1.6f, 0.00f, 0.5f, 5, 1.0f },   { "Flatwound", 8.0f, 0.36f, 1.9f, 0.18f, 0.5f, 6, 0.15f },
        { "Halfwound", 10.0f, 0.70f, 1.7f, 0.08f, 0.5f, 5, 0.5f },    { "Tapewound", 8.0f, 0.26f, 1.2f, 0.35f, 0.7f, 7, 0.1f },
        { "Steel Rope", 5.2f, 0.62f, 0.55f, 0.10f, 0.8f, 9, 0.35f },  { "Gut", 2.1f, 0.155f, 0.35f, 0.55f, 1.6f, 22, 0.30f },
        { "Nylon Core", 3.4f, 0.27f, 0.40f, 0.35f, 1.2f, 14, 0.12f }, { "Weedwhacker", 1.7f, 0.115f, 0.30f, 0.75f, 2.2f, 30, 0.08f },
        { "Piano Wire", 22.0f, 4.20f, 3.6f, 0.00f, 1.2f, 3, 0.8f },   { "Rubber", 1.05f, 0.060f, 0.10f, 1.20f, 3.0f, 60, 0.02f },
    };
    return s[i < 0 ? 0 : i >= kBassSets ? kBassSets - 1 : i];
}

struct Stroke
{
    float vel = 0.8f;
    float pos = 0.2f;           // fraction of the OPEN string between bridge and finger
    float ms = 1.2f;            // softness and width of what plucks
    float lift = 0.4f;          // 0 across the neck .. 1 straight away from it
    float power = 1;            // extra pull
    float mute = 0;             // 0 rings .. 1 a dead thud
    float scrape = 0.3f;
    bool strike = false;        // hit, not pulled
    int harmonic = 0;           // 2, 3, 4: a finger resting on that node
};

class BassStrings
{
public:
    static constexpr int kCount = 4, kLen = 8192, kTouch = 9, kTick = 16;

    struct Feel
    {
        int set = 0;
        bool fretless = false;
        float sustain = 0.5f, age = 0.3f, palm = 0, stiff = 0, drone = 0, action = 0.5f, growl = 0.5f, couple = 0.3f;
        float bend = 0;
    };

    void prepare(float fs) { fs_ = fs; rest_ = std::exp(-1 / (0.008f * fs)); reset(); }
    void reset() { for (auto& s : s_) s.clear(); any_ = 0; knock_ = 0; }
    void set(const Feel& f) { feel_ = f; }
    void open(int i, float note) { s_[i].openNote = note; }

    void pluck(int i, float note, const Stroke& k)
    {
        Str& s = s_[i];
        const BassSet& set = bassSet(feel_.set);
        const bool ringing = s.on && !s.bowed;
        if (s.bowed) s.empty();
        s.note = s.to = note; s.slide = 0; s.t60 = -1; s.mute = k.mute; s.on = true; s.bowed = false; s.bowTo = 0;
        s.swing = 0;
        aim(s, i, true);
        const int n = std::min(kLen - 640, std::max(8, (int)(s.d + s.lag + 0.5f)));      // one whole period, filters included
        const float half = 0.5f * n;
        const float p = clampf(k.pos / s.part, 0.03f, 0.93f);
        const float v = (0.10f + 0.90f * std::pow(k.vel, 1.6f)) * k.power * (k.strike ? 0.45f : 1.0f);
        // the shape as the string has it: [0 .. n) is one trip round, from the bridge to the nut and back
        const float up = k.strike ? 1.0f : std::sin(k.lift * 1.5708f), across = k.strike ? 0.12f : std::cos(k.lift * 1.5708f);
        for (int j = 0; j < n; ++j)
        {
            const bool out = j < half;
            const float x = (out ? j : n - j) / half;
            float y;
            if (k.strike) y = 0.5f * v * (x > p ? 1.0f : 0.0f) - 0.5f * v * (1 - p);        // speed at p: a step in both waves alike
            else y = (x < p ? x / p : (1 - x) / (1 - p)) * 0.5f * v * (out ? 1.0f : -1.0f);  // a corner at p: opposite in the two waves
            tmp_[j] = y;
        }
        const float ms = std::max(0.05f, k.ms + set.soft);
        const int w = std::max(1, std::min(n / 5, (int)(ms * 0.001f * fs_)));
        blur(n, w); blur(n, std::max(1, w * 5 / 8));
        if (k.harmonic > 1)                                            // only the partials that have a node there survive
        {
            std::memcpy(alt_, tmp_, sizeof(float) * (size_t)n);
            const float g = 1.35f / k.harmonic;
            for (int j = 0; j < n; ++j) { float y = 0; for (int h = 0; h < k.harmonic; ++h) y += alt_[(j + (int)((float)h * n / k.harmonic)) % n]; tmp_[j] = y * g; }
        }
        if (k.scrape > 0.001f)                                         // skin or plectrum over the winding, just before it lets go
        {
            const float g = 0.013f * k.scrape * v * (0.25f + set.scrape), c = p * half;
            float lo = 0, lo2 = 0;
            const int m = std::min(n / 2 - 2, (int)(0.004f * fs_));
            for (int j = 0; j < m; ++j)
            {
                const float r = rng_.bi(); lo += 0.55f * (r - lo); lo2 += 0.08f * (lo - lo2);
                const float e = (lo - lo2) * g * (1 - (float)j / m);
                const int at = ((int)c + j) % n;
                tmp_[at] += e; tmp_[(n - at) % n] -= e;
            }
        }
        const float keep = ringing ? 0.10f : 0;                        // the finger that lands on the string stops it
        const int back = std::min(kLen - 8, n + 520);
        for (int j = 0; j < back; ++j)                                 // more than a period: the filters below want to hear what came before
        {
            const int a = (s.w - j) & (kLen - 1), q = j % n;
            s.a[a] = (j < n ? keep * s.a[a] : 0) + up * tmp_[q];
            s.b[a] = (j < n ? keep * s.b[a] : 0) + across * tmp_[q];
        }
        s.lpA = s.lpB = 0;
        for (int q = 0; q < 4; ++q) s.zA[q] = s.zB[q] = 0;
        for (int j = std::min(500, back - (int)s.d - 6); j > 0; --j) { float x, y; round(s, s.w + 1 - j, x, y); }   // the filters settle, as if it had swung like this for ever
        {   // the first new sample has to follow on from the last drawn one: the small gap the losses leave is spread over the whole round
            float zA[4], zB[4], x, y; const float lA = s.lpA, lB = s.lpB;
            std::memcpy(zA, s.zA, sizeof zA); std::memcpy(zB, s.zB, sizeof zB);
            round(s, s.w + 1, x, y);
            s.lpA = lA; s.lpB = lB; std::memcpy(s.zA, zA, sizeof zA); std::memcpy(s.zB, zB, sizeof zB);
            const int m = std::max(4, (int)s.d - 4), w1 = (s.w - 1) & (kLen - 1), w0 = s.w & (kLen - 1);
            const float ga = x - (2 * s.a[w0] - s.a[w1]), gb = y - (2 * s.b[w0] - s.b[w1]);
            for (int j = 0; j < m; ++j) { const int q = (s.w - j) & (kLen - 1); const float r = 1 - (float)j / m; s.a[q] += r * ga; s.b[q] += r * gb; }
        }
        s.level = std::max(s.level * keep, v * 0.5f); s.hit = v;
        s.fresh = true;
    }
    // hammer-on, pull-off, one fret of a slide: the string swings on at its new length, with a small knock at the finger
    void fret(int i, float note, float knock)
    {
        Str& s = s_[i];
        if (!s.on) return;
        s.note = s.to = note; s.slide = 0; s.t60 = -1; s.mute = 0;
        aim(s, i, false);
        tap(s, knock);
    }
    void glide(int i, float note, float seconds)
    {
        Str& s = s_[i];
        if (!s.on) return;
        s.to = note; s.t60 = -1; s.mute = 0;
        s.slide = (note - s.note) / std::max(1.0f, seconds * fs_ / kTick);
    }
    void bow(int i, float note, float vel, float pos, float force, bool legato)
    {
        Str& s = s_[i];
        if (!s.on || !s.bowed) { s.clear(); s.bowV = 0; legato = false; }
        s.on = true; s.bowed = true; s.note = s.to = note; s.slide = 0; s.t60 = -1; s.mute = 0; s.hit = 0;
        s.bowTo = 0.07f + 0.17f * vel; s.bowP = pos; s.bowF = force;
        if (!legato) s.bowV *= 0.25f;
        aim(s, i, !legato);
        s.level = std::max(s.level, 0.02f);
        s.fresh = true;
    }
    void bowPressure(int i, float vel, float force) { Str& s = s_[i]; if (s.bowed && s.bowTo > 0) { s.bowTo = 0.07f + 0.17f * vel; s.bowF = force; } }
    void lift(int i) { s_[i].bowTo = 0; }
    void damp(int i, float seconds) { Str& s = s_[i]; if (s.on) { s.t60 = seconds; s.bowTo = 0; s.slide = 0; s.to = s.note; } }
    bool sounding(int i) const { return s_[i].on; }
    bool bowing(int i) const { return s_[i].on && s_[i].bowed && s_[i].bowTo > 0; }
    float level(int i) const { return s_[i].on ? s_[i].level * (s_[i].bowed ? 1.2f : 2.0f) : 0; }
    float note(int i) const { return s_[i].note; }

    void tick()                                                        // every kTick samples
    {
        any_ = 0;
        for (int i = 0; i < kCount; ++i)
        {
            Str& s = s_[i];
            if (!s.on) continue;
            s.level = std::max(s.peak, s.level * 0.985f); s.peak = 0;
            if (s.level < 6e-6f && (feel_.drone <= 0 || s.t60 > 0) && s.bowTo <= 0) { s.clear(); continue; }
            if (s.slide != 0)
            {
                const float was = s.note;
                s.note += s.slide;
                if ((s.slide > 0) == (s.note >= s.to)) { s.note = s.to; s.slide = 0; }
                if (!feel_.fretless && !s.bowed && std::floor(was + 0.5f) != std::floor(s.note + 0.5f)) tap(s, 0.035f);
            }
            s.swing += 0.02f * (std::min(1.0f, s.level * s.level * 3) - s.swing);
            aim(s, i, false);
            s.step = (s.dTo - s.d) / (float)kTick;
            if (s.bowed) { const float t = s.bowTo; s.bowV += (t > s.bowV ? 0.010f : 0.030f) * (t - s.bowV); if (t <= 0 && s.bowV < 0.002f) s.bowV = 0; }
            place(s, i);
            live_[any_++] = i;
        }
        couple_ = any_ > 1 ? 0.006f * feel_.couple : 0;
    }

    void run()                                                         // one sample
    {
        float sum = 0;
        knock_ = 0;
        for (int q = 0; q < any_; ++q)
        {
            Str& s = s_[live_[q]];
            s.d += s.step; s.g += s.gUp; s.gB += s.gBUp; s.k += s.kUp;
            float x, y;
            round(s, s.w + 1, x, y);
            s.fA = x; s.fB = y;
            if (!s.bowed) sum += x;
        }
        const float pull = couple_ * sum;
        for (int q = 0; q < any_; ++q)
        {
            Str& s = s_[live_[q]];
            s.w = (s.w + 1) & (kLen - 1);
            const float f = clampf(s.bowed ? s.fA : s.fA - pull, -4, 4);
            s.a[s.w] = f; s.b[s.w] = s.fB;
            if (s.bowed)
            {
                if (s.bowV > 0)
                {
                    const float vb = s.bowV * (1 + 0.10f * rng_.bi());
                    const int i1 = (s.w - s.bowD) & (kLen - 1), i2 = (s.w - s.bowE) & (kLen - 1);
                    const float dv = vb - (s.a[i1] - s.a[i2]);
                    float t = std::fabs(dv) * s.bowS + 0.75f; t *= t; t = std::min(1.0f, 1 / (t * t));
                    const float push = dv * t;
                    s.a[i1] += push; s.a[i2] -= push;
                }
                s.out = f * s.loudB;
            }
            else
            {
                for (int c = 0; c < s.touches; ++c)                    // does the string swing below a fret (or the board)?
                {
                    const int i1 = (s.w - s.tl[c]) & (kLen - 1), i2 = (s.w - s.tr[c]) & (kLen - 1);
                    const float under = -s.gap[c] - (s.a[i1] - s.a[i2]);
                    if (under > 0) 
                    {                                                  // the crown of a fret is round and the string is stiff: the push is a few samples wide
                        const float e = under * hard_;
                        for (int j = -2; j <= 2; ++j) { const float u = e * push_[j + 2]; s.a[(i1 + j) & (kLen - 1)] += u; s.a[(i2 + j) & (kLen - 1)] -= u; }
                        knock_ += e;
                    }
                }
                const float u = f + 0.75f * s.fB;                      // the slope of the string at the bridge is the force on it
                if (s.fresh) { s.last = u; s.born = true; s.pull = s.out; s.out = 0; }
                else
                {                                                      // the finger pulled slowly: letting go starts from the force it had built up, not from nothing
                    const float o = (u - s.last) * s.loud;
                    if (s.born) { s.pull = o - s.pull; s.born = false; }
                    s.out = o - s.pull; s.pull *= rest_; s.last = u;
                }
            }
            const float r = std::fabs(f) + 0.5f * std::fabs(s.fB);
            if (r > s.peak) s.peak = r;
        }
    }
    void settled() { for (int q = 0; q < any_; ++q) s_[live_[q]].fresh = false; }   // after the pickups have looked
    int count() const { return any_; }
    int index(int q) const { return live_[q]; }
    float out(int i) const { return s_[i].out; }                       // force on the bridge
    bool bowed(int i) const { return s_[i].bowed; }
    float knock() const { return knock_; }                             // string against wood or fret, all strings
    bool fresh(int i) const { return s_[i].fresh; }
    float loud(int i) const { return s_[i].loud; }
    // displacement at a fraction of the open string away from the bridge; as a magnet above the string sees it
    float at(int i, float pos) const
    {
        const Str& s = s_[i];
        const float all = s.d + s.lag, x = std::min(pos * s.inv, 0.985f) * 0.5f * all, y = all - x;   // the way back includes what the filters take
        return s.part * (tap2(s.a, s.w, x) - tap2(s.a, s.w, y) + 0.45f * (tap2(s.b, s.w, x) - tap2(s.b, s.w, y)));
    }

private:
    struct Str
    {
        float a[kLen], b[kLen];
        int w = 0, touches = 0, tl[kTouch], tr[kTouch], bowD = 10, bowE = 90;
        bool on = false, bowed = false, fresh = false, born = false;
        float gap[kTouch];
        float openNote = 28, note = 28, to = 28, slide = 0, d = 100, dTo = 100, step = 0, off = 0, part = 1, inv = 1, loud = 1, loudB = 1;
        float k = 1, g = 1, gB = 1, gTo = 1, gBTo = 1, kTo = 1, gUp = 0, gBUp = 0, kUp = 0, period = 100, ap = 0, zA[4], zB[4], lpA, lpB, fA, fB, out, last, level, peak, t60, mute, hit, swing;
        float pull = 0, bowTo = 0, bowV = 0, bowP = 0.1f, bowF = 0.5f, bowS = 3, key = -1, base = 100, lag = 0;
        void empty() { std::memset(a, 0, sizeof a); std::memset(b, 0, sizeof b); lpA = lpB = fA = fB = last = level = 0; for (int q = 0; q < 4; ++q) zA[q] = zB[q] = 0; }
        void clear()
        {
            empty();
            on = bowed = fresh = born = false; pull = 0; key = -1; touches = 0; bowTo = bowV = slide = 0;
            out = peak = mute = hit = swing = step = gUp = gBUp = kUp = 0; t60 = -1;
        }
        Str() { clear(); }
    };

    static void round(Str& s, int w, float& x, float& y)               // once through the losses and the stiffness, both planes
    {
        x = read(s.a, w, s.d); y = read(s.b, w, s.d + s.off);
        s.lpA += s.k * (x - s.lpA); s.lpB += s.k * (y - s.lpB);
        x = s.g * s.lpA; y = s.gB * s.lpB;
        if (s.ap == 0) return;
        for (int k = 0; k < 4; ++k)
        {
            const float u = x - s.ap * s.zA[k]; const float o = s.ap * u + s.zA[k]; s.zA[k] = u; x = o;
            const float r = y - s.ap * s.zB[k]; const float p = s.ap * r + s.zB[k]; s.zB[k] = r; y = p;
        }
    }
    static float read(const float* b, int w, float d)                  // four points, d samples behind w
    {
        const int k = (int)d; const float t = d - (float)k;
        const float xm = b[(w - k + 1) & (kLen - 1)], x0 = b[(w - k) & (kLen - 1)], x1 = b[(w - k - 1) & (kLen - 1)], x2 = b[(w - k - 2) & (kLen - 1)];
        const float c1 = x1 - xm * (1.0f / 3) - 0.5f * x0 - x2 * (1.0f / 6), c2 = 0.5f * (xm + x1) - x0, c3 = (x2 - xm) * (1.0f / 6) + 0.5f * (x0 - x1);
        return ((c3 * t + c2) * t + c1) * t + x0;                      // Lagrange: flatter than a spline, and the pitch is exact
    }
    static float tap2(const float* b, int w, float d)
    {
        const int k = (int)d; const float t = d - (float)k, x = b[(w - k) & (kLen - 1)];
        return x + t * (b[(w - k - 1) & (kLen - 1)] - x);
    }
    void blur(int n, int w)                                            // a running mean round the closed loop
    {
        if (w < 2) return;
        std::memcpy(alt_, tmp_, sizeof(float) * (size_t)n);
        double s = 0; const int h = w / 2;
        for (int j = -h; j < w - h; ++j) s += alt_[(j + n) % n];
        for (int j = 0; j < n; ++j)
        {
            tmp_[j] = (float)(s / w);
            int in = j + w - h, out = j - h;
            if (in >= n) in -= n; if (out < 0) out += n;
            s += alt_[in] - alt_[out];
        }
    }
    void tap(Str& s, float v)                                          // a small blow next to the stopping finger
    {
        if (v <= 0 || s.bowed) return;
        const int n = (int)(s.d + s.lag), w = std::max(2, (int)(0.0011f * fs_)), c = (int)(0.96f * 0.5f * n);
        for (int j = c - w; j <= n - c + w; ++j)
        {
            const float up = clampf((float)(j - c + w) / (2 * w), 0, 1), dn = clampf((float)(n - c + w - j) / (2 * w), 0, 1);
            s.a[(s.w - j) & (kLen - 1)] += 0.5f * v * std::min(up, dn);
        }
        s.fresh = true;
    }
    static float passDelay(float a, float w) { return 1 - 2 * std::atan2(a * std::sin(w), 1 + a * std::cos(w)) / w; }

    void aim(Str& s, int i, bool now)
    {
        const BassSet& set = bassSet(feel_.set);
        const float note = s.note + feel_.bend;
        const float key = s.note * 131 + s.t60 * 17 + s.mute * 977 + feel_.set * 3001.0f + feel_.sustain * 41 + feel_.age * 53 + feel_.palm * 71 + feel_.stiff * 97 + s.openNote * 1013 + (s.bowed ? 0.37f : 0);
        if (key != s.key)
        {
            s.key = key;
            const float hz = clampf(midiHz(s.note), 20.0f, 1400.0f), T = fs_ / hz, w = kTau / T;
            s.part = std::min(1.0f, std::exp2((s.openNote - s.note) / 12)); s.inv = 1 / s.part;
            float ring = set.ring * std::pow(9.0f, feel_.sustain - 0.5f) * std::pow(41.2f / hz, 0.45f);
            float high = set.high * std::pow(4.0f, feel_.sustain - 0.5f) * std::pow(10.0f, 0.30f - 1.0f * feel_.age) * std::pow(41.2f / hz, 0.22f);
            const float hush = std::max(feel_.palm, s.mute);
            if (hush > 0)
            {
                const float to = s.mute > feel_.palm ? 0.075f : 0.42f, th = s.mute > feel_.palm ? 0.030f : 0.055f, r = std::sqrt(hush);
                ring = std::exp(mix(std::log(ring), std::log(to), r)); high = std::exp(mix(std::log(std::min(high, ring)), std::log(th), r));
            }
            if (s.t60 > 0) { ring = std::min(ring, s.t60); high = std::min(high, s.t60 * 0.35f); }
            high = std::min(high, ring * 0.95f);
            // one pole that takes "high" at 2 kHz and leaves "ring" at the note itself
            const float ref = std::max(2000.0f, hz * 2.5f), wr = kTau * std::min(ref, 0.4f * fs_) / fs_;
            const double g0 = std::exp(-6.9078 * T / (fs_ * ring)), g1 = std::exp(-6.9078 * T / (fs_ * high));
            const double r2 = std::max(1e-6, (g1 / g0) * (g1 / g0)), c0 = std::cos(w), c1 = std::cos(wr);
            double a = 0;
            if (r2 < 0.999999) { const double be = (c0 - r2 * c1) / (1 - r2); a = be - std::sqrt(std::max(0.0, be * be - 1)); }
            a = std::min(0.985, std::max(0.0, a));
            const double mag = (1 - a) / std::sqrt(1 + a * a - 2 * a * c0);
            s.kTo = (float)(1 - a);
            s.gTo = (float)std::min(g0 / mag, 0.999996);
            s.gBTo = (float)std::min(std::pow(g0, 1.5) / mag, 0.999996);
            const double lag = std::atan2(a * std::sin(w), 1 - a * c0) / w;
            // stiffness: find the all-pass that bends the partial near 1300 Hz as far as B says
            const float open = midiHz(s.openNote), rel = hz / open;
            const float B = 1e-4f * set.stiff * std::pow(41.2f / open, 0.75f) * rel * rel * std::pow(90.0f, feel_.stiff);
            const int n = std::max(4, (int)(1300 / hz + 0.5f));
            const float fn = std::min(0.40f * fs_, n * hz * std::sqrt((1 + B * n * n) / (1 + B))), wn = kTau * fn / fs_;
            const float want = std::min(T * (1 - (float)n * hz / fn), 0.42f * T);
            float lo = -0.975f, hi = 0;
            for (int q = 0; q < 16; ++q) { const float m = 0.5f * (lo + hi); (4 * (passDelay(m, w) - passDelay(m, wn)) > want ? lo : hi) = m; }
            s.ap = want < 0.02f || s.bowed ? 0 : 0.5f * (lo + hi);
            const float disp = s.ap == 0 ? 0 : 4 * passDelay(s.ap, w);
            s.base = clampf(T - disp - (float)lag, 5.0f, (float)kLen - 16); s.period = T; s.lag = T - s.base;
            s.off = T * (std::exp2(set.beat / 1200.0f) - 1) * (i & 1 ? 1.0f : -1.0f);
            // out() and at() count in speed: the same pull is as loud on every string and at every fret
            s.loud = 0.36f * T * std::pow(41.2f / open, 0.22f); s.loudB = 5.2f * std::pow(41.2f / open, 0.15f);
        }
        // bend and stretch move the length without working the filters out again
        const float cents = 100 * (note - s.note) + set.stretch * s.hit * s.swing;
        s.dTo = clampf(s.base + s.period * (std::exp2(-cents / 1200) - 1), 5.0f, (float)kLen - 16);
        if (now) { s.d = s.dTo; s.g = s.gTo; s.gB = s.gBTo; s.k = s.kTo; s.step = s.gUp = s.gBUp = s.kUp = 0; return; }
        float to = s.gTo;                                              // every value slides: a step of gain would click once a round
        if (feel_.drone > 0 && s.t60 < 0 && s.mute < 0.5f && !s.bowed)  // an endless string: give back what it lost, up to a level
        {
            const float over = 1 - s.level / (0.06f + 0.14f * feel_.drone);
            to = std::min(1.004f, s.gTo + (1 - s.gTo + 0.0022f) * feel_.drone * clampf(over * 2, 0, 1));
        }
        const float u = 0.25f / kTick;
        s.gUp = u * (to - s.g); s.gBUp = u * (s.gBTo - s.gB); s.kUp = u * (s.kTo - s.k);
    }
    void place(Str& s, int i)                                          // where frets, board and bow are on the string as it is now
    {
        const float all = s.d + s.lag, half = 0.5f * all;
        const int last = (int)s.d - 3;                                 // later than this and a push would never come round again
        s.touches = 0;
        if (s.bowed)
        {
            s.bowD = std::max(2, (int)(clampf(s.bowP * s.inv, 0.03f, 0.45f) * half)); s.bowE = std::min(last, (int)(all + 0.5f) - s.bowD);
            s.bowS = 5.2f - 4.2f * clampf(s.bowF, 0, 1);
            return;
        }
        if (s.mute > 0.5f && s.t60 < 0) {}                             // a dead note still slaps the wood
        const float fretNo = std::max(0.0f, s.note - s.openNote), low = feel_.fretless ? 0.35f + 2.2f * feel_.action : 0.45f + 3.2f * feel_.action * feel_.action + 1.3f * feel_.action;
        auto put = [&](float fromFinger, float gap)
        {
            const float p = 1 - fromFinger;                            // fraction of the sounding length from the bridge
            const int l = (int)(p * half);
            if (l < 2 || s.touches >= kTouch) return;
            s.tl[s.touches] = l; s.tr[s.touches] = std::min(last, (int)(all + 0.5f) - l); s.gap[s.touches++] = gap;
        };
        if (feel_.fretless)
        {
            static const float at[kTouch] = { 0.010f, 0.022f, 0.040f, 0.065f, 0.10f, 0.15f, 0.22f, 0.33f, 0.46f };
            const float g = low * mix(0.95f, 0.16f, feel_.growl);
            for (float u : at) if (fretNo * 0.0577623f + u < 1.6f) put(u, 0.0012f + g * (u < 0.12f ? u * (0.42f + 4.8f * u) : u));
        }
        else
        {
            static const int up[kTouch] = { 1, 2, 3, 4, 5, 7, 10, 14, 20 };
            const float g = low * mix(1.25f, 0.55f, feel_.growl), nut = fretNo < 0.5f ? 0.02f : 0.004f;
            for (int k : up) if (fretNo + k <= 20.5f) { const float u = 1 - std::exp2(-k / 12.0f); put(u, nut + g * u * (1 + 0.25f * (1 - u))); }
        }
        hard_ = feel_.fretless ? 0.40f : 0.75f;
        (void)i;
    }

    float fs_ = 44100, couple_ = 0, knock_ = 0, hard_ = 0.9f;
    static constexpr float push_[5] = { 0.08f, 0.24f, 0.36f, 0.24f, 0.08f };
    int any_ = 0, live_[kCount] = {};
    Feel feel_;
    Rng rng_;
    Str s_[kCount];
    float rest_ = 0.997f, tmp_[kLen] = {}, alt_[kLen] = {};
};

}  // namespace gz
