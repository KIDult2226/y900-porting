// SPDX-License-Identifier: GPL-2.0
/*
 * Experimental Y900 IFE980 FD hardware provider child for y900-camera-broker.
 *
 * Speaks the Braun session protocol over an inherited SOCK_SEQPACKET fd
 * (broker env Y900_BROKER_HW_CMD=/usr/lib/y900-fd-3a/ife980-fd-hw). It reuses
 * the validated 3A/calibration core in ife980_fd_3a.c, exposes BGRA preview
 * slots to the broker and encodes stills with libjpeg-turbo.
 *
 * This is an opt-in experimental path: it keeps the Braun hardware service as
 * the default. Preview/photo dimensions follow the FD VFE output sizes
 * (sc820acs 1632x1224, ov13b10 1402x1040, ov02b10 800x600) until the ISP
 * pipeline gains higher-resolution/photo tuning.
 */
#define main ife980_cli_main
#include "ife980_fd_3a.c"
#undef main

#include <linux/v4l2-controls.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/syscall.h>
#include <turbojpeg.h>
#include "fd_gpu.h"

/* Luma-only coring unsharp fallback for IFE980 FD's missing ASF block. */
static double g_sharpen = 0.45;
static double g_sharpen_thresh = 2.0;
/* Still denoise is adaptive to the AE gain: FD has no ANR/HNR/MFNR. */
static double g_denoise = 0.85;
static double g_chroma_nr = 0.80;
/* Software LTM/GTM stand-ins for the IPE blocks absent from IFE980 FD. */
static double g_ltm = 0.25;
static double g_tone = 0.12;
static int g_gpu_mode = 1;
static int g_gpu_disabled;
static int g_gpu_failed;
static int g_gpu_w, g_gpu_h;
static struct fd_gpu *g_gpu;
static int g_gpu_still_w, g_gpu_still_h;
static struct fd_gpu *g_gpu_still;
static unsigned char *g_cpu_y;
static size_t g_cpu_y_cap;

static void hw_ltm_y_plane(unsigned char *buf, int w, int h, int bpl,
                           double ltm, double tone, int radius);

#define HW_MAX_SLOTS 4
#define HW_ROUTE_DEFAULT "/usr/lib/y900-fd-3a/fd_route.sh"

struct hw_cam {
    const char *id;
    const char *vfe;
    const char *video;
    int w, h;              /* preview output (already downscaled by FD) */
    int rotate;
    int mirror;
    int native_w, native_h; /* full sensor geometry for still capture */
};

static const struct hw_cam hw_cams[] = {
    /* Front output is mirrored, matching the Braun service/broker contract. */
    { "sc820acs", "msm_vfe1_pix", "msm_vfe1_video3", 1632, 1224, 0, 1, 3264, 2448 },
    { "ov13b10", "msm_vfe0_pix", "msm_vfe0_video3", 1402, 1040, 0, 0, 4208, 3120 },
    { "ov02b10", "msm_vfe2_pix", "msm_vfe2_video3", 800, 600, 180, 0, 1600, 1200 },
};

struct hw_req {
    int kind;
    char id[64];
    float x, y;
    uint32_t shot;
    uint32_t w, h;
    int has_size;
    uint32_t slot;
    int manual;
    float ev, exposure_us, gain, wb_ct;
};

struct hw_stream {
    struct a3_state a3;
    int active;
    int streamon;
    int vfd, vfe_fd, sensor_fd, lens_fd;
    int slots_fd;
    unsigned char *slots;
    uint32_t slots_n, slot_bytes;
    bool slot_busy[HW_MAX_SLOTS];
    uint32_t seq;
    const struct hw_cam *cam;
    int out_w, out_h, rotate, mirror; /* preview contract dimensions */
    int cap_w, cap_h, bpl;           /* active VFE capture geometry */
    enum v4l2_buf_type type;
    struct v4l2_requestbuffers req;
    void *maps[4];
    size_t lens[4];
    int exp_fds[4];                  /* VFE dma-buf fds (preview zero-copy) */
    int focus_min, focus_max;
    bool focus_active;
    int focus_req_x, focus_req_y;
    int focus_state, focus_wait;
    int focus_pos, focus_best_pos;
    int focus_fine_pos, focus_fine_end, focus_fine_best;
    double focus_best_fom, focus_fine_fom;
};

static uint32_t hw_u32(const unsigned char *p)
{
    uint32_t v;
    memcpy(&v, p, sizeof(v));
    return v;
}

static void hw_put_u32(unsigned char *p, uint32_t v)
{
    memcpy(p, &v, sizeof(v));
}

static void hw_put_u64(unsigned char *p, uint64_t v)
{
    memcpy(p, &v, sizeof(v));
}

static void hw_put_f32(unsigned char *p, float v)
{
    memcpy(p, &v, sizeof(v));
}

static float hw_f32(const unsigned char *p)
{
    float v;
    memcpy(&v, p, sizeof(v));
    return v;
}

static int hw_send_msg(int fd, const void *buf, size_t len, int pass_fd, int flags)
{
    struct iovec iov = { .iov_base = (void *)buf, .iov_len = len };
    struct msghdr msg;
    memset(&msg, 0, sizeof(msg));
    msg.msg_iov = &iov;
    msg.msg_iovlen = 1;
    char control[CMSG_SPACE(sizeof(int))];
    if (pass_fd >= 0) {
        memset(control, 0, sizeof(control));
        msg.msg_control = control;
        msg.msg_controllen = sizeof(control);
        struct cmsghdr *c = CMSG_FIRSTHDR(&msg);
        c->cmsg_level = SOL_SOCKET;
        c->cmsg_type = SCM_RIGHTS;
        c->cmsg_len = CMSG_LEN(sizeof(int));
        memcpy(CMSG_DATA(c), &pass_fd, sizeof(int));
    }
    for (;;) {
        ssize_t n = sendmsg(fd, &msg, MSG_NOSIGNAL | flags);
        if (n >= 0)
            return (int)n;
        if (errno == EINTR)
            continue;
        return -errno;
    }
}

/* Returns bytes, -EAGAIN when nonblocking and empty, or -1 on EOF/error. */
static int hw_recv_msg(int fd, void *buf, size_t cap, int *out_fd, bool wait)
{
    *out_fd = -1;
    struct iovec iov = { .iov_base = buf, .iov_len = cap };
    struct msghdr msg;
    memset(&msg, 0, sizeof(msg));
    msg.msg_iov = &iov;
    msg.msg_iovlen = 1;
    char control[CMSG_SPACE(sizeof(int))];
    memset(control, 0, sizeof(control));
    msg.msg_control = control;
    msg.msg_controllen = sizeof(control);
    int flags = MSG_CMSG_CLOEXEC | (wait ? 0 : MSG_DONTWAIT);
    ssize_t n;
    for (;;) {
        n = recvmsg(fd, &msg, flags);
        if (n >= 0)
            break;
        if (errno == EINTR)
            continue;
        if (!wait && (errno == EAGAIN || errno == EWOULDBLOCK))
            return -EAGAIN;
        return -1;
    }
    if (n == 0)
        return -1;
    for (struct cmsghdr *c = CMSG_FIRSTHDR(&msg); c; c = CMSG_NXTHDR(&msg, c)) {
        if (c->cmsg_level == SOL_SOCKET && c->cmsg_type == SCM_RIGHTS) {
            int fd_in;
            memcpy(&fd_in, CMSG_DATA(c), sizeof(int));
            if (*out_fd < 0)
                *out_fd = fd_in;
            else
                close(fd_in);
        }
    }
    return (int)n;
}

static int hw_parse_req(const unsigned char *buf, int len, struct hw_req *r)
{
    memset(r, 0, sizeof(*r));
    if (len < 1)
        return -1;
    r->kind = buf[0];
    switch (r->kind) {
    case 1: {
        int n = len - 1;
        if (n > (int)sizeof(r->id) - 1)
            n = (int)sizeof(r->id) - 1;
        memcpy(r->id, buf + 1, n);
        r->id[n] = '\0';
        break;
    }
    case 3:
        if (len < 9)
            return -1;
        r->x = hw_f32(buf + 1);
        r->y = hw_f32(buf + 5);
        break;
    case 5:
        if (len < 5)
            return -1;
        r->shot = hw_u32(buf + 1);
        if (len >= 13) {
            r->w = hw_u32(buf + 5);
            r->h = hw_u32(buf + 9);
            r->has_size = 1;
        }
        break;
    case 6:
        if (len < 5)
            return -1;
        r->slot = hw_u32(buf + 1);
        break;
    case 7:
        if (len < 19)
            return -1;
        r->manual = buf[1] != 0;
        r->ev = hw_f32(buf + 2);
        r->exposure_us = hw_f32(buf + 6);
        r->gain = hw_f32(buf + 10);
        r->wb_ct = hw_f32(buf + 14);
        break;
    case 2:
    case 4:
    case 8:
        break;
    default:
        return -1;
    }
    return 0;
}

static int hw_send_opened(int fd, uint32_t w, uint32_t h, bool lens,
                          uint32_t slots, uint32_t slot_bytes, int memfd)
{
    unsigned char msg[18];
    msg[0] = 1;
    hw_put_u32(msg + 1, w);
    hw_put_u32(msg + 5, h);
    msg[9] = lens ? 1 : 0;
    hw_put_u32(msg + 10, slots);
    hw_put_u32(msg + 14, slot_bytes);
    return hw_send_msg(fd, msg, sizeof(msg), memfd, 0);
}

static void hw_send_failed(int fd, uint32_t shot, const char *text)
{
    unsigned char msg[1024];
    size_t n = strlen(text);
    if (n > sizeof(msg) - 5)
        n = sizeof(msg) - 5;
    msg[0] = 5;
    hw_put_u32(msg + 1, shot);
    memcpy(msg + 5, text, n);
    hw_send_msg(fd, msg, 5 + n, -1, 0);
}

static int hw_send_frame(int fd, uint32_t slot, uint32_t w, uint32_t h, uint64_t seq)
{
    unsigned char msg[21];
    msg[0] = 2;
    hw_put_u32(msg + 1, slot);
    hw_put_u32(msg + 5, w);
    hw_put_u32(msg + 9, h);
    hw_put_u64(msg + 13, seq);
    return hw_send_msg(fd, msg, sizeof(msg), -1, MSG_DONTWAIT);
}

