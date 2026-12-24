"""bz_skin.py - the skin of Bassz and Uprightz: the live parts on top of the rendered panels.

    python tools/bz_skin.py build/params.json skins --preview docs/skin-preview

Needs only Pillow + NumPy; the 3D pictures in tools/chassis/ were rendered once (bz_render.py, and the handbook's shared/bass/gear) and are
checked in. Knobs: the plate holds the knob, one film strip its pointer line. Keys: cut from the plate and its lit twin.
PLAY: four strings that swing, a dot where every finger is, and an XY pad over the whole picture: touch a string to play it, slide along
it to slide.
"""
import argparse
import json
import math
import os
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

here = Path(__file__).resolve().parent
sdk = Path(os.getenv("MPC_SDK", here.parents[2]))
sys.path.insert(0, str(sdk / "tools"))
from gen_ui import (  # noqa: E402
    Obj, obj, entry, component_definition as comp, action, button_data, hit_button, HIT_IMAGE,
    knob_filmstrip_data, overlay_component, knob_overlay_data, menu_overlay_data, dump_json,
)
import bz_geom as G  # noqa: E402
import bz_paint  # noqa: E402  # prints the Greasy.wtf mark with gc_mark
import panel  # noqa: E402
from knob_indent_line import indent_line_strip  # noqa: E402

ap = argparse.ArgumentParser()
ap.add_argument("params", type=Path)
ap.add_argument("out", type=Path)
ap.add_argument("--preview", type=Path, required=True)
args = ap.parse_args()
for path in (args.out, args.preview):
    path.mkdir(parents=True, exist_ok=True)

P = json.loads(args.params.read_text(encoding="utf-8"))["params"]
assert len(P) == len(panel.params) and all(p["name"] == q[1] for p, q in zip(P, panel.params)), "tools/panel.py and %s disagree" % args.params
ID, T, CHASSIS = panel.ID, panel.THEME, Path(G.CHASSIS)
PTR = json.loads((CHASSIS / "pointer.json").read_text(encoding="utf-8"))
KNOB, FRAMES, SIZES = 72, 101, (28, 25, 22)
WARM, FOCUS = T["warm"], T["focus"]
VIB, DOT = 12, 22

# ---- what the previews show where the engine writes while it plays ------------------------------------------------------
SHOW = {}
for s, fret, swing in zip((4, 3, 2, 1), panel.DEMO, (9, 0, 5, 0)):
    SHOW[ID["d%d" % s]] = (0 if fret is None else fret + 1) / (DOT - 1.0)
    SHOW[ID["v%d" % s]] = swing / (VIB - 1.0)
SHOW.update({ID["p1"]: 1.0, ID["stepnow"]: 6 / 16.0, ID["songnow"]: 3 / 16.0, ID["glow"]: 4 / 7.0, ID["platex"]: .735, ID["plate"]: 1 - 42 / 504.0})


def handle(i): return "Parameter %d" % i
def rect(*v): return " ".join(str(int(round(x))) for x in v)
def argb(c): return "ff%02x%02x%02x" % tuple(c[:3])
def norm(i): return SHOW.get(i, P[i]["default"])
def ttf(size): return bz_paint.font(size * 0.72, "bold", 1)


assets = {HIT_IMAGE: Image.new("RGBA", (8, 8), (0, 0, 0, 0))}
defs = {"knob overlay": overlay_component("KnobOverlay", knob_overlay_data(False), "ff1a1c1c")}
tabs, links, touch = [], [], []
ACTS = [action("Mouse Down", "Q-Link", "Data", ""), action("Double Click", "Show Overlay", "Data", "knob overlay"),
        action("Enter Pressed", "Show Overlay", "Data", "knob overlay")]


def asset(name, make):
    if name not in assets:
        assets[name] = make()
        assert assets[name].height <= 8192, name
    return name


def frame_of(name, frames, v):
    im = assets[name]
    h = im.height // frames
    f = min(frames - 1, max(0, int(round(v * (frames - 1)))))
    return im.crop((0, f * h, im.width, (f + 1) * h)).convert("RGBA")


