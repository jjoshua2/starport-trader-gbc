/* Original music for Starport Trader. SPDX-License-Identifier: GPL-2.0-or-later
 * Each bar reads left to right in four beats. Pulse 1 gets sixteenths.
 * Wave bass plays even steps, pulse 2 answers on odd steps (quiet plucks).
 * H sustains, R releases, P is a softer passing note. Last field selects drums.
 */
enum {
    H, R,
    C2, Cs2, D2, Eb2, E2, F2, Fs2, G2, Ab2, A2, Bb2, B2,
    C3, Cs3, D3, Eb3, E3, F3, Fs3, G3, Ab3, A3, Bb3, B3,
    C4, Cs4, D4, Eb4, E4, F4, Fs4, G4, Ab4, A4, Bb4, B4,
    C5, Cs5, D5, Eb5, E5, F5, Fs5, G5, Ab5, A5, Bb5, B5
};
#define P(n) (64u + (n))

/* Round 2048 - 131072 / f once, with A4 = 440 Hz. Wave indexes
 * one octave higher since its 32-sample period is twice as long. */
static const uint16_t periods[] = {
    0, 0,
    44, 157, 263, 363, 457, 547, 631, 711, 786, 856, 923, 986,
    1046, 1102, 1155, 1205, 1253, 1297, 1339, 1379, 1417, 1452, 1486, 1517,
    1547, 1575, 1602, 1627, 1650, 1673, 1694, 1714, 1732, 1750, 1767, 1783,
    1798, 1812, 1825, 1837, 1849, 1860, 1871, 1881, 1890, 1899, 1907, 1915
};

typedef struct {
    uint8_t lead[16], bass[8], reply[8], rhythm;
} STBar;

enum { AIR, GLINT, LOUNGE, SKIP, BREAK, DRIVE, FILL, CHASE, RUSH, SIGNAL, MARCH };
enum { _, K, S, T, O, L };
/* Kick, snare, tick, open hat and low tom. */
static const uint8_t drums[][16] = {
    {_,_,_,_,  _,_,_,_,  _,_,_,_,  _,_,_,_},
    {_,_,_,_,  _,_,T,_,  _,_,_,_,  _,_,O,_},
    {K,_,T,_,  S,_,_,K,  _,_,T,_,  S,_,T,_},
    {K,_,_,T,  S,_,T,_,  _,K,_,_,  S,_,_,T},
    {K,_,_,_,  _,_,T,_,  S,_,_,_,  _,_,O,_},
    {K,_,T,_,  S,_,O,_,  K,_,T,K,  S,_,O,_},
    {K,_,T,_,  S,_,_,K,  _,_,L,_,  S,L,_,S},
    {K,_,T,K,  S,_,K,_,  K,_,T,K,  S,_,O,_},
    {K,T,_,K,  S,_,K,T,  _,K,T,_,  S,_,L,S},
    {L,_,_,_,  _,_,T,_,  _,_,_,_,  L,_,_,_},
    {K,_,_,_,  S,_,_,S,  K,_,T,_,  S,_,S,S}
};

