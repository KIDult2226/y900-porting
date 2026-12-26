// SPDX-FileCopyrightText: 2026 Y900 contributors
// SPDX-License-Identifier: GPL-3.0-or-later
// Optional greetd hook. Only open_session may commit a key or release it to gazed.
#define _GNU_SOURCE
#include <dirent.h>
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
#include <sys/file.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <syslog.h>
#include <systemd/sd-login.h>
#include <unistd.h>
#include "kernel/gaze_hwkm.h"

#define STATE "/var/lib/gaze"
#define SOCKET_PATH "/run/gaze/password-session.sock"
#define LEGACY "password-session.v1"
#define BUNDLE "password-session.v2"
#define SLOT "gaze.session.v2"
#define DEK_BYTES GAZE_KEY_LEN
#define ACCOUNT "kidult226"
#define OWNER 1001

/* CP103 is read-only. A v2 record is mandatory once present, even when a
 * crash has left both names. Never use the legacy record to bypass HWKM. */
static const unsigned char context[] = "Gaze/Y900/v1:Argon2id13:3:67108864:1001:" ACCOUNT;
struct envelope {
    unsigned char salt[crypto_pwhash_SALTBYTES];
    unsigned char nonce[crypto_aead_xchacha20poly1305_ietf_NPUBBYTES];
    unsigned char box[DEK_BYTES + crypto_aead_xchacha20poly1305_ietf_ABYTES];
};
_Static_assert(sizeof(struct envelope) == 88 && sizeof(struct gaze_blob) == 176 &&
               sizeof(struct gaze_request) == 208, "Gaze record ABI changed");