def value_label(col, size, just="left"):
    return obj(("version", 1), ("textStyle", obj(
        ("version", 1), ("font", obj(("version", 1), ("name", "Titillium Web"), ("style", "SemiBold"), ("height", float(size)))),
        ("colour", argb(col)), ("justification", just + " verticallyCentred"), ("case", "Original"))), ("type", "Value"), ("handleName", "Data"))


def picture(name, file, frames, i, x, y):
    """A film strip that shows a parameter; it takes no touch of its own."""
    im = assets[file]
    data = Obj([("version", 2), ("imageType", "FilmStrip"), ("colour", "0"), ("image", file), ("numFrames", frames), ("handleName", "Data")])
    kids.append(entry(name, "Image", data, rect(x, y, im.width, im.height // frames), "No", "Show", "Always", remap=[("Data", handle(i))]))
    fg.alpha_composite(frame_of(file, frames, norm(i)), (int(x), int(y)))


def ink_at(x, y, w, h, col):
    """T["ink"], or its light twin where the panel is dark there (see bz_paint.ink)."""
    if "ink_light" not in T:
        return col
    c = np.asarray(bg.crop((x, y, x + w, y + h)).convert("RGB").resize((1, 1), Image.BOX), np.float32)[0, 0] / 255.0
    return T["ink_light"] if float(np.dot(c ** 2.2, (.2126, .7152, .0722))) < 0.16 else col


def words(name, i, x, y, w, h, size, col, just="left"):
    """A live value as plain text."""
    kids.append(entry(name, "Label", value_label(col, size, just), rect(x, y, w, h), "No", "Show", "Always", remap=[("Data", handle(i))]))
    s = P[i]["display"]
    for c in panel.params[i][7] or [s]:
        assert ttf(size).getlength(c) <= w, "%s too wide for %s" % (c, name)
    ax = x + w / 2.0 if just != "left" else x
    ImageDraw.Draw(fg).text((ax, y + h / 2.0), s, font=ttf(size), fill=col, anchor="mm" if just != "left" else "lm")


def pointer_strip():
    c = KNOB / 2.0
    return indent_line_strip(KNOB, FRAMES, (c, c + PTR["dy"]), (PTR["rx"], 0), (0, -PTR["ry"]), sweep=G.SWEEP, rho=(0.16, 0.95), width=0.19, depth=1.0,
                             paint=T["pointer"])


def widest(i):
    """Every text this read-out can show, as far as it is known here."""
    par = panel.params[i]
    return max([P[i]["display"]] + list(par[7] or []), key=ttf(28).getlength)


def cell(i, q):
    """One knob with its live value: the whole cell selects its Q-Link column, the knob's own box turns it."""
    x0, y0, x1, y1 = q
    w, h, p = x1 - x0, y1 - y0, G.parts(q)
    kx, ky = p["knob"]
    a, b, c, e = p["window"]
    room = c - a - 13
    size = next((s for s in SIZES if ttf(s).getlength(widest(i)) <= room), None)
    assert size, "value too wide: %s (%d of %d)" % (widest(i), ttf(22).getlength(widest(i)), room)
    file = asset("pointer.png", pointer_strip)
    key = "cell %d %d" % (w, size)
    if key not in defs:
        defs[key] = comp(ACTS, [
            entry("focus", "Focus", obj(("version", 1), ("backgroundColour", "14ffffff"), ("outlineColour", argb(FOCUS)), ("backgroundInset", 1.0),
                                        ("outlineThickness", 2.0)), rect(0, 0, w, h), "No", "Show", "WhenFocussed"),
            entry("knob", "Knob", knob_filmstrip_data(file, FRAMES), rect(kx - x0 - KNOB / 2, ky - y0 - KNOB / 2, KNOB, KNOB), "No", "Show", "Always"),
            entry("value", "Label", value_label(WARM, size), rect(a - x0 + 9, b - y0, room, e - b), "No", "Show", "Always")], "00000000")
    kids.append(entry(P[i]["name"], key, obj(("version", 1), ("handleName", "Data")), rect(x0, y0, w, h), "Yes", "Hide", "Always", remap=[("Data", handle(i))]))
    touch.append((len(tabs), P[i]["name"], x0, y0, w, h))
    ImageDraw.Draw(fg).text((a + 9, (b + e) / 2.0), P[i]["display"], font=ttf(size), fill=WARM, anchor="lm")
    fg.alpha_composite(frame_of(file, FRAMES, norm(i)), (int(kx - KNOB / 2), int(ky - KNOB / 2)))


# ---- keys -----------------------------------------------------------------------------------------------------------------
def key_images(page, box, pic, kind):
    """The key off and on, cut from the page's plate and its lit twin; alike keys share one pair."""
    x, y, w, h = box
    base = "%s_%s_%s" % (page.lower(), pic, kind)
    cut = lambda im: lambda: im.crop((x, y, x + w, y + h)).convert("RGB")
    if pic == "rest":                                            # a rest is chosen too, but it should not shout
        return asset(base + ".png", cut(bg)), asset(base + "_on.png", lambda: Image.blend(cut(bg)(), cut(lit)(), 0.20))
    return asset(base + ".png", cut(bg)), asset(base + "_on.png", cut(lit))


def keys(page):
    for name, (box, pic, kind, pid, number, group) in G.keys(page).items():
        x, y, w, h = box
        i = ID[pid]
        off, on = key_images(page, box, pic, kind)
        down = norm(i) > 0.5 if group == 1 else int(round(norm(i) * (group - 1))) == number
        if down:
            fg.paste(assets[on], (x, y))
        k = 1 if group == 1 else number
        if kind == "pad":                                        # the chord's name is drawn over the key, so an unseen key on top takes the touch
            kids.append(entry(name + " key", "Button", button_data(on, off, k, group), rect(x, y, w, h), "No", "Show", "Always", remap=[("Data", handle(i))]))
            c = pid[1:]
            words(name + " root", ID["c%sr" % c], x + 8, y + 22, w - 16, 60, 60, T["pad_ink"], "horizontallyCentred")
            words(name + " type", ID["c%st" % c], x + 8, y + 76, w - 16, 34, 29, T["pad_ink"], "horizontallyCentred")
            kids.append(hit_button(name, k, group, rect(x, y, w, h), remap=[("Data", handle(i))]))
        else:
            kids.append(entry(name, "Button", button_data(on, off, k, group), rect(x, y, w, h), "No", "Show", "Always", remap=[("Data", handle(i))]))
        touch.append((len(tabs), P[i]["name"], x, y, w, h))


def switch_key(on):
    """The groove switch: a chord pad's own material (rendered) at another size, on a piece of scratch plate, with its state in words."""
    w, h = G.GROOVE_SWITCH["PLAY"][2:]
    pad = Image.open(CHASSIS / ("plate_play_on.png" if on else "plate_play.png")).convert("RGB").crop((
        G.PAD_X, G.PAD_Y, G.PAD_X + G.PAD_W, G.PAD_Y + G.PAD_H))
    e, kw, kh = 9, w - 10, h - 9                                   # e: the rim that keeps its size
    key = Image.new("RGB", (kw, kh))
    xs, ys = [(0, e, 0, e), (40, G.PAD_W - e, e, kw - e), (G.PAD_W - e, G.PAD_W, kw - e, kw)], [(0, e, 0, e), (36, G.PAD_H - e - 4, e, kh - e - 4), (G.PAD_H - e - 4, G.PAD_H, kh - e - 4, kh)]
    for a, b, x0, x1 in xs:
        for c, d, y0, y1 in ys:
            key.paste(pad.crop((a, c, b, d)).resize((x1 - x0, y1 - y0), Image.BICUBIC), (x0, y0))
    q = 4
    plate = Image.new("RGBA", (w * q, h * q), (0, 0, 0, 0))
    d = ImageDraw.Draw(plate)
    dark, line = T.get("plate", (T["frame"], T["soft"]))
    for k, c in ((0, dark), (1.2, line), (2.6, dark)):
        d.rounded_rectangle((k * q, k * q, (w - k) * q - 1, (h - k) * q - 1), (10 - k) * q, fill=tuple(c) + (255,))
    out = plate.resize((w, h), Image.LANCZOS)
    out.paste(key, (5, 5))
    s, f = "GROOVE " + ("ON" if on else "OFF"), bz_paint.font(24, "semi", 1)
    d, x = ImageDraw.Draw(out), (w - bz_paint.width(s, 24, 1.6)) / 2.0
    for c in s:
        d.text((x, 4 + kh / 2.0), c, font=f, fill=T["pad_ink"], anchor="lm")
        x += f.getlength(c) + 1.6
    return out


def groove_switch(page):
    if "grooveon" not in ID or page not in G.GROOVE_SWITCH:
        return
    x, y, w, h = G.GROOVE_SWITCH[page]
    i = ID["grooveon"]
    off, on = (asset("switch_%s.png" % n, lambda k=k: switch_key(k)) for k, n in enumerate(("off", "on")))
    fg.alpha_composite(assets[on if norm(i) > 0.5 else off], (x, y))
    kids.append(entry("groove on", "Button", button_data(on, off, 1, 1), rect(x, y, w, h), "No", "Show", "Always", remap=[("Data", handle(i))]))
    touch.append((len(tabs), "groove on", x, y, w, h))


# ---- PLAY: strings, fingers, the strumming hand --------------------------------------------------------------------------------
def string_strip(s):
    """String s (4 = the low one) in VIB states of swing: wound or gut, its blur, its shadow."""
    w, h, q = G.STRING_W, G.STRING_H, 3
    gauge = {4: 12.6, 3: 10.4, 2: 8.4, 1: 6.8}[s]
    wound, tint = T["strings"][4 - s]
    tint = np.array(tint, np.float32)
    yy = (np.arange(h * q) + 0.5)[:, None] / q - h / 2.0 + 2
    xx = (np.arange(w * q) + 0.5)[None, :] / q
    shape = np.sin(np.pi * np.clip((xx - G.NUT) / (w - G.NUT), 0, 1)) ** 0.8
    out = Image.new("RGBA", (w, h * VIB))
    for f in range(VIB):
        amp = 18.5 * (f / (VIB - 1.0)) ** 0.9 * shape
        spread = gauge / 2.0 + amp
        u = yy / spread
        body = np.clip((spread - np.abs(yy)) * q * 0.8, 0, 1)
        thin = gauge / 2.0 / spread                                  # the same metal over a wider place
        edge = 1.0 / np.sqrt(np.clip(1 - np.clip(u, -.985, .985) ** 2, 0.03, 1))      # it lingers where it turns round
        alpha = body * np.clip(np.where(amp < 0.3, 1.0, thin * 0.95 * edge + 0.10), 0, 1)
        light = 0.42 + 0.78 * np.exp(-((yy + gauge * 0.18) / (gauge * 0.20)) ** 2) + .12 * np.exp(-((yy - gauge * 0.30) / (gauge * 0.10)) ** 2) - 0.25 * np.clip(yy / gauge, 0, 1)
        light = np.where(amp < 0.3, light, 0.80 + 0.12 * edge)
        if wound:                                                    # the turns of the winding
            light = light * (0.82 + 0.26 * np.clip(np.sin((xx * 0.85 + yy * 0.20) * 2.2), -.6, 1))
        rgb = np.clip(tint[None, None] * light[..., None], 0, 255)
        sh = np.exp(-np.clip(np.abs(yy - 13.0) - spread * 0.6, 0, None) ** 2 / 14.0) * 0.50 * np.clip(1.25 - amp / 18.5, .35, 1)
        a = alpha + sh * (1 - alpha)
        c = np.where(a[..., None] > 1e-4, rgb * alpha[..., None] / np.maximum(a, 1e-4)[..., None], 0)
        im = Image.fromarray(np.dstack([c, np.broadcast_to(a, c.shape[:2]) * 255]).astype(np.uint8), "RGBA").resize((w, h), Image.BOX)
        out.paste(im, (0, f * h))
    return out


def ball(im, q, cx, cy, r, colour, soft=3):
    d = ImageDraw.Draw(im)
    sh = Image.new("L", im.size, 0)
    ImageDraw.Draw(sh).ellipse([(cx - r + 1) * q, (cy - r + 3) * q, (cx + r + 3) * q, (cy + r + 5) * q], fill=150)
    im.paste((0, 0, 0, 255), (0, 0), sh.filter(ImageFilter.GaussianBlur(soft * q)))
    for k in range(20):
        t = k / 19.0
        rr = r * (1 - t * 0.9)
        c = tuple(int(a + (b - a) * t * 0.55) for a, b in zip(colour, (255, 255, 255)))
        d.ellipse([(cx - rr - 2.6 * t) * q, (cy - rr - 3.0 * t) * q, (cx + rr - 2.6 * t) * q, (cy + rr - 3.0 * t) * q], fill=c + (255,))


def dot_strip():
    """Not played, open, or a fingertip behind one of twenty frets (on the note itself where there are none)."""
    q, w, h = 4, G.DOT_W, G.DOT_H
    out = Image.new("RGBA", (w, h * DOT))
    for f in range(1, DOT):
        im = Image.new("RGBA", (w * q, h * q), (0, 0, 0, 0))
        if f == 1:
            ImageDraw.Draw(im).ellipse([(20 - 11) * q, (h / 2 - 11) * q, (20 + 11) * q, (h / 2 + 11) * q], outline=T["finger"] + (255,), width=int(4.0 * q))
        else:
            k = f - 1
            ball(im, q, G.FRET[k] - panel.BEHIND * (G.FRET[k] - G.FRET[k - 1]), h / 2.0, 19.5, T["finger"])
        out.paste(im.resize((w, h), Image.LANCZOS), (0, f * h))
    return out


def fingertip():
    """What the touch pad shows: a ring of light where the string was plucked."""
    q, n = 4, 80
    im = Image.new("RGBA", (n * q, n * q), (0, 0, 0, 0))
    yy, xx = np.mgrid[0:n * q, 0:n * q] / float(q) - n / 2.0
    r = np.hypot(xx, yy)
    a = np.clip(.95 * np.exp(-((r - 25) / 2.8) ** 2) + .30 * np.exp(-((r - 25) / 8.0) ** 2) + .16 * (r < 25), 0, 1)
    c = np.array(T["touch"], np.float32)
    im = Image.fromarray(np.dstack([np.broadcast_to(c, a.shape + (3,)), a * 255]).astype(np.uint8), "RGBA")
    return im.resize((n, n), Image.LANCZOS)


def neck_strip():
    """The other fingerboard: with or without frets."""
    file = next(CHASSIS.glob("neck_*.png"))
    im = Image.open(file).convert("RGBA")
    out = Image.new("RGBA", (im.width, im.height * 2), (0, 0, 0, 0))
    out.paste(im, (0, im.height * int(file.stem[-1])))
    return out


def play_stage():
    x0, y0, x1, y1 = G.STAGE
    picture("fingerboard", asset("neck.png", neck_strip), 2, ID["fretless"], x0 + G.NECK[0], y0 + G.NECK[1])
    dots = asset("fingers.png", dot_strip)
    for s in range(4, 0, -1):
        picture("string %d" % s, asset("string_%d.png" % s, lambda: string_strip(s)), VIB, ID["v%d" % s], G.STRING_X, round(G.STRING_Y[4 - s] - G.STRING_H / 2 - 2))
    for s in range(4, 0, -1):
        picture("finger %d" % s, dots, DOT, ID["d%d" % s], x0, round(G.STRING_Y[4 - s] - G.DOT_H / 2))
    file = asset("touch.png", fingertip)
    kids.append(entry("play here", "XYPad", obj(("version", 1), ("xPositionHandle", handle(ID["platex"])), ("yPositionHandle", handle(ID["plate"])), ("image", file)),
                      rect(x0, y0, x1 - x0, y1 - y0), "No", "Show", "Always"))
    touch.append((len(tabs), "play here", x0, y0, x1 - x0, y1 - y0))
    im = assets[file]
    fg.alpha_composite(im, (int(x0 + norm(ID["platex"]) * (x1 - x0) - im.width / 2), int(y0 + (1 - norm(ID["plate"])) * (y1 - y0) - im.height / 2)))


# ---- the running light, the pictures of amps, cabinets and bodies ------------------------------------------------------------
def light_strip(n, w):
    h, q = G.HEAD_H, 3
    out = Image.new("RGBA", (n * w, h * (n + 1)), (0, 0, 0, 0))
    for f in range(n + 1):
        im = Image.new("RGBA", (n * w * q, h * q), (0, 0, 0, 0))
        d = ImageDraw.Draw(im)
        for k in range(n):
            on = k == f - 1
            cx = (k + .5) * w * q
            half = (w * .5 - 7) * q
            d.rounded_rectangle((cx - half, 4.5 * q, cx + half, (h - 4.5) * q), 2.5 * q, fill=T.get("light", T["key_on"]) + (255,) if on else (92, 84, 80, 255))
            if on:
                d.rounded_rectangle((cx - half - 4 * q, 1.5 * q, cx + half + 4 * q, (h - 1.5) * q), 5 * q, outline=T.get("light", T["key_on"]) + (110,), width=2 * q)
        out.paste(im.resize((n * w, h), Image.LANCZOS), (0, f * h))
    return out


def glow_strip():
    w, h = 390, G.HEAD_PART
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    g = np.exp(-(((xx - w / 2) / 150) ** 2 + ((yy - h * .55) / 60) ** 2))
    out = Image.new("RGBA", (w, h * 8), (0, 0, 0, 0))
    for f in range(8):
        a = np.clip(g * 74 * (f / 7.0) ** 1.2, 0, 255)
        out.paste(Image.fromarray(np.dstack([np.full_like(g, 255), np.full_like(g, 132), np.full_like(g, 44), a]).astype(np.uint8), "RGBA"), (0, f * h))
    return out


def frames_of(kind, n, size):
    """tools/chassis/<kind>_00.png ... one under the other; a second finish falls back on the first one's pictures."""
    def stack():
        out = Image.new("RGB", (size[0], size[1] * n))
        for k in range(n):
            im = Image.open(own if (own := CHASSIS / ("%s_%02d.png" % (kind, k))).exists() else Path(G.PICTURES) / own.name).convert("RGB")
            assert im.size == size, (kind, k, im.size)
            out.paste(im, (0, size[1] * k))
        return out
    return stack


def pictures(page):
    """panel.PICTURES: photographs that follow a parameter, laid over the plate: page -> [(parameter, file, how many, box)]."""
    for pid, file, n, (x, y, w, h) in getattr(panel, "PICTURES", {}).get(page, []):
        picture(file.split(".")[0], asset(file, frames_of(file.split(".")[0], n, (w, h))), n, ID[pid], x, y)


def scene(page):
    x, y = G.SCENE[:2]
    for pid, file, n, dy, h in panel.SCENE_PARAM.get(page, []):
        kind = file.split(".")[0]
        picture(kind, asset(file, frames_of(kind, n, (390, h))), n, ID[pid], x, y + dy)
        if kind in ("heads", "eras"):                               # the valves warm up with the sound
            picture("glow", asset("glow.png", glow_strip), 8, ID["glow"], x, y + dy + (h - G.HEAD_PART) * 3 // 5)


# ---- page plumbing ---------------------------------------------------------------------------------------------------------
def qmap(groups):
    q = {13 + c - 4 * r: v for c, col in enumerate(groups) for r, v in enumerate(col)}
    return Obj(("Q-Link %d" % n, q.get(n, -1)) for n in range(1, 17))


def build_page(name):
    global bg, fg, kids, lit
    bg = Image.open(CHASSIS / ("plate_%s.png" % name.lower())).convert("RGBA")
    assert bg.size == (G.W, G.H)
    if G.keys(name):
        lit = Image.open(CHASSIS / ("plate_%s_on.png" % name.lower())).convert("RGBA")
    if name == "PLAY" and "pickup" not in ID:                      # one picture behind the strings: part of the page
        bg.paste(Image.open(CHASSIS / "stage_00.png"), G.STAGE[:2])
    fg, kids = Image.new("RGBA", bg.size, (0, 0, 0, 0)), []
    keys(name)
    groove_switch(name)
    pictures(name)
    if name == "PLAY":
        play_stage()
        import gz_keybar
        gz_keybar.place(globals())
    if name in G.ROWS:
        w = G.STEP_OF[name]
        picture("light", asset("light%d.png" % w, lambda: light_strip(16, w)), 17, ID["songnow" if name == "SONG" else "stepnow"], G.GRID_X[name], G.HEAD_Y)
    if name == "SONG":
        for r in range(8):
            y = G.ROWS_Y + 62 * r + 8
            words("row %d root" % (r + 1), ID["c%dr" % (r + 1)], 54, y, 42, 44, 32, ink_at(54, y, 42, 44, T["ink"]))
            words("row %d type" % (r + 1), ID["c%dt" % (r + 1)], 97, y + 2, 78, 42, 25, ink_at(97, y, 78, 42, T["soft"]))
    scene(name)
    groups, boxes = [], []
    for _, (fx0, _, fx1, _), col in G.columns(name):
        for i, q in col:
            cell(i, q)
        groups.append([i for i, _ in col])
        boxes.append(rect(fx0 + 3, G.ROW0 - 3, fx1 - fx0 - 6, G.PITCH * (len(col) - 1) + G.CELL_H + 6))
    if name == "PLAY" and not groups:                              # no knob on the page, but the Q-Links go on doing what KNOBS shows
        groups = [ids for _, ids in panel.pages["KNOBS"]]
    num = len(tabs)
    tab, fn, sub = panel.TABS[num]
    file = "page_%d.png" % num
    assets[file] = bg.convert("RGB")
    tabs.append(obj(("version", 1), ("tabName", tab), ("fnKeyIndex", fn), ("fnKeySubIndex", sub),
                    ("componentDefinition", comp([], kids, argb(T["panel"]), bg_image=file)), ("qlinkBoundsData", boxes)))
    links.append(obj(("Tab", fn + 1), ("SubTab", sub + 1), ("Bank Direction", "Column"), ("Q-Links", qmap(groups))))
    im = bg.copy()
    im.alpha_composite(fg)
    im.convert("RGB").save(args.preview / ("%d-%s.png" % (num + 1, name)))
    return im


for name in G.PAGES:
    shot = build_page(name)
    if name == G.PAGES[0]:
        Image.open(CHASSIS / "tile.jpg").save(args.params.parent / "tile_art.png")

# ---- checks ---------------------------------------------------------------------------------------------------------------
for a in range(len(touch)):
    for b in range(a + 1, len(touch)):
        ta, na, ax, ay, aw, ah = touch[a]
        tb, nb, bx, by, bw, bh = touch[b]
        if ta == tb and ax < bx + bw and bx < ax + aw and ay < by + bh and by < ay + ah:
            sys.exit("touch areas overlap on page %d: %s / %s" % (ta + 1, na, nb))
placed = {n for _, n, *_ in touch} | {"Strings Across", "Strings Along"}
missing = [p[1] for p in panel.params[:panel.SOUND] if p[1] not in placed]
assert not missing, "not on any page: %s" % missing

total = 0
for name, im in assets.items():
    im.save(args.out / name, optimize=True)
    if not name.startswith("page_"):
        total += im.width * im.height * 4
print("skin: %d images, film strips and pictures unpack to %.1f MB (pages %.1f MB)" % (len(assets), total / 1e6, len(tabs) * G.W * G.H * 4 / 1e6))

strings = [obj(("key", handle(p["index"])), ("value", p["choices"])) for p in P if p["choices"] and panel.params[p["index"]][6] == "choice"]
info = obj(("version", 1), ("type", "CompleteDescription"))
tui = obj(("version", 1), ("componentDefinitions", obj(("version", 2), ("importFiles", []),
                                                       ("localComponentDefinitions", [obj(("key", k), ("value", v)) for k, v in defs.items()]))),
          ("replacementStrings", strings), ("info", info), ("tabs", tabs))
q = obj(("version", 4), ("info", info), ("Screen Mode Q-Links", obj(("version", 4), ("map", links))),
        ("Program Mode Q-Links", qmap([[ID[k] for k in col] for col in panel.PROGRAM_KNOBS])))
for fn, data in (("TUI", obj(("pageData", tui))), ("Q-Links", q)):
    (args.out / (fn + ".json")).write_text(dump_json(data) + "\n", encoding="utf-8")
