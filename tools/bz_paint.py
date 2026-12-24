"""bz_paint.py - the print on the panel and on its keys, one picture per page (3 x screen pixels).

    python tools/bz_paint.py          writes tools/chassis/print_<page>.png, keys_<page>_off/on.png

The Greasy.wtf mark (gc_mark.stamp, never the name in a font) and the plugin's wordmark in the header, a thin frame with
a title tab round every Q-Link column, scale marks round every knob, names, notes. Colours come from panel.THEME.
Original lettering and drawings; no maker's marks but our own.
"""
import math
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gc_mark  # noqa: E402
import bz_geom as G  # noqa: E402
import panel  # noqa: E402

S = 3
T = panel.THEME
OUT = G.CHASSIS


def font(size, kind="semi", s=S):
    name = {"semi": "BarlowSemiCondensed-SemiBold.ttf", "medium": "BarlowSemiCondensed-Medium.ttf",
            "black": "TitilliumWeb-Black.ttf", "bold": "TitilliumWeb-Bold.ttf"}[kind]
    return ImageFont.truetype(os.path.join(HERE, "fonts", name), int(round(size * s)))


def width(s, size, track=0.0, kind="semi"):
    f = font(size, kind)
    return sum(f.getlength(c) for c in s) / S + track * (len(s) - 1) if track else f.getlength(s) / S


def ink(im, box, fill):
    """On a panel that is light in one place and dark in another (THEME["ink_light"]), the ink that reads best at that place."""
    if "ink_light" not in T or tuple(fill[:3]) not in (tuple(T["ink"]), tuple(T["soft"])):
        return fill
    c = np.asarray(im.crop([int(v * S) for v in box]).convert("RGB").resize((1, 1), Image.BOX), np.float32)[0, 0] / 255.0
    lum = float(np.dot(np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4), (.2126, .7152, .0722)))
    return T["ink_light"] if lum < 0.16 else fill


def text(d, x, y, s, size, fill, anchor="lm", track=0.0, kind="semi"):
    f = font(size, kind)
    if hasattr(d, "_image"):
        w = width(s, size, track, kind)
        left = x - (w / 2 if anchor[0] == "m" else w if anchor[0] == "r" else 0)
        fill = ink(d._image, (left, y - size * .4, left + max(w, 1), y + size * .4), fill)
    if not track:
        d.text((x * S, y * S), s, font=f, fill=fill, anchor=anchor)
        return f.getlength(s) / S
    w = width(s, size, track, kind)
    cx = x - w / 2.0 if anchor[0] == "m" else x - w if anchor[0] == "r" else x
    for c in s:
        d.text((cx * S, y * S), c, font=f, fill=fill, anchor="l" + anchor[1])
        cx += f.getlength(c) / S + track
    return w


def wrap(s, size, room, track, kind):
    lines, line = [], ""
    for word in s.split():
        t = (line + " " + word).strip()
        if line and width(t, size, track, kind) > room:
            lines.append(line)
            line = word
        else:
            line = t
    return lines + [line]