/* Beacon Rising • the boot call opens out into a D minor ninth. */
static const STBar title[] = {
    {{D4,H,H,A4,  H,H,E5,H,  H,H,D5,H,  P(C5),H,A4,H},
     {D2,H,  A2,D3,  H,A2,  C3,A2}, {A3,D4,  F4,A4,  C5,A4,  F4,D4}, DRIVE},
    {{F4,H,H,H,  A4,H,C5,H,  H,H,H,G4,  H,H,P(E4),H},
     {Bb2,H,  F3,H,  A2,H,  F3,H}, {D4,R,  A4,F4,  R,D4,  F4,A4}, LOUNGE},
    {{G4,H,H,D5,  H,H,B4,H,  H,A4,H,H,  G4,H,P(D4),H},
     {G2,H,  D3,G3,  H,D3,  B2,H}, {B3,D4,  G4,A4,  B4,G4,  D4,B3}, DRIVE},
    {{E4,H,H,H,  H,H,R,R,  A4,H,G4,H,  E4,H,P(C4),H},
     {C3,H,  G2,C3,  H,G2,  A2,C3}, {G3,C4,  E4,G4,  R,E4,  G4,R}, FILL},
    {{D4,H,H,A4,  H,H,E5,H,  H,H,F5,H,  E5,H,C5,H},
     {D2,H,  A2,D3,  H,A2,  C3,A2}, {F3,A3,  D4,F4,  A4,D5,  A4,F4}, DRIVE},
    {{D5,H,H,H,  H,H,P(A4),H,  C5,H,A4,H,  H,H,R,R},
     {Bb2,H,  F3,Bb2,  H,A2,  F3,H}, {F3,Bb3,  D4,A4,  R,F4,  D4,A3}, SKIP},
    {{B4,H,H,G4,  H,H,D5,H,  H,H,A4,H,  B4,H,G4,H},
     {G2,H,  D3,G3,  H,D3,  G2,B2}, {D4,G4,  B4,R,  D4,G4,  B4,R}, DRIVE},
    {{A4,H,H,H,  R,R,E4,H,  Cs4,H,E4,H,  A4,H,P(Cs5),H},
     {A2,H,  E3,A2,  H,E3,  Cs3,E3}, {E4,A4,  R,D4,  Cs4,R,  E4,R}, FILL},
    /* Bridge • move the hook to the bass and leave the upper register open. */
    {{F5,H,H,H,  H,H,R,R,  R,R,C5,H,  A4,H,P(G4),H},
     {F2,H,  C3,H,  G3,H,  F3,C3}, {A3,R,  C4,R,  A4,G4,  R,C4}, BREAK},
    {{E5,H,H,H,  D5,H,H,H,  R,R,R,R,  G4,H,A4,H},
     {C3,H,  G2,H,  D3,H,  C3,G2}, {E4,R,  G4,R,  E5,D5,  C5,G4}, GLINT},
    {{B4,H,H,H,  H,H,A4,H,  G4,H,H,H,  D4,H,G4,H},
     {G2,H,  D3,H,  A3,H,  G3,D3}, {B3,D4,  R,G4,  R,B4,  R,A4}, BREAK},
    {{A4,H,H,H,  H,H,R,R,  R,R,R,R,  P(E4),H,P(A4),H},
     {D3,H,  A2,H,  C3,H,  A2,H}, {F4,A4,  D5,E5,  F5,E5,  D5,A4}, GLINT},
    {{D5,H,H,A4,  H,H,F5,H,  H,E5,H,H,  D5,H,A4,H},
     {Bb2,H,  F3,Bb2,  H,F3,  A2,H}, {F3,Bb3,  D4,F4,  R,D4,  F4,A4}, DRIVE},
    {{C5,H,H,G4,  H,H,E5,H,  H,D5,H,H,  C5,H,G4,H},
     {C3,H,  G2,C3,  H,G2,  E3,H}, {G3,C4,  E4,G4,  R,E4,  G4,C5}, DRIVE},
    {{A4,H,H,H,  D5,H,E5,H,  H,H,P(D5),H,  Cs5,H,A4,H},
     {A2,H,  E3,H,  A2,H,  E3,Cs3}, {E4,A4,  R,D4,  E4,R,  Cs4,E4}, MARCH},
    {{D5,H,H,H,  H,H,H,H,  R,R,R,R,  A3,H,P(C4),H},
     {D3,H,  A2,H,  D2,H,  R,A2}, {F4,R,  A4,D5,  R,A4,  F4,R}, FILL},
};

