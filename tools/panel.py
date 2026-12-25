"""Bassz: the ordered parameter list (ids and order are permanent once released) and the pages it sits on.

    python tools/panel.py        writes src/gp_params.h, src/bz_grooves.h and refreshes plugin.json
"""
import os
import pathlib
import sys

root = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "tools"))
import gz_contract as C  # noqa: E402
import bz_bass_panel as BP  # noqa: E402
from gz_contract import add, choice, col, page, params, pages, whole  # noqa: E402,F401

NAME, VERSION, UID = "Bassz", "0.2.1", "Bssz"
DESCRIPTION = (
    "Electric bass with the amplifier attached. Physically modelled strings (no samples) that really hit their frets, so a hard "
    "pluck clanks, a slap cracks and a fretless neck sings; fingers, pick, slap and pop, thumb or tapping; a groove sequencer that "
    "follows your chords, a bass player that walks by itself, a neck you can play and slide on by touch, eight pickups you can "
    "slide along the body, ten amps and twenty cabinets, from an eight-by-ten fridge to the club next door."
)
PICKUPS = ["Split Coil", "Twin Single", "Big Hum", "Mudbucker", "Toaster", "Soap Bar", "Lipstick", "Piezo"]
AMPS = ["Flip Top", "Big Iron 300", "Tweed Bass", "Silver 400", "Brit Bass", "Studio Clean", "Growl Box", "Porch Amp", "Dying Battery", "Woolly Fuzz"]
CABS = ["8x10 Fridge", "1x15 Flip Top", "4x10 Horn", "2x15 Yard Box", "1x18 Folded", "2x12 Brit", "4x10 Tweed", "1x12 Studio", "1x10 Practice",
        "Direct Box", "Car Trunk", "Club Next Door", "Shipping Tube", "Oil Drum", "Gramophone", "Pocket Radio", "Fish Tank", "Rotor", "Torn Cone", "Toy Robot"]
HANDS = ["Fingers", "Pick", "Slap + Pop", "Thumb", "Tapping"]
GROOVES = [  # name, notes, touches (see bz_bass_panel.py), steps, rate
    ("Pocket", "r..r..5.r.x.8.7.", "A.......A...A.h."), ("Eighths", "r.r.r.r.r.r.r.r.", "A.......A......."), ("Soul Stroll", "r..rx5.8r.x35.a.", "A......A....h..."),
    ("Octave Disco", "r.8.r.8.r.8.r.8.", "A...A...A...A..."), ("Funk One", "r-xr-x8-xr-57-8-", "A.....A.......h."), ("Slap And Pop", "r.x8.xr.x8r.x87.", "A..p....Ap...p.."),
    ("Thumb Sixteens", "rxr8xr8xrxr8x787", "A..p..p.A..p.p.p"), ("Reggae Drop", "-...r.r-..3.5.-.", "....A.....A....."), ("Dub Weight", "r..-....r.r-5..-", "A.......A...A..."),
    ("Long Root", "r...............", "A..............."), ("Rock Drive", "r.rrr.r.r.rrr.r5", "A...A...A...A..."), ("Gallop", "r.rrr.rrr.rrr.rr", "A...A...A...A..."),
    ("Half Time", "r.....x.5...r.a.", "A.......A...A.s."), ("Trap Slide", "r.......-.r...8.", "A.........A...s."), ("Boom Bap", "r..r.-...xr.5.-.", "A..A......A....."),
    ("Neo Soul", "r.....x87.5..x3a", "A......Ah.s....h"), ("Afro Skip", "r..5..8.r..5.7..", "A.....A.A......."), ("Tumbao", "...5..8....5..8.", "...A..A....A..A."),
    ("House Offbeat", "..r...r...r...r.", "..A...A...A...A."), ("Boogie", "r.3.5.7.8.7.5.3.", "A.......A......."), ("Country Two", "r.......l.....a.", "A.......A......."),
    ("Sixteenth Push", "rrrrrrrrrrrrrrrr", "A...A...A...A..."), ("Broken Beat", "r..x.r..5.x8..r.", "A....A.....A..s."), ("Harmonic Bells", "r...8...5...8.3.", "A...o...o...o.o."),
]

