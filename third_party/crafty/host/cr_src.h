/* SPDX-License-Identifier: GPL-3.0-only
 * Crafty Synth: the engine's 44.1 kHz to a host's rate, band-limited (0.24). Copyright (C) 2026 Jamie (TwistedGenetics).
 *
 * The engine runs at the FM-1's 44.1 kHz; a host at another rate (48 / 88.2 / 96 kHz...) used to get it through a
 * 4-point Hermite, which lets the images of everything above a few kHz through: at 48 kHz a 10 kHz tone brought a
 * 13.9 kHz one 27 dB down, a 15 kHz tone an 18.9 kHz one 14 dB down (inharmonic, folded back into the band). This is a
 * polyphase windowed-sinc instead (64 taps, 256 phases interpolated, Kaiser): images and aliases below -90 dB, flat
 * to about 18 kHz. No allocation (the table lives in the struct), no libc (its sine and Bessel are its own).
 *
 * Use: cr_src_init once per rate (the message thread: it builds the table), then for each output sample
 * cr_src_begin() says how many engine frames to push first (cr_src_push), and cr_src_out() gives the sample. The output is CR_SRC_DELAY engine frames behind the newest frame pushed (cr_src_latency: in host
 * samples, for the host's delay compensation). At 44.1 kHz it passes the frames through, with the same delay. */
#ifndef CR_SRC_H
#define CR_SRC_H
#include <stdint.h>

#define CR_SRC_TAPS 64u
#define CR_SRC_PHASES 256u
#define CR_SRC_DELAY 32                         /* engine frames from the newest pushed to the output's centre */

typedef struct {
    float tab[(CR_SRC_PHASES + 1u) * CR_SRC_TAPS]; /* each phase's taps (the last: phase 1.0, for interpolating) */
    float hl[2u * CR_SRC_TAPS], hr[2u * CR_SRC_TAPS]; /* the last frames, twice over (a read is one straight run) */
    uint32_t at;                                /* where the next frame goes */
    double step, pos;                           /* engine frames per host sample; how far into the current frame */
    int bypass;                                 /* 44.1 kHz: no filtering */
} cr_src_t;

void cr_src_init(cr_src_t *s, double host_rate);     /* also clears it */
void cr_src_clear(cr_src_t *s);                       /* silence in the history, the same rate */
uint32_t cr_src_begin(cr_src_t *s);                   /* the next output sample: how many frames to push first */
void cr_src_push(cr_src_t *s, float l, float r);
void cr_src_out(const cr_src_t *s, float *l, float *r);
double cr_src_latency(double host_rate);              /* the delay in host samples */
#endif