/* Blue Hour on Pier Nine • unhurried, syncopated electric piano over walking bass. */
static const STBar dock[] = {
    {{R,R,A3,H,  D4,H,H,P(E4),  F4,H,H,H,  R,R,A4,H},
     {D2,H,  H,A2,  H,D3,  F3,H}, {R,A3,  F4,R,  E4,R,  C4,A3}, LOUNGE},
    {{B4,H,H,H,  P(A4),H,G4,H,  H,H,R,R,  D4,H,P(E4),H},
     {G2,H,  D3,G3,  H,D3,  G2,H}, {R,D4,  G4,R,  B4,R,  A4,D4}, SKIP},
    {{G4,H,H,E4,  H,H,R,R,  R,R,D4,H,  E4,H,P(G4),H},
     {C3,H,  H,G2,  H,C3,  E3,H}, {G3,R,  E4,R,  G4,R,  E4,C4}, LOUNGE},
    {{A4,H,H,H,  H,H,P(G4),H,  R,R,R,R,  R,R,P(C4),H},
     {F2,H,  C3,F3,  H,C3,  H,R}, {R,F4,  C4,R,  A4,R,  G4,C4}, BREAK},
    {{D4,H,H,F4,  H,H,A4,H,  C5,H,H,H,  P(A4),H,F4,H},
     {Bb2,H,  H,F3,  H,Bb2,  D3,H}, {R,D3,  D4,R,  F4,R,  D4,A3}, LOUNGE},
    {{E4,H,H,H,  R,R,C4,H,  H,H,G4,H,  A4,H,P(C5),H},
     {A2,H,  E3,A2,  H,A3,  E3,H}, {C4,R,  E4,R,  G4,R,  C5,E4}, SKIP},
    {{Bb4,H,H,A4,  H,H,G4,H,  R,R,D4,H,  F4,H,G4,H},
     {G2,H,  H,D3,  H,G3,  G2,H}, {R,D4,  F4,R,  G4,R,  F4,D4}, LOUNGE},
    {{E4,H,H,H,  Cs4,H,H,H,  R,R,R,R,  R,R,R,R},
     {A2,H,  E3,A2,  H,H,  E3,H}, {Cs4,R,  E4,R,  A4,R,  E4,Cs4}, GLINT},
    /* B • float over a slower backbeat, then answer the first phrase an octave up. */
    {{C5,H,H,H,  A4,H,H,H,  R,R,R,R,  P(G4),H,A4,H},
     {F2,H,  H,H,  C3,H,  F3,H}, {C4,R,  F4,R,  G4,R,  A4,F4}, BREAK},
    {{G4,H,H,H,  H,H,R,R,  R,R,R,R,  P(D4),H,E4,H},
     {C3,H,  H,H,  G2,H,  E3,H}, {C4,R,  E4,R,  G4,R,  D4,C4}, GLINT},
    {{F4,H,H,A4,  H,H,D5,H,  H,H,H,H,  P(C5),H,A4,H},
     {D2,H,  A2,H,  D3,H,  A2,H}, {A3,R,  F4,R,  A4,R,  E4,C4}, BREAK},
    {{G4,H,H,H,  E4,H,H,H,  R,R,R,R,  R,R,R,R},
     {A2,H,  H,H,  E3,H,  A3,H}, {C4,R,  E4,R,  G4,R,  C5,E4}, AIR},
    {{R,R,A4,H,  D5,H,H,P(C5),  A4,H,H,H,  R,R,F4,H},
     {Bb2,H,  H,F3,  H,Bb2,  D3,H}, {R,D3,  A3,R,  D4,R,  F4,A3}, SKIP},
    {{G4,H,H,H,  B4,H,D5,H,  H,H,R,R,  P(B4),H,G4,H},
     {G2,H,  D3,G3,  H,D3,  G2,H}, {R,D4,  G4,R,  B4,R,  A4,D4}, LOUNGE},
    {{Bb4,H,H,H,  A4,H,G4,H,  H,H,D4,H,  P(F4),H,G4,H},
     {G2,H,  H,D3,  H,G3,  G2,H}, {R,D4,  F4,R,  G4,R,  F4,D4}, SKIP},
    {{A4,H,H,H,  R,R,E4,H,  Cs4,H,H,H,  R,R,R,R},
     {A2,H,  E3,A2,  H,E3,  H,R}, {Cs4,R,  E4,R,  A4,R,  E4,Cs4}, FILL},
    /* C • a sparse night shift, then the beacon pickup returns. */
    {{R,R,R,R,  R,R,R,R,  A4,H,H,H,  P(E4),H,R,R},
     {D2,H,  H,H,  D3,H,  H,H}, {A3,F4,  R,A4,  E4,R,  C4,A3}, GLINT},
    {{R,R,R,R,  R,R,R,R,  G4,H,H,H,  P(C4),H,R,R},
     {A2,H,  H,H,  E3,H,  H,H}, {C4,E4,  R,C5,  G4,R,  E4,C4}, AIR},
    {{R,R,R,R,  P(F4),H,A4,H,  R,R,D5,H,  H,H,C5,H},
     {Bb2,H,  H,H,  F3,H,  D3,H}, {D3,D4,  R,F4,  A4,R,  D4,D3}, GLINT},
    {{G4,H,H,H,  H,H,R,R,  R,R,R,R,  P(D4),H,E4,H},
     {C3,H,  G2,C3,  H,H,  G2,H}, {G3,E4,  R,G4,  D4,R,  C4,G3}, BREAK},
    {{A4,H,H,G4,  H,H,E4,H,  F4,H,H,H,  R,R,C4,H},
     {F2,H,  H,C3,  H,F3,  A3,H}, {R,F4,  C4,R,  A4,R,  G4,C4}, LOUNGE},
    {{D4,H,H,H,  R,R,F4,H,  A4,H,H,H,  P(F4),H,D4,H},
     {Bb2,H,  F3,Bb2,  H,F3,  D3,H}, {R,D3,  D4,R,  F4,R,  D4,A3}, SKIP},
    {{E4,H,H,G4,  H,H,B4,H,  H,H,A4,H,  G4,H,E4,H},
     {E2,H,  H,B2,  H,E3,  G3,H}, {R,B3,  D4,R,  G4,R,  E4,B3}, LOUNGE},
    {{Cs4,H,H,H,  E4,H,A4,H,  H,H,R,R,  R,R,R,R},
     {A2,H,  E3,A2,  H,H,  E3,H}, {Cs4,R,  E4,R,  A4,R,  E4,Cs4}, GLINT},
};

