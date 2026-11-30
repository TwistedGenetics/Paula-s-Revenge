/* SPDX-License-Identifier: GPL-3.0-only
 * Crafty Synth: the engine's 44.1 kHz to a host's rate, band-limited (0.24). See cr_src.h.
 * Copyright (C) 2026 Jamie (TwistedGenetics). */
#include "cr_src.h"

#define CR_ENGINE_RATE 44100.0
#define HALF ((double)(CR_SRC_TAPS / 2u))
#define BETA 9.0                                /* Kaiser: about -90 dB in the stopband */

/* (no libc: the WebAssembly build has none) */
static double sin_(double x)
{
    const double pi = 3.14159265358979323846, tau = 2.0 * pi;
    double x2, t, s;
    int k;
    x -= tau * (double)(int64_t)(x / tau);
    if (x > pi)
        x -= tau;
    else if (x < -pi)
        x += tau;
    x2 = x * x;
    t = x;
    s = x;
    for (k = 1; k < 14; k++) {
        t *= -x2 / (double)((2 * k) * (2 * k + 1));
        s += t;
    }
    return s;
}

static double sqrt_(double x)
{
    double r = x > 1.0 ? x : 1.0, n;
    int k;
    if (x <= 0.0)
        return 0.0;
    for (k = 0; k < 80; k++) {                  /* (Newton: from above, it falls to the root and stops) */
        n = 0.5 * (r + x / r);
        if (n >= r)
            break;
        r = n;
    }
    return r;
}

static double bessel_i0(double x)
{
    double s = 1.0, t = 1.0, h = 0.25 * x * x;
    int k;
    for (k = 1; k < 64; k++) {
        t *= h / ((double)k * (double)k);
        s += t;
        if (t < s * 1e-17)
            break;
    }
    return s;
}

/* the kernel at d engine frames from the centre: a sinc at the cutoff (fc: cycles a frame), Kaiser windowed */
static double kernel(double d, double fc, double i0beta)
{
    const double pi = 3.14159265358979323846;
    double r = d / HALF, x = 2.0 * pi * fc * d, sinc;
    if (r <= -1.0 || r >= 1.0)
        return 0.0;
    sinc = (d > -1e-12 && d < 1e-12) ? 2.0 * fc : sin_(x) / (pi * d);
    return sinc * bessel_i0(BETA * sqrt_(1.0 - r * r)) / i0beta;
}

void cr_src_clear(cr_src_t *s)
{
    uint32_t i;
    for (i = 0; i < 2u * CR_SRC_TAPS; i++)
        s->hl[i] = s->hr[i] = 0.f;
    s->at = 0;
    s->pos = 0.0;
}

void cr_src_init(cr_src_t *s, double host_rate)
{
    uint32_t p, j;
    double fc_hz;
    const double i0beta = bessel_i0(BETA);
    if (host_rate <= 0.0)
        host_rate = CR_ENGINE_RATE;
    s->step = CR_ENGINE_RATE / host_rate;
    s->bypass = host_rate > CR_ENGINE_RATE - 0.5 && host_rate < CR_ENGINE_RATE + 0.5;
    /* up: everything the engine makes below ~20 kHz, its images (44.1 kHz - f) gone; down: below the host's Nyquist */
    fc_hz = 20600.0;
    if (fc_hz > 0.5 * host_rate - 2300.0)
        fc_hz = 0.5 * host_rate - 2300.0;
    if (fc_hz < 1000.0)
        fc_hz = 1000.0;
    for (p = 0; p <= CR_SRC_PHASES; p++) {
        double sum = 0.0, g[CR_SRC_TAPS];
        const double frac = (double)p / (double)CR_SRC_PHASES;
        for (j = 0; j < CR_SRC_TAPS; j++) {
            g[j] = kernel((HALF - 1.0) - (double)j + frac, fc_hz / CR_ENGINE_RATE, i0beta);
            sum += g[j];
        }
        for (j = 0; j < CR_SRC_TAPS; j++)       /* each phase exactly unity at DC: no ripple from phase to phase */
            s->tab[p * CR_SRC_TAPS + j] = (float)(g[j] / sum);
    }
    cr_src_clear(s);
}

uint32_t cr_src_begin(cr_src_t *s)
{
    uint32_t n = 0;
    s->pos += s->step;
    while (s->pos >= 1.0) {
        s->pos -= 1.0;
        n++;
    }
    return n;
}

void cr_src_push(cr_src_t *s, float l, float r)
{
    s->hl[s->at] = s->hl[s->at + CR_SRC_TAPS] = l;
    s->hr[s->at] = s->hr[s->at + CR_SRC_TAPS] = r;
    s->at = (s->at + 1u) % CR_SRC_TAPS;
}

void cr_src_out(const cr_src_t *s, float *l, float *r)
{
    /* the oldest of the last CR_SRC_TAPS frames is at s->at: a straight run of CR_SRC_TAPS from there */
    const float *xl = s->hl + s->at, *xr = s->hr + s->at;
    float ph, fr, al = 0.f, ar = 0.f;
    const float *a, *b;
    uint32_t p, j;
    if (s->bypass) {                            /* (the frame CR_SRC_DELAY back: the same delay as the filter's) */
        *l = xl[CR_SRC_TAPS - 1u - (uint32_t)CR_SRC_DELAY];
        *r = xr[CR_SRC_TAPS - 1u - (uint32_t)CR_SRC_DELAY];
        return;
    }
    ph = (float)(s->pos * (double)CR_SRC_PHASES);
    p = (uint32_t)ph;
    if (p >= CR_SRC_PHASES)
        p = CR_SRC_PHASES - 1u;
    fr = ph - (float)p;
    a = s->tab + p * CR_SRC_TAPS;
    b = a + CR_SRC_TAPS;
    for (j = 0; j < CR_SRC_TAPS; j++) {
        const float c = a[j] + (b[j] - a[j]) * fr;
        al += c * xl[j];
        ar += c * xr[j];
    }
    *l = al;
    *r = ar;
}

double cr_src_latency(double host_rate)
{
    if (host_rate <= 0.0)
        host_rate = CR_ENGINE_RATE;
    return ((double)CR_SRC_DELAY - 0.5) * host_rate / CR_ENGINE_RATE;
}
