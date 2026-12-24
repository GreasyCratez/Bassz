// Written by tools/panel.py: do not edit. r root, 3 5 7 8 the chord's tones, l the fifth below, a leads to the next root,
// x a dead note, - stops, . lets ring; A accent, s slide, h hammer, p pop, o harmonic.
#pragma once
#include "bz_player.h"
static const gz::Groove kGrooves[] = {
    { "Pocket", "r..r..5.r.x.8.7.", "A.......A...A.h.", 16, 1 },
    { "Eighths", "r.r.r.r.r.r.r.r.", "A.......A.......", 16, 1 },
    { "Soul Stroll", "r..rx5.8r.x35.a.", "A......A....h...", 16, 1 },
    { "Octave Disco", "r.8.r.8.r.8.r.8.", "A...A...A...A...", 16, 1 },
    { "Funk One", "r-xr-x8-xr-57-8-", "A.....A.......h.", 16, 1 },
    { "Slap And Pop", "r.x8.xr.x8r.x87.", "A..p....Ap...p..", 16, 1 },
    { "Thumb Sixteens", "rxr8xr8xrxr8x787", "A..p..p.A..p.p.p", 16, 1 },
    { "Reggae Drop", "-...r.r-..3.5.-.", "....A.....A.....", 16, 1 },
    { "Dub Weight", "r..-....r.r-5..-", "A.......A...A...", 16, 1 },
    { "Long Root", "r...............", "A...............", 16, 1 },
    { "Rock Drive", "r.rrr.r.r.rrr.r5", "A...A...A...A...", 16, 1 },
    { "Gallop", "r.rrr.rrr.rrr.rr", "A...A...A...A...", 16, 1 },
    { "Half Time", "r.....x.5...r.a.", "A.......A...A.s.", 16, 1 },
    { "Trap Slide", "r.......-.r...8.", "A.........A...s.", 16, 1 },
    { "Boom Bap", "r..r.-...xr.5.-.", "A..A......A.....", 16, 1 },
    { "Neo Soul", "r.....x87.5..x3a", "A......Ah.s....h", 16, 1 },
    { "Afro Skip", "r..5..8.r..5.7..", "A.....A.A.......", 16, 1 },
    { "Tumbao", "...5..8....5..8.", "...A..A....A..A.", 16, 1 },
    { "House Offbeat", "..r...r...r...r.", "..A...A...A...A.", 16, 1 },
    { "Boogie", "r.3.5.7.8.7.5.3.", "A.......A.......", 16, 1 },
    { "Country Two", "r.......l.....a.", "A.......A.......", 16, 1 },
    { "Sixteenth Push", "rrrrrrrrrrrrrrrr", "A...A...A...A...", 16, 1 },
    { "Broken Beat", "r..x.r..5.x8..r.", "A....A.....A..s.", 16, 1 },
    { "Harmonic Bells", "r...8...5...8.3.", "A...o...o...o.o.", 16, 1 },
};
constexpr int kGrooveCount = (int)(sizeof kGrooves / sizeof kGrooves[0]);
