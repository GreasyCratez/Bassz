"""bz_bass_panel.py - the pages Bassz and Uprightz share: playing, sequencing, walking, strings, hands.

panel.py of each plugin calls play(), sequencers(), walk(), strings(), hands(), its own sound page(s) and shown(), in that
order. Lists of names follow src/bz_player.h and bz_strings.h (tests/bass_test.cpp compares them).
"""
from gz_contract import add, choice, col, page, ref, toggle, whole

NOTES = ["C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"]
TYPES = ["Maj", "min", "7", "Maj7", "m7", "sus2", "sus4", "add9", "m add9", "6", "9", "5", "dim", "aug", "m7b5", "7sus4"]
SONGS = ["I V vi IV", "vi IV I V", "I vi IV V", "I IV V IV", "Eight Bar Blues", "Canon", "ii V I", "Lo-Fi Loop", "Soul", "Rock", "Minor Loop",
         "Minor Blues", "Andalusia", "Sad Four", "Dorian", "Power", "Drift", "Suspended", "12 Bar Blues", "Jazz Blues", "Minor Blues 12",
         "Rhythm Tune", "Two Modes", "Falling Fifths", "Turnaround", "Tritone Turn", "Bossa Eight", "Major Thirds", "Slow Minor",
         "Round Block", "Montuno", "Gospel Walk"]
STRINGS = ["Roundwound", "Flatwound", "Halfwound", "Tapewound", "Steel Rope", "Gut", "Nylon Core", "Weedwhacker", "Piano Wire", "Rubber"]
TUNINGS = ["Standard", "Drop D", "Half Down", "Low B", "Drop C", "Solo", "Tenor", "Fifths", "Piccolo", "Open D"]
PLAYS = ["Notes", "Groove", "Walk"]
KEYS = ["Pads", "Scale", "Held"]
SCALES = ["Major", "Minor", "Dorian", "Mixolydian"]
RATES = ["1/8", "1/16", "1/8 T", "1/16 T"]
ROWS = ["Octave", "7th", "5th", "3rd", "Root", "Low 5th", "Lead In", "Ghost", "Stop", "Hold"]
TOUCHES = ["Plain", "Accent", "Slide", "Hammer", "Pop", "Harmonic"]
SONGMODE = ["Off", "On Held", "Auto"]
BARS = ["1/2 Bar", "1 Bar", "2 Bars", "4 Bars"]
FINGERING = ["Double Stops", "One Note", "Hammer On", "Slide"]
STYLES = ["Two Feel", "Walking", "Bebop", "Modal", "Ballad", "Tumbao", "Bossa", "Broken"]
ROW_OF = {"8": 0, "7": 1, "5": 2, "3": 3, "r": 4, "l": 5, "a": 6, "x": 7, "-": 8, ".": 9}
TOUCH_OF = {".": 0, "A": 1, "s": 2, "h": 3, "p": 4, "o": 5}


def grooves_header(root, grooves):
    """src/bz_grooves.h from [(name, notes, touches[, length[, rate]])]."""
    out = ["// Written by tools/panel.py: do not edit. r root, 3 5 7 8 the chord's tones, l the fifth below, a leads to the next root,",
           "// x a dead note, - stops, . lets ring; A accent, s slide, h hammer, p pop, o harmonic.", "#pragma once", '#include "bz_player.h"',
           "static const gz::Groove kGrooves[] = {"]
    for g in grooves:
        name, n, t = g[:3]
        length, rate = (list(g[3:]) + [16, 1][len(g) - 3:])[:2]
        assert len(n) <= 16 and len(t) <= 16 and set(n) <= set(ROW_OF) and set(t) <= set(TOUCH_OF), name
        out.append('    { "%s", "%s", "%s", %d, %d },' % (name, n, t, length, rate))
    out += ["};", "constexpr int kGrooveCount = (int)(sizeof kGrooves / sizeof kGrooves[0]);"]
    (root / "src/bz_grooves.h").write_text("\n".join(out) + "\n", encoding="utf-8", newline="\n")


def play(sound, more, grooves, groove, hands_, hand, start=1, volume=-6.0):
    """PLAY has the chords and the strings and no knob; its knobs are on KNOBS (the same function key again). more: two more columns for it."""
    global _first
    _first = list(grooves[groove]) + [16, 1][len(grooves[groove]) - 3:]
    page("PLAY")
    page("KNOBS")
    add("volume", "Volume", volume, -40.0, 6.0, "dB", dec=1, hidden=True)      # parameter 0: nudged by the MPC on every load
    col("HANDS")
    choice("play", "Play", PLAYS, start)
    choice("groove", "Groove", [g[0] for g in grooves], groove)
    choice("hand", "Right Hand", hands_, hand)
    choice("song", "Song", SONGMODE, 0)
    col("SOUND")
    for id in sound:
        ref(id)
    for caption, ids in more:
        col(caption)
        for id in ids:
            ref(id)
    for k in range(1, 9):
        toggle("p%d" % k, "Chord Pad %d" % k)
    add("plate", "Strings Across", 0.5, 0, 1, "", dec=3, hidden=True)          # the finger on the drawn bass
    add("platex", "Strings Along", 0.8, 0, 1, "", dec=3, hidden=True)


