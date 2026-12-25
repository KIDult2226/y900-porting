// SPDX-License-Identifier: GPL-2.0-only
/* 48 kHz TB522FU approximation. Audio samples only: no VI, power or thermal control. */
#include <complex.h>
#include <fftw3.h>
#include <ladspa.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

struct reg { float hz, lower, upper; int isolated; };
struct bass { float threshold, cut, attack, release; };
struct coeff { double b0, b1, a1, a2; };
#include "tuning.h"

enum { LEFT, RIGHT, OUT_L, OUT_R, REG, BASS, CEQ, ESS, LEVEL, DIALOG, SPACE,
       VOLMAX, PRE_REG, RESERVE, ANCHOR, REF_L, REF_R, LATENCY,
#ifdef STUDIO2_AUDIT
       AUDIT_DRIVE_DB, AUDIT_RESERVE_GAIN,
#endif
       PORTS };
enum { H2 = 4, H3, H4, HPORTS };
enum { NB = sizeof regulator / sizeof *regulator, LF = sizeof low / sizeof *low, BINS = N/2+1 };
#include "stockdax.h"
#include "reserve.h"

struct section { double z1, z2; };
struct generator {
    struct section quadrature[2][4], wet[8];
    double wet_peak;
};
struct partials {
    float *port[HPORTS];
    struct generator v[2];
    double complex carrier;
    int pos;
};
struct voice {
    float in[N], ref[N], out[N];
};
struct state {
    struct voice v[2];
    struct reserve headroom;
    int pos;
    float reduction[NB], bass[LF];
    float program, drive_db, sibilance, dialog;
};
struct processor {
    struct state s;
    float *port[PORTS];
    int band[BINS];
    float window[N];
    float complex side[BINS];
    fftwf_plan forward, inverse;
    float *time;
    fftwf_complex *bins[2];
};

static inline double cascade(double x, const struct coeff *k, struct section *s, int n)
{
    for (int i = 0; i < n; i++) {
        double y = k[i].b0*x + s[i].z1;
        s[i].z1 = k[i].b1*x - k[i].a1*y + s[i].z2;
        s[i].z2 = k[i].b0*x - k[i].a2*y;
        x = y;
    }
    return x;
}

/* Shift the source band to DC, reject its negative-frequency image, then shift
 * back. Powers of the analytic signal produce separately controllable partials
 * without adding the fundamental and DC of ordinary cubic/quartic distortion. */
static inline double synth(struct generator *v, double x, double complex carrier, const float *gain)
{
    double re = cascade(2*x*creal(carrier), source, v->quadrature[0], 4);
    double im = cascade(-2*x*cimag(carrier), source, v->quadrature[1], 4);
    double complex z = (re + I*im)*carrier;
    double env = sqrt(re*re + im*im);
    double complex u = z / fmax(env, 0.001);  /* smooth fade into the noise floor */
    double complex h2 = z*u, h3 = h2*u, h4 = h3*u;
    double wet = gain[0]*creal(h2) + gain[1]*creal(h3) + gain[2]*creal(h4);
    /* Preserve the low note's dry level. Let harmonics lead on quiet kicks,
     * then return headroom on sustained notes instead of hard clipping wet. */
    v->wet_peak += (env - v->wet_peak) * (env > v->wet_peak ? .003 : WET_RELEASE);
    double drive = v->wet_peak / VB_LEVEL;
    wet *= 1.85 / sqrt(1 + drive*drive);
    return cascade(wet, mix, v->wet, 8);
}

/* Extract before the speaker high-pass. Feed the complete dry+wet blend
 * through exactly the same FIR and IIR path, with no second FFT delay. */
static void reset_partials(LADSPA_Handle h)
{
    struct partials *s = h;
    memset(s->v, 0, sizeof s->v);
    s->carrier = 1;
    s->pos = 0;
}

static LADSPA_Handle new_partials(const LADSPA_Descriptor *desc, unsigned long rate)
{
    (void)desc;
    if (rate != RATE) return NULL;
    struct partials *s = calloc(1, sizeof *s);
    if (s) reset_partials(s);
    return s;
}

static void wire_partials(LADSPA_Handle h, unsigned long port, float *data)
{
    ((struct partials *)h)->port[port] = data;
}

