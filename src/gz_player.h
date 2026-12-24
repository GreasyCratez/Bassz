// gz_player.h - the hands of Acousticz and Electricz: which chord, on which frets, struck how and when.
//
//   keys / pads / the screen -> a chord (root + type) -> a fret for each of six strings (real chord shapes, any tuning)
//   the KEYS buttons say what a key is: a pad of the sixteen above (it starts the sequencers), or played by hand: the set
//   chord with this key as its root, one string of the chord held, or simply its own note
//   strum sequencer (down, up, chuck, bass, pinch), picking sequencer (six strings x sixteen steps), song lane (which of
//   the eight chords, bar by bar) -> strokes -> single plucks a few milliseconds apart -> Strings
//
// SPDX-License-Identifier: MIT
#pragma once

#include "gz_strings.h"

namespace gz {

// ---- chords --------------------------------------------------------------------------------------------------------------
constexpr int kTypes = 16;
inline const char* const* typeNames()
{
    static const char* const n[kTypes] = { "Maj", "min", "7", "Maj7", "m7", "sus2", "sus4", "add9", "m add9", "6", "9", "5", "dim", "aug", "m7b5", "7sus4" };
    return n;
}
inline uint16_t typeTones(int t)                                       // bit n = n semitones above the root
{
    auto b = [](std::initializer_list<int> l) { uint16_t m = 0; for (int x : l) m |= (uint16_t)(1u << (x % 12)); return m; };
    static const uint16_t m[kTypes] = { b({0,4,7}), b({0,3,7}), b({0,4,7,10}), b({0,4,7,11}), b({0,3,7,10}), b({0,2,7}), b({0,5,7}), b({0,2,4,7}),
                                        b({0,2,3,7}), b({0,4,7,9}), b({0,2,4,7,10}), b({0,7}), b({0,3,6}), b({0,4,8}), b({0,3,6,10}), b({0,5,7,10}) };
    return m[t < 0 || t >= kTypes ? 0 : t];
}
struct Tuning { const char* name; int open[6]; bool shapes; };         // shapes: the usual intervals, so the usual chord shapes fit
constexpr int kTunings = 10;
inline const Tuning& tuning(int i)
{
    static const Tuning t[kTunings] = {
        { "Standard", { 40, 45, 50, 55, 59, 64 }, true }, { "Half Down", { 39, 44, 49, 54, 58, 63 }, true },
        { "Drop D", { 38, 45, 50, 55, 59, 64 }, false },  { "DADGAD", { 38, 45, 50, 55, 57, 62 }, false },
        { "Open G", { 38, 43, 50, 55, 59, 62 }, false },  { "Open D", { 38, 45, 50, 54, 57, 62 }, false },
        { "Baritone", { 35, 40, 45, 50, 54, 59 }, true }, { "Nashville", { 52, 57, 62, 67, 59, 64 }, true },
        { "Fifths", { 36, 43, 50, 57, 64, 67 }, false },  { "Twins", { 40, 40, 52, 52, 59, 59 }, false },
    };
    return t[i < 0 ? 0 : i >= kTunings ? kTunings - 1 : i];
}
enum Voicing { kOpen, kBarre, kHigh, kPower, kSmall, kVoicings };

struct Frets { int f[6]; };                                            // -1 = not played
class Fretting
{
public:
    static Frets find(int root, int type, int tun, int voicing, int position)
    {
        const Tuning& t = tuning(tun);
        int low = std::max(position, voicing == kHigh ? 7 : 0);
        Frets r;
        if (voicing == kPower) r = greedy(t, root, 11, low, 3);
        else if (voicing == kSmall) r = small(t, root, type, low);
        else if (t.shapes)
        {
            if (voicing == kOpen && low == 0 && cowboy(root - (t.open[0] - (t.open[0] > 48 ? 12 : 0)) + 40, type, r)) return r;
            r = movable(t, root, type, low);
        }
        else r = greedy(t, root, type, low, 6);
        return r;
    }

