/* the tooltips and the short offline manual */
#pragma once
#include "SwtdHelp.h"
static const swtd::TipText kTips[] = {
    { "RECOVER", u8"Lifts what is buried under its neighbours." },
    { "TAME", u8"Takes back what sticks out." },
    { "BRIGHTEN", u8"Tilts the whole target: darker to the left, brighter to the right." },
    { "BIAS", u8"Leans the decision: left lifts more, right tames more." },
    { "SPEED", u8"How fast it reacts. Slow for a mix, fast for a voice." },
    { "RANGE", u8"The most it may change any band." },
    { "MIX", u8"Dry to wet." },
    { "LEVEL", u8"Extra level at the end. The loudness is matched for you." },
    { "DISPLAY", u8"The ball: the spectrum, and the line of what is being changed right now." },
    { "PRESET", u8"Click: the list, save and folder. The arrows: the one before, the next." },
    { "PRO", u8"Every control. The same sound, only more knobs." },
};
static const swtd::ManLine kManual[] = {
    { 'P', u8"An equalizer that listens and moves by itself, all the time.", u8"" },
    { 'H', u8"See clearly in 10 seconds", u8"" },
    { 'R', u8"STEP 1", u8"Load it on a mix, a bus or a dull track (maker swtdr34mz)." },
    { 'R', u8"STEP 2", u8"RECOVER for more detail, TAME for less harshness." },
    { 'R', u8"STEP 3", u8"Compare with MIX. If you hear it working, it is too much." },
    { 'H', u8"Good to know", u8"" },
    { 'P', u8"It needs a short look ahead (about 43 ms). Your DAW lines that up by itself; for playing live, switch it off.", u8"" },
    { 'H', u8"Good to know", u8"" },
    { 'P', u8"Right-click a knob for MIDI Learn. Double-click: back to the default. Cmd/Ctrl-click: type a value. Shift while turning: fine.", u8"" },
    { 0, nullptr, nullptr },
};