BP.play(["amp", "gain", "tone", "balance"], [("PLUCK", ["pluckpos", "soft", "palm", "growl"]), ("RIG", ["pickup", "cab", "thump", "volume"])], GROOVES, 0, HANDS, 0)
BP.sequencers([(7, 0), (2, 0), (4, 1), (0, 0), (9, 1), (11, 1), (7, 7), (2, 6)])
BP.walk(1, 35)
BP.strings(0, 0, place=52, soft=45, action=50, growl=45, drone="Feedback")


def _move():
    col("MOVE")
    add("glide", "Slide Time", 35)
    add("hammer", "Hammer Force", 50)
    add("release", "Release", 25)
    choice("pops", "Pop Strings", ["None", "G", "D + G", "A + D + G"], 2)


BP.hands(_move)
page("PICKUPS")
col("PICKUPS")
choice("pickup", "Pickup", PICKUPS, 0)
add("balance", "Balance", 0)
add("tone", "Tone", 65)
add("level", "Bass Level", 50)
col("PLACE")
add("neckat", "Neck Place", 50)
add("bridgeat", "Bridge Place", 50)
choice("phase", "Phase", ["In", "Out"], 0)
add("cable", "Cable", 30)
page("PREAMP")
col("PREAMP")
add("plow", "Pre Low", 0, -12, 12, "dB", dec=1)
add("phigh", "Pre High", 0, -12, 12, "dB", dec=1)
add("comp", "Compressor", 35)
add("attack", "Comp Attack", 45)
col("OUTPUT")
choice("ampon", "Amp Power", ["Off", "On"], 1)
add("clean", "Clean Blend", 20)
add("thump", "Thump", 50)
C.ref("volume")
page("AMP")
col("AMP")
choice("amp", "Amp", AMPS, 0)
add("gain", "Gain", 42)
add("master", "Master", 42)
add("sag", "Sag", 50)
col("TONE")
add("bass", "Bass", 50)
add("middle", "Middle", 55)
add("treble", "Treble", 50)
add("presence", "Presence", 45)
col("CABINET")
choice("cab", "Cabinet", CABS, 0)
add("mic", "Mic Place", 40)
add("air", "Air", 10)
add("wild", "Wild", 50)
SOUND = BP.shown()
whole("glow", "Glow", 0, 0, 7, hidden=True)
BP.groove_switch()
BP.keyboard()                                                         # stays last: see gz_guitar.h, bz_bass.h
ID = C.finish()
TABS = [("PLAY", 0, 0), ("KNOBS", 0, 1), ("GROOVE", 1, 0), ("TOUCH", 1, 1), ("SONG", 1, 2), ("CHORDS", 1, 3), ("WALK", 2, 0), ("STRINGS", 3, 0), ("HAND", 3, 1), ("PICKUPS", 4, 0), ("PREAMP", 4, 1), ("AMP", 5, 0)]
THEME = dict(                                                         # the seventies natural: blond ash, a black plate, maple and black blocks, chrome
    ground="picture", panel=(236, 206, 152), plate=((24, 23, 23), (238, 234, 222)), ink=(38, 22, 10), soft=(70, 44, 22), ink_light=(248, 240, 222), rule=(120, 82, 42), frame=(48, 28, 14),
    tab=(28, 26, 25), tabtext=(248, 240, 222), accent=(214, 74, 24), warm=(255, 214, 150), focus=(255, 122, 44),
    knob=(26, 25, 26), knob_cap=(206, 208, 212), cap_metal=1.0, cap_rough=0.34, knob_rough=0.34, collar=(226, 228, 232), pointer=(24, 22, 22), bezel=(214, 217, 222), bezel_metal=1.0, screw=(214, 217, 222), flutes=48,
    cheek=((166, 104, 48), (206, 144, 76), (232, 178, 108)), cheek_coat=0.30, piping=(20, 18, 18), panel_rough=0.40, panel_coat=0.16, exposure=0.80,
    key_a=(246, 240, 224), key_b=(214, 204, 184), key_pad=(246, 240, 224), key_on=(250, 118, 40), key_ink=(40, 28, 20), key_soft=(150, 134, 112), key_on_ink=(48, 14, 2),
    key_pad_on=(252, 138, 58), pad_ink=(36, 22, 12), finger=(250, 104, 30), touch=(255, 190, 110),
    strings=[(True, (206, 206, 208)), (True, (206, 206, 208)), (True, (208, 208, 210)), (True, (212, 212, 214))],
)
DEMO, BEHIND = (3, None, 5, None), 0.30                               # the note in the previews; how far behind its fret a finger stands
TILE_ACCENT = "#fffa7a2c"
SUBTITLE = {
    "PLAY": "touch the strings, slide along them, or tap a chord", "KNOBS": "how it plays, how it sounds", "GROOVE": "sixteen steps that follow your chords", "TOUCH": "accents, slides, hammers, pops",
    "SONG": "up to eight chords, in any order", "CHORDS": "the eight chords on the pads", "WALK": "a bass player who makes up the line",
    "STRINGS": "what the strings are, and what plucks them", "HAND": "keys, fingering, slides, bends", "PICKUPS": "eight basses; slide the pickups along the body",
    "PREAMP": "before the amp, and around it", "AMP": "ten amps, twenty cabinets",
}
SHORT = {
    "grate": "Rate", "glen": "Steps", "songlen": "Steps", "bars": "Length", "hand": "Hand", "wplace": "Place", "wrange": "Range", "wstyle": "Style", "wchroma": "Chromatic",
    "wdyn": "Dynamics", "age": "Age", "pluckpos": "Place", "scrape": "Noise", "palm": "Palm", "action": "Height", "vrate": "Vib Rate", "bend": "Range", "level": "Level",
    "neckat": "Neck", "bridgeat": "Bridge", "comp": "Compress", "attack": "Attack", "ampon": "Amp Power", "clean": "Clean", "mic": "Mic", "accents": "Accents", "ghosts": "Ghosts", "prog": "Changes",
}
for _k in range(1, 9):
    SHORT["c%dt" % _k] = "Type %d" % _k