    // The chord with exactly this note at the bottom: the same chord all the way up the neck. pitch: with the capo taken off.
    static Frets rooted(int pitch, int type, int tun, int voicing)
    {
        const Tuning& t = tuning(tun);
        static const int reach[4] = { 7, 9, 12, 17 };                  // the furthest fret a root sits on, string by string
        if (voicing == kPower) type = 11;
        const int roots = t.open[3] > t.open[4] ? 3 : 4;               // Nashville: nothing sounds above its fourth string
        auto seat = [&](int p) { for (int s = 0; s < roots; ++s) if (p >= t.open[s] && p - t.open[s] <= reach[s]) return s; return -1; };
        int top = 0; for (int s = 0; s < roots; ++s) top = std::max(top, t.open[s] + reach[s]);
        while (pitch < t.open[0]) pitch += 12;
        while (pitch > top) pitch -= 12;
        for (int k = 0; k < 4 && seat(pitch) < 0; ++k) pitch += pitch + 12 <= top ? 12 : -12;
        const int s = std::max(0, seat(pitch)), f = std::max(0, pitch - t.open[s]);
        Frets r;
        auto starts = [&](const Frets& q) { for (int i = 0; i < 6; ++i) if (q.f[i] >= 0) return t.open[i] + q.f[i] == pitch; return false; };
        if (t.shapes && t.open[0] < 48 && voicing != kSmall && voicing != kPower)
        {
            if (voicing == kOpen && cowboy(pitch - t.open[0] + 40, type, r) && starts(r)) return r;
            if (s < 2)
            {
                r = movable(t, pitch, type, 0);                        // the usual barre shapes, where they begin on this note
                if (starts(r)) return r;
            }
        }
        for (int& x : r.f) x = -1;
        r.f[s] = f;
        const uint16_t tones = typeTones(type);
        const int strings = voicing == kPower ? 3 : voicing == kSmall ? 4 : 6;
        int lo = f > 0 ? f : 99, hi = f, last = pitch;
        uint16_t have = 1;
        for (int i = s + 1; i < std::min(6, s + strings); ++i)
        {
            int best = -1, score = -99;
            for (int x = std::max(0, f - 4); x <= f + 4; ++x)
            {
                if (x == 0 && f > 4) continue;
                if (x > 0 && lo < 99 && std::max(hi, x) - std::min(lo, x) > 4) continue;
                const int note = t.open[i] + x, tone = (((note - pitch) % 12) + 12) % 12;
                if (!(tones >> tone & 1) || note <= last) continue;    // always upwards, so the root stays at the bottom
                const int v = ((have >> tone & 1) ? 0 : tone == 7 ? 5 : 9) - std::abs(x - f) - (note - last) / 5;
                if (v > score) { score = v; best = x; }
            }
            r.f[i] = best;
            if (best < 0) continue;
            if (best > 0) { lo = std::min(lo, best); hi = std::max(hi, best); }
            last = t.open[i] + best;
            have |= (uint16_t)(1u << ((((last - pitch) % 12) + 12) % 12));
        }
        return r;
    }
    // A chord as six strings that all play, moved up the neck `up` times: each string goes to its next note of the chord.
    static Frets everyString(const Frets& from, int root, int type, int tun, int up)
    {
        const Tuning& t = tuning(tun);
        const uint16_t tones = typeTones(type);
        auto in = [&](int i, int f) { return (tones >> ((((t.open[i] + f - root) % 12) + 12) % 12)) & 1; };
        int sum = 0, n = 0;
        for (int f : from.f) if (f > 0) { sum += f; ++n; }
        const int hand = n ? (sum + n / 2) / n : 0;
        Frets r = from;
        for (int i = 0; i < 6; ++i)
        {
            if (r.f[i] < 0)                                            // left out of the chord: its nearest note of it
                for (int d = 0; d < 12 && r.f[i] < 0; ++d) { if (hand - d >= 0 && in(i, hand - d)) r.f[i] = hand - d; else if (in(i, hand + d)) r.f[i] = hand + d; }
            for (int k = 0; k < up && r.f[i] >= 0; ++k)
                for (int f = r.f[i] + 3; f <= r.f[i] + 14; ++f) if (in(i, f)) { r.f[i] = f; break; }
        }
        return r;
    }

private:
    static bool shape(const char* s, Frets& r)
    {
        for (int i = 0; i < 6; ++i) r.f[i] = s[i] == 'x' ? -1 : s[i] - '0';
        return true;
    }
    static bool cowboy(int root, int type, Frets& r)                   // the shapes everyone learns first
    {
        struct S { int root, type; const char* f; };
        static const S s[] = {
            { 0, 0, "x32010" }, { 2, 0, "xx0232" }, { 4, 0, "022100" }, { 7, 0, "320003" }, { 9, 0, "x02220" },
            { 2, 1, "xx0231" }, { 4, 1, "022000" }, { 9, 1, "x02210" },
            { 0, 2, "x32310" }, { 2, 2, "xx0212" }, { 4, 2, "020100" }, { 7, 2, "320001" }, { 9, 2, "x02020" }, { 11, 2, "x21202" },
            { 0, 3, "x32000" }, { 2, 3, "xx0222" }, { 4, 3, "021100" }, { 5, 3, "xx3210" }, { 7, 3, "320002" }, { 9, 3, "x02120" },
            { 2, 4, "xx0211" }, { 4, 4, "022030" }, { 9, 4, "x02010" }, { 11, 4, "x20202" },
            { 2, 5, "xx0230" }, { 9, 5, "x02200" }, { 0, 5, "x30013" }, { 7, 5, "300033" }, { 2, 6, "xx0233" }, { 4, 6, "022200" }, { 9, 6, "x02230" }, { 7, 6, "330013" },
            { 0, 7, "x32030" }, { 7, 7, "320203" }, { 2, 7, "x54230" }, { 4, 7, "024100" }, { 4, 8, "024000" }, { 9, 8, "x02410" },
            { 0, 9, "x32210" }, { 2, 9, "xx0202" }, { 4, 9, "022120" }, { 7, 9, "320000" }, { 9, 9, "x02222" },
            { 0, 10, "x32330" }, { 4, 10, "020102" }, { 7, 10, "300201" }, { 9, 10, "x02423" }, { 9, 15, "x02030" }, { 4, 15, "020200" }, { 2, 15, "xx0213" },
        };
        root = ((root % 12) + 12) % 12;
        for (const S& q : s) if (q.root == root && q.type == type) return shape(q.f, r);
        return false;
    }
    static Frets movable(const Tuning& t, int root, int type, int low) // barre shapes with the root on string six or five
    {
        static const char* const e[kTypes] = { "022100", "022000", "020100", "021100", "020000", nullptr, "022200", "024100", "024000", "022120", "020102", "022xxx", nullptr, "032110", nullptr, "020200" };
        static const char* const a[kTypes] = { "x02220", "x02210", "x02020", "x02120", "x02010", "x02200", "x02230", "x02420", "x02410", "x02222", "x21222", "x022xx", "x0121x", "x03221", "x0101x", "x02030" };
        auto up = [low](int f) { while (f < low) f += 12; return f; };
        const int fe = up((((root - t.open[0]) % 12) + 12) % 12), fa = up((((root - t.open[1]) % 12) + 12) % 12);
        Frets r;
        if (e[type] && fe <= fa) { shape(e[type], r); for (int& f : r.f) if (f >= 0) f += fe; return r; }
        shape(a[type], r);
        const int base = type == 10 ? fa - 2 + (fa < 2 ? 12 : 0) : fa; // the ninth's shape starts two frets below its root
        for (int i = 0; i < 6; ++i) if (r.f[i] >= 0) r.f[i] += type == 10 ? (i == 1 ? base : base) : base;
        return r;
    }
    static Frets greedy(const Tuning& t, int root, int type, int low, int strings)
    {
        const uint16_t tones = typeTones(type);
        Frets r{ { -1, -1, -1, -1, -1, -1 } };
        int first = 0, best = 99;
        for (int s = 0; s < 3; ++s)
        {
            int f = (((root - t.open[s]) % 12) + 12) % 12;
            while (f < low) f += 12;
            if (f < best - s) { best = f; first = s; }                 // the lowest string wins unless another is much nearer
        }
        r.f[first] = best;
        int lo = best > 0 ? best : 99, hi = best;                      // the hand spans five frets, open strings are free
        uint16_t have = 1;
        for (int s = first + 1; s < std::min(6, first + strings); ++s)
        {
            int pickF = -1, score = -99;
            for (int f = low == 0 && strings > 3 ? 0 : best; f <= best + 5; ++f)
            {
                if (f > 0 && std::max(hi, f) - std::min(lo, f) > 4 && lo < 99) continue;
                if (f > 5 && lo == 99) continue;
                const int tone = (((t.open[s] + f - root) % 12) + 12) % 12;
                if (!(tones >> tone & 1)) continue;
                int v = (have >> tone & 1) ? 0 : tone == 7 ? 5 : 9;    // thirds and sevenths first, the fifth can wait
                v -= std::abs(f - best) / 2;
                if (f == 0) v += 2;
                if (v > score) { score = v; pickF = f; }
            }
            r.f[s] = pickF;
            if (pickF > 0) { lo = std::min(lo, pickF); hi = std::max(hi, pickF); }
            if (pickF >= 0) have |= (uint16_t)(1u << ((((t.open[s] + pickF - root) % 12) + 12) % 12));
        }
        return r;
    }
    static Frets small(const Tuning& t, int root, int type, int low)   // a triad on the top four strings
    {
        const uint16_t tones = typeTones(type);
        Frets r{ { -1, -1, -1, -1, -1, -1 } };
        const int at = std::max(low, 2 + (((root - t.open[2]) % 12) + 12) % 12 / 2);
        uint16_t have = 0;
        for (int s = 2; s < 6; ++s)
        {
            int pickF = -1, score = -99;
            for (int f = at; f < at + 5; ++f)
            {
                const int tone = (((t.open[s] + f - root) % 12) + 12) % 12;
                if (!(tones >> tone & 1)) continue;
                const int v = ((have >> tone & 1) ? 0 : tone == 7 ? 6 : 9) - (f - at);
                if (v > score) { score = v; pickF = f; }
            }
            r.f[s] = pickF;
            if (pickF >= 0) have |= (uint16_t)(1u << ((((t.open[s] + pickF - root) % 12) + 12) % 12));
        }
        return r;
    }
};

// ---- patterns ------------------------------------------------------------------------------------------------------------
enum Step { kRest, kDown, kUp, kChuck, kBass, kPinch, kStepKinds };
struct Strum { const char* name; const char* s; };                     // sixteen sixteenths; capitals are accents
constexpr int kStrums = 24;
inline const Strum& strumPattern(int i)
{
    static const Strum p[kStrums] = {
        { "Campfire", "D...D.u...u.D.u." },     { "Quarters", "D...d...D...d..." },     { "Eighths", "D.d.D.d.D.d.D.d." },
        { "Down Up", "D.u.D.u.D.u.D.u." },      { "Folk Sixteen", "D.duD.u.D.duD.u." }, { "Ballad", "D.......d.u.d.u." },
        { "Boom Chick", "B...D...B...D..." },   { "Boom Chicka", "B...D.u.B...D.u." },  { "Freight Train", "B.xuB.xuB.xuB.xu" },
        { "Backbeat", "d...X...d.u.X.u." },     { "Chop Pop", "D.duX.u..uduX.u." },     { "Funk", "D.xxu.xuxxD.xuxu" },
        { "Scratch", "DxxUxxUxDxxUxxUx" },      { "Disco", "x.U.x.U.x.U.x.U." },        { "Skank", "....X...D...X..." },
        { "Offbeat", "..U...U...U...U." },      { "Bossa", "B..P..B.P..P..B." },        { "Rumba", "D..u..D.xxD.u.X." },
        { "Three Two", "D..D..D...D.D..." },    { "Gallop", "D.ddD.ddD.ddD.dd" },       { "Chug", "DdddDdddDdddDddd" },
        { "Slow Burn", "D.....D...u...D." },    { "Stabs", "D......D..D....." },        { "Flurry", "DuduDuduXuduDudu" },
    };
    return p[i < 0 ? 0 : i >= kStrums ? kStrums - 1 : i];
}
inline int stepKind(char c)
{
    switch (c | 32) { case 'd': return kDown; case 'u': return kUp; case 'x': return kChuck; case 'b': return kBass; case 'p': return kPinch; default: return kRest; }
}
inline bool stepAccent(char c) { return c >= 'A' && c <= 'Z'; }

struct Picking { const char* name; const char* s; };                   // string numbers, 6 = low E; "." = nothing
constexpr int kPickings = 16;
inline const Picking& picking(int i)
{
    static const Picking p[kPickings] = {
        { "Travis", "61 . 4 2 5 . 4 1 6 . 4 2 5 1 4 ." },          { "Rise And Fall", "6 . 4 . 3 . 2 . 1 . 2 . 3 . 4 ." },
        { "Wave", "6 4 3 2 1 2 3 4 6 4 3 2 1 2 3 4" },            { "Ballad", "6 . 3 . 2 . 3 . 1 . 3 . 2 . 3 ." },
        { "Pinch Roll", "61 . 3 2 4 . 3 2 61 . 3 2 4 . 3 1" },    { "Roll", "3 2 1 3 2 1 3 2 1 3 2 1 3 1 2 1" },
        { "Thumb Chord", "6 . 321 . 4 . 321 . 6 . 321 . 4 . 321 ." }, { "Bossa", "6 . 321 . . 321 4 . . 321 . . 6 . 321 ." },
        { "Lullaby", "6 . . 3 . . 2 . . 1 . . 2 . 3 ." },          { "Music Box", "1 . 2 . 1 . 3 . 1 . 2 . 1 . 4 ." },
        { "Midnight", "6 . 4 . 2 . 1 . 3 . 2 . 1 . 2 ." },         { "Sparse", "6 . . . . . 2 . . . 1 . . . 3 ." },
        { "Stairs", "6 5 4 3 5 4 3 2 4 3 2 1 3 2 1 2" },          { "Harp", "6 5 4 3 2 1 2 3 4 5 4 3 2 1 2 3" },
        { "Tremolo", "6 1 1 1 5 1 1 1 4 1 1 1 5 1 1 1" },         { "Three Three 2", "6 . . 321 . . 32 . 5 . . 321 . . 21 ." },
    };
    return p[i < 0 ? 0 : i >= kPickings ? kPickings - 1 : i];
}
inline void pickingBits(int i, uint8_t out[16])                        // bit 0 = low E
{
    const char* s = picking(i).s;
    for (int k = 0; k < 16; ++k)
    {
        out[k] = 0;
        while (*s == ' ') ++s;
        for (; *s && *s != ' '; ++s) if (*s >= '1' && *s <= '6') out[k] |= (uint8_t)(1u << ('6' - *s));
    }
}

struct Song { const char* name; int chord[8][2]; int lane[8]; int len; };   // semitones above the key, chord type; the lane plays 1..8
constexpr int kSongs = 18;
inline const Song& song(int i)
{
    static const Song s[kSongs] = {
        { "I V vi IV", {{0,0},{7,0},{9,1},{5,0},{2,1},{4,1},{0,7},{7,6}}, {1,2,3,4,1,2,3,4}, 4 },
        { "vi IV I V", {{9,1},{5,0},{0,0},{7,0},{2,1},{4,1},{5,7},{7,6}}, {1,2,3,4,1,2,3,4}, 4 },
        { "I vi IV V", {{0,0},{9,1},{5,0},{7,0},{2,1},{4,1},{0,3},{7,2}}, {1,2,3,4,1,2,3,4}, 4 },
        { "I IV V IV", {{0,0},{5,0},{7,0},{2,1},{9,1},{4,1},{0,2},{10,0}}, {1,2,3,2,1,2,3,2}, 4 },
        { "Eight Bar Blues", {{0,2},{5,2},{7,2},{0,10},{5,10},{7,10},{2,2},{9,2}}, {1,3,2,2,1,3,1,3}, 8 },
        { "Canon", {{0,0},{7,0},{9,1},{4,1},{5,0},{0,0},{5,0},{7,0}}, {1,2,3,4,5,6,7,8}, 8 },
        { "ii V I", {{2,4},{7,2},{0,3},{9,4},{5,3},{4,4},{11,14},{7,10}}, {1,2,3,3,1,2,3,4}, 8 },
        { "Lo-Fi Loop", {{5,3},{4,4},{2,4},{0,3},{9,4},{7,10},{5,8},{0,7}}, {1,2,3,4,1,2,3,5}, 8 },
        { "Soul", {{0,3},{4,4},{5,3},{5,4},{2,4},{7,15},{9,4},{0,9}}, {1,2,3,4,1,2,5,6}, 8 },
        { "Rock", {{0,0},{10,0},{5,0},{7,0},{3,0},{8,0},{0,11},{5,11}}, {1,2,3,1,1,2,3,4}, 8 },
        { "Minor Loop", {{0,1},{8,0},{3,0},{10,0},{5,1},{7,1},{0,8},{7,0}}, {1,2,3,4,1,2,3,4}, 4 },
        { "Minor Blues", {{0,4},{5,4},{7,4},{8,3},{7,2},{3,3},{10,2},{0,8}}, {1,1,2,1,4,5,1,1}, 8 },
        { "Andalusia", {{0,1},{10,0},{8,0},{7,0},{5,1},{3,0},{7,2},{0,1}}, {1,2,3,4,1,2,3,4}, 4 },
        { "Sad Four", {{0,8},{8,3},{3,7},{10,6},{5,4},{7,4},{8,0},{10,0}}, {1,2,3,4,1,2,5,6}, 8 },
        { "Dorian", {{0,4},{5,2},{0,8},{5,10},{3,3},{10,0},{2,4},{7,4}}, {1,2,1,2,3,4,1,2}, 8 },
        { "Power", {{0,11},{3,11},{5,11},{8,11},{10,11},{7,11},{1,11},{6,11}}, {1,1,2,3,1,1,4,5}, 8 },
        { "Drift", {{0,3},{3,3},{8,3},{1,3},{5,7},{10,7},{0,5},{7,6}}, {1,2,3,4,1,2,3,4}, 4 },
        { "Suspended", {{0,5},{0,6},{5,5},{7,6},{9,8},{10,5},{2,15},{0,7}}, {1,2,3,4,1,2,5,6}, 8 },
    };
    return s[i < 0 ? 0 : i >= kSongs ? kSongs - 1 : i];
}

// ---- the player ------------------------------------------------------------------------------------------------------------
enum Play { kPlayStrum, kPlayPattern, kPlayPicking, kPlayNotes, kPlayLead, kPlays };
enum Keys { kKeysPads, kKeysScale, kKeysHeld, kKeyModes };
enum ByHand { kHandPads, kHandChord, kHandStrings, kHandNotes, kHandModes };   // the KEYS buttons; the first is the sixteen pads and the sequencers

struct Hands
{
    int play = 1, keys = 0, key = 0, scale = 0, tuning = 0, capo = 0, voicing = 0, position = 0;
    int by = kHandPads, set = 1;                                       // set: the chord every key plays, 0 = the scale's own, else its type + 1
    bool hold = false, twelve = false;
    int chordRoot[8] = {}, chordType[8] = {};
    int strumRate = 1, strumLen = 16, pickRate = 1, pickLen = 16;
    uint8_t steps[16] = {}, bits[16] = {};
    bool accent[16] = {};
    float swing = 0, speed = 0.4f, human = 0.2f, upstroke = 0.6f, velo = 0.7f, thumb = 0.5f, release = 0.3f;
    float pos = 0.2f, edge = 0.6f, scrape = 0.4f, vibrato = 0, vibRate = 5.2f, bendRange = 2, bar = 0;
    int song = 0, songBars = 1, songLen = 4, lane[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
};
struct Clock { bool playing = false, ppq = false; double bpm = 120, pos = 0; };

class Player
{
public:
    static constexpr int kTick = 16;
    float squeak = 0;                                                  // set when a hand slides on wound strings; the sound part takes it

