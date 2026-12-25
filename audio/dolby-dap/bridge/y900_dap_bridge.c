/*
 * y900_dap_bridge.c - LADSPA stereo bridge to the vendor Dolby DAP2 helper.
 *
 * The Y900/TB522FU stock Android audio effect is a Bionic ARM64 library
 * (libswdapaidl.so).  It cannot be loaded into PipeWire's glibc process, so
 * this LADSPA plugin spawns a small Bionic helper and exchanges fixed
 * 512-frame stereo float blocks over a full-duplex Unix socket.
 *
 * Audio ports are F32P 48 kHz stereo. The plugin keeps a small frame FIFO so
 * the helper can be called synchronously from PipeWire's filter-chain process
 * without blocking graph startup.
 */
#define _GNU_SOURCE
#include <errno.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

typedef float LADSPA_Data;
typedef void *LADSPA_Handle;
typedef int LADSPA_PortDescriptor;
typedef int LADSPA_Properties;
typedef struct LADSPA_PortRangeHint {
    int HintDescriptor;
    LADSPA_Data LowerBound;
    LADSPA_Data UpperBound;
} LADSPA_PortRangeHint;
typedef struct LADSPA_Descriptor {
    unsigned long UniqueID;
    const char *Label;
    LADSPA_Properties Properties;
    const char *Name;
    const char *Maker;
    const char *Copyright;
    unsigned long PortCount;
    const LADSPA_PortDescriptor *PortDescriptors;
    const char **PortNames;
    const LADSPA_PortRangeHint *PortRangeHints;
    void *ImplementationData;
    void *(*instantiate)(const struct LADSPA_Descriptor *, unsigned long);
    void (*connect_port)(void *, unsigned long, LADSPA_Data *);
    void (*activate)(void *);
    void (*run)(void *, unsigned long);
    void (*run_adding)(void *, unsigned long);
    void (*set_run_adding_gain)(void *, LADSPA_Data);
    void (*deactivate)(void *);
    void (*cleanup)(void *);
} LADSPA_Descriptor;

#define LADSPA_PORT_INPUT 0x1
#define LADSPA_PORT_OUTPUT 0x2
#define LADSPA_PORT_CONTROL 0x4
#define LADSPA_PORT_AUDIO 0x8

#define BLOCK_FRAMES 512UL
#define CHANNELS 2UL
#define SAMPLE_RATE 48000UL
#define OUT_RING_FRAMES 16384UL
#define PATH_CAP 1024UL
#define MSG_NOSIGNAL_FLAG 0x4000 /* Linux MSG_NOSIGNAL */

struct dap_bridge {
    LADSPA_Data *port[4];
    int sock_fd;
    pid_t child;
    int started;
    int failed;
    float pending[BLOCK_FRAMES * CHANNELS];
    unsigned long pending_frames;
    float out_ring[OUT_RING_FRAMES * CHANNELS];
    unsigned long out_rd;
    unsigned long out_wr;
    unsigned long out_count;
    unsigned long rate;
    char helper[PATH_CAP];
    char params[PATH_CAP];
    char libdir[PATH_CAP];
    char ld_env[PATH_CAP + 64];
};

static const char *k_names[4] = {"Input L", "Input R", "Output L", "Output R"};
static const LADSPA_PortDescriptor k_ports[4] = {
    LADSPA_PORT_INPUT | LADSPA_PORT_AUDIO,
    LADSPA_PORT_INPUT | LADSPA_PORT_AUDIO,
    LADSPA_PORT_OUTPUT | LADSPA_PORT_AUDIO,
    LADSPA_PORT_OUTPUT | LADSPA_PORT_AUDIO,
};
static const LADSPA_PortRangeHint k_hints[4] = {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}};

static void log_msg(const char *s)
{
    (void)!write(2, "y900-dap-bridge: ", 17);
    (void)!write(2, s, strlen(s));
    (void)!write(2, "\n", 1);
}

static int copy_env_path(char *dst, size_t cap, const char *env, const char *fallback)
{
    const char *v = getenv(env);
    if (!v || !*v)
        v = fallback;
    size_t n = strlen(v);
    if (n >= cap)
        return -1;
    memcpy(dst, v, n + 1);
    return 0;
}