/* Parallax • high, delayed stars over a slow Dorian pedal. */
static const STBar navigation[] = {
    {{A4,H,H,H,  H,H,R,R,  R,R,E5,H,  H,H,P(D5),H},
     {D2,H,  H,H,  D3,H,  H,H}, {A3,R,  D4,A4,  R,F4,  D4,A3}, AIR},
    {{B4,H,H,H,  R,R,R,R,  R,R,R,R,  P(G4),H,A4,H},
     {G2,H,  H,H,  D3,H,  H,H}, {B3,R,  D4,G4,  R,A4,  D4,B3}, GLINT},
    {{G4,H,H,H,  H,H,R,R,  R,R,D5,H,  H,H,P(C5),H},
     {C3,H,  H,H,  C3,H,  H,H}, {G3,R,  C4,E4,  R,G4,  D4,C4}, AIR},
    {{E4,H,H,H,  R,R,R,R,  R,R,R,R,  R,R,R,R},
     {A2,H,  H,H,  E3,H,  H,H}, {C4,R,  E4,G4,  R,C5,  E4,C4}, GLINT},
    {{D4,H,H,H,  A4,H,H,H,  E5,H,H,H,  R,R,P(D5),H},
     {D2,H,  A2,H,  D3,H,  H,H}, {A3,D4,  R,F4,  A4,R,  E4,A3}, BREAK},
    {{C5,H,H,H,  A4,H,H,H,  R,R,R,R,  R,R,R,R},
     {F2,H,  H,H,  C3,H,  F3,H}, {A3,C4,  R,F4,  G4,R,  A4,C4}, GLINT},
    {{B4,H,H,H,  R,R,D5,H,  H,H,P(A4),H,  G4,H,H,H},
     {G2,H,  D3,H,  G3,H,  H,H}, {B3,D4,  R,G4,  A4,R,  B4,D4}, BREAK},
    {{E4,H,H,H,  R,R,R,R,  R,R,R,R,  R,R,P(A4),H},
     {A2,H,  H,H,  E3,H,  H,H}, {D4,E4,  R,A4,  B4,R,  A4,E4}, AIR},
    /* B • the relay signal moves into the foreground. */
    {{D5,H,H,H,  H,H,R,R,  F5,H,H,H,  P(E5),H,D5,H},
     {Bb2,H,  H,H,  F3,H,  H,H}, {D3,R,  D4,R,  F4,R,  A4,D3}, SIGNAL},
    {{E5,H,H,H,  R,R,R,R,  R,R,R,R,  P(G4),H,A4,H},
     {C3,H,  H,H,  G2,H,  E3,H}, {G3,R,  C4,R,  E4,R,  D4,G3}, GLINT},
    {{C5,H,H,H,  H,H,R,R,  A4,H,H,H,  P(F4),H,E4,H},
     {D2,H,  H,H,  D3,H,  H,H}, {A3,R,  F4,R,  A4,R,  E4,A3}, SIGNAL},
    {{G4,H,H,H,  R,R,R,R,  R,R,R,R,  R,R,R,R},
     {E2,H,  H,H,  B2,H,  E3,H}, {G3,R,  B3,R,  D4,R,  E4,G3}, AIR},
    {{A4,H,H,H,  C5,H,H,H,  E5,H,H,H,  P(C5),H,A4,H},
     {F2,H,  C3,H,  F3,H,  H,H}, {R,C4,  F4,G4,  R,A4,  F4,C4}, BREAK},
    {{B4,H,H,H,  D5,H,H,H,  R,R,R,R,  R,R,P(A4),H},
     {G2,H,  H,H,  D3,H,  G3,H}, {R,B3,  D4,G4,  R,A4,  D4,B3}, GLINT},
    {{G4,H,H,H,  E4,H,H,H,  R,R,P(D4),H,  E4,H,H,H},
     {A2,H,  H,H,  E3,H,  H,H}, {R,D4,  E4,A4,  R,B4,  E4,D4}, SIGNAL},
    {{Cs4,H,H,H,  H,H,R,R,  R,R,R,R,  R,R,R,R},
     {A2,H,  H,H,  E3,H,  A2,H}, {Cs4,R,  E4,R,  A4,R,  R,R}, AIR},
};