def frame(d, box, title, plate=False):
    x0, y0, x1, y1 = box
    q = lambda e: [(x0 + e) * S, (y0 + e) * S, (x1 - e) * S, (y1 - e) * S]
    if plate:                                                      # three layers of plastic, cut at a slant: black, white, black
        for e, c in ((0, T["plate"][0]), (1.4, T["plate"][1]), (3.6, T["plate"][0])):
            d.rounded_rectangle(q(e), radius=(11 - e) * S, fill=c)
        for x, y in ((x0 + 12, y1 - 12), (x1 - 12, y0 + 12), (x1 - 12, y1 - 12))[plate == "caption":]:
            d.ellipse([(x - 4.2) * S, (y - 4.2) * S, (x + 4.2) * S, (y + 4.2) * S], fill=(176, 178, 182))
            d.line([(x - 2.6) * S, (y - 2.6) * S, (x + 2.6) * S, (y + 2.6) * S], fill=(40, 40, 42), width=S)
            d.line([(x - 2.6) * S, (y + 2.6) * S, (x + 2.6) * S, (y - 2.6) * S], fill=(40, 40, 42), width=S)
    elif "purfling" in T:                                          # the inlaid line round the edge of a fiddle: dark, light, dark
        for e, c, wd in ((0, T["purfling"][0], 4.4), (1.5, T["purfling"][1], 1.5)):
            d.rounded_rectangle(q(e), radius=(11 - e) * S, outline=c, width=int(wd * S))
    else:
        d.rounded_rectangle(q(0), radius=9 * S, outline=T["frame"], width=int(1.5 * S))
    w = width(title, 19, 1.8)
    assert x0 + w + 30 < x1, "tab too wide: " + title
    tab, on_tab = (T["plate"][1], T["plate"][0]) if plate else (T["tab"], T["tabtext"])
    d.rounded_rectangle([x0 * S, y0 * S, (x0 + w + 30) * S, (y0 + G.TAB_H) * S], radius=9 * S, fill=tab)
    d.rectangle([x0 * S, (y0 + 12) * S, (x0 + 12) * S, (y0 + G.TAB_H) * S], fill=tab)
    d.rectangle([(x0 + w + 18) * S, y0 * S, (x0 + w + 30) * S, (y0 + 12) * S], fill=tab)
    text(d, x0 + 15, y0 + G.TAB_H / 2.0 - 0.5, title, 19, on_tab, "lm", 1.8)