static void run_partials(LADSPA_Handle h, unsigned long count)
{
    struct partials *s = h;
    float gain[3];
    for (int i = 0; i < 3; i++) gain[i] = harmonic[i] * (*s->port[H2+i] > .5f);
    for (unsigned long j = 0; j < count; j++) {
        for (int c = 0; c < 2; c++) {
            float x = s->port[c][j];
            s->port[OUT_L+c][j] = x + synth(&s->v[c], x, s->carrier, gain);
        }
        s->carrier *= step;
        if (++s->pos == HOP) {
            s->carrier /= cabs(s->carrier);
            s->pos = 0;
        }
    }
}

static inline float follow(float *state, float target, float attack, float release)
{
    *state += (target - *state) * (target > *state ? attack : release);
    return exp2f(-*state * 0.16609640474f);
}

static inline float power(float complex z)
{
    return crealf(z)*crealf(z) + cimagf(z)*cimagf(z);
}

static inline float clamp01(float x)
{
    return fminf(1, fmaxf(0, x));
}

static inline float db_power(float energy)
{
    return 10*log10f(energy + 1e-20f);
}

static inline int enabled(const struct processor *p, int control)
{
    return *p->port[control] > .5f;
}

/* Link the channels without sending a hard-panned voice into the other one.
 * Demand correlated, multi-band speech energy. No centre boost for a tone,
 * anti-phase ambience, or sibilance alone. These are local cues, not Dolby MI. */
static void articulation(struct processor *p, float level[2][NB], float norm, float *gain)
{
    struct state *s = &p->s;
    float voice = 0, outside = 0, hiss = 0, cross = 0, excess = 0;
    for (int i = 0; i < NB; i++) {
        float both = level[0][i] + level[1][i];
        if (i >= 2 && i <= 12) voice += both;
        else outside += both;
        if (i >= 13 && i < 19) {
            hiss += both;
            float loud = fmaxf(level[0][i], level[1][i]);
            excess = fmaxf(excess, db_power(norm*loud) - sib_knee[i-13]);
        }
    }
    float dominance = hiss / (voice + outside + 1e-12f);
    float deess = fminf(4.5f, .45f*excess)*clamp01((dominance-.09f)*4);
    float hf = follow(&s->sibilance, enabled(p, ESS) ? deess : 0, .68f, .061f);
    for (int i = 13; i < 19; i++)
        gain[i] *= (i == 13 || i == 18) ? sqrtf(hf) : hf;

    for (int k = 1; k < BINS && p->band[k] <= 12; k++) {
        if (p->band[k] >= 2)
            cross += crealf(p->bins[0][k] * conjf(p->bins[1][k]));
    }
    float centre = clamp01((2*cross/(voice+1e-12f) - .42f)/.48f);
    float spread = 0;
    for (int i = 2; i <= 12; i++)
        spread += clamp01((level[0][i]+level[1][i])/(.035f*voice+1e-12f));
    float voiced = centre * clamp01((spread-2.5f)/2.5f) * clamp01(norm*voice*5000)
                 * clamp01((voice/(voice+outside+1e-12f)-.38f)*2.5f);
    float presence = follow(&s->dialog, enabled(p,DIALOG) ? DIALOG_DB*voiced : 0, .18f, .045f);
    for (int i = 8; i <= 12; i++)
        gain[i] /= (i == 8 || i == 12) ? sqrtf(presence) : presence;
}

/* FIR, IIR and complex EQ are already in the signal. Only the kernel's
 * 100 Hz high-pass remains to be predicted. The final limiter is separate. */
static float drive(struct state *s, float rms2, float nominal)
{
    float now = db_power(rms2);
    s->program += (rms2-s->program) * (rms2 > s->program ? .025f : .009f);
    float slow = db_power(s->program);
    /* Local RMS reference for this transducer, not a Dolby gain constant.
     * Recover moderate passages without raising the loud-frame ceiling. */
    float requested = nominal + .70f*(PROGRAM_DB + 2.5f - slow);
    float attack_room = 1.65f*clamp01((now-slow-2)*.17f);
    float ceiling = -11.75f + attack_room - now;
    float goal = fminf(11.0f, fminf(requested,ceiling));
    /* Silence must not wind the gain up before a notification. */
    if (now < -55) goal = 0;
    s->drive_db += (goal-s->drive_db) * (goal < s->drive_db ? .48f : .021f);
    return exp2f(s->drive_db * .16609640474f);
}

