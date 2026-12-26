// SPDX-License-Identifier: GPL-2.0
/*
 * Standalone Y900 SM8750 IFE980 FD 3A/calibration helper.
 *
 * Captures SC820ACS/OV13B10 Bayer through CSID IPP -> VFE PIX and programs
 * calibrated stock AWB locus / CCT CCM / 17x13 LSC mesh / GLUT / ABF using
 * the kernel FD V4L2 controls. Prototype for Dux camera FD integration.
 */
#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/videodev2.h>
#include <math.h>
#include <poll.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

#include "y900_fd_calib.h"

#define CID_EXPOSURE_ID 0x00980911u
#define CID_ANALOGUE_GAIN_ID 0x009E0903u
#define CID_VBLANK_ID 0x009E0901u
#define CID_FOCUS_ABS_ID 0x009a090aU

#define CID_CC131 0x00981900u
#define CID_GLUT160 0x00981901u
#define CID_GLUT160_ENABLE 0x00981902u
#define CID_LSC502_ENABLE 0x00981903u
#define CID_LSC502_MESH 0x00981904u
#define CID_AE_BG_STATS 0x00981905u
#define CID_ABF451_STRENGTH 0x00981906u
#define CID_WB141 0x00981907u
#define CID_CAF_STATS 0x00981908u

#define AE_BG_CELLS 256
#define AE_BG_WORDS_PER_CELL 20
#define LSC_NODES Y900_FD_LSC_NODES
#define LSC_CHANNELS 4

static const struct y900_fd_calib *g_cal;
static int g_calib_enabled = 1;
static int g_lsc_enabled = 1;
static int g_awb_enabled = 1;
static int g_ae_enabled = 1;
static double g_y_target = 2200.0;
static int g_init_ct = 0;
static double g_init_r = 0.0, g_init_b = 0.0;
static int g_ae_hold = 0;
static double g_max_exp_ms = 50.0;
static double g_fixed_lift = -999.0;
static double g_fixed_contrast = -999.0;
static int g_fixed_abf = -1;

/* Simple center-ROI luma-gradient sharpness metric for CDAF. */
static double sharpness_nv12(const unsigned char *buf, int w, int h, int bpl)
{
    if (!buf || w < 64 || h < 64 || bpl < w)
        return 0.0;
    int x0 = w * 30 / 100, x1 = w * 70 / 100;
    int y0 = h * 30 / 100, y1 = h * 70 / 100;
    x0 = x0 < 4 ? 4 : x0;
    y0 = y0 < 4 ? 4 : y0;
    x1 = x1 > w - 4 ? w - 4 : x1;
    y1 = y1 > h - 4 ? h - 4 : y1;
    double grad = 0.0, lum = 0.0;
    long n = 0;
    for (int y = y0; y < y1; y += 4) {
        const unsigned char *row = buf + (size_t)y * bpl;
        const unsigned char *up = buf + (size_t)(y - 2) * bpl;
        const unsigned char *dn = buf + (size_t)(y + 2) * bpl;
        for (int x = x0; x < x1; x += 4) {
            int gx = (int)row[x + 2] - (int)row[x - 2];
            int gy = (int)dn[x] - (int)up[x];
            grad += (double)(gx * gx + gy * gy);
            lum += row[x];
            n++;
        }
    }
    if (n <= 0)
        return 0.0;
    double my = lum / (double)n;
    return (grad / (double)n) / fmax(my * my, 100.0) * 10000.0;
}

static int xioctl(int fd, unsigned long req, void *arg)
{
    int r;
    do { r = ioctl(fd, req, arg); } while (r < 0 && errno == EINTR);
    return r;
}

static double mono_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}

static bool set_ctrl(int fd, uint32_t id, int value)
{
    struct v4l2_control c = { .id = id, .value = value };
    return xioctl(fd, VIDIOC_S_CTRL, &c) == 0;
}

static bool get_ctrl(int fd, uint32_t id, int *value)
{
    struct v4l2_control c = { .id = id };
    if (xioctl(fd, VIDIOC_G_CTRL, &c) != 0)
        return false;
    *value = c.value;
    return true;
}

static bool set_ext_bytes(int fd, uint32_t id, const void *ptr, size_t size)
{
    struct v4l2_ext_control c = {
        .id = id, .size = (uint32_t)size, .ptr = (void *)ptr,
    };
    struct v4l2_ext_controls cs = {
        .which = 0, .count = 1, .controls = &c,
    };
    return xioctl(fd, VIDIOC_S_EXT_CTRLS, &cs) == 0;
}

static bool get_ext_bytes(int fd, uint32_t id, void *ptr, size_t size)
{
    struct v4l2_ext_control c = {
        .id = id, .size = (uint32_t)size, .ptr = ptr,
    };
    struct v4l2_ext_controls cs = {
        .which = 0, .count = 1, .controls = &c,
    };
    return xioctl(fd, VIDIOC_G_EXT_CTRLS, &cs) == 0;
}

static bool set_exp_gain_cooldown(int sensor_fd, int exp, int gain)
{
    struct v4l2_ext_control cs[2];
    memset(cs, 0, sizeof(cs));
    cs[0].id = CID_EXPOSURE_ID;
    cs[0].value = exp;
    cs[1].id = CID_ANALOGUE_GAIN_ID;
    cs[1].value = gain;
    struct v4l2_ext_controls ctrls;
    memset(&ctrls, 0, sizeof(ctrls));
    ctrls.which = 0;
    ctrls.count = 2;
    ctrls.controls = cs;
    if (xioctl(sensor_fd, VIDIOC_S_EXT_CTRLS, &ctrls) == 0)
        return true;
    bool a = set_ctrl(sensor_fd, CID_EXPOSURE_ID, exp);
    bool b = set_ctrl(sensor_fd, CID_ANALOGUE_GAIN_ID, gain);
    return a || b;
}

static bool query_range(int fd, uint32_t id, int *min, int *max, int *def)
{
    struct v4l2_queryctrl qc;
    memset(&qc, 0, sizeof(qc));
    qc.id = id;
    if (xioctl(fd, VIDIOC_QUERYCTRL, &qc) != 0 || qc.maximum < qc.minimum)
        return false;
    *min = qc.minimum;
    *max = qc.maximum;
    *def = qc.default_value;
    return true;
}

/* Find /dev node by sysfs video4linux name (exact or prefix). */
static int find_dev_node(const char *want, bool prefix, char *out, size_t outlen)
{
    DIR *dir = opendir("/sys/class/video4linux");
    if (!dir)
        return -1;
    struct dirent *de;
    int found = -1;
    while ((de = readdir(dir))) {
        if (strncmp(de->d_name, "video", 5) != 0 &&
            strncmp(de->d_name, "v4l-subdev", 10) != 0)
            continue;
        char path[512], name[128];
        snprintf(path, sizeof(path), "/sys/class/video4linux/%s/name", de->d_name);
        FILE *f = fopen(path, "r");
        if (!f)
            continue;
        if (fgets(name, sizeof(name), f)) {
            size_t n = strlen(name);
            while (n && (name[n - 1] == '\n' || name[n - 1] == '\r'))
                name[--n] = 0;
            bool match = prefix ? strncmp(name, want, strlen(want)) == 0
                                : strcmp(name, want) == 0;
            if (match) {
                snprintf(out, outlen, "/dev/%.*s",
                         (int)(outlen > 6 ? outlen - 6 : 0), de->d_name);
                found = 0;
                fclose(f);
                break;
            }
        }
        fclose(f);
    }
    closedir(dir);
    return found;
}

