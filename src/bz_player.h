// bz_player.h - the hands of Bassz and Uprightz: which note, on which string and fret, played how and when.
//
//   keys                    -> NOTES: double stops, one note, hammer-ons or slides
//   a chord (pads, keys)    -> GROOVE: sixteen steps of "root, fifth, octave, ghost ..." that follow whatever chord is held
//                           -> WALK: a line made up as it goes: chord tones on the strong beats, a lead-in to the next root
//   the KEYS buttons        -> or the keys are played by hand: the set chord with this key as its root, one string of the
//                              chord held, or simply the key's own note
//   the song lane           -> which of the eight chords, bar by bar, for GROOVE and WALK
//   all of it               -> seat(): a string and a fret near where the hand already is -> Stroke -> BassStrings
//
// The chord names and the first eighteen Changes are the guitars' own (gz_player.h), so a bass follows them bar for bar.
//
// SPDX-License-Identifier: MIT
#pragma once

#include "bz_strings.h"
#include "gz_player.h"

namespace gz {

struct BassTuning { const char* name; int open[4]; };
constexpr int kBassTunings = 10;
inline const BassTuning& bassTuning(int i)
{
    static const BassTuning t[kBassTunings] = {
        { "Standard", { 28, 33, 38, 43 } }, { "Drop D", { 26, 33, 38, 43 } },    { "Half Down", { 27, 32, 37, 42 } }, { "Low B", { 23, 28, 33, 38 } },
        { "Drop C", { 24, 31, 36, 41 } },   { "Solo", { 30, 35, 40, 45 } },      { "Tenor", { 33, 38, 43, 48 } },     { "Fifths", { 24, 31, 38, 45 } },
        { "Piccolo", { 40, 45, 50, 55 } },  { "Open D", { 26, 33, 38, 42 } },
    };
    return t[i < 0 ? 0 : i >= kBassTunings ? kBassTunings - 1 : i];
}

// ---- changes: the guitars' eighteen, then fourteen for a jazz trio ----------------------------------------------------------
struct BassSong { const char* name; int chord[8][2]; int lane[16]; int len; int bars; };   // bars: chord length to set (0 half a bar, 1 a bar, -1 leave it)
constexpr int kJazzSongs = 14, kBassSongs = kSongs + kJazzSongs;
inline BassSong bassSong(int i)
{
    static const BassSong s[kJazzSongs] = {
        { "12 Bar Blues", {{0,2},{5,2},{7,2},{0,10},{5,10},{7,10},{2,2},{9,2}}, {1,1,1,1,2,2,1,1,3,2,1,3,1,1,1,1}, 12, 1 },
        { "Jazz Blues", {{0,2},{5,2},{6,12},{9,2},{2,4},{7,2},{0,10},{5,10}}, {1,2,1,1,2,3,1,4,5,6,1,6,1,1,1,1}, 12, 1 },
        { "Minor Blues 12", {{0,4},{5,4},{8,2},{7,2},{3,3},{10,2},{2,14},{0,8}}, {1,1,1,1,2,2,1,1,3,4,1,4,1,1,1,1}, 12, 1 },
        { "Rhythm Tune", {{0,9},{9,2},{2,4},{7,2},{4,4},{5,2},{6,12},{0,2}}, {1,2,3,4,5,2,3,4,1,8,6,7,1,2,3,4}, 16, 0 },
        { "Two Modes", {{0,4},{1,4},{5,4},{3,3},{10,2},{7,4},{8,3},{0,8}}, {1,1,1,1,1,1,1,1,2,2,2,2,1,1,1,1}, 16, 1 },
        { "Falling Fifths", {{5,4},{10,2},{3,3},{8,3},{2,14},{7,2},{0,1},{0,4}}, {1,2,3,4,5,6,7,8,1,2,3,4,5,6,7,8}, 8, 1 },
        { "Turnaround", {{0,3},{9,2},{2,4},{7,2},{4,4},{3,12},{5,3},{1,2}}, {1,2,3,4,5,2,3,4,1,2,3,4,5,2,3,4}, 8, 0 },
        { "Tritone Turn", {{0,3},{3,2},{8,3},{1,2},{2,4},{7,2},{4,4},{9,2}}, {1,2,3,4,1,2,3,4,1,2,3,4,1,2,3,4}, 4, 0 },
        { "Bossa Eight", {{0,9},{2,2},{2,4},{1,2},{7,2},{0,3},{5,3},{5,4}}, {1,1,2,2,3,4,1,4,1,1,2,2,3,4,1,4}, 8, 1 },
        { "Major Thirds", {{0,3},{3,2},{8,3},{11,2},{4,3},{10,4},{7,2},{1,4}}, {1,2,3,4,5,5,6,2,3,4,5,7,1,1,8,7}, 16, 0 },
        { "Slow Minor", {{0,1},{8,2},{2,14},{7,2},{5,4},{0,8},{3,3},{10,2}}, {1,5,3,4,1,2,3,4,1,5,3,4,1,2,3,4}, 8, 1 },
        { "Round Block", {{9,2},{2,2},{7,2},{0,3},{4,2},{5,3},{0,9},{7,10}}, {1,1,2,2,3,3,4,4,1,1,2,2,3,3,4,4}, 8, 1 },
        { "Montuno", {{0,4},{5,4},{7,2},{10,2},{3,3},{8,3},{2,14},{0,8}}, {1,2,3,2,1,2,3,2,1,2,3,2,1,2,3,2}, 4, 1 },
        { "Gospel Walk", {{0,0},{0,2},{5,0},{6,12},{0,9},{9,2},{2,2},{7,15}}, {1,2,3,4,5,6,7,8,1,2,3,4,5,6,7,8}, 8, 0 },
    };
    i = std::min(kBassSongs - 1, std::max(0, i));
    if (i >= kSongs) return s[i - kSongs];
    const Song& g = song(i);
    BassSong o;
    o.name = g.name; o.len = g.len; o.bars = -1;
    for (int k = 0; k < 8; ++k) { o.chord[k][0] = g.chord[k][0]; o.chord[k][1] = g.chord[k][1]; }
    for (int k = 0; k < 16; ++k) o.lane[k] = g.lane[k % 8];
    return o;
}

// ---- grooves ---------------------------------------------------------------------------------------------------------------
enum StepNote { kNOct, kN7, kN5, kN3, kNRoot, kNLow5, kNLead, kNGhost, kNStop, kNHold, kStepNotes };   // the rows of the GROOVE page, top to bottom
enum Touch { kPlain, kAccent, kSlide, kHammer, kPop, kHarmonic, kTouches };
struct Groove { const char* name; const char* notes; const char* touch; int len, rate; };              // rate: 0 1/8, 1 1/16, 2 1/8T, 3 1/16T
inline int grooveNote(char c)
{
    switch (c) { case '8': return kNOct; case '7': return kN7; case '5': return kN5; case '3': return kN3; case 'r': return kNRoot; case 'l': return kNLow5;
                 case 'a': return kNLead; case 'x': return kNGhost; case '-': return kNStop; default: return kNHold; }
}
inline int grooveTouch(char c)
{
    switch (c) { case 'A': return kAccent; case 's': return kSlide; case 'h': return kHammer; case 'p': return kPop; case 'o': return kHarmonic; default: return kPlain; }
}

// ---- what the right hand does --------------------------------------------------------------------------------------------------
enum HandKind { kFingers, kPlectrum, kSlapHand, kThumbHand, kTapHand, kBowHand, kStickHand, kDoubleSlap };

enum BassPlay { kNotes, kGroove, kWalk };
enum Fingering { kStops, kOneNote, kHammerOn, kSlideOn };
enum WalkStyle { kTwoFeel, kWalking, kBebop, kModal, kBallad, kTumbao, kBossa, kBroken, kWalkStyles };

struct BassHands
{
    int play = 1, keys = 0, key = 7, scale = 0, tuning = 0, octave = 0, fingering = 2, position = 0;
    int by = kHandPads, set = 1;                                       // the KEYS buttons (gz_player.h); the chord on every key: 0 = the scale's own, else its type + 1
    bool hold = false;
    HandKind hand = kFingers;
    int chordRoot[8] = {}, chordType[8] = {};
    int notes[16] = {}, touch[16] = {}, rate = 1, len = 16;
    float swing = 0, lay = 0, accents = 0.6f, ghosts = 0.6f, human = 0.25f, velo = 0.7f, release = 0.3f, glide = 0.3f, hammer = 0.5f;
    int popFrom = 2;                                                   // slap: how many of the top strings are popped
    float pos = 0.2f, soft = 0.5f, scrape = 0.35f, vibrato = 0, vibRate = 5, bendRange = 2, bar = 0;
    float bowForce = 0.5f, bowPlace = 0.10f;
    int song = 0, songBars = 1, songLen = 4, lane[16] = {};
    int style = 1, take = 1; bool vary = false;
    float skips = 0.3f, chroma = 0.4f, leaps = 0.3f, rakes = 0.1f, dyn = 0.4f, place = 0.3f; int range = 17;
    bool fretless = false;
};

class BassPlayer
{
public:
    static constexpr int kTick = 16;
    float squeak = 0;                                                  // a hand sliding on wound strings; the sound part takes it

