#!/bin/bash
# Host regression for IFE980 FD 3A/calibration tool (no board access).
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
CROSS=${AARCH64_CLANG:-/home/kidult226/Y900/tmp/camera-cross/aarch64-clang}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/fd-3a-host-test.XXXXXX")
trap 'rm -rf "$TMP"' EXIT

cc -O2 -Wall -Wextra "$HERE/ife980_fd_3a.c" -o "$TMP/ife980_fd_3a_host" -lm
"$TMP/ife980_fd_3a_host" --selftest

cc -O2 -Wall -Wextra "$HERE/ife980_fd_hw.c" "$HERE/fd_gpu.c" -o "$TMP/ife980_fd_hw_host" -lm -lturbojpeg -ldl
"$TMP/ife980_fd_hw_host" --selftest
"$TMP/ife980_fd_hw_host" --gpu-selftest
python3 - "$TMP/ife980_fd_hw_host" <<'PY'
import socket, struct, subprocess, sys
ours, theirs = socket.socketpair(socket.AF_UNIX, socket.SOCK_SEQPACKET)
proc = subprocess.Popen([sys.argv[1], "--fd", str(theirs.fileno())],
                        pass_fds=(theirs.fileno(),))
theirs.close()
ours.send(bytes([1]) + b"bogus_cam")
reply = ours.recv(1024)
assert reply and reply[0] == 5, reply
assert struct.unpack_from("<I", reply, 1)[0] == 0
assert b"unknown FD camera" in reply[5:], reply
ours.close()
assert proc.wait(timeout=5) == 0
print("FD_HW_PROTOCOL_OK")
PY

if [[ -x $CROSS ]]; then
    "$CROSS" -O2 -Wall -Wextra "$HERE/ife980_fd_3a.c" -o "$TMP/ife980_fd_3a_aarch64" -lm
    file "$TMP/ife980_fd_3a_aarch64" | grep -q 'ARM aarch64'
    "$CROSS" -O2 -Wall -Wextra "$HERE/ife980_fd_hw.c" "$HERE/fd_gpu.c" -o "$TMP/ife980_fd_hw_aarch64" -lm -lturbojpeg -ldl
    file "$TMP/ife980_fd_hw_aarch64" | grep -q 'ARM aarch64'
    echo "AARCH64_BUILD_OK"
else
    echo "SKIP aarch64 build (missing $CROSS)"
fi

CF_DIR=$HERE
if [ ! -f "$CF_DIR/compare_frames.py" ]; then
    CF_DIR=$(cd "$HERE/.." && pwd)
fi
python3 -m py_compile "$CF_DIR/compare_frames.py"
python3 - "$CF_DIR" <<'PY'
import sys
from pathlib import Path
sys.path.insert(0, sys.argv[1])
import compare_frames as cf
import numpy as np

# Synthetic padded NV12 (bpl=1664 for 1632x1224) and contiguous 1280x720.
w, h, bpl = 1632, 1224, 1664
raw = np.zeros((h + h // 2, bpl), dtype=np.uint8)
raw[:h, :w] = np.tile(np.arange(w, dtype=np.uint8), (h, 1)) // 2 + 64
raw[h:, :w] = 128
assert cf.detect_nv12_bpl(raw.tobytes(), w, h) == bpl
rgb = cf.nv12_to_rgb(raw.tobytes(), w, h)
assert rgb.shape == (h, w, 3)
assert cf.detect_nv12_bpl(bytes(1280 * 720 * 3 // 2), 1280, 720) == 1280
arr = np.arange(4 * 4 * 3, dtype=np.uint8).reshape(4, 4, 3)
assert np.array_equal(cf.rotate180_rgb(arr), arr[::-1, ::-1, :])
flat = np.full((16, 16, 3), 128, dtype=np.uint8)
assert (cf.unsharp_rgb(flat, 0.8, 1.2) == 128).all()
print('NV12_BPL_FULLRANGE_OK')
PY
echo HOST_TEST_PASS