static int send_full(int fd, const void *buf, size_t len)
{
    const char *p = (const char *)buf;
    while (len) {
        ssize_t r = send(fd, p, len, MSG_NOSIGNAL_FLAG);
        if (r < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        if (r == 0)
            return -1;
        p += (size_t)r;
        len -= (size_t)r;
    }
    return 0;
}

static int recv_full(int fd, void *buf, size_t len)
{
    char *p = (char *)buf;
    while (len) {
        ssize_t r = recv(fd, p, len, 0);
        if (r < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        if (r == 0)
            return -1;
        p += (size_t)r;
        len -= (size_t)r;
    }
    return 0;
}

static int exchange_block(struct dap_bridge *p, const float *in, float *out)
{
    if (send_full(p->sock_fd, in, BLOCK_FRAMES * CHANNELS * sizeof(float)) < 0)
        return -1;
    return recv_full(p->sock_fd, out, BLOCK_FRAMES * CHANNELS * sizeof(float));
}

static void close_helper(struct dap_bridge *p)
{
    if (p->sock_fd >= 0) {
        shutdown(p->sock_fd, SHUT_RDWR);
        close(p->sock_fd);
        p->sock_fd = -1;
    }
    if (p->child > 0) {
        int status = 0;
        pid_t r = waitpid(p->child, &status, WNOHANG);
        if (r == 0) {
            kill(p->child, SIGTERM);
            for (int i = 0; i < 100; i++) {
                r = waitpid(p->child, &status, WNOHANG);
                if (r != 0)
                    break;
                usleep(1000);
            }
            if (r == 0) {
                kill(p->child, SIGKILL);
                (void)waitpid(p->child, &status, 0);
            }
        }
        p->child = -1;
    }
}

static int start_helper(struct dap_bridge *p)
{
    int sv[2] = {-1, -1};
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) < 0) {
        log_msg("socketpair failed");
        return -1;
    }
    pid_t child = fork();
    if (child < 0) {
        log_msg("fork failed");
        close(sv[0]);
        close(sv[1]);
        return -1;
    }
    if (child == 0) {
        /* Child: connect stdin and stdout to the same socket endpoint. */
        if (dup2(sv[0], STDIN_FILENO) < 0 || dup2(sv[0], STDOUT_FILENO) < 0)
            _exit(127);
        close(sv[0]);
        close(sv[1]);
        for (int fd = 3; fd < 1024; fd++)
            close(fd);
        char *argv[5];
        argv[0] = p->helper;
        argv[1] = p->params;
        argv[2] = (char *)"1";
        argv[3] = (char *)"1";
        argv[4] = NULL;
        char *envp[3];
        envp[0] = p->ld_env;
        envp[1] = (char *)"PATH=/usr/bin:/bin";
        envp[2] = NULL;
        execve(p->helper, argv, envp);
        _exit(127);
    }
    close(sv[0]);
    p->sock_fd = sv[1];
    p->child = child;
    p->started = 1;
    p->failed = 0;

    /* Warm up: this forces Bionic loader and Dap2Process::init before the
     * first audio callback. Discard the warmed-up silence block. */
    float zeros[BLOCK_FRAMES * CHANNELS];
    float tmp[BLOCK_FRAMES * CHANNELS];
    memset(zeros, 0, sizeof(zeros));
    if (exchange_block(p, zeros, tmp) < 0) {
        log_msg("helper warmup failed");
        p->failed = 1;
        close_helper(p);
        return -1;
    }
    return 0;
}

static LADSPA_Handle instantiate(const LADSPA_Descriptor *desc, unsigned long rate)
{
    (void)desc;
    if (rate != SAMPLE_RATE)
        return NULL;
    struct dap_bridge *p = (struct dap_bridge *)calloc(1, sizeof(*p));
    if (!p)
        return NULL;
    p->sock_fd = -1;
    p->child = -1;
    p->rate = rate;
    if (copy_env_path(p->helper, sizeof(p->helper), "Y900_DOLBY_HELPER",
                      "/usr/lib/y900-dolby/bin/y900-dap-helper") < 0 ||
        copy_env_path(p->params, sizeof(p->params), "Y900_DOLBY_PARAMS",
                      "/usr/share/y900-dolby/profiles/landscape.params") < 0 ||
        copy_env_path(p->libdir, sizeof(p->libdir), "Y900_DOLBY_LIBDIR",
                      "/usr/lib/y900-dolby/lib64") < 0) {
        free(p);
        return NULL;
    }
    int n = snprintf(p->ld_env, sizeof(p->ld_env), "LD_LIBRARY_PATH=%s", p->libdir);
    if (n < 0 || (size_t)n >= sizeof(p->ld_env)) {
        free(p);
        return NULL;
    }
    return p;
}