    void prepare(float fs) { fs_ = fs; reset(); }
    void reset()
    {
        for (auto& e : ev_) e.left = -1;
        std::memset(held_, 0, sizeof held_); numHeld_ = 0; screen_ = 0; heldWait_ = -1; latched_ = gate_ = running_ = locked_ = auto_ = false;
        cur_ = root_ = -1; type_ = 0; phase_ = 0; stepNow = songNow = 0; bendNow = 0; bend_ = wheel_ = 0; beat_ = 0; finger_ = 0; line_ = -1; lineNote_ = -1; hand_ = 2;
        for (int i = 0; i < 4; ++i) { owner_[i] = -1; at_[i] = -1; }
        pedal_ = lift_ = letGo_ = false;
        lastStep_ = lastSong_ = lastBeat_ = INT64_MIN; plateWait_ = -1; plateQuiet_ = 1 << 20; plateString_ = -1; plateLift_ = -1; walkPrev_ = -1; walkDir_ = 1; chordBeats_ = 0;
    }
    void set(BassHands h)
    {
        if (h.by != kHandPads) { h.play = kNotes; h.song = 0; }        // played by hand: no groove, no walk, no song
        if (h.by != h_.by) letGo_ = true;                              // the keys mean something else now: nothing held stays held
        if (h.play == kNotes && h_.play != kNotes) { latched_ = false; screen_ = 0; }      // what Hold or a pad on the screen kept going ends for good
        h_ = h;
        if (cur_ >= 0 && cur_ < 8 && (h.chordRoot[cur_] != root_ || h.chordType[cur_] != type_)) { root_ = h.chordRoot[cur_]; type_ = h.chordType[cur_]; }
    }
    void clock(const Clock& c) { c_ = c; blockPos_ = 0; }

    // ---- input ---------------------------------------------------------------------------------------------------------------
    void noteOn(BassStrings& st, int note, int vel)
    {
        const float v = velocity(vel);
        if (letGo_) letGo(st);
        if (h_.by == kHandChord)
        {
            press(note);
            chord(8, note % 12, h_.set > 0 ? h_.set - 1 : inScale(note % 12));
            int n = shifted(note);
            while (n < open(0)) n += 12;
            while (n > open(2) + 17) n -= 12;                          // room for one more string above it
            stops(n, v, note);
            return;
        }
        if (h_.by == kHandStrings) { pickKey(note, v); return; }
        if (h_.play == kNotes) { single(st, note, v); return; }
        if (h_.keys == kKeysPads)
        {
            const int k = (((note - 36) % 16) + 16) % 16;
            if (k >= 8)                                                // the upper pads: one note of the chord, now
            {
                static const int row[8] = { kNRoot, kN3, kN5, kN7, kNOct, kNLead, kNGhost, kNRoot };
                if (root_ < 0) chord(0, h_.chordRoot[0], h_.chordType[0]);
                step(row[k - 8], k == 15 ? kSlide : v > 0.93f ? kAccent : kPlain, v, 0);
                return;
            }
            press(note);
            begin(k, h_.chordRoot[k], h_.chordType[k], v);
        }
        else if (h_.keys == kKeysScale) { press(note); begin(8, note % 12, inScale(note % 12), v); }
        else { press(note); heldWait_ = (int)(0.014f * fs_); heldVel_ = v; }
    }
    void noteOff(BassStrings& st, int note)
    {
        if (h_.play != kNotes) { release(note); return; }
        if (h_.by == kHandChord || h_.by == kHandStrings)
        {
            release(note);
            for (int i = 0; i < 4; ++i) if (owner_[i] == note)
            {
                owner_[i] = -1;
                if (h_.hold || pedal_) continue;
                hush(st, i);
                for (auto& e : ev_) if (e.left >= 0 && e.kind == 3 && e.string == i) e.off = true;
            }
            return;
        }
        for (int i = 0; i < 4; ++i) if (owner_[i] == note)
        {
            owner_[i] = -1;
            if (h_.fingering != kStops)                                // back to a key that is still down
            {
                int best = -1; uint32_t when = 0;
                for (int k = 0; k < 128; ++k) if (held_[k] && k != note && order_[k] >= when) { best = k; when = order_[k]; }
                if (best >= 0)
                {
                    const int b = shifted(best);
                    if (h_.fingering == kOneNote || b < open(i) || b > open(i) + 24) { release(note); if (!h_.hold && !pedal_) hush(st, i); numHeld_ = std::max(0, numHeld_); single(st, best, 0.6f); return; }
                    owner_[i] = best; at_[i] = b;
                    if (h_.fingering == kSlideOn) st.glide(i, (float)b, glideTime()); else st.fret(i, (float)b, 0.05f + 0.10f * h_.hammer);
                    release(note);
                    return;
                }
            }
            if (!h_.hold && !pedal_) hush(st, i);
        }
        release(note);
    }
    void pedal(bool down)                                              // the sustain pedal, for keys played by hand
    {
        if (h_.by == kHandPads) { pedal_ = false; return; }
        if (pedal_ && !down) lift_ = true;
        pedal_ = down;
    }
    void allOff(BassStrings& st)
    {
        std::memset(held_, 0, sizeof held_); numHeld_ = 0; latched_ = false; screen_ = 0;
        for (int i = 0; i < 4; ++i) { st.damp(i, 0.08f); owner_[i] = at_[i] = -1; }
        for (auto& e : ev_) e.left = -1;
        running_ = gate_ = pedal_ = false; line_ = -1;
    }
    void tapChord(int k)                                               // a chord pad on the screen
    {
        if (h_.play != kNotes)
        {
            if (screen_ == k + 1) { screen_ = 0; return; }
            screen_ = k + 1;
            begin(k, h_.chordRoot[k], h_.chordType[k], 0.8f);
            return;
        }
        chord(k, h_.chordRoot[k], h_.chordType[k]);
        if (h_.by == kHandChord) stops(base(), 0.8f, -1);
        else step(kNRoot, kPlain, 0.8f, 0);
        plateLift_ = (int)(1.6f * fs_);
    }
    void bend(float b) { bend_ = b; }
    void wheel(float w) { wheel_ = w; }
    // a finger on the picture: y 0 = above the low string .. 1 = below the high one; x 0 = at the nut's end .. 1 = at the bridge's end.
    // nut and bridge say where those two are on that scale.
    void finger(float y, float x, bool silent) { plateX_ = x; plateY_ = y; if (silent) { plateQuiet_ = 1 << 20; plateWait_ = -1; plateString_ = -1; } else if (plateWait_ < 0) plateWait_ = (int)(0.005f * fs_); }
    // first and gap: the low string and the way to the next one, down the picture (tools/bz_geom.py STRING_Y).
    float nut = 0.052f, bridge = 0.965f, first = 42 / 504.0f, gap = 140 / 504.0f;