static void hw_send_focused(int fd, float x, float y, uint32_t pos)
{
    unsigned char msg[13];
    msg[0] = 8;
    hw_put_f32(msg + 1, x);
    hw_put_f32(msg + 5, y);
    hw_put_u32(msg + 9, pos);
    hw_send_msg(fd, msg, sizeof(msg), -1, 0);
}

static void hw_send_shot(int fd, uint32_t shot, int saved)
{
    unsigned char msg[5];
    msg[0] = saved ? 4 : 3;
    hw_put_u32(msg + 1, shot);
    hw_send_msg(fd, msg, sizeof(msg), -1, 0);
}

static int hw_route(bool up, const char *sensor, char *video, size_t vlen)
{
    const char *script = getenv("Y900_FD_ROUTE");
    if (!script || !*script)
        script = HW_ROUTE_DEFAULT;
    char cmd[256];
    if (up)
        snprintf(cmd, sizeof(cmd), "%s up %s", script, sensor);
    else
        snprintf(cmd, sizeof(cmd), "%s down", script);
    FILE *fp = popen(cmd, "r");
    if (!fp)
        return -1;
    char line[128] = "";
    if (up) {
        while (fgets(line, sizeof(line), fp)) {
            if (!strncmp(line, "/dev/", 5))
                break;
            line[0] = '\0';
        }
        size_t n = strlen(line);
        while (n && (line[n - 1] == '\n' || line[n - 1] == '\r'))
            line[--n] = '\0';
    }
    int rc = pclose(fp);
    if (!up)
        return 0;
    if (rc != 0 || !line[0])
        return -1;
    snprintf(video, vlen, "%s", line);
    return 0;
}

static int hw_route_fmt(const char *sensor, int w, int h)
{
    const char *script = getenv("Y900_FD_ROUTE");
    if (!script || !*script)
        script = HW_ROUTE_DEFAULT;
    char cmd[256];
    snprintf(cmd, sizeof(cmd), "%s fmt %s %d %d", script, sensor, w, h);
    FILE *fp = popen(cmd, "r");
    if (!fp)
        return -1;
    char line[128];
    while (fgets(line, sizeof(line), fp))
        ;
    return pclose(fp) == 0 ? 0 : -1;
}

static void hw_release_buffers(struct hw_stream *st)
{
    if (st->vfd < 0)
        return;
    if (st->streamon) {
        enum v4l2_buf_type type = st->type;
        xioctl(st->vfd, VIDIOC_STREAMOFF, &type);
        st->streamon = 0;
    }
    for (unsigned i = 0; i < st->req.count && i < 4; i++) {
        if (st->maps[i]) {
            munmap(st->maps[i], st->lens[i]);
            st->maps[i] = NULL;
        }
        if (st->exp_fds[i] >= 0) {
            close(st->exp_fds[i]);
            st->exp_fds[i] = -1;
        }
        st->lens[i] = 0;
    }
    struct v4l2_requestbuffers free_req;
    memset(&free_req, 0, sizeof(free_req));
    free_req.type = st->type;
    free_req.memory = V4L2_MEMORY_MMAP;
    free_req.count = 0;
    xioctl(st->vfd, VIDIOC_REQBUFS, &free_req);
    memset(&st->req, 0, sizeof(st->req));
}

static int hw_setup_buffers(struct hw_stream *st, int width, int height,
                            char *err, size_t elen)
{
    st->type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    if (hw_route_fmt(st->cam->id, width, height) != 0) {
        snprintf(err, elen, "FD route fmt failed for %s %dx%d",
                 st->cam->id, width, height);
        return -1;
    }
    struct v4l2_format fmt;
    memset(&fmt, 0, sizeof(fmt));
    fmt.type = st->type;
    fmt.fmt.pix_mp.width = (uint32_t)width;
    fmt.fmt.pix_mp.height = (uint32_t)height;
    fmt.fmt.pix_mp.pixelformat = V4L2_PIX_FMT_NV12;
    fmt.fmt.pix_mp.num_planes = 1;
    if (xioctl(st->vfd, VIDIOC_S_FMT, &fmt) != 0) {
        snprintf(err, elen, "FD S_FMT %dx%d: %s", width, height,
                 strerror(errno));
        return -1;
    }
    st->cap_w = (int)fmt.fmt.pix_mp.width;
    st->cap_h = (int)fmt.fmt.pix_mp.height;
    st->bpl = (int)fmt.fmt.pix_mp.plane_fmt[0].bytesperline;
    if (st->cap_w != width || st->cap_h != height || st->bpl < st->cap_w) {
        snprintf(err, elen, "FD S_FMT got %dx%d bpl=%d, wanted %dx%d",
                 st->cap_w, st->cap_h, st->bpl, width, height);
        return -1;
    }
    memset(&st->req, 0, sizeof(st->req));
    st->req.count = 4;
    st->req.type = st->type;
    st->req.memory = V4L2_MEMORY_MMAP;
    if (xioctl(st->vfd, VIDIOC_REQBUFS, &st->req) != 0) {
        snprintf(err, elen, "FD REQBUFS: %s", strerror(errno));
        return -1;
    }
    for (unsigned i = 0; i < st->req.count && i < 4; i++) {
        struct v4l2_buffer b;
        struct v4l2_plane pl;
        memset(&b, 0, sizeof(b));
        memset(&pl, 0, sizeof(pl));
        b.type = st->type;
        b.memory = V4L2_MEMORY_MMAP;
        b.index = i;
        b.m.planes = &pl;
        b.length = 1;
        if (xioctl(st->vfd, VIDIOC_QUERYBUF, &b) != 0) {
            snprintf(err, elen, "FD QUERYBUF: %s", strerror(errno));
            hw_release_buffers(st);
            return -1;
        }
        st->lens[i] = pl.length;
        st->maps[i] = mmap(NULL, st->lens[i], PROT_READ | PROT_WRITE,
                           MAP_SHARED, st->vfd, pl.m.mem_offset);
        if (st->maps[i] == MAP_FAILED) {
            st->maps[i] = NULL;
            snprintf(err, elen, "FD mmap: %s", strerror(errno));
            hw_release_buffers(st);
            return -1;
        }
        /* Export each VFE buffer as a dma-buf before QBUF (vb2 only allows
         * exporting dequeued buffers) so preview can import it straight into
         * EGL without a CPU NV12 upload.  Export failure is non-fatal:
         * hw_nv12_to_bgra falls back to the MMAP CPU upload. */
        struct v4l2_exportbuffer exp;
        memset(&exp, 0, sizeof(exp));
        exp.type = st->type;
        exp.index = i;
        exp.flags = O_CLOEXEC;
        if (xioctl(st->vfd, VIDIOC_EXPBUF, &exp) == 0) {
            st->exp_fds[i] = exp.fd;
        } else {
            st->exp_fds[i] = -1;
        }
        if (xioctl(st->vfd, VIDIOC_QBUF, &b) != 0) {
            snprintf(err, elen, "FD QBUF init: %s", strerror(errno));
            hw_release_buffers(st);
            return -1;
        }
    }
    if (xioctl(st->vfd, VIDIOC_STREAMON, &st->type) != 0) {
        snprintf(err, elen, "FD STREAMON %dx%d: %s", width, height,
                 strerror(errno));
        hw_release_buffers(st);
        return -1;
    }
    st->streamon = 1;
    /* VFE stream-on reprograms the FD defaults; restore current 3A/IQ. */
    a3_reapply(&st->a3, st->sensor_fd, st->vfe_fd);
    return 0;
}

static void hw_stop(struct hw_stream *st)
{
    if (!st->active)
        return;
    hw_release_buffers(st);
    if (st->vfd >= 0) close(st->vfd);
    if (st->vfe_fd >= 0) close(st->vfe_fd);
    if (st->sensor_fd >= 0) close(st->sensor_fd);
    if (st->lens_fd >= 0) close(st->lens_fd);
    if (st->slots) munmap(st->slots, (size_t)st->slots_n * st->slot_bytes);
    if (st->slots_fd >= 0) close(st->slots_fd);
    const struct hw_cam *cam = st->cam;
    memset(st, 0, sizeof(*st));
    st->vfd = st->vfe_fd = st->sensor_fd = st->lens_fd = st->slots_fd = -1;
    st->focus_min = 0;
    st->focus_max = 512;
    if (cam)
        hw_route(false, cam->id, NULL, 0);
}