    void prepare(float fs) { fs_ = fs; reset(); }
    void reset()
    {
        for (auto& p : pend_) p.left = -1;
        std::memset(held_, 0, sizeof held_); numHeld_ = 0;
        cur_ = -1; root_ = -1; gate_ = false; screen_ = 0; latched_ = false; running_ = false; heldWait_ = -1; swing_ = 0; phase_ = 0; stepNow = 0; songNow = 0;
        for (int i = 0; i < 6; ++i) { fr_.f[i] = look_.f[i] = -1; owner_[i] = -1; }
        keyed_ = -1; pedal_ = letGo_ = false;
        lastStep_ = lastSong_ = INT64_MIN; beat_ = 0; bend_ = wheel_ = 0; plateQuiet_ = 1 << 20; plate_ = -1; auto_ = false;
    }
    void set(const Hands& h)
    {
        const bool shape = h.tuning != h_.tuning || h.capo != h_.capo || h.voicing != h_.voicing || h.position != h_.position;
        const bool other = h.by != h_.by;
        h_ = h;
        if (h_.by != kHandPads)                                        // played by hand: no sequencer, no song
        {
            h_.song = 0;
            h_.play = h_.by == kHandNotes ? (h.play == kPlayLead ? kPlayLead : kPlayNotes) : kPlayStrum;
        }
        if (other) letGo_ = true;                                      // the keys mean something else now: nothing held stays held
        if (keyed_ >= 0 && shape) chord(cur_, root_, type_, keyed_);
        else if (cur_ >= 0 && cur_ < 8 && (h.chordRoot[cur_] != root_ || h.chordType[cur_] != type_)) chord(cur_, h.chordRoot[cur_], h.chordType[cur_]);
        else if (shape && root_ >= 0) chord(cur_, root_, type_);
    }
    void clock(const Clock& c) { c_ = c; blockPos_ = 0; }