struct candidate {
    struct envelope legacy;
    unsigned char legacy_key[crypto_aead_xchacha20poly1305_ietf_KEYBYTES];
    struct gaze_request request;
    struct gaze_blob wrapped;
    unsigned char dek[DEK_BYTES];
    bool fresh, migrate;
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

static bool read_record(int dir, const char *name, void *out, size_t size) {
    int fd = openat(dir, name, O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
    if (fd < 0) return false;
    struct stat st;
    bool ok = !fstat(fd, &st) && S_ISREG(st.st_mode) && st.st_uid == geteuid() &&
              (st.st_mode & 07777) == 0600 && st.st_nlink == 1 && st.st_size == (off_t)size &&
              read(fd, out, size) == (ssize_t)size;
    close(fd);
    return ok;
}

static bool store_ok(int dir) {
    static const char encrypted[] = "encrypted\n";
    char format[sizeof(encrypted) - 1];
    struct stat st;
    if (empty_store(dir)) return true;
    return absent(dir, "tpm") && read_record(dir, ".gaze-store.format", format, sizeof(format)) &&
           !memcmp(format, encrypted, sizeof(format)) &&
           !fstatat(dir, "users", &st, AT_SYMLINK_NOFOLLOW) && S_ISDIR(st.st_mode) &&
           st.st_uid == geteuid() && !(st.st_mode & 0077);
}

/* A pristine store gets a new data key so a snapshot of v1 cannot open
 * future enrollments. Preserve the data key whenever any entry exists. */
static bool users_empty(int dir) {
    int fd = openat(dir, "users", O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    if (fd < 0) return errno == ENOENT;
    DIR *entries = fdopendir(fd);
    if (!entries) { close(fd); return false; }
    struct dirent *entry;
    errno = 0;
    while ((entry = readdir(entries))) {
        if (strcmp(entry->d_name, ".") && strcmp(entry->d_name, "..")) break;
    }
    bool empty = !entry && !errno;
    closedir(entries);
    return empty;
}

static bool derive(unsigned char *key, const char *token, const unsigned char *salt) {
    return !crypto_pwhash(key, GAZE_KEY_LEN, token, strlen(token), salt,
                         3, 64U << 20, crypto_pwhash_ALG_ARGON2ID13);
}

/* Authentication only derives factors. No file writes, hardware calls,
 * plaintext data key or retained login password before open_session. */
static bool prepare(int dir, const char *token, struct candidate *c) {
    sodium_memzero(c, sizeof(*c));
    if (!token || !*token || !store_ok(dir)) return false;
    c->fresh = absent(dir, BUNDLE);
    c->migrate = !absent(dir, LEGACY);
    if (c->fresh) {
        if (!c->migrate && !empty_store(dir)) return false;
        randombytes_buf(c->wrapped.salt, sizeof(c->wrapped.salt));
    } else if (!read_record(dir, BUNDLE, &c->wrapped, sizeof(c->wrapped))) return false;
    if (c->migrate && (!read_record(dir, LEGACY, &c->legacy, sizeof(c->legacy)) ||
                       !derive(c->legacy_key, token, c->legacy.salt))) return false;
    return derive(c->request.password_key, token, c->wrapped.salt);
}

static bool matches(int dir, const char *name, const void *record, size_t size) {
    unsigned char disk[sizeof(struct gaze_blob)];
    return size <= sizeof(disk) && read_record(dir, name, disk, size) &&
           !sodium_memcmp(disk, record, size);
}

static bool publish(int dir, const struct gaze_blob *blob) {
    int fd = openat(dir, ".", O_TMPFILE | O_WRONLY | O_CLOEXEC, 0600);
    if (fd < 0) return false;
    bool ok = write(fd, blob, sizeof(*blob)) == sizeof(*blob) && !fsync(fd) &&
              !linkat(fd, "", dir, BUNDLE, AT_EMPTY_PATH) && !fsync(dir);
    close(fd);
    return ok && matches(dir, BUNDLE, blob, sizeof(*blob));
}

/* dir is a private, one-shot open file description. Close releases the lock. */
static bool unlock_record(int dir, int device, struct candidate *c) {
    if (device < 0 || flock(dir, LOCK_EX | LOCK_NB) || !store_ok(dir)) return false;
    if (c->fresh ? !absent(dir, BUNDLE) : !matches(dir, BUNDLE, &c->wrapped, sizeof(c->wrapped)))
        return false;
    if (c->migrate) {
        const struct envelope *old = &c->legacy;
        if (!matches(dir, LEGACY, old, sizeof(*old)) ||
            crypto_aead_xchacha20poly1305_ietf_decrypt(c->dek, NULL, NULL, old->box, sizeof(old->box),
                context, sizeof(context) - 1, old->nonce, c->legacy_key)) return false;
    } else if (!absent(dir, LEGACY) || (c->fresh && !empty_store(dir))) return false;

    struct gaze_request *req = &c->request;
    bool rotate = c->migrate && users_empty(dir);
    if (c->fresh) {
        if (!c->migrate || rotate) randombytes_buf(c->dek, sizeof(c->dek));
        req->blob = c->wrapped;
        memcpy(req->blob.box, c->dek, sizeof(c->dek));
        if (ioctl(device, GAZE_SEAL, req)) return false;
        c->wrapped = req->blob;
    }
    req->blob = c->wrapped;
    if (ioctl(device, GAZE_OPEN, req)) return false;
    if ((c->fresh || (c->migrate && !rotate)) &&
        sodium_memcmp(c->dek, req->blob.box, sizeof(c->dek))) return false;
    if (c->fresh && !publish(dir, &c->wrapped)) return false;
    /* Both files after a crash: authenticate v2 first, then finish retiring
     * v1. There is never a password-only release path or a backup of v1. */
    if (c->migrate && (fsync(dir) || unlinkat(dir, LEGACY, 0) || fsync(dir))) return false;
    memcpy(c->dek, req->blob.box, sizeof(c->dek));
    return true;
}

static bool commit_key(int dir, int device, struct candidate *c) {
    bool ok = unlock_record(dir, device, c);
    sodium_memzero(c->legacy_key, sizeof(c->legacy_key));
    sodium_memzero(&c->request, sizeof(c->request));
    if (!ok) sodium_memzero(c->dek, sizeof(c->dek));
    return ok;
}

static int hardware(void) {
    int fd = open("/dev/" GAZE_DEVICE, O_RDWR | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
    if (fd < 0) return -1;
    struct stat st;
    if (fstat(fd, &st) || !S_ISCHR(st.st_mode) || st.st_uid || (st.st_mode & 07777) != 0600) {
        close(fd);
        return -1;
    }
    return fd;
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
    pid_t leader;
    bool ok = sd_pid_get_session(0, &sid) >= 0 && sd_session_is_remote(sid) == 0 &&
              sd_session_get_uid(sid, &uid) >= 0 && uid == OWNER &&
              sd_session_get_leader(sid, &leader) >= 0 && leader == getpid() &&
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
        if (!l->pending || sodium_mlock(l->pending, sizeof(*l->pending)) ||
            !prepare(dir, token, l->pending) || pam_set_data(pamh, SLOT, l, cleanup))
            cleanup(pamh, l, 0);
    }
    close(dir);
    return PAM_IGNORE;
}

ENTRY(pam_sm_setcred) {
    UNUSED_ARGS; (void)pamh;
    return PAM_IGNORE;
}

static int connect_daemon(void) {
    int dir = state_dir("/run/gaze");
    if (dir < 0) return -1;
    close(dir);
    int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
    if (fd < 0) return -1;
    struct sockaddr_un addr = { .sun_family = AF_UNIX, .sun_path = SOCKET_PATH };
    struct ucred peer;
    socklen_t n = sizeof(peer);
    if (!connect(fd, (struct sockaddr *)&addr, sizeof(addr)) &&
        !getsockopt(fd, SOL_SOCKET, SO_PEERCRED, &peer, &n) && !peer.uid) return fd;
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
    if (local_session()) {
        int dir = state_dir(STATE);
        int device = hardware();
        if (dir >= 0 && device >= 0) {
            int fd = connect_daemon();
            if (fd >= 0) {
                if (commit_key(dir, device, l->pending) &&
                    send(fd, l->pending->dek, DEK_BYTES, MSG_NOSIGNAL) == DEK_BYTES) {
                    l->fd = fd;
                    pam_syslog(pamh, LOG_INFO, "Gaze HWKM v2 session key handed to local daemon");
                } else close(fd);
            }
        }
        if (device >= 0) close(device);
        if (dir >= 0) close(dir);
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
