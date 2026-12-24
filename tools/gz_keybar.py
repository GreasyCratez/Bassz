"""gz_keybar.py - the KEYS buttons in the header of PLAY (Acousticz, Electricz, Bassz, Uprightz).

Four buttons say what a key of the keyboard is (PADS, CHORD, STRINGS, NOTES); the box beside them is the chord that CHORD
puts on every key (touch it for the list). Touch only, on no Q-Link. The painter prints "KEYS" in front of them; the faces are
cut from the rendered chord pads, so they are the same material. Master copy: GreasyCratez-Handbook/shared/guitar/tools.
"""
import panel
from PIL import Image, ImageDraw

NAMES = ["PADS", "CHORD", "STRINGS", "NOTES"]
Y, H = 2, 53


def layout():
    """x of the first button, width of a button, the chord box (x, width)."""
    if any(p[0] == "grooveon" for p in panel.params):              # the groove switch stands on the right of them
        return 370, 107, (806, 112)
    return 478, 112, (934, 160)


def label_x():
    return layout()[0] - 12


def place(g):
    """g: the skin script's globals()."""
    ID, T, G, P, fg, kids, assets = (g[k] for k in ("ID", "T", "G", "P", "fg", "kids", "assets"))
    mode, chord = ID["keymode"], ID["keychord"]
    paint = g.get("gz_paint") or g["bz_paint"]
    x0, w, (cx, cw) = layout()

    def face(on, width, words):
        pad = Image.open(g["CHASSIS"] / ("plate_play_on.png" if on else "plate_play.png")).convert("RGB").crop((G.PAD_X, G.PAD_Y, G.PAD_X + G.PAD_W, G.PAD_Y + G.PAD_H))
        e, kw, kh = 9, width - 6, H - 9                            # e: the rim that keeps its size
        key = Image.new("RGB", (kw, kh))
        xs = [(0, e, 0, e), (40, G.PAD_W - e, e, kw - e), (G.PAD_W - e, G.PAD_W, kw - e, kw)]
        ys = [(0, e, 0, e), (36, G.PAD_H - e - 4, e, kh - e - 4), (G.PAD_H - e - 4, G.PAD_H, kh - e - 4, kh)]
        for a, b, u0, u1 in xs:
            for c, d, v0, v1 in ys:
                key.paste(pad.crop((a, c, b, d)).resize((u1 - u0, v1 - v0), Image.BICUBIC), (u0, v0))
        q = 4
        plate = Image.new("RGBA", (width * q, H * q), (0, 0, 0, 0))
        ImageDraw.Draw(plate).rounded_rectangle((0, 0, width * q - 1, H * q - 1), 9 * q, fill=tuple(T.get("plate", (T["frame"],))[0]) + (255,))
        out = plate.resize((width, H), Image.LANCZOS)
        out.paste(key, (3, 4))
        d = ImageDraw.Draw(out)
        if words is None:                                          # the chord box: its value is live, this is only the arrow
            m = Image.new("L", (16 * q, 10 * q), 0)
            ImageDraw.Draw(m).polygon([(0, 0), (16 * q - 1, 0), (8 * q, 10 * q - 1)], fill=255)
            out.paste(tuple(T["pad_ink"]), (width - 27, 22), m.resize((16, 10), Image.LANCZOS))
            return out
        size = next(s for s in (24, 23, 22) if paint.width(words, s, 1.0) <= width - 16)
        f, x = paint.font(size, "semi", 1), (width - paint.width(words, size, 1.0)) / 2.0
        for c in words:
            d.text((x, 3 + kh / 2.0), c, font=f, fill=tuple(T["pad_ink"]), anchor="lm")
            x += f.getlength(c) + 1.0
        return out

    now = int(round(g["norm"](mode) * (len(NAMES) - 1)))
    def button(name, x, width, number, words):
        off, on = (g["asset"]("keys_%s_%s.png" % (name, s), lambda k=k: face(k, width, words)) for k, s in enumerate(("off", "on")))
        kids.append(g["entry"]("keys " + name, "Button", g["button_data"](on, off, number, len(NAMES)), g["rect"](x, Y, width, H), "No", "Show", "Always",
                               remap=[("Data", g["handle"](mode))]))
        fg.alpha_composite(assets[on if now == number else off], (x, Y))

    for k, words in enumerate(NAMES):
        button(words.lower(), x0 + w * k, w - 4, k, words)
        g["touch"].append((len(g["tabs"]), "keys " + words, x0 + w * k, Y, w - 4, H))
    strip = Image.new("RGBA", (cw, H * len(NAMES)))                # the chord box: a picture, lit with CHORD; the menu on top of it takes the touch
    for k in range(len(NAMES)):
        strip.paste(face(k == 1, cw, None), (0, H * k))
    g["asset"]("keys_chord_box.png", lambda: strip)
    g["picture"]("keys chord box", "keys_chord_box.png", len(NAMES), mode, cx, Y)
    g["defs"]["menu overlay"] = g["overlay_component"]("MenuOverlay", g["menu_overlay_data"](), "ff1a1c1c")
    g["defs"]["chord menu"] = g["comp"]([g["action"]("Mouse Down", "Show Overlay", "Data", "menu overlay"), g["action"]("Enter Pressed", "Show Overlay", "Data", "menu overlay")],
                                        [g["entry"]("value", "Label", g["value_label"](T["pad_ink"], 28), g["rect"](14, 3, cw - 42, H - 9), "No", "Show", "Always")], "00000000")
    kids.append(g["entry"]("key chord", "chord menu", g["obj"](("version", 1), ("handleName", "Data")), g["rect"](cx, Y, cw, H), "Yes", "Hide", "Always",
                           remap=[("Data", g["handle"](chord))]))
    for c in panel.params[chord][7]:
        assert g["ttf"](28).getlength(c) <= cw - 42, "too wide for the chord box: " + c
    ImageDraw.Draw(fg).text((cx + 14, Y + 1 + H / 2.0 - 2), P[chord]["display"], font=g["ttf"](28), fill=tuple(T["pad_ink"]), anchor="lm")
    g["touch"].append((len(g["tabs"]), "key chord", cx, Y, cw, H))
