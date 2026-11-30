// Paula's Revenge - the held DSP modifications (branch engineering/dsp-held), each switchable on its own
//
// Three DSP algorithm changes made during the engineering audit's G4 stage are held here, off the audit branch, until
// DSP-Lab M2 is independently accepted and M3 integration evaluates them (docs/engineering/DSP_HELD.md). Each can be
// built on (1) or off (0) by itself - CMake options PRV_DSP_BLEP_OSC, PRV_DSP_CRAFTY_SRC, PRV_DSP_DRIVE_OS4 - and off
// is the code the reference commit has, so any one can be measured against the reference alone.
#pragma once

#ifndef PRV_DSP_BLEP_OSC
#define PRV_DSP_BLEP_OSC 1     // NEW-007: MORPH, PAD, ACID, TG101 saws / pulses as band-limited steps (0: 2-point polyBLEP)
#endif
#ifndef PRV_DSP_CRAFTY_SRC
#define PRV_DSP_CRAFTY_SRC 1   // DSP-026: CRAFTY's 44.1 kHz core through Crafty's cr_src (0: 4-point Hermite)
#endif
#ifndef PRV_DSP_DRIVE_OS4
#define PRV_DSP_DRIVE_OS4 1    // DSP-009: DRIVE's tanh at 4x, latency 23 (0: at the song's rate, latency 0)
#endif