def scale(d, x, y, bipolar, steps=0):
    r = G.KNOB[0] * G.PPU
    n = steps if 2 <= steps <= 12 else 11
    for i in range(n):
        a = math.radians(-G.SWEEP / 2.0 + G.SWEEP * i / (n - 1))
        major = i in (0, n - 1) or (n % 2 == 1 and i == n // 2) or 2 <= steps <= 12
        centre = bipolar and n % 2 == 1 and i == n // 2
        p = [(x + q * math.sin(a), y - q * math.cos(a)) for q in (r + 5, r + (13.5 if centre else 12 if major else 9.5))]
        d.line([(p[0][0] * S, p[0][1] * S), (p[1][0] * S, p[1][1] * S)], fill=T["accent"] if centre else T["ink"] if major else T["soft"],
               width=int((3.4 if centre else 2.2 if major else 1.5) * S))


def noise(rng, h, w, dh, dw):
    return np.asarray(Image.fromarray((rng.random((h // dh + 2, w // dw + 2)) * 255).astype(np.uint8)).resize((w, h), Image.BICUBIC), np.float32) / 255 - 0.5


def ground(kind, colour, w=G.W * S, h=G.H * S, seed=12, edge=None):
    """The panel's own surface: 'spruce' (close straight grain), 'lacquer' (flat), 'brushed' (fine lines in metal)."""
    if kind == "picture":                                          # the wood of the instrument (gear/paint.py)
        return Image.open(os.path.join(OUT, "ground.jpg")).convert("RGB").resize((w, h))
    rng = np.random.default_rng(seed)
    base = np.array(colour, np.float32)[None, None]
    if kind == "spruce":
        # growth rings run along the neck: hair lines, unevenly spaced and uneven in strength, with silk across them
        bend = 30 * noise(rng, h, w, 420, 1600) + 6 * noise(rng, h, w, 90, 900)
        at = np.cumsum(rng.uniform(9, 26, h // 12) + 6 * np.sin(np.arange(h // 12) / 9.0))
        dark, soft_ = rng.uniform(.25, 1, len(at)), np.zeros(h + 200, np.float32)
        for c, k in zip(at, dark):
            lo = int(c) - 14
            for j in range(max(0, lo), min(h + 200, int(c) + 4)):
                soft_[j] += k * (np.exp(-((j - c) / 1.9) ** 2) + (.22 * (1 + (j - c) / 14) if j < c else 0))
        row = np.clip(np.arange(h)[:, None] + 100 + bend, 0, h + 199).astype(np.int32)
        silk = noise(rng, h, w, 5, 70) * 0.5 + noise(rng, h, w, 260, 42) * 0.7
        v = -13 * soft_[row] + 8 * silk + 9 * noise(rng, h, w, 500, 800)
        im = base + v[..., None] * np.array([1, 1.12, 1.35], np.float32) + 8
    elif kind == "brushed":
        v = 11 * noise(rng, h, w, 1, 260) + 7 * noise(rng, h, w, 2, 900) + 5 * noise(rng, h, w, 500, 500)
        im = base + v[..., None] * np.array([1, .95, .8], np.float32)
    elif kind == "vinyl":
        # covering cloth: a leathery pebble, light on the crowns and dark in the creases
        a = noise(rng, h, w, 9, 11) + 0.6 * noise(rng, h, w, 5, 6)
        v = -15 * np.exp(-(a / 0.35) ** 2) + 5 * np.clip(a, -1, 1) + 2.5 * noise(rng, h, w, 96, 96) + 4
        im = base + v[..., None] * np.array([1, .8, .6], np.float32)
    elif kind == "burst":
        # a carved maple top: flame across the grain, amber in the middle, tobacco brown to nearly black at the rim
        y, x = np.mgrid[0:h, 0:w].astype(np.float32) / S
        W_, H_ = w / S, h / S
        e = edge or (G.CHEEK, 0, W_ - G.CHEEK, H_ + 8)
        side = np.minimum(x - e[0], e[2] - x) * 4.2
        top, low = (y - e[1]) * 1.0, (e[3] - y) * 4.2
        near = np.minimum(np.minimum(side, low), top)
        far = np.sort(np.stack([side, np.minimum(low, top)]), axis=0)
        round_ = 125.0                                             # corners go dark further in, as on a guitar
        c = np.clip(round_ - far, 0, None)
        near = np.where((far[1] < round_), round_ - np.hypot(c[0], c[1]), near) + 7 * noise(rng, h, w, 160, 160)
        stops = [0, 26, 48, 74, 110, 170, 300]
        cols = np.array([*T["burst"], colour], np.float32)                # rim to middle
        near = np.clip(near, 0, 300)
        im = np.stack([np.interp(near, stops, cols[:, k]) for k in range(3)], -1)
        flame = noise(rng, h, w, 700, 13) * .6 + noise(rng, h, w, 260, 6) * .4
        silk = noise(rng, h, w, 3, 60)
        im = im * (1 + (T.get("flame", 0.085) * flame + 0.03 * silk))[..., None]
        if "flame" in T:                                           # plain spruce under the colour: close straight grain along the neck
            im = im * (1 + 0.07 * noise(rng, h, w, 7, 900) + 0.05 * noise(rng, h, w, 17, 1500))[..., None]
    else:
        v = 2.4 * noise(rng, h, w, 96, 96) + 3.0 * noise(rng, h, w, 2, 2)
        im = base + v[..., None]
    return Image.fromarray(np.clip(im, 0, 255).astype(np.uint8))


def header(im, d, page):
    gc_mark.stamp(im, 64 * S, int((G.HEADER_Y - 100 / gc_mark.ASPECT / 2) * S), 100 * S, ink(im, (64, 14, 164, 50), T["ink"]))
    x = 182 + text(d, 182, G.HEADER_Y - 1, panel.NAME.upper(), 31, T["ink"], "lm", 5.5, "black") + 20
    if page == "PLAY" and any(p[0] == "keymode" for p in panel.params):      # the KEYS buttons stand here (gz_keybar.py, drawn by the skin)
        import gz_keybar
        at = gz_keybar.label_x()
        assert at - text(d, at, G.HEADER_Y, "KEYS", 22, T["ink"], "rm", 1.6) > x - 14, "no room for KEYS"
        end = gz_keybar.layout()[0]
    else:
        d.line([x * S, (G.HEADER_Y - 14) * S, x * S, (G.HEADER_Y + 14) * S], fill=ink(im, (x - 4, 18, x + 4, 46), T["soft"]), width=int(1.4 * S))
        end = x + 20 + text(d, x + 20, G.HEADER_Y, panel.SUBTITLE[page], 22, T["soft"], "lm", 0.4, "medium")
    w = text(d, G.W - 74, G.HEADER_Y, page, 22, T["ink"], "rm", 3.2)
    cx, cy = G.W - 74 - w - 26, G.HEADER_Y
    assert end < cx - 27, "header text collides on " + page
    if T.get("sign") == "f":                                       # an f hole
        c = ink(im, (cx - 8, cy - 12, cx + 8, cy + 12), T["ink"])
        pts = [(cx - 4.2 * math.sin(t * math.pi), cy + 11.5 * t) for t in np.linspace(-.92, .92, 40)]
        for (a, b_), t in zip(pts, np.linspace(-1, 1, 40)):
            r = 2.3 - 1.3 * abs(t)
            d.ellipse([(a - r) * S, (b_ - r) * S, (a + r) * S, (b_ + r) * S], fill=c)
        for s_ in (-1, 1):
            d.ellipse([(cx - s_ * 1.6 - 2.7) * S, (cy + s_ * 9.4 - 2.7) * S, (cx - s_ * 1.6 + 2.7) * S, (cy + s_ * 9.4 + 2.7) * S], fill=c)
        d.line([(cx - 4) * S, cy * S, (cx + 4) * S, cy * S], fill=c, width=int(1.3 * S))
    else:                                                          # a plectrum
        pts = []
        for k in range(60):
            a = k * math.tau / 60
            rr = 11 * (1 + 0.17 * math.cos(3 * (a - math.pi / 2)))
            pts.append(((cx + rr * math.cos(a)) * S, (cy + rr * math.sin(a)) * S))
        d.polygon(pts, fill=T["accent"])
    d.line([44 * S, 57 * S, (G.W - 44) * S, 57 * S], fill=T["rule"], width=int(1.2 * S))


# ---- the pictures on keys ------------------------------------------------------------------------------------------------
def icon(d, kind, cx, cy, c, big=1.0):
    q = lambda *v: [(cx + a * big) * S if i % 2 == 0 else (cy + a * big) * S for i, a in enumerate(v)]
    w = int(3.4 * S * big)
    if kind == "rest":
        d.rounded_rectangle(q(-6, -1.7, 6, 1.7), radius=S, fill=c)
    elif kind == "accent":
        d.line(q(-10, -11, 10, 0, -10, 11), fill=c, width=int(w * 1.2), joint="curve")
    elif kind == "slide":                            # a line that climbs to its note
        d.line(q(-13, 9, 6, -5), fill=c, width=w)
        d.ellipse(q(3, -13, 15, -1), fill=c)
    elif kind == "hammer":                           # a tie between two notes
        d.arc(q(-14, -12, 14, 14), 200, 340, fill=c, width=w)
        d.ellipse(q(-16, 0, -6, 10), fill=c)
        d.ellipse(q(6, 0, 16, 10), fill=c)
    elif kind == "pop":
        d.line(q(0, 13, 0, -4), fill=c, width=w)
        d.polygon(q(-9, -3, 9, -3, 0, -15), fill=c)
    elif kind == "harmonic":
        d.polygon(q(0, -13, 10, 0, 0, 13, -10, 0), fill=c)
    elif kind == "ghost":
        d.line(q(-8, -8, 8, 8), fill=c, width=w)
        d.line(q(-8, 8, 8, -8), fill=c, width=w)
    elif kind == "stop":
        d.rectangle(q(-8, -8, 8, 8), fill=c)
    elif kind == "lead":
        d.line(q(-11, 7, 5, -4), fill=c, width=w)
        d.polygon(q(13, -10, 9, 3, 0, -9), fill=c)
    elif kind == "low5":
        text(d, cx, cy - 2, "5", 25 * big, c, "mm", 0, "bold")
        d.rounded_rectangle(q(-8, 12, 8, 14.6), radius=S, fill=c)
    elif kind.startswith("deg"):
        text(d, cx, cy, kind[3:], 25 * big, c, "mm", 0, "bold")
    elif kind.startswith("num"):
        text(d, cx, cy, kind[3:], 25 * big, c, "mm", 0, "bold")


def keys_print(page, on):
    im = Image.new("RGB", (G.W * S, G.H * S), T["key_a"])
    d = ImageDraw.Draw(im)
    for box, pic, kind, *_ in G.keys(page).values():
        x0, y0, x1, y1 = G.cap(box)
        fill = T["key_pad_on" if kind == "pad" else "key_on"] if on else T["key_" + kind]
        d.rectangle([(x0 - 3) * S, (y0 - 3) * S, (x1 + 3) * S, (y1 + 6) * S], fill=fill)
        ink = T["key_on_ink"] if on else T["key_ink"]
        if kind == "pad":
            text(d, x0 + 17, y0 + 20, pic[3:], 25, T["pad_ink"] if on else T["key_soft"], "mm", 0, "bold")
        elif on:                                                    # an empty step is an empty key: the line stands out
            icon(d, pic, (x0 + x1) / 2.0, (y0 + y1) / 2.0, ink, 1.0)
    im.save(os.path.join(OUT, "keys_%s_%s.png" % (page.lower(), "on" if on else "off")))


def paint(page, base):
    im = base.copy()
    d = ImageDraw.Draw(im)
    header(im, d, page)
    for caption, box, _ in G.columns(page):
        frame(d, box, caption)
    plate = "plate" in T
    if page == "PLAY":
        frame(d, G.CHORD_FRAME, "CHORDS", plate)
        frame(d, G.PLAY_FRAME, "PLAY THE STRINGS", plate)
    if page in G.ROWS:
        frame(d, G.GRID_FRAME, dict(GROOVE="NOTES", TOUCH="TOUCH", SONG="CHORDS")[page], plate)
        x, w, h = G.GRID_X[page], G.STEP_OF[page], G.ROW_H[page]
        for r, s in enumerate(G.ROWS[page] if page != "SONG" else []):
            assert width(s, 22, .4) < x - 10 - 48, s
            text(d, x - 10, G.ROWS_Y + h * r + h / 2.0 - 1.5, s, 22, T["ink"], "rm", .4)
        for k in range(16):                                         # the beats, over the running light
            if k % 4 == 0:
                text(d, x + w * k + w / 2.0, 80, str(k // 4 + 1), 19, T["soft"], "mm", 0, "bold")
    if G.has_scene(page):
        title, lines = panel.SCENES[page]
        frame(d, G.LEFT_FRAME, title, plate and "caption")
        for k, line in enumerate(lines):
            assert 62 + text(d, 62, 575 + 26 * k, line, 22, T["soft"], "lm", 0.2, "medium") < G.LEFT_FRAME[2] - 8, line
    for box, title in getattr(panel, "FRAMES", {}).get(page, []):
        frame(d, box, title, plate)
    for i, cell, name in G.cells(page):
        p = G.parts(cell)
        par = panel.params[i]
        steps = len(par[7]) if par[6] == "choice" else par[4] - par[3] + 1 if par[6] == "int" else 0
        scale(d, p["knob"][0], p["knob"][1], par[3] == -par[4], steps)
        assert p["name"][0] + text(d, p["name"][0], p["name"][1], name, 22, T["ink"], "lm", 1.4) <= cell[2] + 1, "name too wide: " + name
    for box, title, x, y, room, paragraphs in G.notes(page):
        frame(d, box, title)
        for n, para in enumerate(paragraphs):
            y += 17 if n else 0
            for line in wrap(para, 23, room, 0.2, "medium"):
                text(d, x, y, line, 23, T["soft"], "lm", 0.2, "medium")
                y += 30
        assert y - 30 + 12 < box[3] - 8, "notes too long on " + page
    im.save(os.path.join(OUT, "print_%s.png" % page.lower()))
    if G.keys(page):
        keys_print(page, False)
        keys_print(page, True)


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    base = ground(T["ground"], T["panel"])
    for page in G.PAGES:
        paint(page, base)
    print("print: %d pages" % len(G.PAGES))