static int hw_start(struct hw_stream *st, const char *id, char *err, size_t elen)
{
    memset(st, 0, sizeof(*st));
    st->active = 1;
    st->vfd = st->vfe_fd = st->sensor_fd = st->lens_fd = st->slots_fd = -1;
    for (int i = 0; i < 4; i++)
        st->exp_fds[i] = -1;
    st->focus_min = 0;
    st->focus_max = 512;
    const struct hw_cam *cam = NULL;
    for (size_t i = 0; i < sizeof(hw_cams) / sizeof(hw_cams[0]); i++) {
        if (!strcmp(hw_cams[i].id, id)) {
            cam = &hw_cams[i];
            break;
        }
    }
    if (!cam) {
        snprintf(err, elen, "unknown FD camera %s", id);
        return -1;
    }
    st->cam = cam;
    if (!strcmp(id, "sc820acs"))
        g_cal = &y900_fd_calib_sc820acs;
    else if (!strcmp(id, "ov13b10"))
        g_cal = &y900_fd_calib_ov13b10;
    else
        g_cal = &y900_fd_calib_ov02b10;
    g_calib_enabled = 1;
    g_lsc_enabled = 1;
    g_awb_enabled = 1;
    g_ae_enabled = 1;
    g_ae_hold = 0;
    g_y_target = 2200.0;
    g_init_ct = 0;
    g_init_r = g_init_b = 0.0;
    g_fixed_lift = -999.0;
    g_fixed_contrast = -999.0;
    g_fixed_abf = -1;
    g_max_exp_ms = 50.0;
    const char *env;
    if ((env = getenv("Y900_FD_LIFT")) && *env)
        g_fixed_lift = atof(env);
    if ((env = getenv("Y900_FD_CONTRAST")) && *env)
        g_fixed_contrast = atof(env);
    if ((env = getenv("Y900_FD_ABF")) && *env)
        g_fixed_abf = atoi(env);
    if ((env = getenv("Y900_FD_Y_TARGET")) && *env)
        g_y_target = atof(env);
    if ((env = getenv("Y900_FD_SHARPEN")) && *env)
        g_sharpen = atof(env);
    if ((env = getenv("Y900_FD_SHARPEN_THRESH")) && *env)
        g_sharpen_thresh = atof(env);
    g_denoise = 0.85;
    g_chroma_nr = 0.80;
    g_ltm = 0.25;
    g_tone = 0.12;
    g_gpu_mode = 1;
    if ((env = getenv("Y900_FD_DENOISE")) && *env)
        g_denoise = atof(env);
    if ((env = getenv("Y900_FD_CHROMA_NR")) && *env)
        g_chroma_nr = atof(env);
    if ((env = getenv("Y900_FD_LTM")) && *env)
        g_ltm = atof(env);
    if ((env = getenv("Y900_FD_TONE")) && *env)
        g_tone = atof(env);
    if ((env = getenv("Y900_FD_GPU")) && *env &&
        (!strcmp(env, "0") || !strcmp(env, "off") || !strcmp(env, "no")))
        g_gpu_mode = 0;

    char video[64];
    if (hw_route(true, id, video, sizeof(video)) != 0) {
        snprintf(err, elen, "FD route setup failed for %s", id);
        hw_stop(st);
        return -1;
    }
    char vfe_dev[64], sensor_dev[64], lens_dev[64];
    if (find_dev_node(cam->vfe, false, vfe_dev, sizeof(vfe_dev)) != 0 ||
        find_dev_node(id, true, sensor_dev, sizeof(sensor_dev)) != 0) {
        snprintf(err, elen, "FD media nodes missing for %s", id);
        hw_stop(st);
        return -1;
    }
    st->vfe_fd = open(vfe_dev, O_RDWR | O_CLOEXEC);
    st->sensor_fd = open(sensor_dev, O_RDWR | O_CLOEXEC);
    st->vfd = open(video, O_RDWR | O_NONBLOCK | O_CLOEXEC);
    if (st->vfe_fd < 0 || st->sensor_fd < 0 || st->vfd < 0) {
        snprintf(err, elen, "open FD devices: %s", strerror(errno));
        hw_stop(st);
        return -1;
    }
    if (!strcmp(id, "ov13b10") && find_dev_node("gt9772b", true, lens_dev, sizeof(lens_dev)) == 0) {
        st->lens_fd = open(lens_dev, O_RDWR | O_CLOEXEC);
        if (st->lens_fd >= 0) {
            int mn, mx, df;
            if (query_range(st->lens_fd, CID_FOCUS_ABS_ID, &mn, &mx, &df)) {
                st->focus_min = mn;
                st->focus_max = mx > 512 ? 512 : mx;
            }
        }
    }
    a3_init(&st->a3, st->sensor_fd, st->vfe_fd);

    st->out_w = cam->w;
    st->out_h = cam->h;
    st->rotate = cam->rotate;
    st->mirror = cam->mirror;
    st->type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    if (hw_setup_buffers(st, cam->w, cam->h, err, elen) != 0) {
        hw_stop(st);
        return -1;
    }
    st->slots_n = HW_MAX_SLOTS;
    st->slot_bytes = (uint32_t)st->out_w * (uint32_t)st->out_h * 4u;
    st->slots_fd = (int)syscall(SYS_memfd_create, "y900-fd-preview", MFD_CLOEXEC);
    if (st->slots_fd < 0 ||
        ftruncate(st->slots_fd, (off_t)st->slots_n * st->slot_bytes) != 0) {
        snprintf(err, elen, "FD preview memfd: %s", strerror(errno));
        hw_stop(st);
        return -1;
    }
    st->slots = mmap(NULL, (size_t)st->slots_n * st->slot_bytes,
                     PROT_READ | PROT_WRITE, MAP_SHARED, st->slots_fd, 0);
    if (st->slots == MAP_FAILED) {
        st->slots = NULL;
        snprintf(err, elen, "FD preview mmap: %s", strerror(errno));
        hw_stop(st);
        return -1;
    }
    st->active = 1;
    return 0;
}

static inline unsigned char hw_clamp8(int v)
{
    return (unsigned char)(v < 0 ? 0 : (v > 255 ? 255 : v));
}

static int g_dmabuf_preview_disabled;

static void hw_nv12_to_bgra(const unsigned char *nv, int w, int h, int bpl,
                            int rotate, int mirror, double sharpen,
                            unsigned char *dst, int dmabuf_fd,
                            size_t dmabuf_uv_offset)
{
    if (!g_gpu_disabled && g_gpu_mode && w >= 16 && h >= 16 && !(h & 1)) {
        if (g_gpu && (g_gpu_w != w || g_gpu_h != h)) {
            fd_gpu_destroy(g_gpu);
            g_gpu = NULL;
        }
        if (!g_gpu && !g_gpu_failed) {
            char gerr[256] = "";
            g_gpu = fd_gpu_create(w, h, gerr, sizeof(gerr));
            if (!g_gpu) {
                g_gpu_failed = 1;
                fprintf(stderr, "y900-fd-hw: GPU preview unavailable (%s); using CPU\n",
                        gerr);
            } else {
                g_gpu_w = w;
                g_gpu_h = h;
            }
        }
        if (g_gpu) {
            int flipx = (rotate == 180) ^ (mirror != 0);
            int flipy = (rotate == 180);
            double radius = (double)(w < h ? w : h) / 128.0;
            if (radius < 4.0)
                radius = 4.0;
            if (dmabuf_fd >= 0 && !g_dmabuf_preview_disabled) {
                if (fd_gpu_process_nv12_dmabuf(g_gpu, dmabuf_fd, w, h, bpl,
                                               dmabuf_uv_offset, flipx, flipy,
                                               sharpen, g_sharpen_thresh,
                                               g_ltm, g_tone, radius, dst) == 0)
                    return;
                g_dmabuf_preview_disabled = 1;
                fprintf(stderr, "y900-fd-hw: GPU dma-buf preview import failed; falling back to CPU upload\n");
            }
            if (fd_gpu_process(g_gpu, nv, w, h, bpl, flipx, flipy, sharpen,
                               g_sharpen_thresh, g_ltm, g_tone, radius,
                               dst) == 0)
                return;
            fprintf(stderr, "y900-fd-hw: GPU preview failed; disabling GPU\n");
            g_gpu_failed = 1;
        }
    }
    /* CPU fallback: keep the same local/global tone mapping as the still path.
     * Only used when EGL/GPU init failed or Y900_FD_GPU=0. */
    unsigned char *ltm_y = NULL;
    if (w >= 64 && h >= 64 && (g_ltm > 0.001 || g_tone > 0.001)) {
        size_t need = (size_t)w * (size_t)h;
        if (need > g_cpu_y_cap) {
            unsigned char *nb = realloc(g_cpu_y, need);
            if (nb) {
                g_cpu_y = nb;
                g_cpu_y_cap = need;
            }
        }
        if (g_cpu_y) {
            for (int y = 0; y < h; y++)
                memcpy(g_cpu_y + (size_t)y * w, nv + (size_t)y * bpl,
                       (size_t)w);
            int r = (w < h ? w : h) / 128;
            if (r < 4)
                r = 4;
            if (r > 48)
                r = 48;
            hw_ltm_y_plane(g_cpu_y, w, h, w, g_ltm, g_tone, r);
            ltm_y = g_cpu_y;
        }
    }
    const unsigned char *uv = nv + (size_t)bpl * h;
    int thresh = (int)lround(g_sharpen_thresh);
    int ystride = ltm_y ? w : bpl;
    for (int y = 0; y < h; y++) {
        const unsigned char *row = ltm_y ? ltm_y + (size_t)y * w
                                         : nv + (size_t)y * bpl;
        const unsigned char *urow = uv + (size_t)(y >> 1) * bpl;
        const unsigned char *up = y > 0 ? row - ystride : row;
        const unsigned char *dn = y + 1 < h ? row + ystride : row;
        int dy = rotate == 180 ? h - 1 - y : y;
        for (int x = 0; x < w; x++) {
            int Y = row[x];
            if (sharpen > 0.001 && x > 0 && x + 1 < w && y > 0 && y + 1 < h) {
                int blur = (up[x] + dn[x] + row[x - 1] + row[x + 1] + 2) >> 2;
                int d = Y - blur;
                if (d > thresh)
                    d -= thresh;
                else if (d < -thresh)
                    d += thresh;
                else
                    d = 0;
                Y = hw_clamp8(Y + (int)lround(sharpen * (double)d));
            }
            int U = urow[(x & ~1)] - 128;
            int V = urow[(x & ~1) + 1] - 128;
            int r = Y + ((1436 * V + 512) >> 10);
            int g = Y - ((352 * U + 731 * V + 512) >> 10);
            int b = Y + ((1815 * U + 512) >> 10);
            int dx = x;
            if (rotate == 180)
                dx = w - 1 - dx;
            if (mirror)
                dx = w - 1 - dx;
            unsigned char *p = dst + ((size_t)dy * w + dx) * 4;
            p[0] = hw_clamp8(b);
            p[1] = hw_clamp8(g);
            p[2] = hw_clamp8(r);
            p[3] = 255;
        }
    }
}