def sequencers(chords, changes=0, lay=0, swing=0, bars=1, songlen=4, lane=(1, 2, 3, 4)):
    page("GROOVE")
    col("GROOVE")
    ref("groove")
    choice("grate", "Groove Rate", RATES, _first[4])
    whole("glen", "Groove Steps", _first[3], 1, 16)
    add("swing", "Swing", swing)
    page("TOUCH")
    col("TOUCH")
    add("accents", "Accents", 60)
    add("ghosts", "Ghost Level", 60)
    add("human", "Human", 25)
    add("lay", "Lay Back", lay, -40, 40, "ms")
    page("SONG")
    col("SONG")
    choice("prog", "Changes", SONGS, changes)
    ref("song")
    choice("bars", "Chord Length", BARS, bars)
    whole("songlen", "Song Steps", songlen, 1, 16)
    n, t = _first[1].ljust(16, "."), _first[2].ljust(16, ".")
    for k in range(1, 17):
        choice("n%02d" % k, "Note %d" % k, ROWS, ROW_OF[n[k - 1]], hidden=True)
    for k in range(1, 17):
        choice("t%02d" % k, "Touch %d" % k, TOUCHES, TOUCH_OF[t[k - 1]], hidden=True)
    for k in range(1, 17):
        choice("l%02d" % k, "Song Step %d" % k, ["Chord %d" % c for c in range(1, 9)], lane[(k - 1) % len(lane)] - 1, hidden=True)
    page("CHORDS")
    for a in (1, 3, 5, 7):
        col("CHORDS %d + %d" % (a, a + 1))
        for k in (a, a + 1):
            choice("c%dr" % k, "Chord %d" % k, NOTES, chords[k - 1][0])
            choice("c%dt" % k, "Chord %d Type" % k, TYPES, chords[k - 1][1])


def walk(style=1, chroma=40):
    page("WALK")
    col("THE LINE")
    choice("wstyle", "Walk Style", STYLES, style)
    whole("wtake", "Take", 1, 1, 32)
    choice("wvary", "Vary", ["Same Take", "Each Time"], 0)
    add("wskips", "Skips", 30)
    col("ITS NOTES")
    add("wchroma", "Chromatic", chroma)
    add("wleaps", "Leaps", 25)
    add("wplace", "Walk Place", 20)
    whole("wrange", "Walk Range", 17, 12, 31, "st")
    col("ITS FEEL")
    ref("swing")
    ref("lay")
    add("wrakes", "Rakes", 15)
    add("wdyn", "Dynamics", 40)


def strings(set_, fretless, place=50, soft=50, action=50, growl=50, age=30, drone="Drone"):
    page("STRINGS")
    col("STRINGS")
    choice("strings", "Strings", STRINGS, set_)
    choice("fretless", "Neck", ["Frets", "Fretless"], fretless)
    add("sustain", "Sustain", 50)
    add("age", "String Age", age)
    col("PLUCK")
    add("pluckpos", "Pluck Place", place)
    add("soft", "Fingertip", soft)
    add("scrape", "Finger Noise", 35)
    add("velo", "Velocity", 70)
    col("CONTACT")
    add("palm", "Palm Mute", 0)
    add("action", "String Height", action)
    add("growl", "Growl", growl)
    add("couple", "Sympathy", 30)
    col("WILD")
    add("stiff", "Metal", 0)
    add("drone", drone, 0)
    add("bar", "Dive", 0, -24, 12, "st", dec=1)
    add("tune", "Fine Tune", 0, -100, 100, "ct")


def hands(move, octave=-1, fingering=2, key=7, scale=0):
    """move: the four things of the third column (a function that adds them)."""
    page("HAND")
    col("KEYS")
    choice("keys", "Keys", KEYS, 0)
    choice("key", "Key", NOTES, key)
    choice("scale", "Scale", SCALES, scale)
    choice("hold", "Hold", ["Off", "On"], 0)
    col("FINGERING")
    choice("fingering", "Fingering", FINGERING, fingering)
    whole("position", "Position", 0, 0, 12)
    choice("tuning", "Tuning", TUNINGS, 0)
    whole("octave", "Octave", octave, -3, 2)
    move()
    col("BEND")
    whole("bend", "Bend Range", 2, 1, 24, "st")
    add("vib", "Vibrato", 0)
    add("vrate", "Vibrato Rate", 5.0, 0.5, 12, "Hz", "log", dec=1)
    ref("volume")


def groove_switch():
    """Do the keys start the groove at all? A button in the header, on no knob. Call it last: it stands behind the pictures (bz_bass.h)."""
    toggle("grooveon", "Groove On", 1)


VIB, DOT = 12, 22          # frames of a drawn string's swing; a finger's places: none, open, frets 1 to 20


def shown():
    """The pictures the engine drives. Returns the first index."""
    from gz_contract import params
    first = len(params)
    for k in range(4, 0, -1):
        whole("v%d" % k, "Swing Of %d" % k, 0, 0, VIB - 1, hidden=True)
    for k in range(4, 0, -1):
        whole("d%d" % k, "Finger On %d" % k, 0, 0, DOT - 1, hidden=True)
    whole("stepnow", "Step Now", 0, 0, 16, hidden=True)
    whole("songnow", "Song Now", 0, 0, 16, hidden=True)
    return first


def keyboard(first="Pads"):
    """The KEYS buttons in the header of PLAY, on no knob: what a key is, and the chord on every key. Call it last: it stands behind the pictures."""
    choice("keymode", "Keyboard", [first, "Chord", "Strings", "Notes"], 0, hidden=True)
    choice("keychord", "Key Chord", ["In Key"] + TYPES, 1, hidden=True)
