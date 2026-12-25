# GreasyCratez Bassz 0.2.0

![Bassz](docs/screenshots/bassz.png)

An electric bass with its amplifier, for Akai MPC standalones. The strings are a physical model, not samples, and they really touch the frets:
pluck hard and they clank, slap and they crack, take the frets out and they sing. Eight basses whose pickups slide along the body, ten amps,
twenty cabinets (from an 8x10 Fridge to a Car Trunk, a Shipping Tube and the Club Next Door), forty-three programs.

## Playing the keyboard by hand

The four **KEYS** buttons at the top of PLAY say what a key is. They are touch buttons (no Q-Link), saved with the project, and choosing another
program leaves them alone. With CHORD, STRINGS or NOTES no pattern or song runs: a key sounds at once, and every key plays.

| KEYS | What a key does |
|---|---|
| PADS | the sixteen pads below, repeated over the keyboard: chords that start the groove or the walk, single strokes, single notes. This is how it always worked, and how it starts |
| CHORD | the chord in the box beside the buttons, with **this key as its root**, moving up the neck as you go up. It is a bass chord: the root with a seventh or octave and a third above it. Touch the box to choose the chord, or tap a chord pad on the screen to use its kind. *In Key* gives each key the chord that belongs to Key and Scale (HAND page) |
| STRINGS | the keys are the strings of one chord. **From C3 up**: C D E F are the four strings, low to high; black keys, G and A are two strings together; Bb and B are all four, down and up. Each octave higher is the same chord further up the neck. **Below C3**, C to G choose chords 1 to 8 (and pluck its root), G# and A are the two low strings, Bb and B strokes |
| NOTES | every key is its own note |

Notes are named as on the MPC (note 36 = C2, note 48 = C3). A sustain pedal holds what you play in these three modes; so does **Hold** on the HAND page.

## Playing it on an MPC

Load it on a track, open a pad or keyboard screen, and hold **one** pad:

| Notes (from C2, note 36) | What they do |
|---|---|
| 1 to 8 | the eight chords. Hold one: the bass keeps going under it, in time with the MPC |
| 9 to 13 | root, third, fifth, seventh, octave of the chord you last chose |
| 14 | the lead-in to the next root |
| 15 | a dead note |
| 16 | the root, slid into |

The same sixteen repeat all over the keyboard. **Keys** (HAND page) can also give every key the chord of a scale, or read real chords you hold.
**Just want to play the bass?** Touch **GROOVE ON** at the top of the PLAY or GROOVE page so it reads **GROOVE OFF**: every key is then its own note and no groove, walk or song
starts, whatever Play and Song say. It is a touch button only (no Q-Link), it is saved with the project, and choosing another program leaves it as you set it.
Touch it again and the keys start the groove as before (if Play is on *Notes*, it moves to *Groove*).

Playing by hand (GROOVE OFF, or **Play** on *Notes*): double stops, one note, hammer-ons or slides, with the pitch wheel for bends and the mod wheel for vibrato.

- **Play** = *Groove*: sixteen steps that name notes by their place in the chord (root, fifth, octave, lead-in, ghost ...), so one groove fits every chord. Twenty-four are ready; change any step on GROOVE and TOUCH.
- **Play** = *Walk*: a bass player who makes up the line. Eight styles, 32 takes of each, or a new one on every round.
- **Song**: up to eight chords over sixteen steps; one held pad is a whole tune.
- **PLAY page**: the eight chords and the strings, nothing else. The strings are close to life size (49 mm from the lowest to the highest on a 7 inch screen): touch one to pluck it where you touch, slide along it to slide.
- **KNOBS page**: press the PLAY key again. Sixteen knobs; the Q-Links turn the same ones while PLAY is open.
- **Right hand**: Fingers, Pick, Slap + Pop, Thumb, Tapping.

## Status (honest)

- **0.2.1** (2026-12-25). Tested on an MPC Key 61 with MPC OS 3.11. Not tried on a 64-bit (Gen2) MPC.
- The programs were written from how the engine works and levelled by measurement.
- Tests (`tests/`): tuning, silence after loading, the groove button, a touch on the drawn neck plays the string and fret under it, grooves and walking lines on the beat at any block size, every program sounds, stays in range and ends, random
  use at 44.1 / 48 / 96 kHz with blocks of 1 to 512, no memory allocation while playing. Host simulator: no failures.
- CPU on the PC, one core: about 2.8 %, amp included. An MPC is several times slower; no CPU figure has been taken on the hardware.

## Good to know

- **Amp Power** off leaves the bare bass, for amps and pedals of your own.
- No MPE: slides, bends and vibrato work from the wheels, the knobs and the drawn neck.

## Where the sound comes from

Everything is written for this family (MIT). No samples, no captured impulses, no code copied. What we read to get there:

- strings that touch frets: E. Rank and G. Kubin, [A waveguide model for slapbass synthesis](https://www2.spsc.tugraz.at/people/franklyn/ICASSP97/pdf/author/ic970443.pdf), ICASSP 1997
- the waveguide literature from CCRMA; the stick-slip friction curve of McIntyre, Schumacher and Woodhouse (1983) for the bow

Pickup places, string stiffness, amp and cabinet curves are our own estimates of types, not measurements of products. The names describe types;
this plugin is not connected with or endorsed by any maker.

## Install

Copy the folder `GreasyCratez - VST - Bassz` into the `VST2 Plugins` folder of a drive in your MPC. Needs MPC OS 3.10.1 or later and
Preferences > Enhancements (Beta) > Enable Enhancements and External Plugin Support. It is an instrument, so it does not run on the MPC Sample.

## Build

`python tools/build_all.py` inside the MPC Plugin SDK 1.2 (`<sdk>/plugins/Bassz`): tests, both ARM builds, skin, host simulator, previews, zip.
The `gz_*` and `bz_*` files are shared by the guitars and basses. MIT, copyright 2026 GreasyCratez. Fonts: Barlow and Titillium Web (OFL).

## Changes

- **0.2.1** (2026-12-25): fixes a high whistle (a G, about 392 Hz) that could build up in the Air room while you play, and the chord list of the KEYS buttons shows its names on screen again (it was blank).
- **0.2.0** (2026-12-23): first public release; big strings on PLAY, the KNOBS page, the GROOVE ON / OFF button and the KEYS buttons.

## Contact

Found a bug? Open an issue here with the plugin version, your MPC model and MPC OS version.
Anything else: [support@greasy.wtf](mailto:support@greasy.wtf). New releases and announcements:
[Discord](https://greasy.wtf/discord). Made something with it? We love being tagged:
[X @GreasyCratez](https://x.com/GreasyCratez) · [Instagram @greasy.wtf](https://instagram.com/greasy.wtf) ·
[Reddit u/GreasyCratez](https://www.reddit.com/user/GreasyCratez/),
or post it in #show-and-tell on [Discord](https://greasy.wtf/discord).
All GreasyCratez plugins: [greasy.wtf/cratez](https://greasy.wtf/cratez).

## Licence

MIT, Copyright (c) 2026 GreasyCratez. Fonts: Barlow Semi Condensed and Titillium Web (SIL Open Font License, see
`tools/fonts/`).