static double clampd(double v, double lo, double hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

/* Align an exposure line count to the nearest 10 ms (50 Hz half-period). */
static int snap_exp_half_cycle(int exp_lines, double line_us, int exp_min, int exp_max)
{
    double exp_us = (double)exp_lines * line_us;
    if (exp_us < 10000.0)
        return exp_lines;
    double half_f = exp_us / 10000.0;
    int half = (int)floor(half_f + 0.5);
    if (half < 1)
        half = 1;
    int snapped = (int)lround((half * 10000.0) / line_us);
    return (int)clampd(snapped, exp_min, exp_max);
}

/* Compute the VBLANK value needed to raise exp_max to target_lines. */
static int compute_vblank_for_exp(int cur_exp_max, int cur_vb, int target_lines,
                                  int vb_min, int vb_max)
{
    if (target_lines <= cur_exp_max)
        return cur_vb;
    return (int)clampd((double)cur_vb + (target_lines - cur_exp_max),
                       (double)vb_min, (double)vb_max);
}

static int32_t s12(double v)
{
    long r = lround(clampd(v, -2048.0, 2047.0));
    return (int32_t)((r < 0 ? (r + 4096) : r) & 0xFFF);
}

static void locus_at(const struct y900_fd_calib *cal, double ct, double *rg, double *bg)
{
    if (ct <= cal->locus[0].ct) {
        *rg = cal->locus[0].rg; *bg = cal->locus[0].bg; return;
    }
    for (int i = 0; i + 1 < cal->locus_count; i++) {
        const struct y900_fd_locus_pt *a = &cal->locus[i], *b = &cal->locus[i + 1];
        if (ct <= b->ct) {
            double t = (ct - a->ct) / (double)(b->ct - a->ct);
            *rg = a->rg + (b->rg - a->rg) * t;
            *bg = a->bg + (b->bg - a->bg) * t;
            return;
        }
    }
    *rg = cal->locus[cal->locus_count - 1].rg;
    *bg = cal->locus[cal->locus_count - 1].bg;
}

/* Map raw WB gains (G/R, G/B) back to CCT through calibrated locus R/B ratio. */
static double cct_from_gains(const struct y900_fd_calib *cal, double rgain, double bgain)
{
    if (bgain <= 1e-6)
        return cal->locus[cal->locus_count - 1].ct;
    double ratio = rgain / bgain; /* locus bg/rg = (G/Rgain)/(G/Bgain) */
    double prev_r = cal->locus[0].bg / cal->locus[0].rg;
    if (ratio <= prev_r)
        return cal->locus[0].ct;
    for (int i = 1; i < cal->locus_count; i++) {
        double cur_r = cal->locus[i].bg / cal->locus[i].rg;
        if (ratio <= cur_r) {
            double t = (ratio - prev_r) / (cur_r - prev_r);
            return cal->locus[i - 1].ct + (cal->locus[i].ct - cal->locus[i - 1].ct) * t;
        }
        prev_r = cur_r;
    }
    return cal->locus[cal->locus_count - 1].ct;
}

static int lsc_index_at(const struct y900_fd_calib *cal, double ct)
{
    int best = 0;
    double best_dist = 1e9;
    for (int i = 0; i < cal->lsc_count; i++) {
        const struct y900_fd_lsc_map *m = &cal->lsc[i];
        if (ct >= m->ct_min && ct <= m->ct_max)
            return i;
        double d = ct < m->ct_min ? m->ct_min - ct : ct - m->ct_max;
        if (d < best_dist) { best = i; best_dist = d; }
    }
    return best;
}

static int lsc_index_hysteresis(const struct y900_fd_calib *cal, double ct,
                                int cur_idx, double hyst);

static void ccm_at(const struct y900_fd_calib *cal, double ct, double m[3][3])
{
    const struct y900_fd_ccm_pt *a = &cal->ccm[0], *b = &cal->ccm[cal->ccm_count - 1];
    if (ct <= a->ct) {
        memcpy(m, a->m, sizeof(a->m));
        return;
    }
    if (ct >= b->ct) {
        memcpy(m, b->m, sizeof(b->m));
        return;
    }
    for (int i = 0; i + 1 < cal->ccm_count; i++) {
        a = &cal->ccm[i];
        b = &cal->ccm[i + 1];
        if (ct <= b->ct) {
            double t = (ct - a->ct) / (double)(b->ct - a->ct);
            for (int r = 0; r < 3; r++)
                for (int c = 0; c < 3; c++)
                    m[r][c] = a->m[r][c] + (b->m[r][c] - a->m[r][c]) * t;
            return;
        }
    }
}

static bool program_cc131(int vfe_fd, double rgain, double bgain, double ct)
{
    double ccm[3][3], m[3][3];
    ccm_at(g_cal, ct, ccm);
    double wb[3] = { rgain, 1.0, bgain }; /* [R, G, B] */
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 3; c++)
            m[r][c] = ccm[r][c] * wb[c] * 256.0;
    const int order[3] = { 1, 2, 0 }; /* hardware input columns G,B,R */
    uint32_t words[10];
    memset(words, 0, sizeof(words));
    for (int ci = 0; ci < 3; ci++) {
        int in_ch = order[ci];
        int32_t cg = s12(m[1][in_ch]);
        int32_t cb = s12(m[2][in_ch]);
        int32_t cr = s12(m[0][in_ch]);
        words[ci * 2 + 0] = (uint32_t)(cg & 0xFFFF) | ((uint32_t)(cb & 0xFFFF) << 16);
        words[ci * 2 + 1] = (uint32_t)cr;
    }
    words[9] = 1;
    return set_ext_bytes(vfe_fd, CID_CC131, words, sizeof(words));
}

static void build_glut160_lut(double shadow_lift, double contrast, uint32_t lut[3 * 64])
{
    int pts[65];
    for (int i = 0; i < 65; i++) {
        double x = i / 64.0;
        double xh = (x * (1.0 + shadow_lift)) / (1.0 + shadow_lift * x);
        double y = pow(clampd(xh, 0.0, 1.0), 1.0 / 2.2);
        if (contrast > 0.001) {
            double s = y * y * (3.0 - 2.0 * y);
            y = y * (1.0 - contrast) + s * contrast;
        }
        pts[i] = (int)lround(clampd(y * 1023.0, 0.0, 1023.0));
    }
    for (int i = 0; i < 64; i++) {
        uint32_t base = (uint32_t)pts[i] & 0x3FF;
        int32_t delta = pts[i + 1] - pts[i];
        uint32_t v = ((uint32_t)(delta & 0x3FF) << 10) | base;
        lut[0 * 64 + i] = v;
        lut[1 * 64 + i] = v;
        lut[2 * 64 + i] = v;
    }
}

static bool program_glut160(int vfe_fd, double shadow_lift, double contrast)
{
    uint32_t lut[3 * 64];
    build_glut160_lut(shadow_lift, contrast, lut);
    if (!set_ext_bytes(vfe_fd, CID_GLUT160, lut, sizeof(lut)))
        return false;
    return set_ctrl(vfe_fd, CID_GLUT160_ENABLE, 1);
}