/* Closing Speed • short gates and a displaced 3+3+2 E pedal. */
static const STBar encounter[] = {
    {{E4,H,R,E4,  H,R,B4,H,  H,H,R,R,  G4,H,P(E4),H},
     {E2,R,  E2,E3,  R,E2,  B2,E2}, {R,B3,  R,D4,  R,E4,  R,B3}, CHASE},
    {{F4,H,R,F4,  H,R,C5,H,  R,R,B4,H,  A4,H,F4,H},
     {F2,R,  F2,F3,  R,F2,  C3,F2}, {R,C4,  R,F4,  R,A4,  R,F4}, RUSH},
    {{E4,H,R,E4,  H,R,B4,H,  H,H,R,R,  D5,H,B4,H},
     {E2,R,  B2,E3,  R,E2,  B2,E2}, {R,B3,  R,G4,  R,E4,  R,B3}, CHASE},
    {{A4,H,H,H,  Fs4,H,R,R,  Eb4,H,R,P(Eb4),  E4,H,R,R},
     {B2,R,  Fs3,B2,  R,Fs3,  R,B2}, {R,Eb4,  R,Fs4,  R,A4,  R,Fs4}, FILL},
    {{E4,H,R,G4,  H,R,B4,H,  H,H,P(A4),H,  G4,H,E4,H},
     {E2,R,  E2,E3,  R,E2,  B2,E2}, {R,B3,  G4,E4,  R,B3,  R,D4}, CHASE},
    {{C5,H,R,G4,  H,R,E4,H,  R,R,R,R,  G4,H,C5,H},
     {C3,R,  G2,C3,  R,E3,  G2,C3}, {R,G3,  C4,E4,  R,G3,  R,D4}, DRIVE},
    {{A4,H,R,E4,  H,R,C5,H,  H,H,B4,H,  A4,H,E4,H},
     {A2,R,  A2,A3,  R,A2,  E3,A2}, {R,C4,  E4,G4,  R,E4,  R,C4}, CHASE},
    {{Fs4,H,R,Fs4,  H,R,B4,H,  R,R,A4,H,  Fs4,H,Eb4,H},
     {B2,R,  Fs3,B2,  R,Fs3,  R,B2}, {R,Eb4,  Fs4,A4,  R,Fs4,  R,Eb4}, RUSH},
    /* B • longer calls against a doubled response, then thin down for the return. */
    {{E5,H,H,H,  H,H,D5,H,  C5,H,H,H,  G4,H,P(E4),H},
     {C3,H,  G2,R,  C3,E3,  R,G2}, {G3,E4,  C4,R,  G4,R,  E4,C4}, DRIVE},
    {{D5,H,H,H,  H,H,B4,H,  G4,H,H,H,  R,R,B4,H},
     {G2,H,  D3,R,  G2,G3,  R,D3}, {B3,D4,  G4,R,  A4,R,  D4,B3}, CHASE},
    {{C5,H,H,H,  A4,H,R,R,  E5,H,H,H,  D5,H,C5,H},
     {A2,H,  E3,R,  A2,A3,  R,E3}, {C4,E4,  G4,R,  C5,R,  E4,C4}, DRIVE},
    {{B4,H,H,H,  R,R,G4,H,  E4,H,R,R,  P(D4),H,E4,H},
     {E2,R,  E2,E3,  R,E2,  B2,E2}, {G3,B3,  D4,R,  G4,R,  D4,B3}, FILL},
    {{F4,H,R,A4,  H,R,E5,H,  R,R,D5,H,  C5,H,A4,H},
     {F2,R,  F2,F3,  R,F2,  C3,F2}, {R,C4,  R,F4,  R,A4,  R,F4}, CHASE},
    {{G4,H,R,B4,  H,R,D5,H,  R,R,B4,H,  G4,H,E4,H},
     {E2,R,  E2,E3,  R,E2,  B2,E2}, {R,B3,  R,D4,  R,E4,  R,B3}, RUSH},
    {{Fs4,H,R,Eb4,  H,R,A4,H,  H,H,Fs4,H,  Eb4,H,B3,H},
     {B2,R,  Fs3,B2,  R,Fs3,  R,B2}, {R,Eb4,  R,Fs4,  R,A4,  R,Fs4}, CHASE},
    {{B4,H,H,H,  R,R,R,R,  R,R,R,R,  P(B3),H,P(Eb4),H},
     {B2,H,  H,H,  Fs3,R,  B2,R}, {Eb4,R,  R,R,  Fs4,R,  R,R}, BREAK},
};

