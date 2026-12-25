# Y900 loom10 stock audio — StockDAX userspace source

This directory contains the non-proprietary userspace source, build scripts,
pack/profile tooling, deployment and rollback instructions for the Y900
StockDAX3 speaker candidate. It is paired with the kernel source branch
`KIDult2226/linux` `y900/audio-loom10-stock` (based on `y900/loom10`).

**Status (2026-12-25):** userspace source plus guarded deploy/rollback tooling.
On the reference Y900, exact stock **Dolby DAP2** (`y900-dolby-dap 1.0.0-4`,
`y900-dolby.service`) is now the enabled host effect; StockDAX
(`y900-stockdax.service`, landscape profile) remains installed as the rollback
target and `y900-studio2.service` remains the older fallback. DAP bridge/helper,
node routing, `pw-play`, three profiles and offline oracle passed; final user
desktop-login listening check is pending. Proprietary vendor inputs stay untracked.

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

## Profile controls and parity boundary

- `Music` / `Dynamic`: vendor `surround-decoder-enable=true` is dormant because
  `surround-boost=0` and `virtualizer-enable=false`; `Space` stays off and the
  landscape/portrait signal path is unchanged.
- `game` / `Movie`: `Space` turns on when the decoder is enabled and either
  `surround-boost>0` or the virtualizer is enabled. The local nine-sample
  side-reflection gain scales linearly from the vendor `surround-boost`
  (49 -> 0.055, 96 -> 0.108). This is a stereo approximation, not Dolby's
  private renderer or MI steering.
- The game profile uses the vendor `speaker_game` tuning and `game` profile
  (`VolMax=7 dB`, dialog amount 4, surround boost 96). `surround-decoder-enable`
  without boost does not alter Music/Dynamic.
- `libdlbvolaidl` is a pre-gain synchronizer, not an audio DSP; Android
  spatializer is not routed to the speaker; hearing protection is disabled in
  all speaker profiles, and volume-modeler calibration is 0. Dolby's private
  MI steering, exact virtualizer/MBDRC semantics, per-unit F0/Te/R0 calibration
  and `peak-value=256` mapping remain outside this host approximation.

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