static bool program_lsc(int vfe_fd, int lsc_idx)
{
    if (lsc_idx < 0 || lsc_idx >= g_cal->lsc_count)
        return false;
    const struct y900_fd_lsc_map *map = &g_cal->lsc[lsc_idx];
    size_t sz = sizeof(map->mesh);
    struct v4l2_ext_control qc;
    struct v4l2_ext_controls qcs;
    memset(&qc, 0, sizeof(qc));
    memset(&qcs, 0, sizeof(qcs));
    qc.id = CID_LSC502_MESH;
    qc.size = 0;
    qcs.which = 0;
    qcs.count = 1;
    qcs.controls = &qc;
    int qr = xioctl(vfe_fd, VIDIOC_G_EXT_CTRLS, &qcs);
    int qerr = errno;
    unsigned int expect = qc.size;
    /*
     * A zero-sized G_EXT_CTRLS is a size query: the kernel returns -ENOSPC
     * and fills qc.size with the expected payload size. Only a zero size or
     * an unrelated error is a real failure.
     */
    if (expect == 0 || (qr != 0 && qerr != ENOSPC)) {
        fprintf(stderr, "LSC502 probe failed rc=%d errno=%d expect=%u local=%zu\n",
                qr, qerr, expect, sz);
        return false;
    }
    unsigned int send = expect > sz ? expect : (unsigned int)sz;
    unsigned char *buf = calloc(1, send);
    if (!buf)
        return false;
    memcpy(buf, map->mesh, sz);
    bool ok = set_ext_bytes(vfe_fd, CID_LSC502_MESH, buf, send);
    free(buf);
    if (!ok) {
        fprintf(stderr, "LSC502 mesh failed idx=%d size=%u errno=%d (%s)\n",
                lsc_idx, send, errno, strerror(errno));
        return false;
    }
    if (!set_ctrl(vfe_fd, CID_LSC502_ENABLE, g_lsc_enabled ? 1 : 0)) {
        fprintf(stderr, "LSC502 enable failed errno=%d (%s)\n", errno, strerror(errno));
        return false;
    }
    return true;
}

static void update_abf(int vfe_fd, double gain_x, int *last_abf)
{
    int abf = g_fixed_abf >= 0 ? g_fixed_abf :
              (int)lround(clampd(14.0 + 4.5 * gain_x, 16.0, 80.0));
    abf = (int)clampd(abf, 0.0, 100.0);
    if (*last_abf < 0 || abs(abf - *last_abf) >= 4 || g_fixed_abf >= 0) {
        if (set_ctrl(vfe_fd, CID_ABF451_STRENGTH, abf))
            *last_abf = abf;
    }
}

struct ae_result {
    double y_mean, sat_frac, r_sum, g_sum, b_sum, awb_w;
    double cell_ys[256];
    int cell_y_count;
    bool valid;
};

static struct ae_result measure_ae(int vfe_fd, const double *weights, uint32_t *stats)
{
    struct ae_result r;
    memset(&r, 0, sizeof(r));
    if (!get_ext_bytes(vfe_fd, CID_AE_BG_STATS, stats,
                       AE_BG_CELLS * AE_BG_WORDS_PER_CELL * sizeof(uint32_t))) {
        return r;
    }
    double wy = 0.0, wt = 0.0, rsum = 0.0, gsum = 0.0, bsum = 0.0, aww = 0.0;
    uint64_t total_pix = 0, sat_pix = 0;
    for (int cell = 0; cell < AE_BG_CELLS; cell++) {
        const uint32_t *b = stats + cell * AE_BG_WORDS_PER_CELL;
        uint32_t c14 = b[14], c15 = b[15], c16 = b[16], c17 = b[17], c18 = b[18], c19 = b[19];
        uint32_t cnt_r = c14 ? c14 : (b[1] >> 16);
        uint32_t cnt_gr = c15 ? c15 : (b[3] >> 16);
        uint32_t cnt_gb = c16 ? c16 : (b[5] >> 16);
        uint32_t cnt_b = c17 ? c17 : (b[7] >> 16);
        uint32_t cnt_y = c18 ? c18 : (b[9] >> 16);
        uint32_t sat_y = c18 ? c19 : (b[9] & 0xFFFF);
        if (!cnt_y)
            continue;
        double y_cell = (double)b[8] / (double)cnt_y;
        if (r.cell_y_count < 256)
            r.cell_ys[r.cell_y_count++] = y_cell;
        double w = weights[cell];
        wy += y_cell * w;
        wt += w;
        sat_pix += sat_y;
        total_pix += cnt_y;
        if (cnt_r && cnt_gr && cnt_gb && cnt_b &&
            y_cell > 40.0 && y_cell < 12000.0 && sat_y * 10 < cnt_y) {
            double rc = (double)b[0] / (double)cnt_r;
            double gc = 0.5 * ((double)b[2] / (double)cnt_gr +
                               (double)b[4] / (double)cnt_gb);
            double bc = (double)b[6] / (double)cnt_b;
            if (g_cal->swap_rb) {
                double t = rc; rc = bc; bc = t;
            }
            rsum += rc; gsum += gc; bsum += bc;
            aww += 1.0;
        }
    }
    if (wt <= 0.0 || total_pix == 0)
        return r;
    r.y_mean = fmax(1.0, wy / wt);
    r.sat_frac = (double)sat_pix / (double)total_pix;
    r.r_sum = rsum; r.g_sum = gsum; r.b_sum = bsum; r.awb_w = aww;
    r.valid = true;
    return r;
}