/* Cipher • a three-note transmission and its reply, across two tonal centres. */
static const STBar quest[] = {
    {{E4,H,H,B4,  H,H,G4,H,  R,R,R,R,  P(E4),H,R,R},
     {E2,H,  H,B2,  H,H,  E3,H}, {B3,R,  R,D4,  R,R,  G4,B3}, SIGNAL},
    {{R,R,R,R,  G4,H,H,D5,  H,H,C5,H,  R,R,R,R},
     {C3,H,  H,G2,  H,H,  E3,H}, {R,G3,  E4,R,  R,C4,  R,G3}, GLINT},
    {{F4,H,H,C5,  H,H,A4,H,  R,R,R,R,  P(G4),H,R,R},
     {F2,H,  H,C3,  H,H,  F3,H}, {C4,R,  R,F4,  R,R,  A4,C4}, SIGNAL},
    {{E4,H,H,H,  R,R,R,R,  R,R,R,R,  R,R,R,R},
     {E2,H,  H,B2,  H,H,  E3,H}, {R,B3,  D4,R,  R,G4,  R,B3}, AIR},
    {{A4,H,H,E5,  H,H,C5,H,  R,R,R,R,  P(A4),H,R,R},
     {A2,H,  H,E3,  H,H,  A3,H}, {C4,R,  R,E4,  R,R,  G4,C4}, SIGNAL},
    {{R,R,R,R,  B4,H,H,D5,  H,H,G4,H,  R,R,R,R},
     {G2,H,  H,D3,  H,H,  G3,H}, {R,B3,  D4,R,  R,G4,  R,B3}, GLINT},
    {{A4,H,H,C5,  H,H,E5,H,  H,H,P(C5),H,  A4,H,F4,H},
     {F2,H,  H,C3,  H,H,  F3,H}, {C4,R,  R,F4,  R,R,  A4,C4}, SIGNAL},
    {{Fs4,H,H,H,  Eb4,H,H,H,  R,R,R,R,  R,R,R,R},
     {B2,H,  H,Fs3,  H,H,  B2,H}, {Eb4,R,  R,Fs4,  R,R,  A4,Eb4}, BREAK},
    /* B • pull the reply forward, leaving the last two beats unanswered. */
    {{B4,H,H,H,  R,R,E5,H,  H,H,D5,H,  P(B4),H,G4,H},
     {E2,H,  B2,E3,  H,H,  B2,H}, {G3,B3,  D4,R,  G4,R,  D4,B3}, SKIP},
    {{D5,H,H,H,  R,R,B4,H,  R,R,R,R,  P(G4),H,D4,H},
     {G2,H,  D3,G3,  H,H,  D3,H}, {B3,D4,  G4,R,  A4,R,  D4,B3}, SIGNAL},
    {{Eb4,H,H,H,  R,R,G4,H,  H,H,C5,H,  P(G4),H,Eb4,H},
     {C3,H,  G2,Eb3,  H,H,  G2,H}, {G3,C4,  Eb4,R,  G4,R,  C4,G3}, SKIP},
    {{D4,H,H,H,  R,R,Bb4,H,  R,R,R,R,  R,R,R,R},
     {Eb2,H,  Bb2,Eb3,  H,H,  Bb2,H}, {G3,Bb3,  D4,R,  G4,R,  D4,Bb3}, GLINT},
    {{C5,H,H,E5,  H,H,A4,H,  R,R,R,R,  P(E4),H,R,R},
     {A2,H,  H,E3,  H,H,  A3,H}, {C4,R,  R,E4,  R,R,  G4,C4}, SIGNAL},
    {{A4,H,H,C5,  H,H,F4,H,  R,R,R,R,  P(C4),H,R,R},
     {F2,H,  H,C3,  H,H,  F3,H}, {R,C4,  F4,R,  R,A4,  R,C4}, BREAK},
    {{Eb4,H,H,Fs4,  H,H,B4,H,  H,H,A4,H,  Fs4,H,Eb4,H},
     {B2,H,  H,Fs3,  H,H,  B2,H}, {Eb4,R,  R,Fs4,  R,R,  A4,Eb4}, SIGNAL},
    {{E4,H,H,H,  H,H,R,R,  R,R,R,R,  R,R,R,R},
     {E2,H,  H,H,  B2,H,  H,H}, {B3,R,  R,D4,  R,R,  R,R}, AIR},
};

