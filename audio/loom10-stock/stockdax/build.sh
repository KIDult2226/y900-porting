#!/usr/bin/bash
# Build the stock-DAX host/ARM64 candidate and its offline SPA renderer.
# Private inputs are provided through Y900_AUDIO_PRIVATE (and optional
# Y900_ARCH_SYSROOT / Y900_FFTW_SDK / Y900_HIFI_REF); no vendor XML or
# proprietary binaries are stored in this repository.
set -euo pipefail
cd "$(dirname "$(realpath "$0")")"
umask 077
export OPENBLAS_NUM_THREADS=1
: "${Y900_AUDIO_PRIVATE:?set Y900_AUDIO_PRIVATE to the private Y900 project root}"
private=$(realpath "$Y900_AUDIO_PRIVATE")
sysroot=${Y900_ARCH_SYSROOT:-$(realpath "$private/../arch-merged")}
arm=${Y900_ARM64_SYSROOT:-$sysroot/usr/lib}
sdk=${Y900_FFTW_SDK:-$private/cp91/speaker130/build/sdk/usr}
hifi=${Y900_HIFI_REF:-$private/hifi-dsp/ref}
export Y900_AUDIO_PRIVATE="$private"
python3 -B generate.py "${1:-speaker_landscape}" "${2:-Music}"
mkdir -p build/native build/arm64
flags=(-std=gnu11 -O3 -fPIC -fno-math-errno -Wall -Wextra -Werror -Ibuild -I. -I"$hifi" -Wl,-z,defs,-z,relro,-z,now)
cc "${flags[@]}" -shared stockdax.c -o build/native/y900_stockdax.so -lfftw3f -lm
cross=(clang --target=aarch64-linux-gnu --sysroot="$sysroot" -fuse-ld=lld -nostdlib "${flags[@]}" -I"$sdk/include")
libs=("$arm/libm.so.6" "$arm/libc.so.6" "$arm/libgcc_s.so.1" "$arm/ld-linux-aarch64.so.1")
"${cross[@]}" -shared stockdax.c -o build/arm64/y900_stockdax.so "$sdk/lib/libfftw3f.so.3.7.11" "${libs[@]}"
cc "${flags[@]}" render_multi.c -o build/render_multi $(pkg-config --cflags --libs libpipewire-0.3)
for arch in native arm64; do
    (cd build/$arch && sha256sum media.irs graph.json stockdax.conf y900_stockdax.so > SHA256SUMS && sha256sum -c SHA256SUMS)
done
file build/native/y900_stockdax.so build/arm64/y900_stockdax.so
sha256sum build/native/y900_stockdax.so build/arm64/y900_stockdax.so