    // ---- every kTick samples ----------------------------------------------------------------------------------------------------
    void tick(BassStrings& st)
    {
        if (plateQuiet_ < (1 << 20)) plateQuiet_ += kTick;
        if (plateWait_ >= 0 && (plateWait_ -= kTick) < 0) { plateWait_ = -1; plate(st); }
        if (plateLift_ > 0 && (plateLift_ -= kTick) <= 0) { plateLift_ = -1; for (int i = 0; i < 4; ++i) if (st.bowing(i) && owner_[i] < 0) st.lift(i); }
        if (heldWait_ > 0 && (heldWait_ -= kTick) <= 0) { heldWait_ = -1; recognise(); }
        if (letGo_) letGo(st);
        if (lift_) { lift_ = false; if (!h_.hold) for (int i = 0; i < 4; ++i) if (owner_[i] < 0 && at_[i] >= 0) hush(st, i); }     // the pedal is up: what no key holds stops
        const bool was = gate_;
        auto_ = h_.song == 2 && c_.playing && h_.play != kNotes;
        gate_ = (h_.play != kNotes && (numHeld_ > 0 || latched_ || screen_ > 0)) || auto_;
        if (was && !gate_)
        {
            running_ = false; stepNow = songNow = 0;
            for (int i = 0; i < 4; ++i) hush(st, i);
            for (auto& e : ev_) e.left = -1;
            line_ = -1;
        }
        const double bpm = c_.bpm, perSample = bpm / (60.0 * fs_);
        const bool lock = c_.playing && c_.ppq;
        if (gate_)
        {
            if (lock) { beat_ = c_.pos + blockPos_ * perSample; if (!running_ || !locked_) begun(true); }
            else if (!running_ || locked_) { beat_ = 0; begun(false); }
            // ahead of the beat: look a little into the future; behind it: play late
            advance(beat_ + (lock ? std::max(0.0f, -h_.lay) * fs_ * perSample : 0), 1 / perSample);
            if (!lock) beat_ += kTick * perSample;
        }
        blockPos_ += kTick;
        for (int i = 0; i < 4; ++i) if (quiet_[i]) { quiet_[i] = false; if (owner_[i] < 0 && at_[i] >= 0) hush(st, i); }
        for (auto& e : ev_) if (e.left >= 0 && (e.left -= kTick) < 0) sound(st, e);
        phase_ += h_.vibRate * kTick / fs_; if (phase_ >= 1) phase_ -= 1;
        const float t = phase_ < 0.5f ? 4 * phase_ - 1 : 3 - 4 * phase_;
        bendNow = bend_ * h_.bendRange + h_.bar + t * (1.5f - 0.5f * t * t) * 0.45f * std::min(1.0f, h_.vibrato + wheel_);
        for (int i = 0; i < 4; ++i) if (at_[i] >= 0 && !st.sounding(i)) { at_[i] = -1; owner_[i] = -1; }
    }
    float bendNow = 0;
    int stepNow = 0, songNow = 0;
    int struck = 0, struckNote = -1;                                   // for the tests
    int chordNow() const { return gate_ || root_ >= 0 ? cur_ : -1; }
    bool playing() const { return gate_; }
    bool sounded() const { return numHeld_ > 0; }
    int fret(int i) const { return at_[i] < 0 ? -1 : std::max(0, at_[i] - open(i)); }    // for the picture
    int open(int i) const { return bassTuning(h_.tuning).open[i]; }

private:
    struct Event { int left = -1, note = 0, touch = 0; float vel = 0; int kind = 0; int string = -1; bool off = false; };     // kind: 0 a note, 1 stop, 2 a dead note, 3 a note on that string (off: its key is up already)