static void analyse(struct processor *p, const float *input, int channel)
{
    for (int j = 0; j < N; j++)
        p->time[j] = p->window[j] * input[(j+p->s.pos) % N];
    fftwf_execute_dft_r2c(p->forward, p->time, p->bins[channel]);
}

/* Four overlapping periodic Hann windows, sum of their squares = 3/2.
 * A unit sine reads 0 dBFS when all its energy lies in one detector band. */
static void frame(struct processor *p, int regulate, int compress)
{
    struct state *s = &p->s;
    const float norm = 4.0f/(N*N*0.375f);
    float level[2][NB] = {0}, cut[NB], gain[NB], coupled = 0;
    float reference[NB] = {0}, bass_ref[LF] = {0};
    const int correct = enabled(p, CEQ);
    const float nominal = fminf(NOMINAL_DB, fmaxf(0, *p->port[VOLMAX]));
    const float sidechain_db = enabled(p, PRE_REG) ? nominal : 0;
    for (int c = 0; c < 2; c++) {
        /* A deep speaker notch can hide a sustained hot input. Keep the
         * original bass detector floor, and allow at most 1.5 dB relief
         * in the regulator. These bins never enter the synthesis path. */
        if (enabled(p, ANCHOR)) {
            float raw[NB] = {0};
            analyse(p, s->v[c].ref, c);
            for (int k = 1; k < BINS; k++) raw[p->band[k]] += power(p->bins[c][k]);
            for (int i = 0; i < NB; i++) reference[i] = fmaxf(reference[i], raw[i]);
            for (int k = 1; k <= LF; k++)
                bass_ref[k-1] = fmaxf(bass_ref[k-1], power(p->bins[c][k]));
        }
        analyse(p, s->v[c].in, c);
        if (correct)
            for (int k = 0; k < BINS; k++) p->bins[c][k] *= ceq[k];
        for (int k = 1; k < BINS; k++)
            level[c][p->band[k]] += power(p->bins[c][k]);
    }
    /* Isolate VolMax placement: only PRE feeds the nominal boost to the
     * regulator's sidechain. Factor the common gain into drive() once,
     * so both placements keep the same ceiling and LF/dialog detectors. */
    /* Use the measured thresholds, with a local quadratic knee finishing at
     * the high threshold. Only non-isolated bands share the strongest cut. */
    for (int i = 0; i < NB; i++) {
        const struct reg *r = &regulator[i];
        float detected = fmaxf(level[0][i],level[1][i]);
        float db = db_power(norm*fmaxf(detected, .70794578f*reference[i])) + sidechain_db;
        float width = (r->upper-r->lower)*KNEE;
        float d = db-r->upper;
        cut[i] = !regulate || d <= -width ? 0 : SLOPE * (d >= 0 ? d + width/2 :
                 (d+width)*(d+width)/(2*width));
        if (!r->isolated)
            coupled = fmaxf(coupled, cut[i]);
    }
    for (int i = 0; i < NB; i++)
        gain[i] = follow(&s->reduction[i], regulator[i].isolated ? cut[i] : coupled,
                         REG_ATTACK, REG_RELEASE);
    articulation(p,level,norm,gain);
    /* Each low bin is 46.875 Hz. Interpret the final knee/gain pair in
     * each row as a straight downward curve ending at 0 dBFS. No makeup. */
    for (int k = 1; k <= LF; k++) {
        const struct bass *b = &low[k-1];
        float detected = fmaxf(power(p->bins[0][k]),power(p->bins[1][k]));
        float db = db_power(norm*fmaxf(detected,bass_ref[k-1]));
        float target = compress ? b->cut*fminf(1, fmaxf(0, 1-db/b->threshold)) : 0;
        float g = follow(&s->bass[k-1], target, b->attack, b->release);
        for (int c = 0; c < 2; c++)
            p->bins[c][k] *= g;
    }
    const int spatial = enabled(p,SPACE);
    float energy[2] = {0};
    for (int k = 0; k < BINS; k++) {
        if (spatial) {
            float complex side = (p->bins[0][k] - p->bins[1][k]) * p->side[k];
            p->bins[0][k] += side;
            p->bins[1][k] -= side;
        }
        for (int c = 0; c < 2; c++) {
            float complex z = p->bins[c][k] * gain[p->band[k]];
            p->bins[c][k] = z;
            energy[c] += power(z)*hp_power[k];
        }
    }
    float scale = 2.0f/(3*N);
    if (enabled(p,LEVEL))
        scale *= drive(s, .5f*norm*fmaxf(energy[0],energy[1]), nominal);
    else if (nominal > 0)
        scale *= exp2f(nominal * .16609640474f);
    for (int c = 0; c < 2; c++) {
        fftwf_execute_dft_c2r(p->inverse, p->bins[c], p->time);
        for (int j = 0; j < N; j++)
            s->v[c].out[(s->pos+j) % N] += p->time[j]*p->window[j]*scale;
    }
}