/* First Light • the title call, finally in D major. */
static const STBar victory[] = {
    {{D4,H,H,A4,  H,H,E5,H,  Fs5,H,H,H,  E5,H,D5,H},
     {D2,H,  A2,D3,  H,A2,  D2,H}, {A3,D4,  Fs4,R,  A4,R,  Fs4,D4}, MARCH},
    {{B4,H,H,H,  G4,H,A4,H,  B4,H,D5,H,  H,H,P(B4),H},
     {G2,H,  D3,G3,  H,D3,  G2,H}, {B3,D4,  G4,R,  A4,R,  D4,B3}, DRIVE},
    {{Fs4,H,H,B4,  H,H,D5,H,  E5,H,H,H,  D5,H,B4,H},
     {B2,H,  Fs3,B2,  H,Fs3,  H,B2}, {D4,Fs4,  A4,R,  B4,R,  Fs4,D4}, MARCH},
    {{Cs5,H,H,H,  A4,H,H,H,  R,R,E4,H,  A4,H,Cs5,H},
     {A2,H,  E3,A3,  H,E3,  A2,H}, {Cs4,E4,  A4,R,  Cs5,R,  E4,Cs4}, FILL},
    {{D5,H,H,H,  B4,H,H,H,  G5,H,H,H,  Fs5,H,E5,H},
     {G2,H,  D3,H,  G3,H,  D3,H}, {B3,R,  D4,G4,  A4,R,  G4,D4}, DRIVE},
    {{Fs5,H,H,H,  E5,H,D5,H,  A4,H,H,H,  P(Fs4),H,D4,H},
     {D2,H,  A2,H,  D3,H,  A2,H}, {A3,R,  D4,Fs4,  A4,R,  Fs4,D4}, MARCH},
    {{E4,H,Fs4,H,  A4,H,H,H,  Cs5,H,E5,H,  A4,H,Cs5,H},
     {A2,H,  E3,A3,  H,E3,  A2,H}, {Cs4,E4,  A4,R,  Cs5,R,  E4,Cs4}, FILL},
    {{D5,H,H,H,  H,H,H,H,  R,R,R,R,  R,R,R,R},
     {D3,H,  A2,H,  D2,H,  H,H}, {A3,R,  D4,Fs4,  R,A4,  R,R}, BREAK},
};