static void hw_denoise_y_plane(unsigned char *buf, int w, int h, int bpl,
                               double gain_x)
{
    if (g_denoise <= 0.001 || w < 7 || h < 7 || bpl < w)
        return;
    if (gain_x < 1.0)
        gain_x = 1.0;
    double adapted = g_denoise *
        clampd(0.25 + 0.25 * (gain_x - 1.0), 0.25, 1.0);
    if (adapted <= 0.001)
        return;
    int noise = (int)lround(clampd(4.0 + 2.5 * gain_x, 4.0, 24.0));
    static const unsigned char wt[5][5] = {
        { 1, 2, 4, 2, 1 }, { 2, 4, 8, 4, 2 }, { 4, 8, 16, 8, 4 },
        { 2, 4, 8, 4, 2 }, { 1, 2, 4, 2, 1 },
    };
    unsigned char *src = malloc((size_t)w * (size_t)h);
    if (!src)
        return;
    for (int y = 0; y < h; y++)
        memcpy(src + (size_t)y * w, buf + (size_t)y * bpl, (size_t)w);
    for (int y = 2; y + 2 < h; y++) {
        unsigned char *out = buf + (size_t)y * bpl;
        for (int x = 2; x + 2 < w; x++) {
            int center = src[(size_t)y * w + x];
            int sum = 0, wsum = 0;
            for (int dy = -2; dy <= 2; dy++) {
                const unsigned char *row = src + (size_t)(y + dy) * w;
                for (int dx = -2; dx <= 2; dx++) {
                    int v = row[x + dx];
                    int d = v > center ? v - center : center - v;
                    int rw = d <= noise ? 4 :
                             d <= noise * 2 ? 2 :
                             d <= noise * 3 ? 1 : 0;
                    if (!rw)
                        continue;
                    int ww = wt[dy + 2][dx + 2] * rw;
                    sum += ww * v;
                    wsum += ww;
                }
            }
            if (wsum > 0) {
                int avg = (sum + wsum / 2) / wsum;
                out[x] = hw_clamp8(center +
                    (int)lround(adapted * (double)(avg - center)));
            }
        }
    }
    free(src);
}

static void hw_denoise_uv_plane(unsigned char *nv, int w, int h, int bpl,
                                double gain_x)
{
    if (g_chroma_nr <= 0.001 || w < 8 || h < 8 || bpl < w || (w & 1) || (h & 1))
        return;
    if (gain_x < 1.0)
        gain_x = 1.0;
    double adapted = g_chroma_nr *
        clampd(0.25 + 0.25 * (gain_x - 1.0), 0.25, 1.0);
    if (adapted <= 0.001)
        return;
    int noise = (int)lround(clampd(8.0 + 3.0 * gain_x, 8.0, 40.0));
    int uw = w / 2, uh = h / 2;
    unsigned char *uv = nv + (size_t)bpl * (size_t)h;
    unsigned char *src = malloc((size_t)w * (size_t)uh);
    if (!src)
        return;
    for (int y = 0; y < uh; y++)
        memcpy(src + (size_t)y * w, uv + (size_t)y * bpl, (size_t)w);
    for (int y = 1; y + 1 < uh; y++) {
        unsigned char *out = uv + (size_t)y * bpl;
        for (int x = 1; x + 1 < uw; x++) {
            for (int ch = 0; ch < 2; ch++) {
                int center = src[(size_t)y * w + 2 * x + ch];
                int sum = 0, wsum = 0;
                for (int dy = -1; dy <= 1; dy++) {
                    const unsigned char *row = src + (size_t)(y + dy) * w;
                    for (int dx = -1; dx <= 1; dx++) {
                        int v = row[2 * (x + dx) + ch];
                        int d = v > center ? v - center : center - v;
                        int rw = d <= noise ? 4 :
                                 d <= noise * 2 ? 2 :
                                 d <= noise * 3 ? 1 : 0;
                        if (!rw)
                            continue;
                        int sw = (dx == 0 ? 2 : 1) * (dy == 0 ? 2 : 1);
                        int ww = sw * rw;
                        sum += ww * v;
                        wsum += ww;
                    }
                }
                if (wsum > 0) {
                    int avg = (sum + wsum / 2) / wsum;
                    out[2 * x + ch] = hw_clamp8(center +
                        (int)lround(adapted * (double)(avg - center)));
                }
            }
        }
    }
    free(src);
}

static void hw_ltm_y_plane(unsigned char *buf, int w, int h, int bpl,
                           double ltm, double tone, int radius)
{
    if ((ltm <= 0.001 && tone <= 0.001) || w < 3 || h < 3 || bpl < w)
        return;
    if (radius < 1)
        radius = 1;
    int maxr = (w < h ? w : h) / 2 - 1;
    if (radius > maxr)
        radius = maxr;
    int cnt = 2 * radius + 1;
    /* Fixed-point reciprocal: avoids a per-pixel integer divide; radius is
     * fixed per frame so the reciprocal is computed once. */
    uint64_t inv = ((1ULL << 32) + (uint64_t)cnt - 1) / (uint64_t)cnt;
    int tone_q8[256];
    for (int i = 0; i < 256; i++) {
        double bn = (double)i / 255.0;
        double t = bn + tone * bn * (1.0 - bn) * (0.5 - bn);
        tone_q8[i] = (int)lround(t * 255.0 * 256.0);
    }
    int scale_q8 = (int)lround((1.0 + ltm) * 256.0);
    unsigned char *tmp = malloc((size_t)w * (size_t)h);
    if (!tmp)
        return;
    for (int y = 0; y < h; y++) {
        const unsigned char *row = buf + (size_t)y * (size_t)bpl;
        uint32_t sum = 0;
        for (int i = -radius; i <= radius; i++) {
            int xx = i < 0 ? 0 : (i >= w ? w - 1 : i);
            sum += row[xx];
        }
        for (int x = 0; x < w; x++) {
            uint32_t s = sum + (uint32_t)(cnt / 2);
            tmp[(size_t)y * w + x] =
                (unsigned char)((uint32_t)(((uint64_t)s * inv) >> 32));
            int oldx = x - radius;
            int newx = x + radius + 1;
            oldx = oldx < 0 ? 0 : oldx;
            newx = newx >= w ? w - 1 : newx;
            sum += (uint32_t)row[newx] - (uint32_t)row[oldx];
        }
    }
    uint32_t *colsum = calloc((size_t)w, sizeof(uint32_t));
    if (!colsum) {
        free(tmp);
        return;
    }
    for (int i = -radius; i <= radius; i++) {
        int yy = i < 0 ? 0 : (i >= h ? h - 1 : i);
        const unsigned char *r = tmp + (size_t)yy * w;
        for (int x = 0; x < w; x++)
            colsum[x] += r[x];
    }
    for (int y = 0; y < h; y++) {
        unsigned char *row = buf + (size_t)y * (size_t)bpl;
        for (int x = 0; x < w; x++) {
            uint32_t s = colsum[x] + (uint32_t)(cnt / 2);
            int base = (int)((uint32_t)(((uint64_t)s * inv) >> 32));
            int yv = row[x];
            int out_q8 = tone_q8[base] + (yv - base) * scale_q8;
            int out = (out_q8 + 128) >> 8;
            row[x] = (unsigned char)(out < 0 ? 0 : (out > 255 ? 255 : out));
        }
        if (y + 1 < h) {
            int oldy = y - radius;
            int newy = y + radius + 1;
            oldy = oldy < 0 ? 0 : oldy;
            newy = newy >= h ? h - 1 : newy;
            const unsigned char *orow = tmp + (size_t)oldy * w;
            const unsigned char *nrow = tmp + (size_t)newy * w;
            for (int x = 0; x < w; x++)
                colsum[x] += nrow[x] - orow[x];
        }
    }
    free(colsum);
    free(tmp);
}

static void hw_sharpen_y_plane(unsigned char *buf, int w, int h, int bpl,
                               double sharpen)
{
    if (sharpen <= 0.001 || w < 3 || h < 3)
        return;
    unsigned char *rows = malloc((size_t)3 * (size_t)w);
    if (!rows)
        return;
    unsigned char *up = rows;
    unsigned char *cur = rows + w;
    unsigned char *dn = rows + 2 * w;
    memcpy(up, buf, (size_t)w);
    memcpy(cur, buf, (size_t)w);
    memcpy(dn, buf + (size_t)bpl, (size_t)w);
    int thresh = (int)lround(g_sharpen_thresh);
    for (int y = 0; y < h; y++) {
        unsigned char *dst = buf + (size_t)y * (size_t)bpl;
        for (int x = 1; x + 1 < w; x++) {
            int Y = cur[x];
            int blur = (up[x] + dn[x] + cur[x - 1] + cur[x + 1] + 2) >> 2;
            int d = Y - blur;
            if (d > thresh)
                d -= thresh;
            else if (d < -thresh)
                d += thresh;
            else
                d = 0;
            dst[x] = hw_clamp8(Y + (int)lround(sharpen * (double)d));
        }
        memcpy(up, cur, (size_t)w);
        memcpy(cur, dn, (size_t)w);
        if (y + 2 < h)
            memcpy(dn, buf + (size_t)(y + 2) * (size_t)bpl, (size_t)w);
        else
            memcpy(dn, cur, (size_t)w);
    }
    free(rows);
}

