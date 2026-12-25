#!/usr/bin/env bash
# Build the y900_dap_bridge LADSPA plugin for the host and/or ARM64 sysroot.
# Usage: Y900_ARCH_SYSROOT=/path/to/sysroot ./build.sh
set -euo pipefail
cd "$(dirname "$(realpath "$0")")"
mkdir -p build
cc -std=gnu11 -O3 -fPIC -shared -Wall -Wextra -Werror \
    bridge/y900_dap_bridge.c -o build/y900_dap_bridge.so
if [ -n "${Y900_ARCH_SYSROOT:-}" ]; then
    S=$Y900_ARCH_SYSROOT
    clang --target=aarch64-linux-gnu --sysroot="$S" -fuse-ld=lld -nostdlib \
        -std=gnu11 -O3 -fPIC -shared -Wall -Wextra -Werror \
        bridge/y900_dap_bridge.c -o build/y900_dap_bridge.aarch64.so \
        "$S/usr/lib/libc.so.6" "$S/usr/lib/libgcc_s.so.1" "$S/usr/lib/ld-linux-aarch64.so.1"
    file build/y900_dap_bridge.aarch64.so
fi
file build/y900_dap_bridge.so