    // ---- input -------------------------------------------------------------------------------------------------------------
    void noteOn(Strings& st, int note, int vel)
    {
        const float v = velocity(vel);
        if (letGo_) letGo(st);
        if (h_.play >= kPlayNotes) { single(st, note, v); return; }
        if (h_.by == kHandChord)
        {
            press(note); latched_ = false; vel_ = v;
            chord(8, note % 12, h_.set > 0 ? h_.set - 1 : inScale(note % 12), note);
            stroke(kDown, v);
            return;
        }
        if (h_.by == kHandStrings) { pickKey(note, v); return; }
        if (h_.keys == kKeysPads)
        {
            const int k = (((note - 36) % 16) + 16) % 16;
            if (k >= 8)                                                // the upper pads are single strokes and strings
            {
                if (root_ < 0) chord(0, h_.chordRoot[0], h_.chordType[0]);
                if (k < 12) { static const int s[4] = { kDown, kUp, kChuck, kBass }; stroke(s[k - 8], v); }
                else later(k - 10, v, 0, 0);
                return;
            }
            press(note);
            begin(k, h_.chordRoot[k], h_.chordType[k], v);
        }
        else if (h_.keys == kKeysScale)
        {
            press(note);
            begin(8, note % 12, inScale(note % 12), v);
        }
        else { press(note); heldWait_ = (int)(0.014f * fs_); heldVel_ = v; }
    }
    void noteOff(Strings& st, int note)
    {
        if (h_.play >= kPlayNotes || h_.by == kHandStrings)
        {
            for (int i = 0; i < 6; ++i) if (owner_[i] == note)
            {
                owner_[i] = -1;
                if (h_.play == kPlayLead)                              // pull off to a key still held
                {
                    int best = -1; uint32_t when = 0;
                    for (int k = 0; k < 128; ++k) if (held_[k] && k != note && order_[k] >= when) { best = k; when = order_[k]; }
                    if (best >= 0 && best - openNote(i) >= 0) { owner_[i] = best; st.fret(i, (float)best, 0.12f); release(note); return; }
                }
                if (!h_.hold && !pedal_) { st.damp(i, releaseTime()); if (h_.by != kHandPads) st.damp(i + 6, releaseTime()); for (auto& p : pend_) if (p.string == i) p.off = true; }
            }
            release(note);
            return;
        }
        if (!held_[note]) return;
        release(note);
        if (h_.keys == kKeysHeld && numHeld_ > 0) return;
    }
    void allOff(Strings& st)
    {
        std::memset(held_, 0, sizeof held_); numHeld_ = 0; latched_ = false; screen_ = 0;
        for (int i = 0; i < 12; ++i) st.damp(i, 0.08f);
        for (auto& p : pend_) p.left = -1;
        for (int& o : owner_) o = -1;
        running_ = false; gate_ = false; pedal_ = false;
    }
    void pedal(bool down)                                              // the sustain pedal, for keys played by hand
    {
        if (h_.by == kHandPads) { pedal_ = false; return; }
        if (pedal_ && !down) lift_ = true;
        pedal_ = down;
    }
    void tapChord(int k)                                               // a chord pad on the screen
    {
        if (h_.play == kPlayPattern || h_.play == kPlayPicking)
        {
            if (screen_ == k + 1) { screen_ = 0; return; }             // touch it again to stop
            screen_ = k + 1;
        }
        begin(k, h_.chordRoot[k], h_.chordType[k], 0.8f);
    }
    void stop() { screen_ = 0; latched_ = false; }
    void bend(float b) { bend_ = b; }
    void wheel(float w) { wheel_ = w; }
    // a finger on the drawn strings: y 0 = below the low string .. 1 = above the high one, x 0 = over the neck .. 1 = at the bridge
    void finger(float y, float x, bool silent)
    {
        const int cell = std::min(5, std::max(0, (int)(y * 6)));
        const float pos = mix(0.46f, 0.045f, x);
        if (silent || plate_ < 0) { if (!silent && plate_ < 0) touch(cell, 0.75f, pos); plate_ = cell; plateY_ = y; plateQuiet_ = silent ? 1 << 20 : 0; return; }
        const bool fresh = std::fabs(y - plateY_) > 0.5f || (plateQuiet_ > (int)(0.08f * fs_) && std::abs(cell - plate_) >= 3)
            || (plateQuiet_ > (int)(0.15f * fs_) && std::abs(cell - plate_) == 2);   // lifted and put down two strings on: a new touch, not a stroke
        const float v = clampf(0.5f + 5.0f * std::fabs(y - plateY_), 0.4f, 1.0f);
        if (fresh || (cell == plate_ && plateQuiet_ > (int)(0.25f * fs_))) touch(cell, 0.75f, pos);
        else for (int c = plate_; c != cell;) { c += cell > plate_ ? 1 : -1; touch(c, v, pos, std::abs(c - plate_) * 0.004f); }
        plate_ = cell; plateY_ = y; plateQuiet_ = 0;
    }

