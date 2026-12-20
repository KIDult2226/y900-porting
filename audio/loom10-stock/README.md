# Y900 loom10 stock audio — StockDAX userspace source

This directory contains the non-proprietary userspace source, build scripts,
pack/profile tooling, deployment and rollback instructions for the Y900
StockDAX3 speaker candidate. It is paired with the kernel source branch
`KIDult2226/linux` `y900/audio-loom10-stock` (based on `y900/loom10`).

**Status (2026-12-21):** userspace source plus guarded deploy/rollback tooling.
The reference Y900 deployed the `landscape` profile through `y900-stockdax.service`
on 2026-12-20 (see the hub tutorial and [Releases](../../docs/RELEASES.md));
`y900-studio2.service` remains the fallback. Proprietary vendor inputs stay untracked.

## Layout

- `stockdax/`: `stockdax.c` LADSPA plugin source, `reserve.h`, generator
  `generate.py`, build scripts `build.sh` and `build-pack.sh`, offline SPA
  renderer `render_multi.c`.
- `stockdax/pack/`: userspace systemd unit, profile switcher and pack README.
- `stockdax/scripts/`: user-level `deploy-stockdax.sh` and
  `rollback-stockdax.sh`.
- `DEPLOY-STOCKDAX.md`: build/deploy/acceptance procedure.
- `ROLLBACK-STOCKDAX.md`: rollback and restoration to `y900-studio2`.

## Private inputs (not committed)

No vendor XML, DAX/ACF/Android blobs, IR fixtures, generated headers,
prebuilt `.so`/`.irs`/`.conf` or profile pack directories are committed.
Point `Y900_AUDIO_PRIVATE` at the private Y900 project root containing:

- `factory-audio-76/etc/dolby/dax-default.xml` (`dbbc298f...`)
- `cp91/studio2/build/studio2.json`
- `cp91/speaker120/irs/y900-speaker-media-fbdb3834e6.irs`
- `cp91/speaker120/irs/y900-speaker-game-87a78d40be.irs`
- `cp91/speaker130/` (`prepare.py`, `measure.py`, signals/helpers)
- `hifi-dsp/ref/` (fftw/LADSPA reference headers)

ARM64 builds also need the private `arch-merged` sysroot and the FFTW SDK
under `cp91/speaker130/build/sdk/usr`; override with `Y900_ARCH_SYSROOT`,
`Y900_ARM64_SYSROOT`, `Y900_FFTW_SDK` and `Y900_HIFI_REF` if relocated.

## Build (private inputs present)

```bash
cd audio/loom10-stock/stockdax
Y900_AUDIO_PRIVATE=/path/to/private/tb522fu-loom7 ./build-pack.sh
```

This builds ARM64/native `y900_stockdax.so` for `landscape`, `portrait` and
`game` into ignored `pack/<profile>/` directories with per-pack `SHA256SUMS`.
The private inputs and pack outputs remain untracked.

## Deploy / rollback

See `DEPLOY-STOCKDAX.md` and `ROLLBACK-STOCKDAX.md`. Deployment only stages
user files under `~/.local/lib/y900-stockdax` and the user systemd unit; it
does not stop `y900-studio2` or change audio routes by itself. Do not run it
until the main session provides the guarded audio window.