static int hw_write_all(int fd, const unsigned char *buf, size_t len)
{
    while (len) {
        ssize_t n = write(fd, buf, len);
        if (n < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        buf += n;
        len -= (size_t)n;
    }
    return 0;
}

/*
 * Transform a VFE NV12 buffer (bpl-padded rows, optional 180-degree rotation
 * and mirror) into a compact, MCU-width-padded NV12 buffer suitable for the
 * qcom-jenc M2M encoder. The only pad is the 4-pixel MNDS margin lost by
 * IFE980 FD: native widths are 16-pixel aligned (4208/3264/1600).
 */
static int hw_nv12_to_padded_still(const unsigned char *src, unsigned char *dst,
                                   int sw, int sh, int sbpl, int pad_w,
                                   int rotate, int mirror)
{
    int pad_x;
    if (!src || !dst || sw < 2 || sh < 2 || sbpl < sw || pad_w < sw ||
        (sw & 1) || (sh & 1) || (pad_w & 1))
        return -1;
    pad_x = (pad_w - sw) / 2;
    if (pad_x & 1)
        return -1;
    int rev_x = ((rotate == 180) ? 1 : 0) ^ (mirror ? 1 : 0);
    int uv_h = sh / 2;
    size_t total = (size_t)pad_w * (size_t)sh * 3 / 2;
    memset(dst, 0, total);
    for (int dy = 0; dy < sh; dy++) {
        int sy = rotate == 180 ? sh - 1 - dy : dy;
        const unsigned char *srow = src + (size_t)sy * (size_t)sbpl;
        unsigned char *drow = dst + (size_t)dy * (size_t)pad_w;
        if (!rev_x) {
            memcpy(drow + pad_x, srow, (size_t)sw);
        } else {
            for (int x = 0; x < sw; x++)
                drow[pad_x + x] = srow[sw - 1 - x];
        }
        if (pad_x > 0) {
            unsigned char left = drow[pad_x];
            unsigned char right = drow[pad_x + sw - 1];
            memset(drow, left, (size_t)pad_x);
            memset(drow + pad_x + sw, right, (size_t)pad_x);
        }
    }
    const unsigned char *suv = src + (size_t)sbpl * (size_t)sh;
    unsigned char *duv = dst + (size_t)pad_w * (size_t)sh;
    for (int dy = 0; dy < uv_h; dy++) {
        int sy = rotate == 180 ? uv_h - 1 - dy : dy;
        const unsigned char *srow = suv + (size_t)sy * (size_t)sbpl;
        unsigned char *drow = duv + (size_t)dy * (size_t)pad_w;
        if (!rev_x) {
            memcpy(drow + pad_x, srow, (size_t)sw);
        } else {
            int pairs = sw / 2;
            for (int p = 0; p < pairs; p++) {
                int sp = pairs - 1 - p;
                drow[pad_x + 2 * p] = srow[2 * sp];
                drow[pad_x + 2 * p + 1] = srow[2 * sp + 1];
            }
        }
        if (pad_x > 0) {
            for (int x = 0; x < pad_x; x++)
                drow[x] = drow[pad_x + (x & 1)];
            for (int x = 0; x < pad_x; x++)
                drow[pad_x + sw + x] = drow[pad_x + sw - 2 + (x & 1)];
        }
    }
    return 0;
}

static int hw_jpeg_find_device(char *path, size_t path_len)
{
    const char *override = getenv("Y900_JPEG_DEVICE");
    if (override && override[0]) {
        if (strlen(override) >= path_len)
            return -1;
        snprintf(path, path_len, "%s", override);
        return 0;
    }
    for (int i = 0; i < 96; i++) {
        char candidate[32];
        snprintf(candidate, sizeof(candidate), "/dev/video%d", i);
        int fd = open(candidate, O_RDWR | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0)
            continue;
        struct v4l2_capability cap;
        memset(&cap, 0, sizeof(cap));
        int ok = xioctl(fd, VIDIOC_QUERYCAP, &cap) == 0 &&
                 strcmp((char *)cap.driver, "qcom-jpeg-enc") == 0;
        close(fd);
        if (ok) {
            snprintf(path, path_len, "%s", candidate);
            return 0;
        }
    }
    return -1;
}

/* Encode compact NV12 with the SM8750 qcom-jenc V4L2 M2M engine. */
static int hw_jpeg_encode_nv12(const unsigned char *src, int width, int height,
                               int quality, unsigned char **out, size_t *out_len)
{
    *out = NULL;
    *out_len = 0;
    const char *force_cpu = getenv("Y900_FD_JPEG");
    if (force_cpu && !strcmp(force_cpu, "cpu"))
        return -1;
    if (!src || width < 256 || height < 256 || width > 8192 || height > 8192 ||
        (width % 16) || (height % 16))
        return -1;
    char dev[64];
    if (hw_jpeg_find_device(dev, sizeof(dev)) != 0)
        return -1;
    int fd = open(dev, O_RDWR | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0)
        return -1;
    int result = -1, streaming_out = 0, streaming_cap = 0;
    void *ymap = MAP_FAILED, *uvmap = MAP_FAILED, *cmap = MAP_FAILED;
    size_t ylen = 0, uvlen = 0, clen = 0;
    struct v4l2_format of, cf;
    struct v4l2_requestbuffers rq;
    struct v4l2_plane op[2], cp[1];
    struct v4l2_buffer ob, cb;
    unsigned char *jpg = NULL;

    int q = quality < 1 ? 1 : (quality > 100 ? 100 : quality);
    struct v4l2_control ctl = {
        .id = V4L2_CID_JPEG_COMPRESSION_QUALITY,
        .value = q,
    };
    if (xioctl(fd, VIDIOC_S_CTRL, &ctl) != 0)
        goto cleanup;

    memset(&of, 0, sizeof(of));
    of.type = V4L2_BUF_TYPE_VIDEO_OUTPUT_MPLANE;
    of.fmt.pix_mp.width = (unsigned int)width;
    of.fmt.pix_mp.height = (unsigned int)height;
    of.fmt.pix_mp.pixelformat = V4L2_PIX_FMT_NV12M;
    of.fmt.pix_mp.num_planes = 2;
    if (xioctl(fd, VIDIOC_S_FMT, &of) != 0)
        goto cleanup;
    if (of.fmt.pix_mp.width != (unsigned int)width ||
        of.fmt.pix_mp.height != (unsigned int)height ||
        of.fmt.pix_mp.num_planes < 2)
        goto cleanup;
    unsigned int ybpl = of.fmt.pix_mp.plane_fmt[0].bytesperline;
    unsigned int uvbpl = of.fmt.pix_mp.plane_fmt[1].bytesperline;
    if (ybpl < (unsigned int)width || uvbpl < (unsigned int)width)
        goto cleanup;

    memset(&cf, 0, sizeof(cf));
    cf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    cf.fmt.pix_mp.width = (unsigned int)width;
    cf.fmt.pix_mp.height = (unsigned int)height;
    cf.fmt.pix_mp.pixelformat = V4L2_PIX_FMT_JPEG;
    cf.fmt.pix_mp.num_planes = 1;
    if (xioctl(fd, VIDIOC_S_FMT, &cf) != 0)
        goto cleanup;

    memset(&rq, 0, sizeof(rq));
    rq.count = 1;
    rq.memory = V4L2_MEMORY_MMAP;
    rq.type = V4L2_BUF_TYPE_VIDEO_OUTPUT_MPLANE;
    if (xioctl(fd, VIDIOC_REQBUFS, &rq) != 0)
        goto cleanup;
    memset(&rq, 0, sizeof(rq));
    rq.count = 1;
    rq.memory = V4L2_MEMORY_MMAP;
    rq.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    if (xioctl(fd, VIDIOC_REQBUFS, &rq) != 0)
        goto cleanup;

    memset(op, 0, sizeof(op));
    memset(&ob, 0, sizeof(ob));
    ob.type = V4L2_BUF_TYPE_VIDEO_OUTPUT_MPLANE;
    ob.memory = V4L2_MEMORY_MMAP;
    ob.index = 0;
    ob.m.planes = op;
    ob.length = 2;
    if (xioctl(fd, VIDIOC_QUERYBUF, &ob) != 0)
        goto cleanup;

    memset(cp, 0, sizeof(cp));
    memset(&cb, 0, sizeof(cb));
    cb.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    cb.memory = V4L2_MEMORY_MMAP;
    cb.index = 0;
    cb.m.planes = cp;
    cb.length = 1;
    if (xioctl(fd, VIDIOC_QUERYBUF, &cb) != 0)
        goto cleanup;

    ylen = op[0].length;
    uvlen = op[1].length;
    clen = cp[0].length;
    if (ylen < (size_t)ybpl * (size_t)height ||
        uvlen < (size_t)uvbpl * (size_t)(height / 2) || clen < 4)
        goto cleanup;
    ymap = mmap(NULL, ylen, PROT_READ | PROT_WRITE, MAP_SHARED, fd,
                op[0].m.mem_offset);
    uvmap = mmap(NULL, uvlen, PROT_READ | PROT_WRITE, MAP_SHARED, fd,
                 op[1].m.mem_offset);
    cmap = mmap(NULL, clen, PROT_READ | PROT_WRITE, MAP_SHARED, fd,
                cp[0].m.mem_offset);
    if (ymap == MAP_FAILED || uvmap == MAP_FAILED || cmap == MAP_FAILED)
        goto cleanup;

    /*
     * IFE980 FD CST120 emits BT.601 full-range YCbCr and qcom-jenc embeds
     * the supplied bytes into the JFIF stream. Copy directly; only apply a
     * limited->full expansion if explicitly requested for legacy inputs.
     */
    int expand = getenv("Y900_FD_JPEG_LIMITED") &&
                 !strcmp(getenv("Y900_FD_JPEG_LIMITED"), "1");
    unsigned char y_lut[256], c_lut[256];
    if (expand) {
        for (int i = 0; i < 256; i++) {
            int yn = (i - 16) * 255;
            int yv = yn >= 0 ? (yn + 109) / 219 : (yn - 109) / 219;
            y_lut[i] = (unsigned char)(yv < 0 ? 0 : (yv > 255 ? 255 : yv));
            int cn = (i - 128) * 255;
            int cv = 128 + (cn >= 0 ? (cn + 112) / 224 : (cn - 112) / 224);
            c_lut[i] = (unsigned char)(cv < 0 ? 0 : (cv > 255 ? 255 : cv));
        }
    }
    const unsigned char *src_y = src;
    const unsigned char *src_uv = src + (size_t)width * (size_t)height;
    for (int row = 0; row < height; row++) {
        unsigned char *dst = (unsigned char *)ymap + (size_t)row * ybpl;
        const unsigned char *in = src_y + (size_t)row * (size_t)width;
        if (expand) {
            for (int col = 0; col < width; col++)
                dst[col] = y_lut[in[col]];
        } else {
            memcpy(dst, in, (size_t)width);
        }
    }
    for (int row = 0; row < height / 2; row++) {
        unsigned char *dst = (unsigned char *)uvmap + (size_t)row * uvbpl;
        const unsigned char *in = src_uv + (size_t)row * (size_t)width;
        if (expand) {
            for (int col = 0; col < width; col++)
                dst[col] = c_lut[in[col]];
        } else {
            memcpy(dst, in, (size_t)width);
        }
    }

    int type = V4L2_BUF_TYPE_VIDEO_OUTPUT_MPLANE;
    if (xioctl(fd, VIDIOC_STREAMON, &type) != 0)
        goto cleanup;
    streaming_out = 1;
    type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    if (xioctl(fd, VIDIOC_STREAMON, &type) != 0)
        goto cleanup;
    streaming_cap = 1;

    memset(op, 0, sizeof(op));
    op[0].bytesused = of.fmt.pix_mp.plane_fmt[0].sizeimage;
    op[0].length = ylen;
    op[1].bytesused = of.fmt.pix_mp.plane_fmt[1].sizeimage;
    op[1].length = uvlen;
    memset(&ob, 0, sizeof(ob));
    ob.type = V4L2_BUF_TYPE_VIDEO_OUTPUT_MPLANE;
    ob.memory = V4L2_MEMORY_MMAP;
    ob.index = 0;
    ob.m.planes = op;
    ob.length = 2;
    memset(cp, 0, sizeof(cp));
    cp[0].length = clen;
    memset(&cb, 0, sizeof(cb));
    cb.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    cb.memory = V4L2_MEMORY_MMAP;
    cb.index = 0;
    cb.m.planes = cp;
    cb.length = 1;
    if (xioctl(fd, VIDIOC_QBUF, &cb) != 0 ||
        xioctl(fd, VIDIOC_QBUF, &ob) != 0)
        goto cleanup;
    struct pollfd pfd = { .fd = fd, .events = POLLIN | POLLERR };
    if (poll(&pfd, 1, 5000) <= 0)
        goto cleanup;
    if (xioctl(fd, VIDIOC_DQBUF, &cb) != 0 ||
        xioctl(fd, VIDIOC_DQBUF, &ob) != 0)
        goto cleanup;
    size_t used = cp[0].bytesused;
    if (used < 4 || used > clen)
        goto cleanup;
    const unsigned char *bytes = (const unsigned char *)cmap;
    if (bytes[0] != 0xff || bytes[1] != 0xd8 ||
        bytes[used - 2] != 0xff || bytes[used - 1] != 0xd9)
        goto cleanup;
    jpg = malloc(used);
    if (!jpg)
        goto cleanup;
    memcpy(jpg, bytes, used);
    *out = jpg;
    *out_len = used;
    jpg = NULL;
    result = 0;

cleanup:
    if (streaming_out) {
        int t = V4L2_BUF_TYPE_VIDEO_OUTPUT_MPLANE;
        xioctl(fd, VIDIOC_STREAMOFF, &t);
    }
    if (streaming_cap) {
        int t = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
        xioctl(fd, VIDIOC_STREAMOFF, &t);
    }
    if (ymap != MAP_FAILED)
        munmap(ymap, ylen);
    if (uvmap != MAP_FAILED)
        munmap(uvmap, uvlen);
    if (cmap != MAP_FAILED)
        munmap(cmap, clen);
    free(jpg);
    close(fd);
    return result;
}

static int hw_jpeg_encode_cpu(const unsigned char *nv12, int w, int h,
                              int quality, unsigned char **out, size_t *out_len)
{
    *out = NULL;
    *out_len = 0;
    unsigned char *bgra = malloc((size_t)w * (size_t)h * 4);
    if (!bgra)
        return -1;
    hw_nv12_to_bgra(nv12, w, h, w, 0, 0, 0.0, bgra, -1, 0);
    tjhandle tj = tjInitCompress();
    if (!tj) {
        free(bgra);
        return -1;
    }
    unsigned char *jpeg = NULL;
    unsigned long jpeg_size = 0;
    int rc = tjCompress2(tj, bgra, w, 0, h, TJPF_BGRX, &jpeg, &jpeg_size,
                         TJSAMP_420, quality, TJFLAG_FASTDCT);
    tjDestroy(tj);
    free(bgra);
    if (rc != 0 || !jpeg)
        return -1;
    unsigned char *copy = malloc((size_t)jpeg_size);
    if (copy)
        memcpy(copy, jpeg, (size_t)jpeg_size);
    tjFree(jpeg);
    if (!copy)
        return -1;
    *out = copy;
    *out_len = (size_t)jpeg_size;
    return 0;
}

static int hw_capture_full_still(struct hw_stream *st, unsigned char **out_nv12,
                                 int *out_w, int *out_h, char *err, size_t elen)
{
    *out_nv12 = NULL;
    *out_w = 0;
    *out_h = 0;
    const struct hw_cam *cam = st->cam;
    int full_w = cam->native_w - 4; /* IFE980 FD MNDS needs a 4px margin */
    int full_h = cam->native_h;
    int pad_w = cam->native_w;
    if (full_w < cam->w || full_h < cam->h || full_w > pad_w ||
        (pad_w % 16) || (full_h % 16) || ((pad_w - full_w) & 1)) {
        snprintf(err, elen, "invalid full-res FD geometry %dx%d->%dx%d",
                 full_w, full_h, pad_w, full_h);
        return -1;
    }
    int rc = -1;
    unsigned char *still = NULL;
    hw_release_buffers(st);
    if (hw_setup_buffers(st, full_w, full_h, err, elen) != 0)
        goto restore;
    still = calloc(1, (size_t)pad_w * (size_t)full_h * 3 / 2);
    if (!still) {
        snprintf(err, elen, "out of memory for full still %dx%d", pad_w, full_h);
        goto restore;
    }
    int cw = st->cap_w, ch = st->cap_h, cbpl = st->bpl;
    if (cw < full_w || ch != full_h || cbpl < cw) {
        snprintf(err, elen, "FD full S_FMT got %dx%d bpl=%d", cw, ch, cbpl);
        goto restore;
    }
    int captured = 0;
    for (int n = 0; n < 14; n++) {
        struct pollfd pfd = { .fd = st->vfd, .events = POLLIN | POLLERR };
        int pr = poll(&pfd, 1, 5000);
        if (pr <= 0) {
            snprintf(err, elen, "full still poll timeout f=%d", n);
            goto restore;
        }
        struct v4l2_buffer b;
        struct v4l2_plane pl;
        memset(&b, 0, sizeof(b));
        memset(&pl, 0, sizeof(pl));
        b.type = st->type;
        b.memory = V4L2_MEMORY_MMAP;
        b.m.planes = &pl;
        b.length = 1;
        if (xioctl(st->vfd, VIDIOC_DQBUF, &b) != 0) {
            snprintf(err, elen, "full still DQBUF: %s", strerror(errno));
            goto restore;
        }
        if (b.index < st->req.count && st->maps[b.index]) {
            a3_step(&st->a3, st->sensor_fd, st->vfe_fd, false);
            if (hw_nv12_to_padded_still(st->maps[b.index], still, cw, ch, cbpl,
                                        pad_w, st->rotate, st->mirror) != 0) {
                xioctl(st->vfd, VIDIOC_QBUF, &b);
                snprintf(err, elen, "full still transform failed");
                goto restore;
            }
            captured = 1;
        }
        if (xioctl(st->vfd, VIDIOC_QBUF, &b) != 0) {
            snprintf(err, elen, "full still QBUF: %s", strerror(errno));
            goto restore;
        }
        if (captured && n >= 4 &&
            (!g_ae_enabled || fabs(st->a3.last_y - g_y_target) <= g_y_target * 0.10))
            break;
    }
    if (!captured) {
        snprintf(err, elen, "full still captured no frame");
        goto restore;
    }
    double gain_x = st->a3.gain_unity > 0
        ? (double)st->a3.cur_gain / (double)st->a3.gain_unity : 1.0;
    double ltm_eff = g_ltm *
        clampd(1.0 - 0.12 * (gain_x - 1.0), 0.25, 1.0);
    int ltm_radius = (pad_w < ch ? pad_w : ch) / 128;
    if (ltm_radius < 4)
        ltm_radius = 4;
    if (ltm_radius > 48)
        ltm_radius = 48;
    double eff_sharpen = g_sharpen *
        clampd(1.0 - 0.15 * (gain_x - 1.0), 0.15, 1.0);
    int gpu_still = 0;
    if (g_gpu_mode && !g_gpu_disabled) {
        if (!g_gpu_still || g_gpu_still_w != pad_w || g_gpu_still_h != ch) {
            if (g_gpu_still)
                fd_gpu_destroy(g_gpu_still);
            g_gpu_still = NULL;
            g_gpu_still_w = 0;
            g_gpu_still_h = 0;
            char gerr[256] = "";
            g_gpu_still = fd_gpu_create(pad_w, ch, gerr, sizeof(gerr));
            if (g_gpu_still) {
                g_gpu_still_w = pad_w;
                g_gpu_still_h = ch;
            } else {
                fprintf(stderr, "y900-fd-hw: still GPU unavailable: %s\n",
                        gerr[0] ? gerr : "unknown error");
            }
        }
        if (g_gpu_still) {
            double tg0 = mono_ms();
            if (fd_gpu_process_still_nv12(g_gpu_still, still, pad_w, ch,
                                          pad_w, gain_x, g_denoise,
                                          g_chroma_nr, eff_sharpen,
                                          g_sharpen_thresh, ltm_eff, g_tone,
                                          ltm_radius) == 0) {
                gpu_still = 1;
                fprintf(stderr,
                        "y900-fd-hw: still GPU denoise gain=%.2fx luma=%.2f "
                        "chroma=%.2f ltm=%.2f tone=%.2f radius=%d "
                        "sharpen=%.3f gpu=%.0fms\n",
                        gain_x, g_denoise, g_chroma_nr, ltm_eff, g_tone,
                        ltm_radius, eff_sharpen, mono_ms() - tg0);
            } else {
                fprintf(stderr, "y900-fd-hw: still GPU process failed\n");
            }
        }
    }
    if (!gpu_still) {
        hw_denoise_y_plane(still, pad_w, ch, pad_w, gain_x);
        hw_denoise_uv_plane(still, pad_w, ch, pad_w, gain_x);
        hw_ltm_y_plane(still, pad_w, ch, pad_w, ltm_eff, g_tone, ltm_radius);
        fprintf(stderr,
                "y900-fd-hw: still CPU denoise gain=%.2fx luma=%.2f chroma=%.2f "
                "ltm=%.2f tone=%.2f radius=%d sharpen=%.3f\n",
                gain_x, g_denoise, g_chroma_nr, ltm_eff, g_tone, ltm_radius,
                eff_sharpen);
        hw_sharpen_y_plane(still, pad_w, ch, pad_w, eff_sharpen);
    }
    *out_nv12 = still;
    *out_w = pad_w;
    *out_h = ch;
    still = NULL;
    rc = 0;

restore:
    hw_release_buffers(st);
    {
        char rerr[128] = "";
        if (hw_setup_buffers(st, cam->w, cam->h, rerr, sizeof(rerr)) != 0) {
            fprintf(stderr, "y900-fd-hw: preview restore failed: %s\n", rerr);
            if (rc == 0)
                snprintf(err, elen, "preview restore failed: %s", rerr);
            rc = -1;
            /* No buffers are left; the stream cannot continue. */
            st->streamon = 0;
        }
    }
    free(still);
    return rc;
}

static void hw_handle_shoot(int sock, struct hw_stream *st, const struct hw_req *r, int photo_fd)
{
    if (photo_fd < 0) {
        hw_send_failed(sock, r->shot, "Shoot carried no photo fd");
        return;
    }
    if (!st->active || !st->cam) {
        close(photo_fd);
        hw_send_failed(sock, r->shot, "stream not active");
        return;
    }
    char err[192] = "";
    double t0 = mono_ms();
    unsigned char *full = NULL;
    int fw = 0, fh = 0;
    if (hw_capture_full_still(st, &full, &fw, &fh, err, sizeof(err)) != 0) {
        close(photo_fd);
        hw_send_failed(sock, r->shot, err[0] ? err : "full still failed");
        return;
    }
    double t_capture = mono_ms();
    unsigned char *jpeg = NULL;
    size_t jpeg_size = 0;
    int hw_enc = 1;
    if (hw_jpeg_encode_nv12(full, fw, fh, 92, &jpeg, &jpeg_size) != 0) {
        hw_enc = 0;
        fprintf(stderr, "y900-fd-hw: qcom-jenc unavailable/failed, CPU fallback %dx%d\n",
                fw, fh);
        if (hw_jpeg_encode_cpu(full, fw, fh, 92, &jpeg, &jpeg_size) != 0) {
            free(full);
            close(photo_fd);
            hw_send_failed(sock, r->shot, "JPEG encode failed");
            return;
        }
    }
    double t_encode = mono_ms();
    fprintf(stderr, "y900-fd-hw: still %dx%d %s bytes=%zu capture=%.0fms encode=%.0fms total=%.0fms\n",
            fw, fh, hw_enc ? "qcom-jenc" : "cpu", jpeg_size,
            t_capture - t0, t_encode - t_capture, t_encode - t0);
    free(full);
    if (hw_write_all(photo_fd, jpeg, jpeg_size) != 0) {
        free(jpeg);
        close(photo_fd);
        hw_send_failed(sock, r->shot, "write photo failed");
        return;
    }
    free(jpeg);
    close(photo_fd);
    hw_send_shot(sock, r->shot, 0);
    hw_send_shot(sock, r->shot, 1);
}

static void hw_focus_tick(struct hw_stream *st, int sess_fd, const unsigned char *nv)
{
    if (!st->focus_active || st->lens_fd < 0 || !nv)
        return;
    if (st->focus_wait > 0) {
        st->focus_wait--;
        return;
    }
    double fom = sharpness_nv12(nv, st->cap_w, st->cap_h, st->bpl);
    if (st->focus_state == 1) {
        if (fom > st->focus_best_fom) {
            st->focus_best_fom = fom;
            st->focus_best_pos = st->focus_pos;
        }
        if (st->focus_pos + 40 <= st->focus_max) {
            st->focus_pos += 40;
            set_ctrl(st->lens_fd, CID_FOCUS_ABS_ID, st->focus_pos);
            st->focus_wait = 2;
        } else {
            st->focus_fine_pos = st->focus_best_pos - 40;
            if (st->focus_fine_pos < st->focus_min)
                st->focus_fine_pos = st->focus_min;
            st->focus_fine_end = st->focus_best_pos + 40;
            if (st->focus_fine_end > st->focus_max)
                st->focus_fine_end = st->focus_max;
            st->focus_fine_best = st->focus_fine_pos;
            st->focus_fine_fom = -1.0;
            set_ctrl(st->lens_fd, CID_FOCUS_ABS_ID, st->focus_fine_pos);
            st->focus_wait = 1;
            st->focus_state = 2;
        }
    } else if (st->focus_state == 2) {
        if (fom > st->focus_fine_fom) {
            st->focus_fine_fom = fom;
            st->focus_fine_best = st->focus_fine_pos;
        }
        if (st->focus_fine_pos + 8 <= st->focus_fine_end) {
            st->focus_fine_pos += 8;
            set_ctrl(st->lens_fd, CID_FOCUS_ABS_ID, st->focus_fine_pos);
            st->focus_wait = 1;
        } else {
            set_ctrl(st->lens_fd, CID_FOCUS_ABS_ID, st->focus_fine_best);
            hw_send_focused(sess_fd, (float)st->focus_req_x,
                            (float)st->focus_req_y,
                            (uint32_t)st->focus_fine_best);
            st->focus_active = false;
            st->focus_state = 0;
            g_ae_hold = 0;
        }
    }
}

/* Returns 0 after a Close request, -1 on control EOF. */
static int hw_serve_stream(int sock, struct hw_stream *st)
{
    for (;;) {
        struct pollfd pfd[2] = {
            { .fd = st->vfd, .events = POLLIN | POLLERR },
            { .fd = sock, .events = POLLIN | POLLHUP | POLLERR },
        };
        int pr = poll(pfd, 2, 200);
        if (pr < 0 && errno != EINTR)
            return -1;
        if (pfd[1].revents & (POLLIN | POLLHUP | POLLERR)) {
            for (;;) {
                unsigned char buf[256];
                int in_fd = -1;
                int n = hw_recv_msg(sock, buf, sizeof(buf), &in_fd, false);
                if (n == -EAGAIN)
                    break;
                if (n < 0) {
                    if (in_fd >= 0)
                        close(in_fd);
                    return -1;
                }
                struct hw_req r;
                if (hw_parse_req(buf, n, &r) != 0) {
                    if (in_fd >= 0)
                        close(in_fd);
                    continue;
                }
                switch (r.kind) {
                case 2:
                    if (in_fd >= 0)
                        close(in_fd);
                    return 0;
                case 6:
                    if (r.slot < st->slots_n)
                        st->slot_busy[r.slot] = false;
                    break;
                case 5:
                    hw_handle_shoot(sock, st, &r, in_fd);
                    in_fd = -1;
                    break;
                case 3:
                    if (st->lens_fd < 0) {
                        hw_send_focused(sock, r.x, r.y, 0);
                    } else {
                        st->focus_active = true;
                        st->focus_req_x = (int)r.x;
                        st->focus_req_y = (int)r.y;
                        st->focus_state = 1;
                        st->focus_pos = st->focus_min;
                        st->focus_best_pos = st->focus_min;
                        st->focus_best_fom = -1.0;
                        st->focus_wait = 2;
                        g_ae_hold = 1;
                        set_ctrl(st->lens_fd, CID_FOCUS_ABS_ID, st->focus_pos);
                    }
                    break;
                case 7: {
                    if (r.manual) {
                        g_ae_enabled = 0;
                        int exp = r.exposure_us > 1.0f
                                      ? (int)lround((double)r.exposure_us / st->a3.line_us)
                                      : st->a3.cur_exp;
                        exp = (int)clampd(exp, st->a3.exp_min, st->a3.exp_max);
                        int gain_code = r.gain > 0.0f
                                            ? (int)lround((double)st->a3.gain_unity * r.gain)
                                            : st->a3.cur_gain;
                        gain_code = (int)clampd(gain_code, st->a3.gain_min,
                                                st->a3.gain_max);
                        set_exp_gain_cooldown(st->sensor_fd, exp, gain_code);
                        st->a3.cur_exp = exp;
                        st->a3.cur_gain = gain_code;
                    } else {
                        g_ae_enabled = 1;
                    }
                    break;
                }
                default:
                    break;
                }
                if (in_fd >= 0)
                    close(in_fd);
            }
        }
        if (!(pfd[0].revents & POLLIN))
            continue;
        struct v4l2_buffer b;
        struct v4l2_plane pl;
        memset(&b, 0, sizeof(b));
        memset(&pl, 0, sizeof(pl));
        b.type = st->type;
        b.memory = V4L2_MEMORY_MMAP;
        b.m.planes = &pl;
        b.length = 1;
        if (xioctl(st->vfd, VIDIOC_DQBUF, &b) != 0) {
            if (errno == EAGAIN)
                continue;
            return -1;
        }
        a3_step(&st->a3, st->sensor_fd, st->vfe_fd, false);
        if (b.index < st->req.count && st->maps[b.index]) {
            hw_focus_tick(st, sock, st->maps[b.index]);
            int slot = -1;
            for (uint32_t i = 0; i < st->slots_n; i++) {
                if (!st->slot_busy[i]) {
                    slot = (int)i;
                    break;
                }
            }
            if (slot >= 0) {
                unsigned char *dst = st->slots + (size_t)slot * st->slot_bytes;
                int exp_fd = b.index < 4 ? st->exp_fds[b.index] : -1;
                hw_nv12_to_bgra(st->maps[b.index], st->cap_w, st->cap_h,
                                st->bpl, st->rotate, st->mirror, g_sharpen, dst,
                                exp_fd, (size_t)st->bpl * st->cap_h);
                st->seq++;
                if (hw_send_frame(sock, (uint32_t)slot, (uint32_t)st->out_w,
                                  (uint32_t)st->out_h, st->seq) >= 0)
                    st->slot_busy[slot] = true;
            }
        }
        if (xioctl(st->vfd, VIDIOC_QBUF, &b) != 0)
            return -1;
    }
}

static int hw_selftest(void)
{
    g_gpu_disabled = 1;
    int fail = 0;
    unsigned char src[36], dst[48];
    memset(src, 0, sizeof(src));
    for (int y = 0; y < 4; y++)
        for (int x = 0; x < 4; x++)
            src[y * 6 + x] = (unsigned char)(y * 16 + x);
    unsigned char *suv = src + 24;
    for (int y = 0; y < 2; y++)
        for (int p = 0; p < 2; p++) {
            suv[y * 6 + 2 * p] = (unsigned char)(100 + y * 10 + 2 * p);
            suv[y * 6 + 2 * p + 1] = (unsigned char)(140 + y * 10 + 2 * p);
        }

    /* No transform: 4px source centered in 8px MCU width, edges padded. */
    if (hw_nv12_to_padded_still(src, dst, 4, 4, 6, 8, 0, 0) != 0) {
        printf("FAIL transform rc\n");
        return 1;
    }
    if (dst[0] != 0 || dst[1] != 0 || dst[2] != 0 || dst[5] != 3 ||
        dst[6] != 3 || dst[7] != 3 || dst[8 + 2] != 16 || dst[8 + 7] != 19) {
        printf("FAIL transform normal Y\n");
        fail++;
    }
    unsigned char *duv = dst + 32;
    if (duv[0] != 100 || duv[1] != 140 || duv[2] != 100 || duv[3] != 140 ||
        duv[6] != 102 || duv[7] != 142 || duv[8] != 110 || duv[9] != 150) {
        printf("FAIL transform normal UV\n");
        fail++;
    }

    /* Rotate 180: row0 comes from source row3 reversed, edges padded. */
    if (hw_nv12_to_padded_still(src, dst, 4, 4, 6, 8, 180, 0) != 0 ||
        dst[2] != 51 || dst[3] != 50 || dst[4] != 49 || dst[5] != 48 ||
        dst[0] != 51 || dst[7] != 48 ||
        duv[0] != 112 || duv[1] != 152 || duv[2] != 112 || duv[5] != 150 ||
        duv[6] != 110 || duv[7] != 150 ||
        duv[8] != 102 || duv[9] != 142) {
        printf("FAIL transform rotate180\n");
        fail++;
    }
    /* Mirror: row0 source row0 reversed, no rotate. */
    if (hw_nv12_to_padded_still(src, dst, 4, 4, 6, 8, 0, 1) != 0 ||
        dst[2] != 3 || dst[5] != 0 || dst[8 + 2] != 19 ||
        duv[2] != 102 || duv[3] != 142 || duv[6] != 100 || duv[7] != 140) {
        printf("FAIL transform mirror\n");
        fail++;
    }
    /* Rotate + mirror: vertical flip only, row0 source row3 normal. */
    if (hw_nv12_to_padded_still(src, dst, 4, 4, 6, 8, 180, 1) != 0 ||
        dst[2] != 48 || dst[5] != 51 ||
        duv[2] != 110 || duv[3] != 150 || duv[4] != 112 || duv[5] != 152) {
        printf("FAIL transform rotate+mirror\n");
        fail++;
    }
    /* Luma-only coring unsharp: flat row unchanged, 10-level bump enhanced. */
    unsigned char sy[5 * 6];
    for (int y = 0; y < 5; y++)
        for (int x = 0; x < 6; x++)
            sy[y * 6 + x] = 100;
    sy[1 * 6 + 2] = 110;
    hw_sharpen_y_plane(sy, 6, 5, 6, 0.5);
    if (sy[1 * 6 + 2] != 114 || sy[2] != 99 || sy[0] != 100 ||
        sy[5] != 100 || sy[2 * 6 + 2] != 99) {
        printf("FAIL sharpen plane row1=%u around=%u border=%u\n",
               sy[1 * 6 + 2], sy[2], sy[0]);
        fail++;
    }
    /* LTM local contrast: flat background unchanged, 30-level bump boosted. */
    unsigned char ly[8 * 8];
    memset(ly, 100, sizeof(ly));
    ly[4 * 8 + 4] = 130;
    hw_ltm_y_plane(ly, 8, 8, 8, 0.5, 0.0, 2);
    if (ly[4 * 8 + 4] <= 135 || ly[0] != 100 || ly[7 * 8 + 7] != 100) {
        printf("FAIL ltm bump center=%u corner=%u/%u\n",
               ly[4 * 8 + 4], ly[0], ly[7 * 8 + 7]);
        fail++;
    }
    /* GTM tone curve: lifts shadows, compresses highlights, mid unchanged. */
    unsigned char ty[4 * 4];
    memset(ty, 100, sizeof(ty));
    hw_ltm_y_plane(ty, 4, 4, 4, 0.0, 0.2, 1);
    int tone_low = ty[0];
    memset(ty, 230, sizeof(ty));
    hw_ltm_y_plane(ty, 4, 4, 4, 0.0, 0.2, 1);
    int tone_high = ty[0];
    if (tone_low < 101 || tone_low > 104 || tone_high > 229 ||
        tone_high < 226) {
        printf("FAIL ltm tone low=%d high=%d\n", tone_low, tone_high);
        fail++;
    }
    /* Adaptive still denoise: flat noise decreases, strong edge unchanged. */
    unsigned char ny[32 * 16];
    long err_before = 0, err_after = 0;
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 32; x++) {
            int base = x < 16 ? 80 : 200;
            int noise = ((x * 5 + y * 7) % 9) - 4;
            ny[y * 32 + x] = (unsigned char)(base + noise);
            if (x >= 4 && x < 12 && y >= 3 && y < 13)
                err_before += noise < 0 ? -noise : noise;
        }
    }
    hw_denoise_y_plane(ny, 32, 16, 32, 4.0);
    for (int y = 3; y < 13; y++)
        for (int x = 4; x < 12; x++) {
            int d = (int)ny[y * 32 + x] - 80;
            err_after += d < 0 ? -d : d;
        }
    if (err_after * 2 >= err_before || ny[5 * 32 + 15] < 78 ||
        ny[5 * 32 + 15] > 82 || ny[5 * 32 + 16] < 198 ||
        ny[5 * 32 + 16] > 202) {
        printf("FAIL denoise y err=%ld->%ld edge=%u/%u\n",
               err_before, err_after, ny[5 * 32 + 15], ny[5 * 32 + 16]);
        fail++;
    }
    /* Chroma denoise on a noisy flat UV plane. */
    unsigned char nv[16 * 8 * 3 / 2];
    memset(nv, 128, sizeof(nv));
    long cerr_before = 0, cerr_after = 0;
    unsigned char *cuv = nv + 16 * 8;
    for (int y = 0; y < 4; y++) {
        for (int p = 0; p < 8; p++) {
            int noise = ((y * 3 + p * 5) % 9) - 4;
            cuv[y * 16 + 2 * p] = (unsigned char)(128 + noise);
            cuv[y * 16 + 2 * p + 1] = (unsigned char)(128 - noise);
            if (p >= 2 && p < 6 && y >= 1 && y < 3)
                cerr_before += (noise < 0 ? -noise : noise) * 2;
        }
    }
    hw_denoise_uv_plane(nv, 16, 8, 16, 4.0);
    for (int y = 1; y < 3; y++)
        for (int p = 2; p < 6; p++) {
            int d0 = (int)cuv[y * 16 + 2 * p] - 128;
            int d1 = (int)cuv[y * 16 + 2 * p + 1] - 128;
            cerr_after += (d0 < 0 ? -d0 : d0) + (d1 < 0 ? -d1 : d1);
        }
    if (cerr_after * 2 >= cerr_before) {
        printf("FAIL denoise uv err=%ld->%ld\n", cerr_before, cerr_after);
        fail++;
    }
    /* CPU preview fallback applies LTM/GTM when GPU is disabled. */
    {
        enum { CW = 64, CH = 64 };
        unsigned char cnv[CW * CH * 3 / 2];
        unsigned char cout[CW * CH * 4];
        memset(cnv, 100, (size_t)CW * CH);
        memset(cnv + CW * CH, 128, (size_t)CW * CH / 2);
        for (int y = 30; y < 34; y++)
            for (int x = 30; x < 34; x++)
                cnv[y * CW + x] = 140;
        double old_ltm = g_ltm, old_tone = g_tone;
        g_ltm = 0.5;
        g_tone = 0.0;
        hw_nv12_to_bgra(cnv, CW, CH, CW, 0, 0, 0, cout, -1, 0);
        g_ltm = old_ltm;
        g_tone = old_tone;
        if (cout[(32 * CW + 32) * 4] <= 140 ||
            cout[(2 * CW + 2) * 4] != 100) {
            printf("FAIL preview CPU LTM center=%u flat=%u\n",
                   cout[(32 * CW + 32) * 4], cout[(2 * CW + 2) * 4]);
            fail++;
        }
    }
    if (fail)
        return 1;
    printf("HW_SELFTEST_PASS\n");
    return 0;
}