    // ---- every kTick samples ---------------------------------------------------------------------------------------------------
    void tick(Strings& st)
    {
        if (plateQuiet_ < (1 << 20)) plateQuiet_ += kTick;
        if (heldWait_ > 0 && (heldWait_ -= kTick) <= 0) { heldWait_ = -1; recognise(); }
        if (letGo_) letGo(st);
        if (lift_)                                                     // the pedal is up: what no key holds stops
        {
            lift_ = false;
            if (!h_.hold) { latched_ = false; if (h_.play >= kPlayNotes || h_.by == kHandStrings) for (int i = 0; i < 6; ++i) if (owner_[i] < 0) { st.damp(i, releaseTime()); st.damp(i + 6, releaseTime()); } }
        }
        const bool was = gate_;
        auto_ = h_.song == 2 && c_.playing && h_.play < kPlayNotes;
        const bool keys = numHeld_ > 0 || latched_ || screen_ > 0;
        gate_ = (keys && h_.play < kPlayNotes && h_.by != kHandStrings) || auto_;
        if (was && !gate_)
        {
            running_ = false; stepNow = 0; songNow = 0;
            for (int i = 0; i < 12; ++i) st.damp(i, releaseTime());
            for (auto& p : pend_) { if (h_.by == kHandPads) p.left = -1; else p.off = true; }
        }
        const double bpm = c_.bpm;
        const bool lock = c_.playing && c_.ppq;
        if (gate_)
        {
            if (lock) { beat_ = c_.pos + blockPos_ * bpm / (60.0 * fs_); if (!running_ || !locked_) begun(true); }
            else if (!running_ || locked_) { beat_ = 0; begun(false); }
            advance(st);
            if (!lock) beat_ += kTick * bpm / (60.0 * fs_);
        }
        blockPos_ += kTick;
        // the plucks that are due
        for (auto& p : pend_)
            if (p.left >= 0 && (p.left -= kTick) < 0) sound(st, p);
        // vibrato
        phase_ += h_.vibRate * kTick / fs_; if (phase_ >= 1) phase_ -= 1;
        const float t = phase_ < 0.5f ? 4 * phase_ - 1 : 3 - 4 * phase_;
        bendNow = bend_ * h_.bendRange + h_.bar + t * (1.5f - 0.5f * t * t) * 0.6f * std::min(1.0f, h_.vibrato + wheel_);
    }
    float bendNow = 0;
    int stepNow = 0, songNow = 0;                                      // for the picture: 1.., 0 = not running
    int chordNow() const { return gate_ || root_ >= 0 ? cur_ : -1; }
    int rootNow() const { return root_; }
    int typeNow() const { return type_; }
    const Frets& frets() const { return look_; }                       // where the fingers are, for the picture
    bool playing() const { return gate_; }
    bool sounded() const { return numHeld_ > 0; }
    int openNote(int s) const { return tuning(h_.tuning).open[s] + h_.capo; }

private:
    struct Pend { int left = -1; int string = 0; float vel = 0, pos = 0, mute = 0; int fret = -1; bool off = false; };   // fret: -1 = where the chord has it; off: the key is up already

