// bz_bass.h - what Bassz and Uprightz have in common as plugins: MIDI, parameters, the GROOVE, TOUCH and SONG grids, the
// screen. The plugin's own .cpp derives from gz::Bass and adds what the strings go through (pickups and an amp, or a body).
//
// Threads: prepare() and reset() may come from the MPC's screen thread while process() runs, so they only leave a note.
// Changing a value by hand and loading a project look different: a load changes many parameters in one block. Only a lone
// change counts as a touch (a chord pad plays, a groove knob writes its grid); a load never makes a sound by itself.
//
// A plugin may have a groove switch: the very last parameter, after the pictures. Off, the keys are only keys: no groove, walk
// or song starts, whatever Play says. After it come what the keys are (KEYS: the sixteen pads, a chord, the strings, notes)
// and the chord they play. Programs stop before all of these, so choosing one leaves them as the player set them.
//
// SPDX-License-Identifier: MIT
#pragma once

#include "gp_params.h"
#include "gp_bank.h"
#include "bz_player.h"

namespace gz {

class Bass : public mpc::Plugin
{
public:
    Bass(const mpc::PluginInfo& info, const Groove* grooves, int count, int grooveSwitch = -1)
        : mpc::Plugin(info), grooves_(grooves), kinds_(count), switch_(grooveSwitch), shown_(grooveSwitch < 0 ? (int)gp::kkeymode : grooveSwitch)
    {
        using namespace gp;
        std::vector<float> seed((size_t)Count);
        for (int i = 0; i < Count; ++i)
        {
            mpc::Param d = descriptor(i);
            if ((i >= kSound && i < shown_) || (i >= kp1 && i <= kplatex)) d.automatable = false;
            addParam(d);
            seed[(size_t)i] = d.def;
        }
        auto grids = [this](std::vector<float>& p, bool song) {
            auto put = [&p](int i, float v) { p[(size_t)i] = v; };
            groove(pick(p[kgroove], kinds_), put);
            if (song) changes(pick(p[kprog], kBassSongs), pick(p[kkey], 12), put); };
        grids(seed, true);
        for (int i = 0; i < Count && wrong_.empty(); ++i) if (seed[(size_t)i] != param(i).def) wrong_ = param(i).id;      // the tests look at this
        for (int i = 0; i < Count; ++i) { shownNow_[i] = param(i).def; last_[i] = param(i).def; }
        for (const auto& b : factoryBank)
        {
            std::vector<float> p = seed;
            for (int j = 0; j < b.count; ++j) p[(size_t)b.values[j].id] = b.values[j].value;
            grids(p, true);
            for (int j = 0; j < b.count; ++j) p[(size_t)b.values[j].id] = b.values[j].value;      // what the program says about a grid wins
            p.resize((size_t)shown_);                                  // not the groove switch and the KEYS buttons: those are the player's
            addProgram(b.name, p);
        }
    }

    const std::string& wrongDefault() const { return wrong_; }          // a default that disagrees with the default groove or changes

    bool formatValue(int i, float v, std::string& out) override
    {
        using namespace gp;
        if (i >= shown_) return false;
        if (i == kkeymode || i == kkeychord) return false;             // added after the picture-only ones, but read on screen
        if (i >= kSound || (i >= kp1 && i <= kplatex)) { out.clear(); return true; }
        char b[24];
        if (i == kposition) { if (v < 0.5f) out = "Follow"; else { std::snprintf(b, sizeof b, "Fret %d", (int)(v + 0.5f)); out = b; } return true; }
        if (i == kbar && std::fabs(v) < 0.05f) { out = "Off"; return true; }
        if (own(i, v, out)) return true;
        const char* u = unitOf[i];
        if (!*u) return false;
        out = param(i).display(v) + " " + u;
        return true;
    }
    void prepare(double, int) override { clear_.store(true, std::memory_order_release); }
    void reset() override { clear_.store(true, std::memory_order_release); }