static int cmp_double(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

struct a3_state {
    int exp_min, exp_max, gain_min, gain_max, gain_unity;
    double line_us;
    int cur_exp, cur_gain;
    double cur_r, cur_b;
    double cur_ct;
    int cur_lsc;
    double cur_lift, cur_contrast;
    double last_lift;
    double last_y, last_sat;
    int last_abf;
    uint64_t frame;
    double last_ae_write_ms;
    double weights[256];
    uint32_t stats[AE_BG_CELLS * AE_BG_WORDS_PER_CELL];
};

static void a3_init(struct a3_state *a, int sensor_fd, int vfe_fd)
{
    memset(a, 0, sizeof(*a));
    a->exp_min = g_cal->exp_min; a->exp_max = g_cal->exp_max;
    a->gain_min = g_cal->gain_min; a->gain_max = g_cal->gain_max;
    a->gain_unity = g_cal->gain_unity;
    a->line_us = g_cal->line_us;
    int mn, mx, df;
    if (query_range(sensor_fd, CID_EXPOSURE_ID, &mn, &mx, &df)) {
        a->exp_min = mn > 0 ? mn : 1;
        a->exp_max = mx >= a->exp_min ? mx : a->exp_max;
    }
    if (query_range(sensor_fd, CID_ANALOGUE_GAIN_ID, &mn, &mx, &df)) {
        a->gain_min = mn > 0 ? mn : 1;
        a->gain_max = mx >= a->gain_min ? mx : a->gain_max;
    }
    /* Extend VTS when the sensor's default exposure ceiling is below the
     * requested low-light exposure (e.g. SC820ACS 20fps VTS=3867 lines). */
    if (g_max_exp_ms > 0.0) {
        int vmn, vmx, vdf, vcur;
        if (query_range(sensor_fd, CID_VBLANK_ID, &vmn, &vmx, &vdf) &&
            get_ctrl(sensor_fd, CID_VBLANK_ID, &vcur)) {
            int target = (int)lround(g_max_exp_ms * 1000.0 / a->line_us);
            if (target > a->exp_max) {
                int new_vb = compute_vblank_for_exp(a->exp_max, vcur, target,
                                                    vmn, vmx);
                if (new_vb > vcur &&
                    set_ctrl(sensor_fd, CID_VBLANK_ID, new_vb)) {
                    if (query_range(sensor_fd, CID_EXPOSURE_ID, &mn, &mx, &df) &&
                        mx >= a->exp_min)
                        a->exp_max = mx;
                    printf("extend exposure vblank=%d..%d cur->%d exp_max=%d target=%.1fms\n",
                           vmn, vmx, new_vb, a->exp_max, g_max_exp_ms);
                }
            }
        }
    }
    int v = a->gain_min;
    if (!get_ctrl(sensor_fd, CID_ANALOGUE_GAIN_ID, &v))
        v = a->gain_min;
    a->cur_gain = v;
    v = a->exp_max;
    if (!get_ctrl(sensor_fd, CID_EXPOSURE_ID, &v))
        v = a->exp_max;
    a->cur_exp = v;
    for (int cell = 0; cell < 256; cell++) {
        double gx = (cell % 16), gy = (cell / 16);
        double dx = (gx - 7.5) / 7.5, dy = (gy - 7.5) / 7.5;
        a->weights[cell] = 1.0 + 1.5 * exp(-(dx * dx + dy * dy) * 2.0);
    }
    a->cur_ct = g_init_ct > 0 ? (double)g_init_ct : 5000.0;
    double rg, bg;
    locus_at(g_cal, a->cur_ct, &rg, &bg);
    a->cur_r = 1.0 / rg;
    a->cur_b = 1.0 / bg;
    if (g_init_r > 0.0 && g_init_b > 0.0) {
        a->cur_r = g_init_r;
        a->cur_b = g_init_b;
    }
    a->cur_lsc = lsc_index_hysteresis(g_cal, a->cur_ct, -1, 150.0);
    a->cur_lift = g_fixed_lift > -900.0 ? g_fixed_lift : 0.10;
    a->cur_contrast = g_fixed_contrast > -900.0 ? g_fixed_contrast : 0.12;
    a->last_lift = a->cur_lift;
    a->last_abf = -1;
    a->frame = 0;
    a->last_ae_write_ms = 0.0;

    if (!g_calib_enabled)
        return;
    uint32_t unity_wb[3] = { 1024, 1024, 1024 };
    if (!set_ext_bytes(vfe_fd, CID_WB141, unity_wb, sizeof(unity_wb)))
        fprintf(stderr, "warn: WB141 unity failed\n");
    if (!program_glut160(vfe_fd, a->cur_lift, a->cur_contrast))
        fprintf(stderr, "warn: GLUT160 failed\n");
    if (!program_lsc(vfe_fd, a->cur_lsc))
        fprintf(stderr, "warn: LSC502 failed\n");
    if (!program_cc131(vfe_fd, a->cur_r, a->cur_b, a->cur_ct))
        fprintf(stderr, "warn: CC131 failed\n");
    double gain_x = (double)a->cur_gain / a->gain_unity;
    update_abf(vfe_fd, gain_x, &a->last_abf);
    if (g_ae_enabled) {
        if (!set_exp_gain_cooldown(sensor_fd, a->cur_exp, a->cur_gain))
            fprintf(stderr, "warn: initial exposure/gain write failed\n");
    }
}

/*
 * Re-apply the current 3A state after the VFE stream is stopped/restarted
 * (for example while switching PIX output geometry for a full-resolution
 * still). camss_vfe_start() reprograms the FD defaults and clears the IQ
 * dirty mask, so every block must be written again explicitly.
 */
static void __attribute__((unused))
a3_reapply(struct a3_state *a, int sensor_fd, int vfe_fd)
{
    if (!g_calib_enabled)
        return;
    uint32_t unity_wb[3] = { 1024, 1024, 1024 };
    if (!set_ext_bytes(vfe_fd, CID_WB141, unity_wb, sizeof(unity_wb)))
        fprintf(stderr, "warn: WB141 unity failed\n");
    if (!program_glut160(vfe_fd, a->cur_lift, a->cur_contrast))
        fprintf(stderr, "warn: GLUT160 failed\n");
    if (!program_lsc(vfe_fd, a->cur_lsc))
        fprintf(stderr, "warn: LSC502 failed\n");
    if (!program_cc131(vfe_fd, a->cur_r, a->cur_b, a->cur_ct))
        fprintf(stderr, "warn: CC131 failed\n");
    a->last_abf = -1;
    update_abf(vfe_fd, (double)a->cur_gain / a->gain_unity, &a->last_abf);
    a->last_lift = a->cur_lift;
    a->last_ae_write_ms = 0.0;
    if (g_ae_enabled &&
        !set_exp_gain_cooldown(sensor_fd, a->cur_exp, a->cur_gain))
        fprintf(stderr, "warn: exposure/gain reapply failed\n");
}

static void a3_step(struct a3_state *a, int sensor_fd, int vfe_fd, bool verbose)
{
    a->frame++;
    struct ae_result ae = measure_ae(vfe_fd, a->weights, a->stats);
    if (!ae.valid) {
        if (verbose)
            fprintf(stderr, "frame %llu: AE_BG stats unavailable\n",
                    (unsigned long long)a->frame);
        return;
    }
    double gain_x = (double)a->cur_gain / a->gain_unity;
    a->last_y = ae.y_mean;
    a->last_sat = ae.sat_frac;

    if (g_awb_enabled && ae.awb_w >= 4.0 && ae.r_sum > 1.0 && ae.b_sum > 1.0) {
        double rt = clampd(ae.g_sum / ae.r_sum, 0.75, 2.85);
        double bt = clampd(ae.g_sum / ae.b_sum, 0.75, 2.85);
        double rb = rt / bt;
        if (rb > 2.85) rt = bt * 2.85;
        else if (rb < 0.35) bt = rt / 0.35;
        double alpha = a->frame <= 4 ? 0.50 : 0.25;
        a->cur_r = (1.0 - alpha) * a->cur_r + alpha * rt;
        a->cur_b = (1.0 - alpha) * a->cur_b + alpha * bt;
        double new_ct = cct_from_gains(g_cal, a->cur_r, a->cur_b);
        new_ct = clampd(new_ct, g_cal->locus[0].ct,
                        g_cal->locus[g_cal->locus_count - 1].ct);
        int new_lsc = lsc_index_hysteresis(g_cal, new_ct, a->cur_lsc, 150.0);
        if (fabs(new_ct - a->cur_ct) >= 150.0 || a->frame <= 6) {
            a->cur_ct = new_ct;
            program_cc131(vfe_fd, a->cur_r, a->cur_b, a->cur_ct);
        }
        if (new_lsc != a->cur_lsc) {
            a->cur_lsc = new_lsc;
            program_lsc(vfe_fd, a->cur_lsc);
        }
    }

    if (g_calib_enabled && g_fixed_lift < -900.0 && g_fixed_contrast < -900.0 &&
        (a->frame % 4) == 0 && ae.cell_y_count >= 16) {
        double ys[256];
        memcpy(ys, ae.cell_ys, sizeof(double) * ae.cell_y_count);
        qsort(ys, ae.cell_y_count, sizeof(double), cmp_double);
        double p50 = fmax(50.0, ys[ae.cell_y_count / 2]);
        double p95 = ys[(ae.cell_y_count * 95) / 100];
        double dr = p95 / p50;
        double target_lift = clampd(0.08 + (dr - 2.5) * 0.12 + ae.sat_frac * 3.0, 0.05, 0.55);
        double target_contrast = dr > 3.5 ? 0.10 : 0.16;
        a->cur_lift = 0.80 * a->cur_lift + 0.20 * target_lift;
        a->cur_contrast = 0.80 * a->cur_contrast + 0.20 * target_contrast;
        if (a->last_lift < 0.0 || fabs(a->cur_lift - a->last_lift) >= 0.03) {
            program_glut160(vfe_fd, a->cur_lift, a->cur_contrast);
            a->last_lift = a->cur_lift;
        }
    }

    double now = mono_ms();
    if (g_ae_enabled && !g_ae_hold && (a->frame % 2) == 0 && (now - a->last_ae_write_ms) >= 100.0) {
        double y_target = g_y_target;
        if (ae.sat_frac > 0.015) {
            double backoff = fmax(0.45, 1.0 - (ae.sat_frac - 0.015) * 8.0);
            y_target *= backoff;
        }
        double ratio = y_target / ae.y_mean;
        if (ratio < 0.94 || ratio > 1.06) {
            double step = clampd(pow(ratio, 0.5), 0.70, 1.45);
            double total_exp = (double)a->cur_exp * gain_x * step;
            int new_exp = (int)lround(clampd(total_exp, a->exp_min, a->exp_max));
            new_exp = snap_exp_half_cycle(new_exp, a->line_us,
                                          a->exp_min, a->exp_max);
            double min_g = (double)a->gain_min / a->gain_unity;
            double max_g = (double)a->gain_max / a->gain_unity;
            double new_gx = clampd(total_exp / fmax(1.0, (double)new_exp), min_g, max_g);
            int new_gain = (int)lround(clampd(new_gx * a->gain_unity,
                                              a->gain_min, a->gain_max));
            if ((new_exp != a->cur_exp || new_gain != a->cur_gain) &&
                set_exp_gain_cooldown(sensor_fd, new_exp, new_gain)) {
                a->cur_exp = new_exp;
                a->cur_gain = new_gain;
                a->last_ae_write_ms = now;
                update_abf(vfe_fd, (double)a->cur_gain / a->gain_unity, &a->last_abf);
            }
        }
    }

    if (verbose || (a->frame % 10) == 0) {
        printf("frame=%llu y=%.1f sat=%.4f exp=%d gain=%d (%.2fx) "
               "awb=%.3f/%.3f awb_cells=%.0f ct=%.0f lsc=%d lift=%.2f contrast=%.2f\n",
               (unsigned long long)a->frame, ae.y_mean, ae.sat_frac,
               a->cur_exp, a->cur_gain, (double)a->cur_gain / a->gain_unity,
               a->cur_r, a->cur_b, ae.awb_w, a->cur_ct, a->cur_lsc,
               a->cur_lift, a->cur_contrast);
        fflush(stdout);
    }
}

static int lsc_index_hysteresis(const struct y900_fd_calib *cal, double ct,
                                int cur_idx, double hyst)
{
    if (cur_idx >= 0 && cur_idx < cal->lsc_count) {
        const struct y900_fd_lsc_map *m = &cal->lsc[cur_idx];
        if (ct >= (double)m->ct_min - hyst && ct <= (double)m->ct_max + hyst)
            return cur_idx;
    }
    return lsc_index_at(cal, ct);
}

/* Rotate NV12 image by 180 degrees in place-compatible dimensions. */
static void rotate180_nv12(const unsigned char *src, unsigned char *dst,
                           int w, int h, int bpl)
{
    int uv_h = h / 2;
    size_t total = (size_t)bpl * h * 3 / 2;
    memset(dst, 0, total);
    for (int y = 0; y < h; y++) {
        const unsigned char *s = src + (size_t)y * bpl;
        unsigned char *d = dst + (size_t)(h - 1 - y) * bpl;
        for (int x = 0; x < w; x++)
            d[w - 1 - x] = s[x];
    }
    const unsigned char *suv = src + (size_t)bpl * h;
    unsigned char *duv = dst + (size_t)bpl * h;
    for (int y = 0; y < uv_h; y++) {
        const unsigned char *s = suv + (size_t)y * bpl;
        unsigned char *d = duv + (size_t)(uv_h - 1 - y) * bpl;
        for (int x = 0; x < w / 2; x++) {
            d[(w / 2 - 1 - x) * 2 + 0] = s[x * 2 + 0];
            d[(w / 2 - 1 - x) * 2 + 1] = s[x * 2 + 1];
        }
    }
}

static int selftest(void)
{
    int fail = 0;
    const struct y900_fd_calib *cals[3] = {
        &y900_fd_calib_sc820acs, &y900_fd_calib_ov13b10, &y900_fd_calib_ov02b10,
    };
    for (int si = 0; si < 3; si++) {
        const struct y900_fd_calib *c = cals[si];
        for (int i = 0; i < c->locus_count; i++) {
            double rg, bg;
            locus_at(c, c->locus[i].ct, &rg, &bg);
            double ct = cct_from_gains(c, 1.0 / rg, 1.0 / bg);
            if (fabs(ct - c->locus[i].ct) > 2.0) {
                printf("FAIL %s locus roundtrip ct=%d got=%.2f\n", c->name, c->locus[i].ct, ct);
                fail++;
            }
        }
        for (int i = 0; i < c->lsc_count; i++) {
            const struct y900_fd_lsc_map *m = &c->lsc[i];
            double ct = (m->ct_min + m->ct_max) / 2.0;
            if (lsc_index_at(c, ct) != i) {
                printf("FAIL %s lsc select ct=%.0f idx=%d\n", c->name, ct, lsc_index_at(c, ct));
                fail++;
            }
            for (int ch = 0; ch < 4; ch++) {
                unsigned corner = m->mesh[ch][0];
                unsigned center = m->mesh[ch][6 * 17 + 8];
                if (center < 900 || center > 1200 || corner <= center + 500) {
                    printf("FAIL %s lsc mesh ch=%d center=%u corner=%u\n",
                           c->name, ch, center, corner);
                    fail++;
                }
            }
        }
        for (int i = 0; i < c->ccm_count; i++) {
            double m[3][3];
            ccm_at(c, c->ccm[i].ct, m);
            for (int r = 0; r < 3; r++) {
                double sum = m[r][0] + m[r][1] + m[r][2];
                if (fabs(sum - 1.0) > 0.01) {
                    printf("FAIL %s ccm ct=%d row=%d sum=%.3f\n", c->name, c->ccm[i].ct, r, sum);
                    fail++;
                }
            }
        }
        /* Verify the WB/CCM packing scales and clamps without overflow. */
        double m[3][3], ccm[3][3];
        ccm_at(c, 5000.0, ccm);
        double rg, bg;
        locus_at(c, 5000.0, &rg, &bg);
        double wb[3] = { 1.0 / rg, 1.0, 1.0 / bg };
        for (int r = 0; r < 3; r++)
            for (int col = 0; col < 3; col++)
                m[r][col] = ccm[r][col] * wb[col] * 256.0;
        for (int r = 0; r < 3; r++)
            for (int col = 0; col < 3; col++) {
                int32_t q = s12(m[r][col]);
                if (q < 0 || q > 0xfff) { printf("FAIL s12\n"); fail++; }
            }
    }
    /* AF sharpness metric: textured checkerboard must score far above flat. */
    {
        const int sw = 256, sh = 256;
        unsigned char *img = calloc(1, (size_t)sw * sh);
        if (!img) {
            fail++;
        } else {
            for (int y = 0; y < sh; y++)
                for (int x = 0; x < sw; x++)
                    img[y * sw + x] = ((x / 4 + y / 4) & 1) ? 200 : 60;
            double s_sharp = sharpness_nv12(img, sw, sh, sw);
            memset(img, 120, (size_t)sw * sh);
            double s_flat = sharpness_nv12(img, sw, sh, sw);
            if (!(s_sharp > 100.0 && s_flat == 0.0)) {
                printf("FAIL af sharpness sharp=%.3f flat=%.3f\n", s_sharp, s_flat);
                fail++;
            }
            free(img);
        }
    }
    /* Exposure/half-cycle snap and VBLANK extension math. */
    {
        const double lu = 12.9412;
        if (snap_exp_half_cycle(2318, lu, 2, 3863) != 2318 ||
            snap_exp_half_cycle(2496, lu, 2, 3863) != 2318 ||
            snap_exp_half_cycle(3863, lu, 2, 3863) != 3863 ||
            snap_exp_half_cycle(3200, lu, 2, 3863) != 3091 ||
            snap_exp_half_cycle(500, lu, 2, 3863) != 500) {
            printf("FAIL snap_exp_half_cycle\n");
            fail++;
        }
        if (compute_vblank_for_exp(2496, 52, 3863, 0, 22552) != 1419 ||
            compute_vblank_for_exp(2496, 52, 2000, 0, 22552) != 52 ||
            compute_vblank_for_exp(100, 0, 500, 0, 300) != 300) {
            printf("FAIL compute_vblank_for_exp\n");
            fail++;
        }
    }
    /* LSC index hysteresis at the 3400/4449/5749 K boundaries. */
    {
        const struct y900_fd_calib *c = &y900_fd_calib_ov13b10;
        if (lsc_index_at(c, 4463.0) != 2 ||
            lsc_index_hysteresis(c, 4463.0, 1, 150.0) != 1 ||
            lsc_index_hysteresis(c, 4463.0, 2, 150.0) != 2 ||
            lsc_index_hysteresis(c, 4700.0, 1, 150.0) != 2 ||
            lsc_index_hysteresis(c, 4200.0, 2, 150.0) != 1) {
            printf("FAIL lsc hysteresis\n");
            fail++;
        }
    }
    /* rotate180_nv12: 4x2 Y and 2x1 UV pairs with padded stride. */
    {
        const int w = 4, h = 2, bpl = 6;
        unsigned char src[6 * 3] = { 0 }, dst[6 * 3] = { 0 };
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
                src[y * bpl + x] = (unsigned char)(y * 4 + x + 1);
        src[bpl * h + 0] = 10; src[bpl * h + 1] = 20;
        src[bpl * h + 2] = 30; src[bpl * h + 3] = 40;
        rotate180_nv12(src, dst, w, h, bpl);
        if (dst[0] != 8 || dst[1] != 7 || dst[2] != 6 || dst[3] != 5 ||
            dst[bpl + 0] != 4 || dst[bpl + 3] != 1 ||
            dst[bpl * h + 0] != 30 || dst[bpl * h + 1] != 40 ||
            dst[bpl * h + 2] != 10 || dst[bpl * h + 3] != 20 ||
            dst[4] != 0 || dst[bpl * h + 4] != 0) {
            printf("FAIL rotate180_nv12\n");
            fail++;
        }
    }
    /* GLUT160 LUT packing: channels match, base/delta monotonic 0..1023 and
     * delta fits the signed 10-bit field; cover next-window sweep presets. */
    {
        const double configs[][2] = {
            { 0.14, 0.09 }, { -0.05, 1.0 }, { 0.0, 1.0 }, { -0.45, 1.0 },
            { 0.10, 0.5 },
        };
        uint32_t lut[3 * 64];
        for (size_t ci = 0; ci < sizeof(configs) / sizeof(configs[0]); ci++) {
            build_glut160_lut(configs[ci][0], configs[ci][1], lut);
            int prev = -1;
            for (int i = 0; i < 64; i++) {
                if (lut[i] != lut[64 + i] || lut[i] != lut[128 + i]) {
                    printf("FAIL glut channel mismatch cfg=%zu i=%d\n", ci, i);
                    fail++;
                    break;
                }
                uint32_t base = lut[i] & 0x3FF, delta = (lut[i] >> 10) & 0x3FF;
                if ((int)base < prev || base > 1023 || delta > 511 ||
                    (int)(base + delta) > 1023 || (i == 0 && base != 0)) {
                    printf("FAIL glut lut cfg=%zu i=%d base=%u delta=%u\n",
                           ci, i, base, delta);
                    fail++;
                    break;
                }
                prev = (int)base;
            }
        }
    }
    printf("SELFTEST %s\n", fail ? "FAIL" : "PASS");
    return fail ? 1 : 0;
}

int main(int argc, char **argv)
{
    const char *sensor_arg = "sc820acs";
    const char *out_path = "/tmp/fd_3a_final.nv12";
    const char *snap_prefix = NULL;
    const char *video_arg = NULL, *vfe_arg = NULL, *sensor_dev_arg = NULL;
    int frames = 90;
    int baseline = 0;
    int verbose = 0;
    int out_w = 0, out_h = 0;
    int focus_pos = -1;
    int af_enable = 0;
    int rotate_deg = 0;

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--sensor") && i + 1 < argc) sensor_arg = argv[++i];
        else if (!strcmp(argv[i], "--out") && i + 1 < argc) out_path = argv[++i];
        else if (!strcmp(argv[i], "--snapshots") && i + 1 < argc) snap_prefix = argv[++i];
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--out-size") && i + 1 < argc) {
            if (sscanf(argv[++i], "%dx%d", &out_w, &out_h) != 2) {
                fprintf(stderr, "--out-size expects WxH\n");
                return 2;
            }
        }
        else if (!strcmp(argv[i], "--focus-pos") && i + 1 < argc) focus_pos = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--af")) af_enable = 1;
        else if (!strcmp(argv[i], "--rotate") && i + 1 < argc) rotate_deg = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--video") && i + 1 < argc) video_arg = argv[++i];
        else if (!strcmp(argv[i], "--vfe-subdev") && i + 1 < argc) vfe_arg = argv[++i];
        else if (!strcmp(argv[i], "--sensor-subdev") && i + 1 < argc) sensor_dev_arg = argv[++i];
        else if (!strcmp(argv[i], "--baseline")) baseline = 1;
        else if (!strcmp(argv[i], "--selftest")) return selftest();
        else if (!strcmp(argv[i], "--y-target") && i + 1 < argc) g_y_target = atof(argv[++i]);
        else if (!strcmp(argv[i], "--max-exp-ms") && i + 1 < argc) g_max_exp_ms = atof(argv[++i]);
        else if (!strcmp(argv[i], "--lift") && i + 1 < argc) g_fixed_lift = atof(argv[++i]);
        else if (!strcmp(argv[i], "--contrast") && i + 1 < argc) g_fixed_contrast = atof(argv[++i]);
        else if (!strcmp(argv[i], "--abf") && i + 1 < argc) g_fixed_abf = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--ct") && i + 1 < argc) g_init_ct = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--gains") && i + 1 < argc) {
            if (sscanf(argv[++i], "%lf,%lf", &g_init_r, &g_init_b) != 2) {
                fprintf(stderr, "--gains expects R,B\n");
                return 2;
            }
        }
        else if (!strcmp(argv[i], "--verbose")) verbose = 1;
        else if (!strcmp(argv[i], "--no-lsc")) g_lsc_enabled = 0;
        else if (!strcmp(argv[i], "--no-awb")) g_awb_enabled = 0;
        else if (!strcmp(argv[i], "--no-ae")) g_ae_enabled = 0;
        else if (!strcmp(argv[i], "--no-calib")) g_calib_enabled = 0;
        else {
            fprintf(stderr, "unknown arg: %s\n", argv[i]);
            return 2;
        }
    }
    const char *vfe_name = NULL, *video_name = NULL;
    if (!strcmp(sensor_arg, "sc820acs")) {
        g_cal = &y900_fd_calib_sc820acs;
        vfe_name = "msm_vfe1_pix";
        video_name = "msm_vfe1_video3";
        if (!out_w) { out_w = 1632; out_h = 1224; }
    } else if (!strcmp(sensor_arg, "ov13b10")) {
        g_cal = &y900_fd_calib_ov13b10;
        vfe_name = "msm_vfe0_pix";
        video_name = "msm_vfe0_video3";
        if (!out_w) { out_w = 1402; out_h = 1040; }
    } else if (!strcmp(sensor_arg, "ov02b10")) {
        g_cal = &y900_fd_calib_ov02b10;
        vfe_name = "msm_vfe2_pix";
        video_name = "msm_vfe2_video3";
        if (!out_w) { out_w = 800; out_h = 600; }
    } else {
        fprintf(stderr, "unknown sensor %s\n", sensor_arg);
        return 2;
    }
    if (baseline) {
        g_calib_enabled = 0; g_lsc_enabled = 0; g_awb_enabled = 0; g_ae_enabled = 0;
    }

    char video[64], vfe_dev[64], sensor_dev[64];
    if (video_arg) snprintf(video, sizeof(video), "%s", video_arg);
    else if (find_dev_node(video_name, false, video, sizeof(video)) != 0) {
        fprintf(stderr, "cannot find %s\n", video_name); return 1;
    }
    if (vfe_arg) snprintf(vfe_dev, sizeof(vfe_dev), "%s", vfe_arg);
    else if (find_dev_node(vfe_name, false, vfe_dev, sizeof(vfe_dev)) != 0) {
        fprintf(stderr, "cannot find %s subdev\n", vfe_name); return 1;
    }
    if (sensor_dev_arg) snprintf(sensor_dev, sizeof(sensor_dev), "%s", sensor_dev_arg);
    else if (find_dev_node(sensor_arg, true, sensor_dev, sizeof(sensor_dev)) != 0) {
        fprintf(stderr, "cannot find %s sensor subdev\n", sensor_arg); return 1;
    }
    printf("devices video=%s vfe=%s sensor=%s calib=%s\n",
           video, vfe_dev, sensor_dev, baseline ? "baseline" : "calibrated");

    int vfe_fd = open(vfe_dev, O_RDWR | O_CLOEXEC);
    int sensor_fd = open(sensor_dev, O_RDWR | O_CLOEXEC);
    int vfd = open(video, O_RDWR | O_NONBLOCK | O_CLOEXEC);
    if (vfe_fd < 0 || sensor_fd < 0 || vfd < 0) {
        perror("open devices");
        return 1;
    }
    int lens_fd = -1;
    int af_min = 0, af_max = 400;
    if (focus_pos >= 0 || af_enable) {
        char lens_dev[64];
        if (find_dev_node("gt9772b", true, lens_dev, sizeof(lens_dev)) == 0) {
            lens_fd = open(lens_dev, O_RDWR | O_CLOEXEC);
            if (lens_fd >= 0) {
                int mn, mx, df;
                if (query_range(lens_fd, CID_FOCUS_ABS_ID, &mn, &mx, &df)) {
                    af_min = mn; af_max = mx;
                }
                if (af_max > 512)
                    af_max = 512;
                printf("lens=%s range=%d..%d default=%d\n", lens_dev, af_min, af_max, df);
                if (focus_pos >= 0) {
                    bool ok = set_ctrl(lens_fd, CID_FOCUS_ABS_ID, focus_pos);
                    printf("focus lens=%s pos=%d ok=%d\n", lens_dev, focus_pos, ok);
                }
            } else {
                fprintf(stderr, "warn: open %s failed\n", lens_dev);
            }
        } else {
            fprintf(stderr, "warn: no gt9772b lens subdev\n");
        }
    }

    struct a3_state a3;
    a3_init(&a3, sensor_fd, vfe_fd);
    printf("start exp_range=%d..%d gain_range=%d..%d unity=%d line_us=%.4f "
           "init_exp=%d init_gain=%d init_ct=%.0f init_awb=%.3f/%.3f\n",
           a3.exp_min, a3.exp_max, a3.gain_min, a3.gain_max, a3.gain_unity,
           a3.line_us, a3.cur_exp, a3.cur_gain, a3.cur_ct, a3.cur_r, a3.cur_b);

    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    struct v4l2_format fmt;
    memset(&fmt, 0, sizeof(fmt));
    fmt.type = type;
    fmt.fmt.pix_mp.width = (uint32_t)out_w;
    fmt.fmt.pix_mp.height = (uint32_t)out_h;
    fmt.fmt.pix_mp.pixelformat = V4L2_PIX_FMT_NV12;
    fmt.fmt.pix_mp.num_planes = 1;
    if (xioctl(vfd, VIDIOC_S_FMT, &fmt) != 0) { perror("S_FMT"); return 1; }
    printf("capture fmt=%ux%u bpl=%u sizeimage=%u fourcc=%c%c%c%c\n",
           fmt.fmt.pix_mp.width, fmt.fmt.pix_mp.height,
           fmt.fmt.pix_mp.plane_fmt[0].bytesperline,
           fmt.fmt.pix_mp.plane_fmt[0].sizeimage,
           (char)(fmt.fmt.pix_mp.pixelformat & 0xff),
           (char)((fmt.fmt.pix_mp.pixelformat >> 8) & 0xff),
           (char)((fmt.fmt.pix_mp.pixelformat >> 16) & 0xff),
           (char)((fmt.fmt.pix_mp.pixelformat >> 24) & 0xff));

    struct v4l2_requestbuffers req;
    memset(&req, 0, sizeof(req));
    req.count = 4; req.type = type; req.memory = V4L2_MEMORY_MMAP;
    if (xioctl(vfd, VIDIOC_REQBUFS, &req) != 0) { perror("REQBUFS"); return 1; }
    void *maps[4] = {0};
    size_t lens[4] = {0};
    for (unsigned i = 0; i < req.count && i < 4; i++) {
        struct v4l2_buffer b; struct v4l2_plane pl;
        memset(&b, 0, sizeof(b)); memset(&pl, 0, sizeof(pl));
        b.type = type; b.memory = V4L2_MEMORY_MMAP; b.index = i;
        b.m.planes = &pl; b.length = 1;
        if (xioctl(vfd, VIDIOC_QUERYBUF, &b) != 0) { perror("QUERYBUF"); return 1; }
        lens[i] = pl.length;
        maps[i] = mmap(NULL, lens[i], PROT_READ | PROT_WRITE, MAP_SHARED, vfd,
                       pl.m.mem_offset);
        if (maps[i] == MAP_FAILED) { maps[i] = NULL; perror("mmap"); return 1; }
        if (xioctl(vfd, VIDIOC_QBUF, &b) != 0) { perror("QBUF init"); return 1; }
    }
    if (xioctl(vfd, VIDIOC_STREAMON, &type) != 0) { perror("STREAMON"); return 1; }

    int saved_final = 0, snaps = 0;
    int af_state = 0, af_wait = 0;
    int af_coarse_pos = af_min, af_coarse_step = 40;
    int af_best_pos = af_min, af_fine_pos = af_min, af_fine_end = af_min;
    int af_fine_step = 8, af_fine_wait = 0, af_fine_best_pos = af_min;
    double af_best_fom = -1.0, af_fine_best = -1.0;
    for (int f = 0; f < frames; f++) {
        struct pollfd pfd = { .fd = vfd, .events = POLLIN | POLLERR };
        int pr = poll(&pfd, 1, 5000);
        if (pr <= 0) { fprintf(stderr, "poll timeout frame %d\n", f); break; }
        struct v4l2_buffer b; struct v4l2_plane pl;
        memset(&b, 0, sizeof(b)); memset(&pl, 0, sizeof(pl));
        b.type = type; b.memory = V4L2_MEMORY_MMAP; b.m.planes = &pl; b.length = 1;
        if (xioctl(vfd, VIDIOC_DQBUF, &b) != 0) {
            if (errno == EAGAIN) { f--; continue; }
            perror("DQBUF"); break;
        }
        a3_step(&a3, sensor_fd, vfe_fd, verbose);
        if (lens_fd >= 0 && af_enable) {
            if (af_state == 0 && f >= 12) {
                g_ae_hold = 1;
                af_coarse_pos = af_min;
                af_best_fom = -1.0;
                af_best_pos = af_min;
                set_ctrl(lens_fd, CID_FOCUS_ABS_ID, af_coarse_pos);
                af_wait = 2;
                af_state = 1;
            } else if (af_state == 1) {
                if (af_wait > 0) {
                    af_wait--;
                } else if (b.index < req.count && maps[b.index]) {
                    double fom = sharpness_nv12(maps[b.index],
                                                fmt.fmt.pix_mp.width,
                                                fmt.fmt.pix_mp.height,
                                                fmt.fmt.pix_mp.plane_fmt[0].bytesperline);
                    if (fom > af_best_fom) {
                        af_best_fom = fom;
                        af_best_pos = af_coarse_pos;
                    }
                    printf("AF coarse pos=%d fom=%.3f\n", af_coarse_pos, fom);
                    if (af_coarse_pos + af_coarse_step <= af_max) {
                        af_coarse_pos += af_coarse_step;
                        set_ctrl(lens_fd, CID_FOCUS_ABS_ID, af_coarse_pos);
                        af_wait = 2;
                    } else {
                        af_fine_pos = af_best_pos - af_coarse_step;
                        if (af_fine_pos < af_min) af_fine_pos = af_min;
                        af_fine_end = af_best_pos + af_coarse_step;
                        if (af_fine_end > af_max) af_fine_end = af_max;
                        af_fine_best = -1.0;
                        af_fine_best_pos = af_fine_pos;
                        set_ctrl(lens_fd, CID_FOCUS_ABS_ID, af_fine_pos);
                        af_fine_wait = 2;
                        af_state = 2;
                    }
                }
            } else if (af_state == 2) {
                if (af_fine_wait > 0) {
                    af_fine_wait--;
                } else if (b.index < req.count && maps[b.index]) {
                    double fom = sharpness_nv12(maps[b.index],
                                                fmt.fmt.pix_mp.width,
                                                fmt.fmt.pix_mp.height,
                                                fmt.fmt.pix_mp.plane_fmt[0].bytesperline);
                    if (fom > af_fine_best) {
                        af_fine_best = fom;
                        af_fine_best_pos = af_fine_pos;
                    }
                    printf("AF fine pos=%d fom=%.3f\n", af_fine_pos, fom);
                    if (af_fine_pos + af_fine_step <= af_fine_end) {
                        af_fine_pos += af_fine_step;
                        set_ctrl(lens_fd, CID_FOCUS_ABS_ID, af_fine_pos);
                        af_fine_wait = 2;
                    } else {
                        set_ctrl(lens_fd, CID_FOCUS_ABS_ID, af_fine_best_pos);
                        printf("AF best=%d coarse_fom=%.3f fine_fom=%.3f frames=%d\n",
                               af_fine_best_pos, af_best_fom, af_fine_best, f);
                        af_state = 3;
                        g_ae_hold = 0;
                    }
                }
            }
        }
        int save_snap = snap_prefix && (f == 0 || f == 9 || f == 24 || f == 49 || f == frames - 1);
        int save_final = (f == frames - 1);
        if ((save_snap || save_final) && b.index < req.count && maps[b.index]) {
            size_t used = pl.bytesused;
            if (used > lens[b.index]) used = lens[b.index];
            if (save_snap) {
                char path[512];
                snprintf(path, sizeof(path), "%s-%03d.nv12", snap_prefix, f);
                FILE *fp = fopen(path, "wb");
                if (fp) {
                    if (rotate_deg == 180) {
                        unsigned char *rot = calloc(1, used);
                        if (rot) {
                            rotate180_nv12(maps[b.index], rot, fmt.fmt.pix_mp.width,
                                           fmt.fmt.pix_mp.height,
                                           fmt.fmt.pix_mp.plane_fmt[0].bytesperline);
                            fwrite(rot, 1, used, fp);
                            free(rot);
                        }
                    } else {
                        fwrite(maps[b.index], 1, used, fp);
                    }
                    fclose(fp);
                    snaps++;
                }
            }
            if (save_final) {
                FILE *fp = fopen(out_path, "wb");
                if (fp) {
                    if (rotate_deg == 180) {
                        unsigned char *rot = calloc(1, used);
                        if (rot) {
                            rotate180_nv12(maps[b.index], rot, fmt.fmt.pix_mp.width,
                                           fmt.fmt.pix_mp.height,
                                           fmt.fmt.pix_mp.plane_fmt[0].bytesperline);
                            fwrite(rot, 1, used, fp);
                            free(rot);
                        }
                    } else {
                        fwrite(maps[b.index], 1, used, fp);
                    }
                    fclose(fp);
                    saved_final = 1;
                }
            }
        }
        if (xioctl(vfd, VIDIOC_QBUF, &b) != 0) { perror("QBUF"); break; }
    }
    if (xioctl(vfd, VIDIOC_STREAMOFF, &type) != 0) perror("STREAMOFF");
    printf("FINAL frames=%llu y=%.1f sat=%.4f exp=%d gain=%d awb=%.3f/%.3f ct=%.0f lsc=%d rotate=%d saved_final=%d snaps=%d\n",
           (unsigned long long)a3.frame, a3.last_y, a3.last_sat, a3.cur_exp,
           a3.cur_gain, a3.cur_r, a3.cur_b, a3.cur_ct, a3.cur_lsc, rotate_deg,
           saved_final, snaps);
    for (unsigned i = 0; i < req.count && i < 4; i++)
        if (maps[i]) munmap(maps[i], lens[i]);
    if (lens_fd >= 0) close(lens_fd);
    close(vfd); close(vfe_fd); close(sensor_fd);
    return saved_final ? 0 : 1;
}