    float velocity(int v) const { return clampf(mix(0.8f, v / 127.0f, h_.velo), 0.05f, 1.0f); }
    float releaseTime() const { return 0.05f * std::pow(160.0f, h_.release); }
    void press(int note)
    {
        if (!held_[note]) { held_[note] = true; ++numHeld_; }
        order_[note] = ++stamp_;
        screen_ = 0;
    }
    void release(int note) { if (held_[note]) { held_[note] = false; if (--numHeld_ == 0 && (h_.hold || pedal_) && h_.play < kPlayNotes) latched_ = true; } }
    void letGo(Strings& st)                                            // the KEYS buttons were touched
    {
        letGo_ = false;
        std::memset(held_, 0, sizeof held_); numHeld_ = 0; latched_ = pedal_ = lift_ = gate_ = running_ = false; screen_ = 0; heldWait_ = -1; stepNow = songNow = 0;
        if (keyed_ >= 0) { keyed_ = root_ = cur_ = -1; }                // that chord belonged to a key
        for (auto& p : pend_) p.left = -1;
        for (int i = 0; i < 6; ++i) { owner_[i] = -1; st.damp(i, 0.12f); st.damp(i + 6, 0.12f); }
    }
    // STRINGS: below C3 the left hand (C to G the eight chords, then bass strings and strokes); from C3 up the six strings of
    // that chord on C D E F G A, two neighbours on a black key, strokes on Bb and B, and each octave further up the neck
    void pickKey(int note, float v)
    {
        press(note); vel_ = v;
        const int k = note % 12;
        if (note < 48 && k < 8) chord(k, h_.chordRoot[k], h_.chordType[k]);
        else if (root_ < 0 || keyed_ >= 0) chord(0, h_.chordRoot[0], h_.chordType[0]);
        const Frets at = Fretting::everyString(fr_, root_ - h_.capo + 12, type_, h_.tuning, note < 48 ? 0 : std::min(3, (note - 48) / 12));
        auto one = [&](int s, float after = 0) { owner_[s] = note; later(s, v, after, 0); };
        over_ = &at;
        if (note < 48 && k < 10)                                       // the thumb: the chord's lowest string, or the one above it
        {
            int low = 0; while (low < 4 && fr_.f[low] < 0) ++low;
            one(low + (k == 9 ? 1 : 0));
        }
        else if (k >= 10)
        {
            const Frets was = fr_;
            if (note >= 60) fr_ = at;                                  // further up the neck all six are fretted
            for (int i = 0; i < 6; ++i) if (fr_.f[i] >= 0) owner_[i] = note;
            stroke(k == 10 ? kUp : kDown, v);
            fr_ = was;
        }
        else
        {
            static const int first[10] = { 0, 0, 1, 1, 2, 3, 3, 4, 4, 5 };
            one(first[k]);
            if (k == 1 || k == 3 || k == 6 || k == 8) one(first[k] + 1, 0.002f);
        }
        over_ = nullptr;
    }
    int inScale(int pc) const
    {
        static const int types[4][12] = {                              // the chord a scale puts on each step; steps outside it are major
            { 0,0,1,0,1,0,0,0,0,1,0,12 }, { 1,0,12,0,0,1,0,1,0,0,0,0 }, { 1,0,1,0,0,0,0,1,0,12,0,0 }, { 0,0,1,0,12,0,0,1,0,1,0,0 } };
        return types[std::min(3, std::max(0, h_.scale))][(((pc - h_.key) % 12) + 12) % 12];
    }
    void begin(int slot, int root, int type, float v)
    {
        if (h_.hold && latched_ && slot == cur_ && slot < 8 && numHeld_ == 1 && (h_.play == kPlayPattern || h_.play == kPlayPicking)) { latched_ = false; dropped_ = true; return; }
        dropped_ = false; latched_ = false;
        const bool was = gate_ || running_;
        chord(slot, root, type);
        vel_ = v;
        if (h_.play != kPlayPattern && h_.play != kPlayPicking) stroke(kDown, v);
        else if (was && c_.playing) late_ = true;                      // a chord a touch behind the beat still catches it
    }
    void chord(int slot, int root, int type, int key = -1)             // key: the note a chord key was pressed on, its lowest
    {
        const Frets old = fr_;
        root_ = ((root % 12) + 12) % 12; type_ = type; cur_ = slot; keyed_ = key;
        fr_ = key >= 0 ? Fretting::rooted(key - h_.capo, type, h_.tuning, h_.voicing) : Fretting::find(root_ - h_.capo + 12, type, h_.tuning, h_.voicing, h_.position);
        look_ = fr_;
        float slide = 0;
        for (int i = 0; i < 4; ++i) if (old.f[i] > 0 && fr_.f[i] > 0 && old.f[i] != fr_.f[i]) slide += 0.06f * std::min(6, std::abs(old.f[i] - fr_.f[i]));
        squeak = std::min(1.0f, slide);
        for (int i = 0; i < 6; ++i) moved_[i] = old.f[i] != fr_.f[i];
        anyMoved_ = true;
        bassTurn_ = 0;
    }
    void recognise()                                                   // the notes held down, read as a chord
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

