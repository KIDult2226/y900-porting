// SPDX-FileCopyrightText: 2026 Y900 contributors
// SPDX-License-Identifier: GPL-3.0-or-later
// Optional greetd hook. Only open_session may commit a key or release it to gazed.
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <pwd.h>
#include <security/pam_ext.h>
#include <security/pam_modules.h>
#include <security/pam_modutil.h>
#include <sodium.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <syslog.h>
#include <systemd/sd-login.h>
#include <unistd.h>

#define STATE "/var/lib/gaze"
#define SOCKET_PATH "/run/gaze/password-session.sock"
#define BUNDLE "password-session.v1"
#define SLOT "gaze.session.v1"
#define DEK_BYTES 32
#define ACCOUNT "kidult226"
#define OWNER 1001

/* Fixed suite, cost and principal for this single-user tablet. Bump the version
 * for any change. The salt and AEAD nonce are fresh, independent random values. */
static const unsigned char context[] = "Gaze/Y900/v1:Argon2id13:3:67108864:1001:" ACCOUNT;
struct envelope {
    unsigned char salt[crypto_pwhash_SALTBYTES];
    unsigned char nonce[crypto_aead_xchacha20poly1305_ietf_NPUBBYTES];
    unsigned char box[DEK_BYTES + crypto_aead_xchacha20poly1305_ietf_ABYTES];
};
struct candidate {
    struct envelope wrapped;
    unsigned char dek[DEK_BYTES];
    bool fresh;
};
struct lease {
    int fd;
    struct candidate *pending;
};

