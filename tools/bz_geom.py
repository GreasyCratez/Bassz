"""bz_geom.py - where everything sits on the pages of Bassz and Uprightz, in final screen pixels (1280 x 628).

The print painter (bz_paint.py), the Blender bake (bz_render.py) and the skin (bz_skin.py) all read this one file and the
plugin's own panel.py (parameters, pages, THEME), so the art, the hardware and the touch areas cannot drift apart.
The camera is orthographic and tilted TILT degrees: a rectangle on the panel stays a rectangle on the screen, a point of
the panel's top lands exactly where it is written here, and only things that stand up shift upwards.
"""
import math
import os

import panel

T = panel.THEME
W, H = 1280, 628
PPU = 100.0
TILT = 15.0
CT = math.cos(math.radians(TILT))
PANEL_Z = 0.42
CHEEK = 36
KNOB = (0.33, 0.37)               # skirt radius and height, in units (1 unit = PPU pixels)
CAP = 0.56
SWEEP = 270.0
HEADER_Y = 32
COL_TOP, COL_BOT = 64, 620
TAB_H = 26
ROW0, PITCH, CELL_H = 98, 129, 124
WIN_H = 42

PAGES = [t[0] for t in panel.TABS if t[0] != "BENT"]     # BENT is drawn by bent_board.py

# ---- PLAY: eight chord pads for one hand, the fingerboard and the body behind four strings for the other, no knobs -------------
# Near life size on a 7 inch MPC (1280 pixels on 151 mm = 8.5 a millimetre): the four strings span 420 pixels, 49 mm; a real electric bass has
# 57 mm at the bridge, less where it is plucked (owner, 2026-12-22, for the guitars: "nearly scale to a real guitar"; the basses the same way).
CHORD_FRAME = (44, COL_TOP, 352, COL_BOT)
PLAY_FRAME = (360, COL_TOP, 1236, COL_BOT)
STAGE = (374, 100, 1222, 604)              # 848 x 504: the picture of the bass (handbook shared/bass/gear); all of it is played by touch
STRING_Y = [STAGE[1] + 42 + 140 * k for k in range(4)]       # the low string at the top; first and gap in bz_player.h
LONG = 848 / 648.0                         # gear/basses.py writes its places along the string on a sheet 648 wide
NUT, BRIDGE = 34 * LONG, 625 * LONG        # inside the picture, as in gear/basses.py and bz_player.h (nut, bridge)
STRING_X, STRING_W, STRING_H = STAGE[0], round(BRIDGE), 70
FRET = [NUT + (BRIDGE - NUT) * (1 - 2 ** (-k / 12.0)) for k in range(21)]
DOT_W, DOT_H = 590, 56
NECK = (36, 7)                             # where the other fingerboard goes (gear/pack.py)
PAD_X, PAD_Y, PAD_W, PAD_H, PAD_GAP = 56, 100, 138, 120, 8

# ---- the sequencers: sixteen steps across, ten notes / six touches / eight chords down ------------------------------------------
GRID_FRAME = (44, COL_TOP, 978, COL_BOT)
STEP_W = 51
GRID_X = {"GROOVE": 154, "TOUCH": 158, "SONG": 178}
ROW_H = {"GROOVE": 50, "TOUCH": 83, "SONG": 62}
STEP_OF = {"GROOVE": 51, "TOUCH": 51, "SONG": 49}
HEAD_Y, HEAD_H = 94, 14                    # the running light
ROWS_Y = 111

# ---- the picture pages (AMP, BODY): a dark stage on the left -------------------------------------------------------------
LEFT_FRAME = (44, COL_TOP, 462, COL_BOT)
SCENE = (58, 98, 448, 548)                 # 390 x 450
HEAD_PART = 150                            # AMP: the amp's part of it; the cabinet stands under it


def has_scene(page):
    return page in panel.SCENES


def columns_x(page):
    """(x of the first column, column width, gap)."""
    if page in ("GROOVE", "TOUCH", "SONG"):
        return (986, 250, 8)
    return (470, 250, 8) if has_scene(page) else (44, 292, 8)