static void connect_port(LADSPA_Handle h, unsigned long port, LADSPA_Data *data)
{
    struct dap_bridge *p = (struct dap_bridge *)h;
    if (port < 4)
        p->port[port] = data;
}

static void reset_queues(struct dap_bridge *p)
{
    p->pending_frames = 0;
    p->out_rd = 0;
    p->out_wr = 0;
    p->out_count = 0;
}

static void activate(LADSPA_Handle h)
{
    struct dap_bridge *p = (struct dap_bridge *)h;
    reset_queues(p);
    if (!p->started)
        (void)start_helper(p);
}

static void append_out(struct dap_bridge *p, const float *block)
{
    if (p->out_count + BLOCK_FRAMES > OUT_RING_FRAMES) {
        log_msg("output ring overflow; dropping block");
        p->out_rd = p->out_wr;
        p->out_count = 0;
    }
    for (unsigned long i = 0; i < BLOCK_FRAMES; i++) {
        p->out_ring[p->out_wr * CHANNELS] = block[i * CHANNELS];
        p->out_ring[p->out_wr * CHANNELS + 1] = block[i * CHANNELS + 1];
        p->out_wr = (p->out_wr + 1) % OUT_RING_FRAMES;
    }
    p->out_count += BLOCK_FRAMES;
}

static void run(LADSPA_Handle h, unsigned long count)
{
    struct dap_bridge *p = (struct dap_bridge *)h;
    LADSPA_Data *in_l = p->port[0], *in_r = p->port[1];
    LADSPA_Data *out_l = p->port[2], *out_r = p->port[3];
    if (!in_l || !in_r || !out_l || !out_r)
        return;
    if (!p->started && !p->failed)
        (void)start_helper(p);

    for (unsigned long j = 0; j < count; j++) {
        float xl = in_l[j], xr = in_r[j];
        if (p->failed) {
            out_l[j] = xl;
            out_r[j] = xr;
            continue;
        }
        p->pending[p->pending_frames * CHANNELS] = xl;
        p->pending[p->pending_frames * CHANNELS + 1] = xr;
        p->pending_frames++;
        if (p->pending_frames == BLOCK_FRAMES) {
            float block[BLOCK_FRAMES * CHANNELS];
            if (exchange_block(p, p->pending, block) < 0) {
                log_msg("helper communication failed; switching to passthrough");
                p->failed = 1;
                out_l[j] = xl;
                out_r[j] = xr;
                continue;
            }
            p->pending_frames = 0;
            append_out(p, block);
        }
        if (p->out_count > 0) {
            out_l[j] = p->out_ring[p->out_rd * CHANNELS];
            out_r[j] = p->out_ring[p->out_rd * CHANNELS + 1];
            p->out_rd = (p->out_rd + 1) % OUT_RING_FRAMES;
            p->out_count--;
        } else {
            out_l[j] = 0.0f;
            out_r[j] = 0.0f;
        }
    }
}

static void cleanup(LADSPA_Handle h)
{
    struct dap_bridge *p = (struct dap_bridge *)h;
    if (!p)
        return;
    close_helper(p);
    free(p);
}

const LADSPA_Descriptor *ladspa_descriptor(unsigned long index)
{
    static const LADSPA_Descriptor desc = {
        .UniqueID = 0x59393001,
        .Label = "y900_dap_bridge",
        .Properties = 0,
        .Name = "Y900 Dolby DAP bridge (48 kHz)",
        .Maker = "TB522FU",
        .Copyright = "GPL-2.0-only",
        .PortCount = 4,
        .PortDescriptors = k_ports,
        .PortNames = k_names,
        .PortRangeHints = k_hints,
        .instantiate = instantiate,
        .connect_port = connect_port,
        .activate = activate,
        .run = run,
        .cleanup = cleanup,
    };
    return index == 0 ? &desc : NULL;
}