    float velocity(int v) const { return clampf(mix(0.8f, v / 127.0f, h_.velo), 0.05f, 1.0f); }
    float releaseTime() const { return 0.045f * std::pow(120.0f, h_.release); }
    float glideTime() const { return 0.02f * std::pow(30.0f, h_.glide); }
    int shifted(int key) const { return key + 12 * h_.octave; }
    void hush(BassStrings& st, int i) { if (st.bowing(i)) st.lift(i); else st.damp(i, releaseTime()); at_[i] = -1; }
    void press(int note) { if (!held_[note]) { held_[note] = true; ++numHeld_; } order_[note] = ++stamp_; screen_ = 0; }
    void release(int note) { if (held_[note]) { held_[note] = false; if (--numHeld_ == 0 && h_.hold && h_.play != kNotes) latched_ = true; } }
    void letGo(BassStrings& st)                                        // the KEYS buttons were touched
    {
        letGo_ = pedal_ = lift_ = latched_ = false; screen_ = 0; heldWait_ = -1;
        std::memset(held_, 0, sizeof held_); numHeld_ = 0;
        for (auto& e : ev_) e.left = -1;
        for (int i = 0; i < 4; ++i) { if (at_[i] >= 0) hush(st, i); owner_[i] = -1; }
        line_ = -1;
    }
    void on(int i, int fret, float v, int key, float after)            // that string, there, soon
    {
        for (auto& e : ev_) if (e.left >= 0 && e.kind == 3 && e.string == i) e.left = -1;
        for (auto& e : ev_) if (e.left < 0) { e.kind = 3; e.string = i; e.note = open(i) + fret; e.touch = kPlain; e.vel = v; e.off = false; e.left = (int)(after * fs_); break; }
        owner_[i] = key;
    }
    // CHORD: a bass chord with this note at the bottom: root, seventh or octave, tenth on the wide strings; closer together further up
    void stops(int note, float v, int key)
    {
        const uint16_t m = typeTones(type_);
        const int third = m >> 4 & 1 ? 4 : m >> 3 & 1 ? 3 : m >> 5 & 1 ? 5 : m >> 2 & 1 ? 2 : -1, fifth = m >> 7 & 1 ? 7 : m >> 6 & 1 ? 6 : 8;
        const int upper = m >> 10 & 1 ? 10 : m >> 11 & 1 ? 11 : m >> 9 & 1 ? 9 : 12;
        int s = 0;
        while (s < 2 && note - open(s) > (s == 0 ? 11 : 12)) ++s;
        const int f = note - open(s);
        int fret[4] = { -1, -1, -1, -1 };
        fret[s] = f;
        auto put = [&](int q, int semis) {                             // the nearest place for that note of the chord, above the root
            if (q > 3) return;
            int x = note + semis - open(q);
            while (x > f + 4) x -= 12;
            if (x < 0 || x < f - 4 || x > 24 || open(q) + x <= note) return;
            fret[q] = x; };
        if (third < 0) { put(s + 1, fifth); put(s + 2, 12); }
        else if (s == 0) { put(2, upper); put(3, 12 + third); if (fret[2] < 0 && fret[3] < 0) put(1, fifth); }
        else if (s == 1) { put(2, third); put(3, upper); }
        else put(3, third);
        int n = 0;
        for (int i = 0; i < 4; ++i)
        {
            if (fret[i] >= 0) on(i, fret[i], v * (n ? 0.86f : 1.0f), key, 0.007f * n + (n ? jitter() * 0.5f : 0));
            else if (at_[i] >= 0) { owner_[i] = -1; quiet_[i] = true; }
            if (fret[i] >= 0) ++n;
        }
    }
    // The chord held as four strings that all play, near its root, moved up the neck `up` times
    void across(int up, int fret[4]) const
    {
        const uint16_t m = typeTones(type_);
        auto in = [&](int i, int f) { return (m >> ((((open(i) + f - root_) % 12) + 12) % 12)) & 1; };
        const int a = (((root_ - open(0)) % 12) + 12) % 12, b = (((root_ - open(1)) % 12) + 12) % 12, hand = std::min(a, b);
        for (int i = 0; i < 4; ++i)
        {
            fret[i] = 0;
            for (int d = 0; d < 12; ++d) { if (hand - d >= 0 && in(i, hand - d)) { fret[i] = hand - d; break; } if (in(i, hand + d)) { fret[i] = hand + d; break; } }
            for (int k = 0; k < up; ++k) for (int f = fret[i] + 3; f <= 22; ++f) if (in(i, f)) { fret[i] = f; break; }
        }
    }
    // STRINGS: below C3 the left hand (C to G the eight chords, then strings and strokes); from C3 up the four strings of that
    // chord on C D E F, two of them on a black key or on G and A, all four on Bb and B, and each octave further up the neck
    void pickKey(int key, float v)
    {
        press(key);
        const int k = key % 12;
        if (key < 48 && k < 8) chord(k, h_.chordRoot[k], h_.chordType[k]);
        else if (root_ < 0) chord(0, h_.chordRoot[0], h_.chordType[0]);
        int fret[4];
        across(key < 48 ? 0 : std::min(3, (key - 48) / 12), fret);
        static const uint8_t upper[12] = { 1, 3, 2, 6, 4, 8, 12, 5, 9, 10, 15, 15 };
        int which = upper[k];
        if (key < 48 && k < 8) which = (((root_ - open(0)) % 12) + 12) % 12 <= (((root_ - open(1)) % 12) + 12) % 12 ? 1 : 2;     // a chord key: its root
        else if (key < 48 && k < 10) which = k == 8 ? 1 : 2;
        const float gap = which == 15 ? 0.016f : 0.002f;
        for (int q = 0, n = 0; q < 4; ++q)
        {
            const int i = k == 10 ? 3 - q : q;                         // Bb from the high string down, B from the low one up
            if (!(which >> i & 1)) continue;
            on(i, fret[i], v * (n ? 0.9f : 1.0f), key, gap * n);
            ++n;
        }
    }
    int inScale(int pc) const
    {
        static const int types[4][12] = { { 3,12,4,2,4,3,14,2,2,4,2,14 }, { 4,3,14,3,2,4,12,4,3,2,2,12 }, { 4,2,4,3,2,2,14,4,3,14,3,12 }, { 2,12,4,2,14,3,14,4,2,4,3,12 } };
        return types[std::min(3, std::max(0, h_.scale))][(((pc - h_.key) % 12) + 12) % 12];
    }
    void begin(int slot, int root, int type, float v)
    {
        if (h_.hold && latched_ && slot == cur_ && slot < 8 && numHeld_ == 1) { latched_ = false; std::memset(held_, 0, sizeof held_); numHeld_ = 0; return; }
        latched_ = false;
        chord(slot, root, type);
        vel_ = v;
    }
    void chord(int slot, int root, int type) { root_ = ((root % 12) + 12) % 12; type_ = std::min(kTypes - 1, std::max(0, type)); cur_ = slot; }
    void recognise()
    {
        uint16_t pcs = 0; int low = -1, n = 0;
        for (int i = 0; i < 128; ++i) if (held_[i]) { if (low < 0) low = i; pcs |= (uint16_t)(1u << (i % 12)); ++n; }
        if (n == 0) return;
        int bestR = low % 12, bestT = n == 1 ? inScale(low % 12) : 0, best = -99;
        if (n > 1)
            for (int r = 0; r < 12; ++r)
                for (int t = 0; t < kTypes; ++t)
                {
                    const uint16_t m = typeTones(t), at = (uint16_t)(((m << r) | (m >> (12 - r))) & 0xFFF);
                    int s = 0;
                    for (int k = 0; k < 12; ++k) { const bool a = at >> k & 1, b = pcs >> k & 1; s += a && b ? 4 : b ? -5 : a ? -2 : 0; }
                    if (r == low % 12) s += 2;
                    if (s > best) { best = s; bestR = r; bestT = t; }
                }
        begin(8, bestR, bestT, heldVel_);
    }