SCENES = {"AMP": ("THE STACK", ["Amp on the shelf, cabinet below.", "Wild: the odd ones get odder."]), "PREAMP": ("WHAT IT FEEDS", ["Off: the bass goes straight in.", "Clean: some of it stays clean."])}
SCENE_PARAM = {k: [("amp", "heads.png", 10, 0, 150), ("cab", "cabs.png", 20, 150, 300)] for k in SCENES}
FRAMES = {"PICKUPS": [((644, 64, 1236, 620), "THE BASS")]}
WINDOWS = {"PICKUPS": [(656, 106, 568, 492)]}
PICTURES = {"PLAY": [("pickup", "stage.png", 8, (374, 100, 848, 504))], "PICKUPS": [("pickup", "basses.png", 8, (656, 106, 568, 492))]}
NOTES = {
    "WALK": [(3, "HOW IT WALKS", ["Set Play to Walk, then hold a chord, or turn Song on.", "Take picks one of 32 lines. Each Time makes a new one on every round.",
                                  "Chromatic adds steps between the chord's notes; Rakes pull a dead note in front."])],
    "PREAMP": [(2, "THE WAY OUT", ["Pickups, Pre Low and High, Compressor, amp, cabinet.", "Clean Blend adds the bass from before the amp.", "Thump lifts the deepest notes after the cabinet."])],
}
PROGRAM_KNOBS = [["play", "groove", "hand", "volume"], ["amp", "gain", "cab", "clean"], ["pickup", "balance", "tone", "thump"], ["pluckpos", "soft", "palm", "growl"]]

if __name__ == "__main__":
    BP.grooves_header(root, GROOVES)
    C.write(root, VERSION, UID, DESCRIPTION, SOUND)
