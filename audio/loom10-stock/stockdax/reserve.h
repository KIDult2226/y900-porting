/* SPDX-License-Identifier: GPL-2.0-only */
/* Linked, feed-forward programme headroom, not a substitute for the PCM guard.
 * Inspect 120-frame windows every 24 frames instead of guessing ALSA's phase.
 * The high-pass is detector-only. Delay is fixed, including the A/B bypass. */
#pragma once

enum { STRIDE = 24, SLICES = 5, WINDOW = STRIDE*SLICES, LOOKAHEAD = 2*WINDOW };
struct reserve {
    double hp[2][2], sum[2], history[2][SLICES];
    float audio[2][LOOKAHEAD], targets[SLICES];
    float envelope, start, end;
#ifdef STUDIO2_AUDIT
    float current_gain;
#endif
    int pos, hold;
};

/* The enclosing DSP clears all delay and filter storage on activation. */
static void reserve_init(struct reserve *r)
{
    r->envelope = r->start = r->end = 1;
#ifdef STUDIO2_AUDIT
    r->current_gain = 1;
#endif
    for (int i = 0; i < SLICES; i++) r->targets[i] = 1;
}

static void reserve_target(struct reserve *r, int index)
{
    double worst = 0;
    for (int c = 0; c < 2; c++) {
        r->history[c][index] = r->sum[c];
        r->sum[c] = 0;
        double total = 0;
        for (int i = 0; i < SLICES; i++) total += r->history[c][i];
        worst = fmax(worst, total);
    }
    /* 1030 / (32768 * 3/32) = .3353. Allow a little margin for the
     * interleaved window phases and for modulation before the real HP. */
    const double cap = .326*.326*WINDOW;
    float want = worst > cap ? (float)sqrt(cap/worst) : 1;
    if (want <= r->envelope) {
        r->envelope = want;
        r->hold = LOOKAHEAD/STRIDE;
    } else if (r->hold) {
        r->hold--;
    } else {
        r->envelope += (want - r->envelope) * .032784f; /* 15 ms release */
    }
    /* Smooth the attack over the spare half of the lookahead; interpolate
     * between targets to avoid imposing steps at the detector cadence. */
    r->targets[index] = r->envelope;
    r->start = r->end;
    float total = 0;
    for (int i = 0; i < SLICES; i++) total += r->targets[i];
    r->end = total / SLICES;
}

static inline void reserve_step(struct reserve *r, float x[2], int apply)
{
    int sub = r->pos % STRIDE;
    float gain = r->start + (r->end - r->start) * ((sub + 1) * (1.0f / STRIDE));
#ifdef STUDIO2_AUDIT
    r->current_gain = gain;
#endif
    for (int c = 0; c < 2; c++) {
        float input = x[c];
        x[c] = r->audio[c][r->pos] * (apply ? gain : 1);
        r->audio[c][r->pos] = input;
        double y = hp_b0 * input + r->hp[c][0];
        r->hp[c][0] = -2*hp_b0 * input - hp_a1*y + r->hp[c][1];
        r->hp[c][1] = hp_b0 * input - hp_a2*y;
        r->sum[c] += y*y;
    }
    if (sub == STRIDE-1) reserve_target(r, (r->pos / STRIDE) % SLICES);
    r->pos = (r->pos + 1) % LOOKAHEAD;
}