    // ---- the clocks of GROOVE, WALK and the song ----------------------------------------------------------------------------------
    void begun(bool locked)
    {
        running_ = true; locked_ = locked; lastStep_ = lastSong_ = lastBeat_ = INT64_MIN; walkPrev_ = -1; walkDir_ = 1;
        songBase_ = locked ? (auto_ ? 0.0 : std::floor(beat_ / 4 + 1e-6) * 4) : 0.0;
    }
    double barLength() const { static const double b[4] = { 2, 4, 8, 16 }; return b[std::min(3, std::max(0, h_.songBars))]; }
    int slotAt(int64_t bar) const { const int len = std::min(16, std::max(1, h_.songLen)); return std::min(7, std::max(0, h_.lane[(int)(((bar % len) + len) % len)] - 1)); }
    void advance(double beat, double samplesPerBeat)
    {
        if (h_.song > 0)
        {
            const int64_t at = (int64_t)std::floor((beat - songBase_) / barLength() + 1e-6);
            if (at != lastSong_)
            {
                lastSong_ = at;
                const int len = std::min(16, std::max(1, h_.songLen)), slot = slotAt(at);
                songNow = (int)(((at % len) + len) % len) + 1;
                chord(slot, h_.chordRoot[slot], h_.chordType[slot]);
            }
        }
        else songNow = 0;
        if (root_ < 0) return;
        if (h_.play == kWalk) { stepNow = 0; walkClock(beat, samplesPerBeat); return; }
        static const int per[4] = { 2, 4, 3, 6 };
        const int r = per[std::min(3, std::max(0, h_.rate))], len = std::min(16, std::max(1, h_.len));
        const double x = (beat - (h_.song > 0 ? songBase_ : 0)) * r + 1e-6;
        int64_t s = (int64_t)std::floor(x);
        if ((s & 1) && r != 3 && r != 6 && x - (double)s < 0.42 * h_.swing) --s;
        if (s == lastStep_) return;
        const bool first = lastStep_ == INT64_MIN;
        lastStep_ = s;
        const int k = (int)(((s % len) + len) % len);
        stepNow = k + 1;
        if (first && locked_ && x - (double)s > 0.5) return;
        const int t = h_.touch[k];
        const float beatPart = k % 4 == 0 ? 0.80f : k % 2 == 0 ? 0.74f : 0.70f;
        float v = (vel_ > 0 ? vel_ / 0.8f : 1) * beatPart;
        if (t == kAccent) v *= 1 + 0.45f * h_.accents;
        else v *= 1 - 0.12f * h_.accents;
        step(h_.notes[k], t, clampf(v, 0.04f, 1), std::max(0.0f, h_.lay) + jitter());
    }
    float jitter() { return h_.human * 0.010f * rng_.uni(); }
    int base() const { const int low = open(0) + 12 * h_.octave; return low + ((((root_ - low) % 12) + 12) % 12); }   // the lowest root there is
    int tone(int which) const
    {
        const uint16_t m = typeTones(type_);
        auto first = [m](std::initializer_list<int> l, int other) { for (int k : l) if (m >> k & 1) return k; return other; };
        const bool minor = m >> 3 & 1;
        switch (which)
        {
            case kN3: return first({ 4, 3, 5, 2 }, 12);
            case kN5: return first({ 7, 6, 8 }, 7);
            case kN7: return first({ 10, 11, 9 }, minor || type_ == 11 ? 10 : 9);
            default: return 0;
        }
    }
    int nextRoot() const                                               // the root the line is on its way to
    {
        if (h_.song > 0) return h_.chordRoot[slotAt(lastSong_ + 1)];
        return root_;
    }
    int nearest(int pc, int to) const { int d = (((pc - to) % 12) + 12) % 12; if (d > 6) d -= 12; return to + d; }
    void step(int row, int touch, float v, float after)
    {
        if (row == kNHold) return;
        if (row == kNStop) { later(1, 0, 0, 0, after); return; }
        const int b = base(), floor_ = open(0) + 12 * h_.octave;
        int n = b;
        switch (row)
        {
            case kNOct: n = b + 12; break;
            case kN7: n = b + tone(kN7); break;
            case kN5: n = b + tone(kN5); break;
            case kN3: n = b + tone(kN3); break;
            case kNLow5: n = b + tone(kN5) - 12; if (n < floor_) n += 12; break;
            case kNLead:
            {
                const int to = nextRoot();
                const int target = floor_ + ((((to - floor_) % 12) + 12) % 12), from = lineNote_ >= 0 ? lineNote_ : b;
                n = to == root_ ? target + (from > target ? 2 : tone(kN5) - 12) : from >= target ? target + 1 : target - 1;
                if (n < floor_) n = target + 1;
                break;
            }
            case kNGhost: later(2, lineNote_ >= 0 ? lineNote_ : b, kPlain, v * (0.35f + 0.65f * h_.ghosts), after); return;
            default: break;
        }
        later(0, n, touch, v, after);
    }
    void later(int kind, int note, int touch, float v, float seconds)
    {
        for (auto& e : ev_) if (e.left < 0) { e.kind = kind; e.note = note; e.touch = touch; e.vel = v; e.left = (int)(seconds * fs_); return; }
    }