int main(int argc, char **argv)
{
    if (argc > 1 && !strcmp(argv[1], "--gpu-selftest"))
        return fd_gpu_selftest();
    if (argc > 1 && !strcmp(argv[1], "--selftest"))
        return hw_selftest();
    int sock = -1;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--fd") && i + 1 < argc)
            sock = atoi(argv[++i]);
    }
    if (sock < 0) {
        fprintf(stderr, "usage: %s --fd <seqpacket-fd>\n", argv[0]);
        return 2;
    }
    signal(SIGPIPE, SIG_IGN);
    struct hw_stream st;
    memset(&st, 0, sizeof(st));
    st.vfd = st.vfe_fd = st.sensor_fd = st.lens_fd = st.slots_fd = -1;
    for (;;) {
        struct pollfd pfd = { .fd = sock, .events = POLLIN | POLLHUP | POLLERR };
        int pr = poll(&pfd, 1, -1);
        if (pr < 0) {
            if (errno == EINTR)
                continue;
            break;
        }
        unsigned char buf[256];
        int in_fd = -1;
        int n = hw_recv_msg(sock, buf, sizeof(buf), &in_fd, true);
        if (n < 0) {
            if (in_fd >= 0)
                close(in_fd);
            break;
        }
        struct hw_req r;
        if (hw_parse_req(buf, n, &r) != 0) {
            if (in_fd >= 0)
                close(in_fd);
            continue;
        }
        if (r.kind != 1)
            continue;
        if (in_fd >= 0)
            close(in_fd);
        char err[128] = "";
        if (hw_start(&st, r.id, err, sizeof(err)) != 0) {
            hw_send_failed(sock, 0, err);
            continue;
        }
        if (hw_send_opened(sock, (uint32_t)st.out_w, (uint32_t)st.out_h,
                           st.lens_fd >= 0, st.slots_n, st.slot_bytes,
                           st.slots_fd) < 0) {
            hw_stop(&st);
            break;
        }
        int rc = hw_serve_stream(sock, &st);
        hw_stop(&st);
        if (rc < 0)
            break;
    }
    hw_stop(&st);
    close(sock);
    return 0;
}