static void activate(LADSPA_Handle h)
{
    struct processor *p = h;
    memset(&p->s, 0, sizeof p->s);
    reserve_init(&p->s.headroom);
}

static void cleanup(LADSPA_Handle h)
{
    struct processor *p = h;
    if (p->forward) fftwf_destroy_plan(p->forward);
    if (p->inverse) fftwf_destroy_plan(p->inverse);
    fftwf_free(p->time);
    fftwf_free(p->bins[0]);
    fftwf_free(p->bins[1]);
    free(p);
}

static LADSPA_Handle instantiate(const LADSPA_Descriptor *desc, unsigned long rate)
{
    (void)desc;
    if (rate != RATE) return NULL;
    struct processor *p = calloc(1, sizeof *p);
    if (!p) return NULL;
    p->time = fftwf_alloc_real(N);
    for (int c = 0; c < 2; c++) p->bins[c] = fftwf_alloc_complex(BINS);
    if (!p->time || !p->bins[0] || !p->bins[1]) goto error;
    p->forward = fftwf_plan_dft_r2c_1d(N, p->time, p->bins[0], FFTW_ESTIMATE);
    p->inverse = fftwf_plan_dft_c2r_1d(N, p->bins[0], p->time, FFTW_ESTIMATE);
    if (!p->forward || !p->inverse) goto error;
    for (int i = 0; i < N; i++) p->window[i] = 0.5 - 0.5*cos(2*M_PI*i/N);
    for (int k = 0, i = 0; k < BINS; k++) {
        while (i+1 < NB && 2.0*k*RATE/N > regulator[i].hz + regulator[i+1].hz) i++;
        p->band[k] = i;
        /* Optional stereo experiment, not an object renderer. Preserve M;
         * add a small angled, nine-sample side reflection above the lows.
         * SURROUND_GAIN is zero for Music/Dynamic (surround-boost=0) and
         * scales from the vendor boost for game/Movie profiles. */
        float hz = (float)k*RATE/N;
        float width = clamp01((hz-500)/800)*clamp01((9500-hz)/3500);
        p->side[k] = SURROUND_GAIN*width*cexpf(-I*(2*M_PI*9*k/N));
    }
    activate(p);
    return p;
error:
    cleanup(p);
    return NULL;
}

static void connect_port(LADSPA_Handle h, unsigned long port, float *data)
{
    ((struct processor *)h)->port[port] = data;
}

static void run(LADSPA_Handle h, unsigned long count)
{
    struct processor *p = h;
    struct state *s = &p->s;
    const int apply = enabled(p, RESERVE);
    if (p->port[LATENCY]) *p->port[LATENCY] = N + LOOKAHEAD;
    for (unsigned long j = 0; j < count; j++) {
        float x[2];
        for (int c = 0; c < 2; c++) {
            struct voice *v = &s->v[c];
            v->in[s->pos] = p->port[c][j];
            v->ref[s->pos] = p->port[REF_L+c][j];
            x[c] = v->out[s->pos];
            v->out[s->pos] = 0;
        }
        reserve_step(&s->headroom, x, apply);
        for (int c = 0; c < 2; c++) p->port[OUT_L+c][j] = x[c];
#ifdef STUDIO2_AUDIT
        if (p->port[AUDIT_DRIVE_DB]) *p->port[AUDIT_DRIVE_DB] = s->drive_db;
        if (p->port[AUDIT_RESERVE_GAIN]) *p->port[AUDIT_RESERVE_GAIN] = s->headroom.current_gain;
#endif
        s->pos = (s->pos+1) % N;
        if (!(s->pos % HOP)) frame(p, enabled(p, REG), enabled(p, BASS));
    }
}