    // ---- WALK ------------------------------------------------------------------------------------------------------------------------
    static uint32_t hash(uint32_t a, uint32_t b, uint32_t c) { uint32_t h = a * 2654435761u ^ (b + 0x9E3779B9u) * 2246822519u ^ (c + 77u) * 3266489917u; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; return h * 3266489917u ^ h >> 16; }
    static uint16_t scaleOf(int type)
    {
        auto b = [](std::initializer_list<int> l) { uint16_t m = 0; for (int x : l) m |= (uint16_t)(1u << x); return m; };
        static const uint16_t major = b({0,2,4,5,7,9,11}), dorian = b({0,2,3,5,7,9,10}), mixo = b({0,2,4,5,7,9,10}), locrian = b({0,1,3,5,6,8,10}),
                              dim = b({0,2,3,5,6,8,9,11}), aug = b({0,2,4,6,8,10}), minor = b({0,2,3,5,7,8,10});
        switch (type) { case 1: case 8: return minor; case 4: return dorian; case 2: case 10: case 15: return mixo; case 12: return dim; case 13: return aug; case 14: return locrian;
                        case 11: return dorian; default: return major; }
    }
    void walkClock(double beat, double samplesPerBeat)
    {
        const double x = beat - (h_.song > 0 ? songBase_ : 0) + 1e-6;
        const int64_t b = (int64_t)std::floor(x);
        if (b == lastBeat_) return;
        const bool first = lastBeat_ == INT64_MIN;
        lastBeat_ = b;
        if (first && locked_ && x - (double)b > 0.5) return;
        const float spb = (float)(samplesPerBeat / fs_), late = std::max(0.0f, h_.lay);
        const int len = std::max(1, (int)(h_.song > 0 ? barLength() : 4)), in = (int)(((b % len) + len) % len), left = len - in;   // beats until the chord changes
        const int round = 4 * std::max(1, h_.song > 0 ? h_.songLen * len / 4 : 4);
        Rng r; r.s = hash((uint32_t)h_.take, (uint32_t)(h_.vary ? b : ((b % round) + round) % round), (uint32_t)h_.style * 31u) | 1u;
        r.next();
        const int beat4 = (int)(((b % 4) + 4) % 4);
        const float late2 = mix(0.5f, 0.667f, h_.swing);               // where an off-beat eighth falls
        auto play = [&](int note, float offset, float v, int touch = kPlain) { lineTo_ = note; later(0, note, touch, clampf(v * (vel_ > 0 ? vel_ / 0.8f : 1), 0.05f, 1), late + offset * spb + jitter()); };
        auto dead = [&](float offset, float v) { later(2, walkPrev_ >= 0 ? walkPrev_ : base(), kPlain, v, late + offset * spb + jitter()); };
        const float d = h_.dyn, lean = beat4 & 1 ? 0.76f + 0.16f * d : 0.74f - 0.08f * d + 0.18f * d * r.uni();
        const int now = root_, to = left == 1 || (h_.style == kTumbao && left <= 1) ? nextRoot() : now;
        switch (h_.style)
        {
            case kTwoFeel:
                if (in % 2 == 0)
                {
                    const int n = in == 0 ? fit(now, walkPrev_ < 0 ? low() : walkPrev_, r) : fit(now + tone(kN5), walkPrev_, r);
                    play(walkPrev_ = n, 0, lean + 0.06f);
                }
                else if (r.uni() < 0.25f + 0.55f * h_.skips) { if (left == 1) play(walkPrev_ = approach(nextRoot(), r), late2, 0.58f, r.uni() < 0.3f ? kHammer : kPlain); else dead(late2, 0.4f); }
                break;
            case kBallad:
                if (in == 0) play(walkPrev_ = fit(now, walkPrev_ < 0 ? low() : walkPrev_, r), 0, lean + 0.05f, r.uni() < 0.35f ? kSlide : kPlain);
                else if (left == 1) play(walkPrev_ = approach(nextRoot(), r), r.uni() < 0.5f ? 0 : late2, 0.6f, r.uni() < 0.4f ? kSlide : kPlain);
                else if (left == 2 && r.uni() < 0.35f + 0.5f * h_.leaps) play(walkPrev_ = fit(now + tone(r.uni() < 0.5f ? kN5 : kN3), walkPrev_, r), 0, 0.55f);
                break;
            case kTumbao:
                if (beat4 == 1) play(walkPrev_ = fit(now + tone(kN5), walkPrev_ < 0 ? low() : walkPrev_, r), 0.5f, lean + 0.05f);
                else if (beat4 == 3) play(walkPrev_ = fit(left == 1 ? nextRoot() : now, walkPrev_ < 0 ? low() : walkPrev_, r), 0, lean + 0.10f);
                else if (walkPrev_ < 0) play(walkPrev_ = fit(now, low(), r), 0, lean);
                else if (r.uni() < 0.4f * h_.skips) dead(0.5f, 0.42f);
                break;
            case kBossa:
                if (beat4 == 0 || beat4 == 2) play(walkPrev_ = fit(beat4 == 0 || in == 0 ? now : now + tone(kN5), walkPrev_ < 0 ? low() : walkPrev_, r), 0, lean + 0.06f);
                else { const bool turn = left == 1; play(walkPrev_ = turn ? approach(nextRoot(), r) : fit(now + tone(kN5), walkPrev_, r), 0.5f, lean - 0.10f); }
                break;
            case kBroken:
                if (in == 0 || r.uni() < 0.52f)
                {
                    const float off = in == 0 ? (r.uni() < 0.25f ? late2 : 0) : r.uni() < 0.55f ? late2 : 0;
                    play(walkPrev_ = in == 0 ? fit(now, walkPrev_ < 0 ? low() : walkPrev_, r) : move(now, now, left + 1, in, r), off, lean, r.uni() < 0.25f ? kSlide : kPlain);
                }
                else if (r.uni() < h_.skips) { dead(0.333f, 0.35f); dead(0.667f, 0.45f); }
                break;
            default:                                                   // Walking, Bebop, Modal: four to the bar
            {
                int n;
                if (in == 0 && (walkPrev_ < 0 || lastRoot_ != now || r.uni() < 0.55f)) n = fit(now, walkPrev_ < 0 ? low() : walkPrev_, r);
                else if (left == 1) n = approach(to, r);
                else n = move(now, nextRoot(), left, in, r);
                const float busy = h_.skips * (h_.style == kBebop ? 0.62f : 0.36f);
                play(n, 0, lean);
                if (r.uni() < busy)                                    // a skip: the note again, or a dead one, just before the next beat
                {
                    if (r.uni() < 0.5f) play(n, late2, 0.50f + 0.12f * r.uni()); else dead(late2, 0.45f);
                }
                else if (r.uni() < h_.rakes * 0.55f) { dead(0.667f, 0.36f); dead(0.84f, 0.44f); }   // dragged across the strings into the next beat
                walkPrev_ = n;
            }
        }
        lastRoot_ = now;
    }
    int low() const { return open(0) + 12 * h_.octave + (int)(h_.place * 14); }
    int high() const { return low() + std::max(12, h_.range); }
    int fit(int pc, int by, Rng& r)                                    // that note of the scale, in range, near the hand (or a leap away)
    {
        pc = ((pc % 12) + 12) % 12;
        int n = nearest(pc, by);
        if (r.uni() < 0.45f * h_.leaps) n += n - low() > (high() - low()) / 2 ? -12 : 12;
        while (n < low()) n += 12;
        while (n > high()) n -= 12;
        return n;
    }
    int approach(int to, Rng& r)                                       // the note before a new chord
    {
        const int from = walkPrev_ < 0 ? low() : walkPrev_;
        int target = nearest(to, from);
        while (target < low()) target += 12;
        while (target > high()) target -= 12;
        const float u = r.uni(), c = h_.chroma;
        int n;
        const int side = from > target ? 1 : from < target ? -1 : r.uni() < 0.5f ? 1 : -1;
        if (u < 0.30f + 0.55f * c) n = target + side;                  // a semitone away, from the side the line comes from
        else if (u < 0.72f + 0.2f * c) n = target + 2 * side;
        else n = target + (target - 5 >= low() ? -5 : 7);              // or its own fifth
        if (n == from) n = target - side * (r.uni() < 0.5f ? 1 : 2);
        if (n < low() - 1) n = target + 1;
        return n;
    }
    int move(int root, int next, int left, int in, Rng& r)             // one more step of the line, on its way to the next root
    {
        const int from = walkPrev_ < 0 ? low() : walkPrev_;
        const uint16_t tones = typeTones(type_), scale = scaleOf(type_);
        int goal = nearest(next, from);
        if (goal < low()) goal += 12; if (goal > high()) goal -= 12;
        if (from <= low() + 2) walkDir_ = 1; else if (from >= high() - 2) walkDir_ = -1; else if (r.uni() < 0.22f) walkDir_ = -walkDir_;
        int best = from + walkDir_ * 2; float score = -1e9f;
        const int reach = h_.style == kModal ? 7 : 5 + (int)(4 * h_.leaps);
        for (int n = std::max(low(), from - reach); n <= std::min(high(), from + reach); ++n)
        {
            if (n == from) continue;
            const int k = (((n - root) % 12) + 12) % 12, step_ = std::abs(n - from);
            const bool chordTone = tones >> k & 1, inScale_ = scale >> k & 1;
            float s = chordTone ? (in % 2 == 0 ? 3.2f : 2.2f) : inScale_ ? 1.6f : -1.4f + 3.0f * h_.chroma * (step_ == 1 ? 1.0f : 0.2f);
            if (h_.style == kBebop && step_ == 1) s += 0.8f;
            if (h_.style == kModal && (step_ == 5 || step_ == 7)) s += 1.8f;
            s -= 0.42f * std::max(0, step_ - 2) * (1 - 0.8f * h_.leaps);
            if ((n - from) * walkDir_ > 0) s += 1.2f;
            if (n == walkOld_) s -= 1.6f;
            s -= 0.30f * std::max(0, std::abs(goal - n) - 2 * left);   // still in reach of where it has to be
            s += 2.6f * r.uni();
            if (s > score) { score = s; best = n; }
        }
        walkOld_ = from;
        return best;
    }