    void begun(bool locked)
    {
        running_ = true; locked_ = locked; lastStep_ = INT64_MIN; lastSong_ = INT64_MIN; bassTurn_ = 0; late_ = locked;
        songBase_ = locked ? (auto_ ? 0.0 : std::floor(beat_ / 4 + 1e-6) * 4) : 0.0;
    }
    void advance(Strings& st)
    {
        if (h_.song > 0)
        {
            static const double beats[4] = { 2, 4, 8, 16 };
            const int64_t at = (int64_t)std::floor((beat_ - songBase_) / beats[std::min(3, std::max(0, h_.songBars))] + 1e-6);
            if (at != lastSong_)
            {
                lastSong_ = at;
                const int len = std::min(8, std::max(1, h_.songLen));
                const int k = (int)(((at % len) + len) % len), slot = std::min(7, std::max(0, h_.lane[k] - 1));
                songNow = k + 1;
                chord(slot, h_.chordRoot[slot], h_.chordType[slot]);
                if (h_.play == kPlayStrum) stroke(kDown, 0.8f);
            }
        }
        else songNow = 0;
        if (h_.play != kPlayPattern && h_.play != kPlayPicking) { stepNow = 0; return; }
        const bool pickMode = h_.play == kPlayPicking;
        static const int per[4] = { 2, 4, 3, 6 };
        const int r = per[std::min(3, std::max(0, pickMode ? h_.pickRate : h_.strumRate))], len = std::max(1, pickMode ? h_.pickLen : h_.strumLen);
        const double x = beat_ * r + 1e-6;
        int64_t s = (int64_t)std::floor(x);
        if ((s & 1) && r != 3 && r != 6 && x - (double)s < 0.42 * h_.swing) --s;
        if (s == lastStep_) return;
        const bool first = lastStep_ == INT64_MIN;
        lastStep_ = s;
        const int k = (int)(((s % len) + len) % len);
        stepNow = k + 1;
        if (first && locked_ && x - (double)s > 0.5) return;           // too late for this one
        if (pickMode)
        {
            uint8_t b = h_.bits[k];
            for (int i = 0; i < 6; ++i)
                if (b >> i & 1)
                {
                    int q = i;
                    while (q < 5 && fr_.f[q] < 0) ++q;                 // a string this chord leaves out: the next one up
                    const float v = (vel_ > 0 ? vel_ : 0.8f) * (i < 3 ? 0.55f + 0.6f * h_.thumb : 1.1f - 0.45f * h_.thumb) * (k % 4 == 0 ? 1.0f : 0.86f);
                    later(q, clampf(v, 0.05f, 1), jitter(), 0);
                }
        }
        else if (h_.steps[k] != kRest) stroke(h_.steps[k], (vel_ > 0 ? vel_ : 0.8f) * (h_.accent[k] ? 1.0f : 0.72f));
        (void)st;
    }
    float jitter() { return h_.human * 0.012f * rng_.uni(); }

