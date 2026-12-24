"""Bassz's factory programs. python tools/bank.py [--level | --check]   (see bz_bank.py)"""
import panel
from bz_bank import P, main

FUNK = dict(pickup="Big Hum", balance=10, amp="Silver 400", cab="4x10 Horn")
PROGRAMS = [
    # ---- played by the grooves
    P("Ash And Maple", groove="Pocket", prog="I V vi IV"),
    P("Basement Hits", groove="Soul Stroll", strings="Flatwound", tone=28, amp="Flip Top", cab="1x15 Flip Top", palm=22, key="Eb", prog="Soul", pluckpos=68),
    P("Thumb Funk", groove="Slap And Pop", hand="Slap + Pop", tone=92, gain=34, key="E", prog="Dorian", comp=55, middle=40, plow=2, phigh=3, clean=35, **FUNK),
    P("Double Thumb", groove="Thumb Sixteens", hand="Slap + Pop", tone=95, gain=30, key="E", prog="Two Modes", comp=60, middle=35, phigh=4, clean=45, action=38, **FUNK),
    P("Disco Octaves", groove="Octave Disco", hand="Pick", palm=24, amp="Silver 400", cab="4x10 Horn", gain=36, key="A", prog="Minor Loop", tone=74),
    P("Finger Funk", groove="Funk One", pickup="Twin Single", balance=88, tone=78, amp="Silver 400", cab="4x10 Horn", growl=62, key="Bb", prog="Dorian", ghosts=72),
    P("Pick Rock", groove="Rock Drive", hand="Pick", amp="Big Iron 300", cab="8x10 Fridge", gain=62, tone=88, key="A", prog="Rock", growl=60),
    P("Punk Downstrokes", groove="Eighths", hand="Pick", amp="Brit Bass", cab="2x12 Brit", gain=70, tone=92, key="E", prog="Power", pluckpos=34),
    P("Iron Gallop", groove="Gallop", soft=20, tone=95, amp="Brit Bass", cab="8x10 Fridge", gain=54, action=32, growl=75, key="E", prog="Power", middle=62),
    P("One Drop", groove="Reggae Drop", hand="Thumb", strings="Flatwound", tone=8, amp="Flip Top", cab="2x15 Yard Box", key="A", prog="Minor Loop", thump=66),
    P("Sound System", groove="Dub Weight", hand="Thumb", tone=4, amp="Studio Clean", cab="2x15 Yard Box", key="G", prog="Minor Loop", plow=3, thump=72, palm=30, sustain=60),
    P("Neo Soul", groove="Neo Soul", pickup="Soap Bar", balance=40, tone=44, amp="Studio Clean", cab="1x12 Studio", key="Eb", prog="ii V I", swing=22, lay=12, strings="Halfwound", clean=40),
    P("Boom Bap Crate", groove="Boom Bap", hand="Thumb", tone=14, strings="Flatwound", age=70, amp="Tweed Bass", cab="1x15 Flip Top", gain=56, key="D", prog="Lo-Fi Loop", swing=30, lay=16),
    P("Trap Slide Eight", groove="Trap Slide", hand="Thumb", strings="Rubber", sustain=100, tone=60, amp="Growl Box", cab="1x18 Folded", gain=62, tuning="Drop C", key="C", prog="Drift", glide=65, octave=-1),
    P("House Offbeat", groove="House Offbeat", pickup="Mudbucker", tone=52, amp="Studio Clean", cab="1x18 Folded", key="F", prog="Minor Loop", palm=35, comp=60),
    P("Afro Skip", groove="Afro Skip", pickup="Twin Single", balance=60, tone=66, palm=28, amp="Silver 400", cab="4x10 Horn", key="G", prog="I IV V IV", ghosts=75),
    P("Boogie Down", groove="Boogie", amp="Tweed Bass", cab="4x10 Tweed", gain=60, tone=70, key="A", prog="12 Bar Blues"),
    P("Honky Two", groove="Country Two", hand="Pick", palm=38, pickup="Lipstick", tone=62, amp="Tweed Bass", cab="1x15 Flip Top", key="C", prog="I IV V IV", soft=60),
    P("Chorus Line Eights", groove="Sixteenth Push", hand="Pick", palm=52, pickup="Toaster", balance=55, tone=76, amp="Studio Clean", cab="Rotor", key="B", prog="vi IV I V", wild=62),
    # ---- walking
    P("Electric Walk", play="Walk", wstyle="Walking", strings="Flatwound", tone=32, amp="Flip Top", cab="1x15 Flip Top", key="F", prog="Jazz Blues", song="On Held", swing=45),
    P("Fusion Fretless", play="Walk", wstyle="Broken", fretless="Fretless", pickup="Twin Single", balance=92, tone=70, growl=80, amp="Studio Clean", cab="1x12 Studio", key="C", prog="Falling Fifths", song="On Held", clean=50, vib=18, soft=62),
    # ---- under your fingers
    P("Finger Bass", play="Notes"),
    P("Flat Thump", play="Notes", hand="Thumb", strings="Flatwound", tone=16, amp="Flip Top", cab="1x15 Flip Top", palm=16),
    P("Singing Fretless", play="Notes", fretless="Fretless", pickup="Twin Single", balance=95, tone=68, growl=85, action=42, amp="Studio Clean", cab="1x12 Studio", clean=55, vib=24, fingering="Slide", glide=30, comp=50),
    P("Bright Slap", play="Notes", hand="Slap + Pop", tone=95, gain=30, comp=58, phigh=4, plow=3, middle=34, clean=45, **FUNK),
    P("Glass Tapping", play="Notes", hand="Tapping", fingering="Double Stops", pickup="Soap Bar", balance=45, tone=88, amp="Studio Clean", cab="4x10 Horn", octave=0, comp=62, clean=60),
    P("Straight Wire", play="Notes", ampon="Off", tone=74, comp=30),
    P("Big Iron", play="Notes", hand="Pick", amp="Big Iron 300", cab="8x10 Fridge", gain=72, tone=90, growl=66),
    P("Growler", play="Notes", pickup="Twin Single", balance=100, tone=90, amp="Growl Box", cab="4x10 Tweed", gain=72, growl=82, action=36),
    P("Hollow Violin", play="Notes", hand="Pick", strings="Flatwound", pickup="Toaster", balance=8, tone=46, amp="Porch Amp", cab="2x12 Brit", palm=30, soft=66),
    P("Eight Foot Chords", play="Notes", fingering="Double Stops", tuning="Piccolo", octave=0, pickup="Lipstick", balance=50, tone=80, amp="Studio Clean", cab="Rotor", air=30, sustain=80),
    P("Low B Doom", play="Notes", tuning="Low B", hand="Pick", pickup="Mudbucker", tone=90, amp="Woolly Fuzz", cab="8x10 Fridge", gain=78, sustain=85),
    P("Woolly", play="Notes", amp="Woolly Fuzz", cab="8x10 Fridge", gain=66, tone=80, clean=35),
    P("Endless E", play="Notes", drone=78, sustain=90, amp="Big Iron 300", cab="4x10 Horn", gain=60, fingering="Slide", glide=48, tone=70),
    # ---- the strange ones
    P("Club Next Door", groove="House Offbeat", amp="Studio Clean", cab="Club Next Door", key="F", prog="Minor Loop", wild=70, pickup="Mudbucker"),
    P("Car Trunk", groove="Trap Slide", hand="Thumb", amp="Growl Box", cab="Car Trunk", tuning="Drop D", key="D", prog="Drift", wild=60, sustain=90),
    P("Shipping Tube", groove="Afro Skip", amp="Tweed Bass", cab="Shipping Tube", key="E", prog="Dorian", wild=75, tone=80),
    P("Pocket Radio", groove="Soul Stroll", amp="Porch Amp", cab="Pocket Radio", key="C", prog="I vi IV V", wild=45),
    P("Fish Tank", groove="Harmonic Bells", amp="Studio Clean", cab="Fish Tank", key="D", prog="Drift", wild=70, sustain=90, tone=80),
    P("Toy Robot", groove="Octave Disco", hand="Pick", amp="Dying Battery", cab="Toy Robot", key="A", prog="Minor Loop", wild=60, octave=0),
    P("Dying Battery", play="Notes", amp="Dying Battery", cab="Torn Cone", gain=66, tone=70),
    P("Piano Wire", play="Notes", strings="Piano Wire", stiff=70, hand="Tapping", ampon="Off", sustain=85, tone=95, octave=0),
    P("Rubber Band", play="Notes", strings="Rubber", hand="Pick", action=20, growl=90, amp="Porch Amp", cab="1x10 Practice", fingering="Slide", glide=22),
]

if __name__ == "__main__":
    main(panel.root, PROGRAMS, "volume")