    // ---- from a note to a string ------------------------------------------------------------------------------------------------------
    int seat(int note, bool avoidHeld)                                 // which string: near the hand, low on the neck, not one that is busy
    {
        int best = -1; float score = -1e9f;
        for (int i = 0; i < 4; ++i)
        {
            const int f = note - open(i);
            float s = f < 0 ? -300.0f + f : f > 24 ? -200.0f - f : 0;
            const int want = h_.position > 0 ? h_.position : hand_;
            if (f > 0) s -= 0.9f * std::max(0, std::abs(f - want - 1) - 2) + 0.16f * f;
            else if (f == 0) s += h_.fretless ? -0.4f : h_.position > 0 ? -3.0f : 0.2f;
            if (avoidHeld && owner_[i] >= 0) s -= 60;
            if (s > score) { score = s; best = i; }
        }
        const int f = note - open(best);
        if (f > 0 && h_.position == 0) { if (f < hand_) hand_ = f; else if (f > hand_ + 3) hand_ = f - 3; hand_ = std::max(1, hand_); }
        return best;
    }
    Stroke stroke(int i, float v, int touch)
    {
        Stroke k;
        const float soft = std::pow(3.6f, h_.soft - 0.5f), wob = 1 + 0.10f * h_.human * rng_.bi();
        k.vel = clampf(v * (1 + 0.14f * h_.human * rng_.bi()), 0.04f, 1);
        k.pos = h_.pos * wob; k.scrape = h_.scrape;
        ++finger_;
        switch (h_.hand)
        {
            case kPlectrum: k.ms = 0.30f * soft; k.lift = 0.35f; k.scrape = 0.3f + 1.2f * h_.scrape; if (finger_ & 1) { k.vel *= 0.93f; k.ms *= 1.2f; } break;
            case kThumbHand: k.ms = 2.9f * soft; k.lift = 0.30f; k.mute = 0; k.scrape *= 0.4f; break;
            case kTapHand: k.ms = 0.9f * soft; k.lift = 1; k.strike = true; k.pos = 0.90f; k.power = 2.0f; k.scrape = 0; break;
            case kStickHand: k.ms = 0.22f * soft; k.lift = 1; k.strike = true; k.pos = h_.pos * 0.9f * wob; k.power = 0.5f; k.scrape = 0; break;
            case kSlapHand:
                if (touch == kPop || i >= 4 - h_.popFrom) { touch = kPop; break; }
                k.strike = true; k.lift = 1; k.ms = 0.75f * soft; k.pos = 0.31f * wob; k.power = 2.3f; k.scrape = 0;
                return k;
            case kDoubleSlap: k.ms = 1.2f * soft; k.lift = 0.95f; k.power = 1.6f; k.pos = std::max(0.26f, h_.pos) * wob; break;   // pulled off the board, it cracks back
            default:                                                   // two fingers, one a little rounder than the other; soft notes are rounder still
                k.ms = 1.05f * soft * (1.45f - 0.65f * v); k.lift = 0.40f + 0.15f * v;
                if (finger_ & 1) { k.vel *= 0.95f; k.ms *= 1.12f; k.pos *= 1.05f; }
        }
        if (touch == kPop) { k.strike = false; k.ms = 0.34f * soft; k.lift = 1; k.power = 1.75f; k.pos = std::min(0.28f, h_.pos * 1.2f) * wob; k.scrape = 0.5f * h_.scrape; }
        if (touch == kHarmonic) { k.strike = false; k.harmonic = 2; k.pos = std::min(k.pos, 0.18f); k.ms = std::min(k.ms, 0.8f); k.lift = 0.4f; k.power = 1; }
        return k;
    }
    void strike(BassStrings& st, int i, int note, float v, int touch, bool legato)
    {
        if (h_.hand == kBowHand && touch != kPop && touch != kHarmonic) st.bow(i, (float)note, v, h_.bowPlace, h_.bowForce, legato && st.bowing(i));
        else st.pluck(i, (float)note, stroke(i, v, touch));
        at_[i] = note; ++struck; struckNote = note;
    }
    void sound(BassStrings& st, const Event& e)
    {
        if (e.kind == 3)
        {
            strike(st, e.string, e.note, e.vel, e.touch, false);
            line_ = e.string; lineNote_ = e.note;
            if (e.off) hush(st, e.string);
            return;
        }
        if (e.kind == 1) { if (line_ >= 0) { hush(st, line_); line_ = -1; } return; }
        if (e.kind == 2)                                               // a finger resting on the string: a thud with no pitch
        {
            const int i = line_ >= 0 ? line_ : seat(e.note, false);
            Stroke k = stroke(i, e.vel, kPlain);
            k.mute = 1; k.harmonic = 0;
            st.pluck(i, (float)std::max(open(i), e.note), k);
            at_[i] = -1; line_ = i;
            return;
        }
        int note = e.note;
        while (note < open(0)) note += 12;
        if (e.touch == kHarmonic) note = std::max(open(0), note);
        const bool ringing = line_ >= 0 && st.sounding(line_) && at_[line_] >= 0;
        if (ringing && (e.touch == kHammer || e.touch == kSlide) && note != at_[line_] && note >= open(line_) && note <= open(line_) + 22 && std::abs(note - at_[line_]) <= (e.touch == kSlide ? 12 : 5))
        {
            if (e.touch == kSlide) { st.glide(line_, (float)note, glideTime()); squeak = std::min(1.0f, 0.12f * std::abs(note - at_[line_])); }
            else st.fret(line_, (float)note, 0.06f + 0.14f * h_.hammer * e.vel);
            at_[line_] = note; lineNote_ = note; ++struck; struckNote = note;
            const int f = note - open(line_);
            if (f > 0) hand_ = std::max(1, std::min(hand_, f)); if (f > hand_ + 3) hand_ = f - 3;
            return;
        }
        const int i = seat(note, false);
        for (int q = 0; q < 4; ++q) if (q != i && at_[q] >= 0) { if (st.bowing(q)) st.lift(q); else st.damp(q, 0.09f); at_[q] = -1; }
        const bool legato = i == line_ && e.touch != kAccent;
        if (e.touch == kSlide && note - 2 >= open(i) && h_.hand != kBowHand) { strike(st, i, note - 2, e.vel, kPlain, false); st.glide(i, (float)note, glideTime() * 0.7f); at_[i] = note; }
        else strike(st, i, note, e.vel, e.touch, legato);
        line_ = i; lineNote_ = note;
    }
    void single(BassStrings& st, int key, float v)                     // NOTES: the keys as they are
    {
        press(key);
        int note = shifted(key);
        while (note < open(0)) note += 12;
        while (note > open(3) + 24) note -= 12;
        if (h_.fingering >= kHammerOn)
            for (int i = 0; i < 4; ++i)
                if (owner_[i] >= 0 && st.sounding(i) && note >= open(i) && note <= open(i) + 24 && note != at_[i] && std::abs(note - (at_[i] < 0 ? note + 99 : at_[i])) <= (h_.fingering == kSlideOn ? 24 : 7))
                {
                    if (h_.fingering == kSlideOn) { st.glide(i, (float)note, glideTime()); squeak = std::min(1.0f, 0.10f * std::abs(note - at_[i])); }
                    else if (st.bowing(i)) st.bow(i, (float)note, v, h_.bowPlace, h_.bowForce, true);
                    else st.fret(i, (float)note, 0.05f + (0.05f + 0.25f * h_.hammer) * v);
                    owner_[i] = key; at_[i] = note;
                    return;
                }
        int i = -1;
        for (int q = 0; q < 4; ++q) if (at_[q] == note && st.sounding(q)) i = q;     // the same note again: the same string
        if (i < 0) i = seat(note, h_.fingering == kStops);
        if (h_.fingering != kStops) for (int q = 0; q < 4; ++q) if (q != i && (owner_[q] >= 0 || at_[q] >= 0)) { owner_[q] = -1; if (st.bowing(q)) st.lift(q); else st.damp(q, 0.07f); at_[q] = -1; }
        owner_[i] = key;
        strike(st, i, note, v, kPlain, false);
        line_ = i; lineNote_ = note;
    }
    void plate(BassStrings& st)                                        // the finger on the picture of the strings
    {
        const int i = std::min(3, std::max(0, (int)std::floor((plateY_ - first) / gap + 0.5f)));      // the nearest string
        const float u = clampf((plateX_ - nut) / (bridge - nut), 0, 0.96f);                  // 0 at the nut .. 1 at the bridge
        const float f = -12 * std::log2(1 - u);
        const bool again = plateQuiet_ > (int)(0.16f * fs_) || i != plateString_;
        plateQuiet_ = 0;
        plateLift_ = (int)(0.5f * fs_);
        if (f < 20.6f)                                                 // on the neck: a finger there, and it can slide
        {
            const float exact = h_.fretless ? std::max(0.0f, f - 0.25f) : std::floor(f + 0.65f);
            const int note = open(i) + (int)(exact + 0.5f);
            if (again || !st.sounding(i)) { strike(st, i, note, 0.78f, kPlain, false); }
            else if (std::fabs(open(i) + exact - st.note(i)) > 0.02f) { st.glide(i, open(i) + exact, h_.fretless ? 0.012f : 0.004f); at_[i] = note; if (!h_.fretless) squeak = 0.12f; }
        }
        else if (again || std::fabs(plateX_ - plateOld_) > 0.05f)      // over the body: pluck there
        {
            const float was = h_.pos;
            h_.pos = clampf(1 - u, 0.045f, 0.45f);
            strike(st, i, at_[i] >= 0 ? at_[i] : open(i) + (hand_ > 1 ? hand_ : 0), 0.8f, kPlain, false);
            h_.pos = was;
            plateOld_ = plateX_;
        }
        plateString_ = i; line_ = i;
    }