    void process(mpc::ProcessContext& ctx) override
    {
        using namespace gp;
        if (ctx.numOutputs < 1) return;
        const float rate = ctx.sampleRate >= 16000 && ctx.sampleRate <= 192000 ? (float)ctx.sampleRate : 44100.0f;
        const bool fresh = clear_.exchange(false, std::memory_order_acq_rel) || rate != fs_;
        if (fresh)
        {
            fs_ = rate;
            strings_.prepare(rate); player_.prepare(rate); begin(rate);
            vol_ = -1; phase_ = 0; squeak_ = 0; sLow_ = sBand_ = 0; quiet_ = (int)(2 * rate); looks_ = 0;
        }
        read(fresh);
        hands();
        double bpm = ctx.transport.bpm;
        if (!ctx.transport.tempoValid || !(bpm >= 20 && bpm <= 400)) bpm = 120;
        Clock c; c.playing = ctx.transport.playing; c.ppq = ctx.transport.ppqValid; c.bpm = bpm; c.pos = ctx.transport.ppqPos;
        player_.clock(c);
        derive(p_);
        if (fresh) { feel_.bend = p_[ktune] * 0.01f; strings_.set(feel_); strings_.tick(); }      // a note may be the first thing in this block

        int e = 0, done = 0;
        float l[BassPlayer::kTick], r[BassPlayer::kTick];
        const float gain = dbGain(p_[kvolume]);
        if (vol_ < 0) vol_ = gain;
        while (done < ctx.numFrames)
        {
            while (e < ctx.numMidiEvents && ctx.midi[e].sampleOffset <= done) midi(ctx.midi[e++]);
            if (phase_ == 0)
            {
                player_.tick(strings_);
                feel_.bend = player_.bendNow + p_[ktune] * 0.01f;
                strings_.set(feel_); strings_.tick();
                if (player_.squeak > 0) { squeak_ = player_.squeak * p_[kscrape] * 0.01f * bassSet(feel_.set).scrape; squeakHz_ = 1100 + 700 * rng_.uni(); player_.squeak = 0; }
            }
            int n = std::min(BassPlayer::kTick - phase_, ctx.numFrames - done);
            if (e < ctx.numMidiEvents) n = std::min(n, std::max(1, ctx.midi[e].sampleOffset - done));
            voice(l, r, n);
            for (int i = 0; i < n; ++i)
            {
                vol_ += 0.002f * (gain - vol_);
                ctx.outputs[0][done + i] = soft(l[i] * vol_);
                if (ctx.numOutputs > 1) ctx.outputs[1][done + i] = soft(r[i] * vol_);
            }
            phase_ = (phase_ + n) % BassPlayer::kTick;
            done += n;
        }
        while (e < ctx.numMidiEvents) midi(ctx.midi[e++]);
        flush();
        show(ctx.numFrames);
    }

protected:
    // ---- the plugin's own part -----------------------------------------------------------------------------------------------
    virtual void begin(float fs) = 0;                                  // audio thread: clear everything, allocate nothing
    virtual void derive(const float* p) = 0;                           // parameters -> settings, once a block
    virtual void technique(const float* p, BassHands& h) = 0;          // which right hand, and what only this bass has
    virtual void voice(float* l, float* r, int n) = 0;                 // up to kTick samples; runs strings_ for each
    virtual void flush() {}
    virtual int glow() { return -1; }                                  // a last picture of the plugin's own, or -1
    virtual bool own(int, float, std::string&) { return false; }

    float handNoise()                                                  // fingers sliding on wound strings
    {
        if (squeak_ < 0.0005f) return 0;
        squeak_ *= 1 - 16.0f / fs_; squeakHz_ += (squeakHz_ > 700 ? -3500.0f : 0.0f) / fs_;
        const float w = kTau * squeakHz_ / fs_, x = rng_.bi() * squeak_ * 0.06f;
        sLow_ += w * sBand_; const float high = x - sLow_ - 0.16f * sBand_; sBand_ += w * high;
        return sBand_;
    }

    float fs_ = 0, p_[gp::Count] = {};
    BassStrings strings_;
    BassPlayer player_;
    BassStrings::Feel feel_;
    Rng rng_;

private:
    static float soft(float x)
    {
        const float a = std::fabs(x);
        if (a <= 0.75f) return x;
        const float y = 0.75f + 0.25f * (1 - 1 / (1 + (a - 0.75f) * 4));
        return x < 0 ? -y : y;
    }
    template <class Put> void groove(int which, Put put)
    {
        const Groove& g = grooves_[std::min(kinds_ - 1, std::max(0, which))];
        bool n = true, t = true;                                       // short strings are filled up with holds
        for (int k = 0; k < 16; ++k)
        {
            n = n && g.notes[k]; t = t && g.touch[k];
            put(gp::kn01 + k, (float)grooveNote(n ? g.notes[k] : '.')); put(gp::kt01 + k, (float)grooveTouch(t ? g.touch[k] : '.'));
        }
        put(gp::kglen, (float)g.len); put(gp::kgrate, (float)g.rate);
    }
    template <class Put> static void changes(int which, int key, Put put)
    {
        const BassSong s = bassSong(which);
        for (int k = 0; k < 8; ++k) { put(gp::kc1r + 2 * k, (float)((key + s.chord[k][0]) % 12)); put(gp::kc1r + 2 * k + 1, (float)s.chord[k][1]); }
        for (int k = 0; k < 16; ++k) put(gp::kl01 + k, (float)(s.lane[k] - 1));
        put(gp::ksonglen, (float)s.len);
        if (s.bars >= 0) put(gp::kbars, (float)s.bars);
    }