const LADSPA_Descriptor *ladspa_descriptor(unsigned long index)
{
    static const LADSPA_PortDescriptor ports[] = {
        LADSPA_PORT_INPUT | LADSPA_PORT_AUDIO, LADSPA_PORT_INPUT | LADSPA_PORT_AUDIO,
        LADSPA_PORT_OUTPUT | LADSPA_PORT_AUDIO, LADSPA_PORT_OUTPUT | LADSPA_PORT_AUDIO,
        [REG ... ANCHOR] = LADSPA_PORT_INPUT | LADSPA_PORT_CONTROL,
        [REF_L ... REF_R] = LADSPA_PORT_INPUT | LADSPA_PORT_AUDIO,
        [LATENCY] = LADSPA_PORT_OUTPUT | LADSPA_PORT_CONTROL
#ifdef STUDIO2_AUDIT
        , [AUDIT_DRIVE_DB] = LADSPA_PORT_OUTPUT | LADSPA_PORT_CONTROL
        , [AUDIT_RESERVE_GAIN] = LADSPA_PORT_OUTPUT | LADSPA_PORT_CONTROL
#endif
    };
    static const char *const names[] = {"Input L", "Input R", "Output L", "Output R",
        "Regulator", "Bass", "ComplexEQ", "DeEss", "Level", "Dialog", "Space", "VolMax", "PreReg",
        "Reserve", "Anchor", "Reference L", "Reference R", "latency"
#ifdef STUDIO2_AUDIT
        , "audit_drive_db", "audit_reserve_gain"
#endif
    };
    static const LADSPA_PortRangeHint hints[PORTS] = {
        [REG ... DIALOG] = {LADSPA_HINT_TOGGLED | LADSPA_HINT_DEFAULT_1, 0, 1},
        [SPACE] = {LADSPA_HINT_TOGGLED | LADSPA_HINT_DEFAULT_0, 0, 1},
        [VOLMAX] = {LADSPA_HINT_BOUNDED_BELOW | LADSPA_HINT_BOUNDED_ABOVE |
                    LADSPA_HINT_DEFAULT_MIDDLE, 0, NOMINAL_DB},
        [PRE_REG] = {LADSPA_HINT_TOGGLED | LADSPA_HINT_DEFAULT_0, 0, 1},
        [RESERVE ... ANCHOR] = {LADSPA_HINT_TOGGLED | LADSPA_HINT_DEFAULT_1, 0, 1}
    };
    static const LADSPA_Descriptor desc = {
        .UniqueID=0x522f5, .Label="y900_stockdax", .Name="Y900 Stock DAX3 (48 kHz)",
        .Maker="TB522FU", .Copyright="GPL-2.0-only", .PortCount=PORTS,
        .PortDescriptors=ports, .PortNames=names, .PortRangeHints=hints,
        .instantiate=instantiate, .connect_port=connect_port, .activate=activate,
        .run=run, .cleanup=cleanup
    };
    static const char *const harmonic_names[] = {"Input L", "Input R", "Output L", "Output R", "H2", "H3", "H4"};
    static const LADSPA_Descriptor bass = {
        .UniqueID=0x522f6, .Label="y900_partials", .Name="Y900 Harmonics (48 kHz)",
        .Maker="TB522FU", .Copyright="GPL-2.0-only", .PortCount=HPORTS,
        .PortDescriptors=ports, .PortNames=harmonic_names, .PortRangeHints=hints,
        .instantiate=new_partials, .connect_port=wire_partials, .activate=reset_partials,
        .run=run_partials, .cleanup=free
    };
    return index == 0 ? &desc : index == 1 ? &bass : NULL;
}