/* Last Ferry • let the high voice finish each line quietly. */
static const STBar retirement[] = {
    {{G4,H,H,H,  D5,H,H,H,  B4,H,H,H,  R,R,P(A4),H},
     {G2,H,  H,H,  D3,H,  G3,H}, {B3,R,  D4,G4,  R,R,  A4,B3}, GLINT},
    {{Fs4,H,H,H,  A4,H,H,H,  R,R,R,R,  P(E4),H,Fs4,H},
     {D2,H,  H,H,  A2,H,  D3,H}, {A3,R,  D4,Fs4,  R,R,  A4,A3}, AIR},
    {{G4,H,H,H,  B4,H,H,H,  D5,H,H,H,  P(B4),H,G4,H},
     {E2,H,  H,H,  B2,H,  E3,H}, {G3,R,  B3,D4,  R,R,  G4,G3}, BREAK},
    {{E4,H,H,H,  H,H,R,R,  R,R,R,R,  R,R,P(D4),H},
     {C3,H,  H,H,  G2,H,  E3,H}, {G3,R,  C4,E4,  R,R,  G4,G3}, AIR},
    {{C4,H,H,H,  E4,H,G4,H,  A4,H,H,H,  P(G4),H,E4,H},
     {A2,H,  H,H,  E3,H,  A3,H}, {C4,R,  E4,G4,  R,R,  C5,C4}, GLINT},
    {{B3,H,H,H,  D4,H,G4,H,  B4,H,H,H,  R,R,R,R},
     {G2,H,  H,H,  D3,H,  G3,H}, {B3,R,  D4,G4,  R,R,  A4,B3}, BREAK},
    {{A4,H,H,H,  Fs4,H,H,H,  E4,H,H,H,  P(D4),H,Fs4,H},
     {D2,H,  H,H,  A2,H,  D3,H}, {A3,R,  D4,Fs4,  R,R,  A4,A3}, GLINT},
    {{G4,H,H,H,  H,H,R,R,  R,R,R,R,  R,R,R,R},
     {G2,H,  H,H,  G3,H,  H,H}, {B3,R,  D4,G4,  R,R,  R,R}, AIR},
};

/* Last Known Position • the signal falls away, no repeated explosion. */
static const STBar defeat[] = {
    {{A4,H,H,H,  H,H,F4,H,  E4,H,H,H,  R,R,R,R},
     {D2,H,  H,H,  A2,H,  H,H}, {R,R,  A3,R,  R,R,  F4,R}, SIGNAL},
    {{G4,H,H,H,  H,H,E4,H,  D4,H,H,H,  R,R,R,R},
     {C3,H,  H,H,  G2,H,  H,H}, {R,R,  G3,R,  R,R,  E4,R}, AIR},
    {{F4,H,H,H,  H,H,D4,H,  A3,H,H,H,  R,R,R,R},
     {Bb2,H,  H,H,  F3,H,  H,H}, {R,R,  D3,R,  R,R,  D4,R}, SIGNAL},
    {{E4,H,H,H,  R,R,R,R,  R,R,R,R,  R,R,R,R},
     {A2,H,  H,H,  E3,H,  H,H}, {R,R,  D4,R,  R,R,  E4,R}, AIR},
    {{D4,H,H,H,  H,H,Bb3,H,  G3,H,H,H,  R,R,R,R},
     {G2,H,  H,H,  D3,H,  H,H}, {R,R,  D4,R,  R,R,  F4,R}, GLINT},
    {{Eb4,H,H,H,  H,H,D4,H,  Bb3,H,H,H,  R,R,R,R},
     {Eb2,H,  H,H,  Bb2,H,  H,H}, {R,R,  G3,R,  R,R,  Bb3,R}, AIR},
    {{A3,H,H,H,  E4,H,H,H,  Cs4,H,H,H,  R,R,R,R},
     {A2,H,  H,H,  E3,H,  H,H}, {R,R,  Cs4,R,  R,R,  E4,R}, SIGNAL},
    {{D4,H,H,H,  H,H,R,R,  R,R,R,R,  R,R,R,R},
     {D2,H,  H,H,  R,H,  H,H}, {R,R,  A3,R,  R,R,  R,R}, AIR},
};

#undef P
typedef struct {
    const STBar *score;
    uint8_t bars, step_frames, envelope, duty;
} STTheme;

#define SONG(name, speed, env, duty) {name, sizeof(name)/sizeof(STBar), speed, env, duty}
static const STTheme themes[ST_MUSIC_SCENE_COUNT] = {
    {0,0,0,0,0},
    SONG(dock,       9, 0x36, AUDLEN_DUTY_50),
    SONG(encounter,  6, 0x43, AUDLEN_DUTY_25),
    SONG(title,      7, 0x45, AUDLEN_DUTY_50),
    SONG(navigation,10, 0x37, AUDLEN_DUTY_25),
    SONG(quest,      8, 0x35, AUDLEN_DUTY_12_5),
    SONG(victory,    7, 0x55, AUDLEN_DUTY_50),
    SONG(retirement,11, 0x46, AUDLEN_DUTY_25),
    SONG(defeat,    12, 0x34, AUDLEN_DUTY_50)
};
#undef SONG