def cell_rect(page, c, r):
    x0, w, gap = columns_x(page)
    x = x0 + (w + gap) * c
    return (x + 5, ROW0 + PITCH * r, x + w - 5, ROW0 + PITCH * r + CELL_H)


def parts(cell):
    x0, y0, x1, y1 = cell
    return dict(knob=(x0 + 50, y0 + 66), name=(x0 + 104, y0 + 36), window=(x0 + 100, y0 + 56, x1 - 9, y0 + 56 + WIN_H))


def columns(page):
    x0, w, gap = columns_x(page)
    return [(cap, (x0 + (w + gap) * c, COL_TOP, x0 + (w + gap) * c + w, COL_BOT), [(i, cell_rect(page, c, r)) for r, i in enumerate(ids)])
            for c, (cap, ids) in enumerate(panel.pages[page])]


def short(i, page=""):
    pid, name = panel.params[i][:2]
    return (name if page == "KNOBS" else panel.SHORT.get(pid, name)).upper()      # KNOBS mixes pages: whole names there


def cells(page):
    return [(i, q, short(i, page)) for _, _, col in columns(page) for i, q in col]


def notes(page):
    x0, w, gap = columns_x(page)
    out = []
    for c, title, paragraphs in panel.NOTES.get(page, []):
        x = x0 + (w + gap) * c
        out.append(((x, COL_TOP, x + w, COL_BOT), title, x + 18, COL_TOP + 62, w - 34, paragraphs))
    return out


# ---- keys: name -> (box, picture, kind, parameter id, button number, buttons in the group) --------------------------------
ROWS = {"GROOVE": ["OCTAVE", "7TH", "5TH", "3RD", "ROOT", "LOW 5TH", "LEAD IN", "GHOST", "STOP", "HOLD"],
        "TOUCH": ["PLAIN", "ACCENT", "SLIDE", "HAMMER", "POP", "HARMONIC"], "SONG": range(1, 9)}
ICONS = {"GROOVE": ["deg8", "deg7", "deg5", "deg3", "degR", "low5", "lead", "ghost", "stop", "rest"],
         "TOUCH": ["rest", "accent", "slide", "hammer", "pop", "harmonic"], "SONG": ["num%d" % k for k in range(1, 9)]}
LETTER = {"GROOVE": "n", "TOUCH": "t", "SONG": "l"}


def plates(page):
    """The frames that are cut from scratch-plate material (panel.THEME["plate"])."""
    if "plate" not in T:
        return []
    out = [CHORD_FRAME, PLAY_FRAME] if page == "PLAY" else [GRID_FRAME] if page in ROWS else [LEFT_FRAME] if has_scene(page) else []
    return out + [box for box, _ in getattr(panel, "FRAMES", {}).get(page, [])]


def keys(page):
    out = {}
    if page == "PLAY":
        for k in range(8):
            x, y = PAD_X + (PAD_W + PAD_GAP) * (k % 2), PAD_Y + (PAD_H + PAD_GAP) * (k // 2)
            out["pad%d" % (k + 1)] = ((x, y, PAD_W, PAD_H), "num%d" % (k + 1), "pad", "p%d" % (k + 1), 0, 1)
    if page in ROWS:
        w, h, n = STEP_OF[page], ROW_H[page], len(ROWS[page])
        for r, icon in enumerate(ICONS[page]):
            for k in range(16):
                out["row%d step%d" % (r + 1, k + 1)] = ((GRID_X[page] + w * k, ROWS_Y + h * r, w, h), icon, "a" if k // 4 % 2 == 0 else "b", "%s%02d" % (LETTER[page], k + 1), r, n)
    return out


GROOVE_SWITCH = {"PLAY": (926, 2, 172, 53), "GROOVE": (926, 2, 172, 53)}      # the button in the header, where the plugin has one


def cap(box):
    x, y, w, h = box
    return (x + 2, y + 2, x + w - 2, y + h - 5)


# a second finish of the same panel (BZ_LOOK=name, see THEMES in panel.py) keeps its plates in its own folder
LOOK = os.environ.get("BZ_LOOK", "")
PICTURES = os.path.join(os.path.dirname(os.path.abspath(__file__)), "chassis")
CHASSIS = PICTURES + ("-" + LOOK if LOOK else "")