    float fs_ = 44100;
    BassHands h_;
    Clock c_;
    Rng rng_;
    Event ev_[24];
    bool held_[128] = {};
    uint32_t order_[128] = {}, stamp_ = 0;
    int numHeld_ = 0, screen_ = 0, heldWait_ = -1, owner_[4] = { -1, -1, -1, -1 }, at_[4] = { -1, -1, -1, -1 };
    float heldVel_ = 0.8f, vel_ = 0.8f, bend_ = 0, wheel_ = 0, phase_ = 0;
    bool pedal_ = false, lift_ = false, letGo_ = false, quiet_[4] = {};
    bool latched_ = false, gate_ = false, running_ = false, locked_ = false, auto_ = false;
    int cur_ = -1, root_ = -1, type_ = 0, finger_ = 0, line_ = -1, lineNote_ = -1, hand_ = 2;
    int64_t lastStep_ = INT64_MIN, lastSong_ = INT64_MIN, lastBeat_ = INT64_MIN;
    double beat_ = 0, blockPos_ = 0, songBase_ = 0;
    int walkPrev_ = -1, walkOld_ = -1, walkDir_ = 1, lastRoot_ = -1, lineTo_ = -1, chordBeats_ = 0;
    int plateWait_ = -1, plateQuiet_ = 1 << 20, plateString_ = -1, plateLift_ = -1;
    float plateX_ = 0, plateY_ = 0, plateOld_ = -1;
};

}  // namespace gz