static int state_dir(const char *path) {
    int fd = open(path, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    if (fd < 0) return -1;
    struct stat st;
    if (fstat(fd, &st) || st.st_uid != geteuid() || (st.st_mode & 0777) != 0700) {
        close(fd);
        return -1;
    }
    return fd;
}

static bool absent(int dir, const char *name) {
    struct stat st;
    return fstatat(dir, name, &st, AT_SYMLINK_NOFOLLOW) < 0 && errno == ENOENT;
}

static bool empty_store(int dir) {
    return absent(dir, "users") && absent(dir, "tpm") && absent(dir, ".gaze-store.format");
}

static bool read_envelope(int dir, struct envelope *w) {
    int fd = openat(dir, BUNDLE, O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
    if (fd < 0) return false;
    struct stat st;
    bool ok = !fstat(fd, &st) && S_ISREG(st.st_mode) && st.st_uid == geteuid() &&
              (st.st_mode & 0777) == 0600 && st.st_nlink == 1 && st.st_size == sizeof(*w) &&
              read(fd, w, sizeof(*w)) == sizeof(*w);
    close(fd);
    return ok;
}

static bool prepare(int dir, const char *token, struct candidate *c) {
    if (!token || !*token) return false;
    struct envelope *w = &c->wrapped;
    c->fresh = absent(dir, BUNDLE);
    if (c->fresh) {
        if (!empty_store(dir)) return false;
        randombytes_buf(w->salt, sizeof(w->salt));
    } else if (!read_envelope(dir, w)) {
        return false;
    }
    unsigned char *kek = sodium_malloc(crypto_aead_xchacha20poly1305_ietf_KEYBYTES);
    if (!kek) return false;
    int rc = crypto_pwhash(kek, crypto_aead_xchacha20poly1305_ietf_KEYBYTES,
                           token, strlen(token), w->salt, 3, 64U << 20, crypto_pwhash_ALG_ARGON2ID13);
    if (!rc && c->fresh) {
        randombytes_buf(w->nonce, sizeof(w->nonce));
        randombytes_buf(c->dek, sizeof(c->dek));
        rc = crypto_aead_xchacha20poly1305_ietf_encrypt(w->box, NULL, c->dek, sizeof(c->dek),
                context, sizeof(context) - 1, NULL, w->nonce, kek);
    } else if (!rc) {
        rc = crypto_aead_xchacha20poly1305_ietf_decrypt(c->dek, NULL, NULL, w->box, sizeof(w->box),
                context, sizeof(context) - 1, w->nonce, kek);
    }
    sodium_free(kek);
    return rc == 0;
}

static bool commit_key(int dir, const struct candidate *c) {
    if (!c->fresh) {
        struct envelope disk;
        return read_envelope(dir, &disk) && !sodium_memcmp(&disk, &c->wrapped, sizeof(disk));
    }
    if (!empty_store(dir)) return false;
    // Never replace an existing envelope, even across concurrent logins.
    int fd = openat(dir, ".", O_TMPFILE | O_WRONLY | O_CLOEXEC, 0600);
    if (fd < 0) return false;
    bool ok = write(fd, &c->wrapped, sizeof(c->wrapped)) == sizeof(c->wrapped) &&
              !fsync(fd) && !linkat(fd, "", dir, BUNDLE, AT_EMPTY_PATH) && !fsync(dir);
    close(fd);
    return ok;
}

static bool local_user(pam_handle_t *pamh) {
    const void *service, *name, *remote;
    if (getuid() || geteuid() || pam_get_item(pamh, PAM_SERVICE, &service) || !service ||
        strcmp(service, "greetd") || pam_get_item(pamh, PAM_RHOST, &remote) ||
        (remote && *(const char *)remote) || pam_get_item(pamh, PAM_USER, &name) ||
        !name || strcmp(name, ACCOUNT)) return false;
    struct passwd *pw = pam_modutil_getpwnam(pamh, name);
    return pw && pw->pw_uid == OWNER;
}

static bool local_session(void) {
    char *sid = NULL, *service = NULL, *seat = NULL, *class = NULL;
    uid_t uid;
    bool ok = sd_pid_get_session(0, &sid) >= 0 && sd_session_is_remote(sid) == 0 &&
              sd_session_get_uid(sid, &uid) >= 0 && uid == OWNER &&
              sd_session_get_service(sid, &service) >= 0 && !strcmp(service, "greetd") &&
              sd_session_get_seat(sid, &seat) >= 0 && !strcmp(seat, "seat0") &&
              sd_session_get_class(sid, &class) >= 0 && !strcmp(class, "user");
    free(class); free(seat); free(service); free(sid);
    return ok;
}

static void end_lease(struct lease *l) {
    if (l->pending) sodium_free(l->pending);
    l->pending = NULL;
    if (l->fd >= 0) {
        shutdown(l->fd, SHUT_RDWR);
        close(l->fd);
        l->fd = -1;
    }
}

static void cleanup(pam_handle_t *pamh, void *data, int status) {
    (void)pamh; (void)status;
    end_lease(data);
    free(data);
}

#define ENTRY(name) PAM_EXTERN int name(pam_handle_t *pamh, int flags, int argc, const char **argv)
#define UNUSED_ARGS (void)flags; (void)argc; (void)argv

ENTRY(pam_sm_authenticate) {
    UNUSED_ARGS;
    const void *prior = NULL, *token = NULL;
    if (pam_get_data(pamh, SLOT, &prior) == PAM_SUCCESS) end_lease((struct lease *)prior);
    if (!local_user(pamh) || pam_get_item(pamh, PAM_AUTHTOK, &token) || !token ||
        !*(const char *)token || sodium_init() < 0) return PAM_IGNORE;
    int dir = state_dir(STATE);
    if (dir < 0) return PAM_IGNORE;
    struct lease *l = calloc(1, sizeof(*l));
    if (l) {
        l->fd = -1;
        l->pending = sodium_malloc(sizeof(*l->pending));
        if (!l->pending || !prepare(dir, token, l->pending) || pam_set_data(pamh, SLOT, l, cleanup))
            cleanup(pamh, l, 0);
    }
    close(dir);
    return PAM_IGNORE;
}

ENTRY(pam_sm_setcred) {
    UNUSED_ARGS; (void)pamh;
    return PAM_IGNORE;
}

static int handoff(const struct candidate *c) {
    int dir = state_dir("/run/gaze");
    if (dir < 0) return -1;
    close(dir);
    int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
    if (fd < 0) return -1;
    struct sockaddr_un addr = { .sun_family = AF_UNIX, .sun_path = SOCKET_PATH };
    struct ucred peer;
    socklen_t n = sizeof(peer);
    if (!connect(fd, (struct sockaddr *)&addr, sizeof(addr)) &&
        !getsockopt(fd, SOL_SOCKET, SO_PEERCRED, &peer, &n) && !peer.uid &&
        send(fd, c->dek, sizeof(c->dek), MSG_NOSIGNAL) == sizeof(c->dek)) return fd;
    close(fd);
    return -1;
}

ENTRY(pam_sm_open_session) {
    UNUSED_ARGS;
    const void *data;
    if (!local_user(pamh)) return PAM_IGNORE;
    if (pam_get_data(pamh, SLOT, &data) != PAM_SUCCESS || !data) {
        pam_syslog(pamh, LOG_NOTICE, "Gaze remains locked: no usable password envelope");
        return PAM_IGNORE;
    }
    struct lease *l = (struct lease *)data;
    if (!l->pending) return PAM_IGNORE;
    int dir = state_dir(STATE);
    if (dir >= 0) {
        if (!local_session()) pam_syslog(pamh, LOG_WARNING, "Gaze requires a local greetd session");
        else if (commit_key(dir, l->pending)) l->fd = handoff(l->pending);
        close(dir);
    }
    sodium_free(l->pending);
    l->pending = NULL;
    if (l->fd < 0) pam_syslog(pamh, LOG_WARNING, "Gaze session not activated; use password");
    return PAM_IGNORE;
}

ENTRY(pam_sm_close_session) {
    UNUSED_ARGS;
    const void *data;
    if (pam_get_data(pamh, SLOT, &data) == PAM_SUCCESS && data) end_lease((struct lease *)data);
    return PAM_IGNORE;
}