    void stroke(int kind, float v)
    {
        for (auto& p : pend_) p.left = -1;                             // a new stroke takes over from one still on its way
        const float total = 0.004f * std::pow(38.0f, h_.speed), wob = h_.human;
        const float start = jitter();
        int s[6], n = 0;
        if (kind == kBass || kind == kPinch)
        {
            for (int i = 0; i < 6; ++i) if (fr_.f[i] >= 0) s[n++] = i;
            if (!n) return;
            if (kind == kBass)                                         // root, then the next string up, as a thumb alternates
            {
                const int i = s[std::min(n - 1, bassTurn_ & 1)];
                ++bassTurn_;
                later(i, v, start, 0);
            }
            else for (int k = std::max(0, n - 3); k < n; ++k) later(s[k], v * 0.85f, start + 0.0015f * k, 0);
            return;
        }
        if (kind == kDown) for (int i = 0; i < 6; ++i) { if (fr_.f[i] >= 0) s[n++] = i; }
        else if (kind == kUp)
        {
            const int most = 3 + (int)(2 * h_.upstroke + wob * rng_.bi() + 0.5f);
            for (int i = 5; i >= 0 && n < most; --i) if (fr_.f[i] >= 0) s[n++] = i;
            v *= 0.55f + 0.5f * h_.upstroke;
        }
        else for (int i = 0; i < 6; ++i) s[n++] = (v > 0.5f) == ((bassTurn_ & 1) == 0) ? i : i;   // a chuck hits all six, dead
        const float span = kind == kChuck ? total * 0.45f : kind == kUp ? total * 0.8f : total;
        for (int k = 0; k < n; ++k)
        {
            const float u = n > 1 ? (float)k / 5 : 0, at = span * u * (1.25f - 0.25f * u);     // the hand speeds up
            const float lean = kind == kUp ? 1 - 0.05f * k : 0.90f + 0.02f * k;
            later(s[k], clampf(v * lean * (1 + 0.22f * wob * rng_.bi()), 0.04f, 1), start + at * (1 + 0.25f * wob * rng_.bi()), kind == kChuck ? 1.0f : 0);
        }
    }
    void touch(int string, float v, float pos, float after = 0)
    {
        if (root_ < 0) chord(0, h_.chordRoot[0], h_.chordType[0]);
        if (fr_.f[string] < 0) { later(string, v * 0.7f, after, 1, pos); return; }
        later(string, v, after, 0, pos);
    }
    void later(int string, float v, float seconds, float mute, float pos = -1)
    {
        Pend* q = nullptr;
        for (auto& p : pend_) if (p.left >= 0 && p.string == string && !q) q = &p;
        for (auto& p : pend_) if (p.left < 0 && !q) q = &p;
        if (!q) return;
        q->left = (int)(seconds * fs_); q->string = string; q->vel = v; q->mute = mute; q->pos = pos;
        q->off = false; q->fret = over_ ? over_->f[string] : -1;
    }
    void sound(Strings& st, const Pend& p)
    {
        if (anyMoved_)                                                 // the hand has moved: whatever it let go of stops
        {
            for (int i = 0; i < 6; ++i) if (moved_[i]) { st.damp(i, 0.10f); st.damp(i + 6, 0.10f); }
            anyMoved_ = false;
        }
        const int f = p.fret >= 0 ? p.fret : fr_.f[p.string];
        if (p.fret >= 0) look_.f[p.string] = p.fret;
        const float note = (float)(openNote(p.string) + (f > 0 ? f : 0));
        hit(st, p.string, note, p.vel, p.pos, p.mute);
        if (p.off) { st.damp(p.string, releaseTime()); st.damp(p.string + 6, releaseTime()); }      // a key shorter than its stroke
    }
    void hit(Strings& st, int i, float note, float v, float pos, float mute)
    {
        const float x = (pos > 0 ? pos : h_.pos) * (1 + 0.12f * h_.human * rng_.bi());
        st.pluck(i, note, v, x, h_.edge, h_.scrape, mute);
        if (h_.twelve)                                                 // the twin: an octave up on the four low courses, unison on top
            st.pluck(i + 6, note + (i < 4 ? 12.0f : 0.0f) + 0.035f * (1 + (i & 1)), v * 0.75f, x * 0.92f, h_.edge, h_.scrape, mute);
    }
    // Notes and Lead: the keys as they are, each note on a string that can play it
    void single(Strings& st, int note, float v)
    {
        press(note);
        if (h_.play == kPlayLead)
        {
            for (int i = 0; i < 6; ++i)
                if (owner_[i] >= 0 && std::abs(owner_[i] - note) <= 7 && note >= openNote(i) && (h_.by == kHandPads || st.level(i) > 0.02f))   // hammer on, on the same string while it rings
                { owner_[i] = note; st.fret(i, (float)note, 0.18f + 0.25f * v); return; }
        }
        int best = -1; float score = -1e9f;
        for (int i = 0; i < 6; ++i)
        {
            const int f = note - openNote(i);
            float s = f < 0 ? -200.0f + f : f > 24 ? -100.0f - f : -0.6f * f + (f == 0 ? 1.0f : 0);
            if (owner_[i] == note) s += 400; else if (owner_[i] >= 0) s -= 40; else if (st.level(i) > 0.02f) s -= 6;
            if (s > score) { score = s; best = i; }
        }
        for (int i = 0; i < 6; ++i) if (h_.play == kPlayLead && i != best && owner_[i] >= 0) { owner_[i] = -1; st.damp(i, 0.08f); }
        owner_[best] = note;
        for (int i = 0; i < 6; ++i) fr_.f[i] = owner_[i] >= 0 ? std::max(0, owner_[i] - openNote(i)) : -1;
        look_ = fr_;
        hit(st, best, (float)note, v, -1, 0);
    }

    float fs_ = 44100;
    Hands h_;
    Clock c_;
    Rng rng_;
    Pend pend_[24];
    bool held_[128] = {};
    uint32_t order_[128] = {}, stamp_ = 0;
    int numHeld_ = 0, screen_ = 0, heldWait_ = -1, owner_[6] = { -1, -1, -1, -1, -1, -1 };
    float heldVel_ = 0.8f, vel_ = 0.8f, bend_ = 0, wheel_ = 0, phase_ = 0, swing_ = 0;
    bool latched_ = false, gate_ = false, running_ = false, locked_ = false, late_ = false, auto_ = false, dropped_ = false;
    int cur_ = -1, root_ = -1, type_ = 0, bassTurn_ = 0;
    Frets fr_, look_;                                                  // the chord, and what the picture shows
    const Frets* over_ = nullptr;                                      // while a STRINGS key is worked out: where it plays
    int keyed_ = -1;
    bool pedal_ = false, lift_ = false, letGo_ = false;
    bool moved_[6] = {}, anyMoved_ = false;
    int64_t lastStep_ = INT64_MIN, lastSong_ = INT64_MIN;
    double beat_ = 0, blockPos_ = 0, songBase_ = 0;
    int plate_ = -1, plateQuiet_ = 1 << 20;
    float plateY_ = 0;
};

}  // namespace gz