    void put(int i, float v)                                           // a value of ours: change it, and tell the MPC a few a block
    {
        if (std::fabs(get(i) - v) > 1e-4f) set(i, v);
        p_[i] = last_[i] = v;
        if (!queued_[i]) { queued_[i] = true; queue_[queueN_++] = i; }
    }
    void read(bool fresh)
    {
        using namespace gp;
        int changed[8], n = 0;
        for (int i = 0; i < kSound; ++i)
        {
            float v = get(i);
            if (!std::isfinite(v)) v = param(i).def;
            p_[i] = v;
            if (v != last_[i]) { if (n < 8) changed[n] = i; ++n; last_[i] = v; }
        }
        const bool on = switch_ < 0 || get(switch_) > 0.5f, pressed = on && !grooveOn_;
        grooveOn_ = on;
        const float set = get(kkeychord); const bool chosen = set != setOld_; setOld_ = set;
        if (fresh || n >= 5)                                           // a project or a program: take it as it is
        {
            if (n >= 5) quiet_ = std::max(quiet_, (int)(1.0f * fs_));
            player_.finger(1 - p_[kplate], p_[kplatex], true);
            key_ = pick(p_[kkey], 12);
            return;
        }
        auto write = [this](int i, float v) { if (std::fabs(p_[i] - v) > 1e-4f) put(i, v); };
        bool plate = false;
        for (int q = 0; q < n; ++q)
        {
            const int i = changed[q];
            if (i >= kp1 && i <= kp8) tapped_[i - kp1] = true;
            else if (i == kplate || i == kplatex) plate = true;
            else if (i == kgroove) groove(pick(p_[i], kinds_), write);
            else if (i == kprog) changes(pick(p_[i], kBassSongs), pick(p_[kkey], 12), write);
            else if (i == kkey)                                        // the whole song moves to the new key
            {
                const int d = pick(p_[i], 12) - key_;
                for (int k = 0; k < 8; ++k) write(kc1r + 2 * k, (float)(((pick(p_[kc1r + 2 * k], 12) + d) % 12 + 12) % 12));
            }
        }
        if (plate) player_.finger(1 - p_[kplate], p_[kplatex], false);
        if (chosen && pick(get(kkeymode), kHandModes) != kHandChord) put(kkeymode, (float)kHandChord);      // a chord chosen for the keys: they play it
        if (pressed && pick(p_[kplay], 3) == kNotes) put(kplay, (float)kGroove);      // switched on by hand while Play has nothing to start
    }
    void hands()
    {
        using namespace gp;
        BassHands& h = hands_;
        const float* p = p_;
        h.by = pick(get(kkeymode), kHandModes); h.set = pick(get(kkeychord), kTypes + 1);
        h.play = grooveOn_ ? pick(p[kplay], 3) : (int)kNotes; h.keys = pick(p[kkeys], 3); h.key = key_ = pick(p[kkey], 12); h.scale = pick(p[kscale], 4);
        h.tuning = pick(p[ktuning], kBassTunings); h.octave = (int)std::lround(p[koctave]); h.fingering = pick(p[kfingering], 4); h.position = pick(p[kposition], 13);
        h.hold = p[khold] > 0.5f;
        for (int k = 0; k < 8; ++k) { h.chordRoot[k] = pick(p[kc1r + 2 * k], 12); h.chordType[k] = pick(p[kc1r + 2 * k + 1], kTypes); }
        for (int k = 0; k < 16; ++k) { h.notes[k] = pick(p[kn01 + k], kStepNotes); h.touch[k] = pick(p[kt01 + k], kTouches); h.lane[k] = 1 + pick(p[kl01 + k], 8); }
        h.rate = pick(p[kgrate], 4); h.len = pick(p[kglen], 17);
        h.swing = p[kswing] * 0.01f; h.lay = p[klay] * 0.001f; h.accents = p[kaccents] * 0.01f; h.ghosts = p[kghosts] * 0.01f; h.human = p[khuman] * 0.01f;
        h.velo = p[kvelo] * 0.01f; h.release = p[krelease] * 0.01f; h.glide = p[kglide] * 0.01f; h.hammer = p[khammer] * 0.01f;
        h.pos = 0.055f * std::pow(7.5f, p[kpluckpos] * 0.01f); h.soft = p[ksoft] * 0.01f; h.scrape = p[kscrape] * 0.01f;
        h.vibrato = p[kvib] * 0.01f; h.vibRate = p[kvrate]; h.bendRange = p[kbend]; h.bar = p[kbar];
        h.song = pick(p[ksong], 3); h.songBars = pick(p[kbars], 4); h.songLen = pick(p[ksonglen], 17);
        h.style = pick(p[kwstyle], kWalkStyles); h.take = pick(p[kwtake], 33); h.vary = p[kwvary] > 0.5f;
        h.skips = p[kwskips] * 0.01f; h.chroma = p[kwchroma] * 0.01f; h.leaps = p[kwleaps] * 0.01f; h.rakes = p[kwrakes] * 0.01f; h.dyn = p[kwdyn] * 0.01f;
        h.place = p[kwplace] * 0.01f; h.range = pick(p[kwrange], 37);
        h.fretless = p[kfretless] > 0.5f;
        technique(p, h);
        player_.set(h);
        feel_.set = pick(p[kstrings], kBassSets); feel_.fretless = h.fretless; feel_.sustain = p[ksustain] * 0.01f; feel_.age = p[kage] * 0.01f; feel_.palm = p[kpalm] * 0.01f;
        if (h.hand == kThumbHand) feel_.palm = std::max(feel_.palm, 0.42f);          // the side of that hand lies on the strings
        feel_.stiff = p[kstiff] * 0.01f; feel_.drone = p[kdrone] * 0.01f; feel_.action = p[kaction] * 0.01f; feel_.growl = p[kgrowl] * 0.01f; feel_.couple = p[kcouple] * 0.01f;
        for (int i = 0; i < 4; ++i) strings_.open(i, (float)player_.open(i));
        for (int k = 0; k < 8; ++k) if (tapped_[k]) { tapped_[k] = false; player_.tapChord(k); touched_[k] = true; if (h.by == kHandChord) put(kkeychord, (float)(h.chordType[k] + 1)); }   // and that is the chord on the keys
    }
    void midi(const mpc::MidiEvent& e)
    {
        if (e.isNoteOn()) player_.noteOn(strings_, e.note(), e.velocity());
        else if (e.isNoteOff()) player_.noteOff(strings_, e.note());
        else if (e.isPitchBend()) player_.bend(e.pitchBend() / 8192.0f);
        else if (e.isController())
        {
            if (e.controller() == 1) player_.wheel(e.controllerValue() / 127.0f);
            else if (e.controller() == 64) player_.pedal(e.controllerValue() >= 64);
            else if (e.controller() == 120 || e.controller() == 123) player_.allOff(strings_);
            else if (e.controller() == 121) { player_.wheel(0); player_.bend(0); }
        }
    }
    // ---- the screen: values we changed first, then the pictures, at most eight a block ------------------------------------------
    void show(int frames)
    {
        using namespace gp;
        int sent = 0;
        while (queueN_ > 0 && sent < 8)
        {
            const int i = queue_[--queueN_];
            queued_[i] = false;
            notifyHostParameterChanged(i); ++sent;
        }
        const int lit = player_.playing() || strings_.count() > 0 || player_.sounded() ? player_.chordNow() : -1;
        for (int k = 0; k < 8; ++k)
        {
            const float want = lit == k ? 1.0f : 0.0f;
            if (p_[kp1 + k] != want || touched_[k]) { touched_[k] = false; put(kp1 + k, want); }
        }
        if (quiet_ > 0) { quiet_ -= frames; return; }
        if ((looks_ -= frames) > 0 || sent >= 8) return;
        looks_ = (int)(fs_ / 24);
        const int extra = glow(), total = shown_ - kSound;
        for (int q = 0; q < total && sent < 8; ++q)
        {
            const int i = kSound + (turn_ + q) % total;
            int v = 0;
            if (i <= kv1)
            {
                const float a = strings_.level(i - kv4);
                v = a < 0.004f ? 0 : std::min(11, 1 + (int)(10.5f * std::sqrt(std::min(1.0f, a * 1.5f))));
            }
            else if (i <= kd1) { const int f = player_.fret(i - kd4); v = f < 0 ? 0 : std::min(21, 1 + f); }
            else if (i == kstepnow) v = player_.stepNow;
            else if (i == ksongnow) v = player_.songNow;
            else v = std::max(0, extra);
            if ((float)v == shownNow_[i]) continue;
            shownNow_[i] = (float)v;
            set(i, (float)v); notifyHostParameterChanged(i); ++sent;
        }
        turn_ = (turn_ + 5) % total;
    }

    std::string wrong_;
    const Groove* grooves_;
    int kinds_, switch_, shown_;                                       // the groove switch or -1; one past the last picture
    bool grooveOn_ = true;
    std::atomic<bool> clear_{ true };
    BassHands hands_;
    float last_[gp::Count] = {}, shownNow_[gp::Count] = {};
    bool queued_[gp::Count] = {}, tapped_[8] = {}, touched_[8] = {};
    int queue_[gp::Count] = {}, queueN_ = 0, key_ = 7, phase_ = 0, quiet_ = 0, looks_ = 0, turn_ = 0;
    float setOld_ = 1, vol_ = -1, squeak_ = 0, squeakHz_ = 1100, sLow_ = 0, sBand_ = 0;
};

}  // namespace gz
