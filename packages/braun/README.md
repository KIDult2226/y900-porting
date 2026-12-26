# braun Y900 local release (2026.12.25.r20)

Built on the host from `tmp/rear-work/braun-integrated` at commit
`92107c1` (branch `y900/camera-perf-20261223`), derived from r19
(`e169592`). Source lineage remains `denialwm/phonewave services/camera/braun`
plus the TB522FU local extensions from r16/r17. The tablet never compiles;
`braun` stays `build: manual` with the prebuilt aarch64 archive uploaded to
the `build-inputs` prerelease and packaged by the GitHub-hosted action with
`allow_manual=true` (or workstation cross-build).

Changes in r20 (relative to r19):
- Photo develop parallelized across CPU rows for green extraction, log guide,
  halving, alignment accumulation, merge, shading, MHC demosaic and tone
  output. On Y900 OV13B10 develop dropped from ~1.4 s to ~0.5 s and total
  photo write from ~1.8 s to ~0.6 s.
- Stills cap the base exposure total at 80 ms (from 341 ms VBLANK); the 2x
  bracket group still reaches 160 ms, bounding the 16-frame burst to ~2.5 s
  instead of ~4.8 s while retaining low-light SNR.
- Focus sweep coarse/fine step changed to 256/64 (10 positions total, down
  from 14), and focus/burst/develop timing is logged (`braun: ... focus ... in
  N ms`, `burst group ...`, `photo burst ...`).
- r19: hardware bus moved to `org.braun.hw`; Y900 camera broker owns
  `org.braun` for DroidLoom Camera2 HAL and system camera clients (CP359/CP361).
- Stock Meishe beauty helper (`duxcamera-meishe`) wired through the broker for
  non-Dux front-camera preview/photo; Dux Configure bypass remains available.

### r18 changes (history)
Changes in r18 (relative to r17, pkgrel 1):

- **OV13B10 orientation fixed**: `braun/ov13b10.toml` uses `rotation = 0`.
  r17 copied the OV02B10 180-degree correction; on the main camera it
  inverted the preview (user report). OV02B10 stays at `rotation = 180`;
  front SC820ACS stays at 0 + mirror.
- **Low-light preview responsiveness**: live auto exposure uses
  `Exposure::of_preview`: the sensor frame time is capped at 50 ms
  (4761 lines on OV13B10, ~20 fps) and missing light is made up with
  analogue gain and up to 4x preview digital gain. Stills convert the
  same total back to the full VBLANK exposure for better SNR. On Y900 in
  a dark room, preview moved from ~3 fps (344 ms exposure) to ~21 fps
  with matching brightness; auto AE settled in ~3 s.
- **Faster, noise-robust AF**: `sharpness_slice` now measures gradients
  on a 5x5 box-blurred green channel (low-light noise was winning over
  defocus in the old raw gradient metric), coarse/fine sweep steps are
  128/32 over 0..=1023 (9+5 measurements), and completion sends a new
  `Reply::Focused { x, y, position }` (protocol kind 8) so clients do not
  wait for a timeout. Tap-to-focus sweep completes in ~1.4 s at ~20 fps.
- **Faster low-light photo burst**: short bracket groups keep the base
  analogue gain and scale exposure time (0.25x / 1/16x) instead of
  lowering gain at the longest exposure.
- Protocol additions are append-only: kind 8 is a reply; older clients
  ignore unknown replies.

The tar ships `bin/braun`, `bin/braunctl`, `braun/{ov13b10,ov02b10,sc820acs}.toml`
to `/etc/braun` (backup files), `sensors/*.toml` to `/usr/share/braun/sensors`,
systemd/D-Bus/sysusers packaging and `LICENSE`. `packages/braun/ov02b10.toml`
still overrides the OV02B10 calibration with `rotation = 180`.

## Host-side verification

- `RUSTUP_TOOLCHAIN=1.100.1 cargo test --locked --offline --lib`:
  28 passed, 0 failed, 1 ignored (`bench_preview_4208x3120`).
- Cross build `cargo build --locked --offline --release --target
  aarch64-unknown-linux-gnu` succeeded on the workstation with the Y900
  sysroot (64-bit ARM64 ELF PIE); `braun` and `braunctl` are AArch64.
- Artifact: `tb522fu-braun-r20.tar.gz`; SHA-256
  `d1fb7da161fb893eb246398fa29c4979750e95c1d434f781e6e4c5642aa0ed66`
  staged on the private `build-inputs` prerelease. Candidate r20 package
  tested on Y900: `braun-2026.12.25.r20-1-aarch64.pkg.tar.zst` SHA-256
  `54cbcd98d516b66449c74035668307b57ab487ee714ca2395e6f0e7905c10d6e`.

## On-device verification (Y900, boot d9c9b2f0-3515-45a0-9539-d05bc3c5e488)

Final installed packages `braun 2026.12.25.r20-1` / `dux-camera 0.1.0.r30.gcamperf-1`
(reinstalled from the GitHub prerelease via `pacman -U`), service PIDs restarted at
01:45, smoke run at 01:48:
- OV13B10 focus log: `focus 0.50,0.50 -> 1023 in 888 ms` (was ~1.4 s in r19).
- OV13B10 16-frame burst: `2466 ms` (was `4771 ms`); develop `0.5 s` merged /
  `0.7 s` done (was `1.4/1.8 s`). SC820ACS front burst `2539 ms`; develop
  `0.3/0.4 s`.
- Both cameras still open on Turnip Adreno 830:
  `vulkan dmabuf, Demosaic/Cell, denoise 0.65`.
- Front system beauty helper remains wired in broker for non-Dux front shots;
  `braunctl shot sc820acs` produced a valid 231,995-byte JPEG through broker.
- v4l2loopback `/dev/video42`: ffmpeg read 5 frames of 1280×720 YUYV, all bytes
  non-zero (`mean 72.0`); broker log `v4l2 writer ready on /dev/video42`.
- Earlier Dux UI smoke (same source, candidate r30) verified default GPU-ISP preview
  without CPU denoise/beauty, front mirrored photo, recording, and settings persistence.

## On-device verification (Y900, boot #6, `de6ff250…`)

- Candidate `braun` with the new toml: `braunctl list` reports OV13B10
  `turned 0 clockwise`, lens gt9772b sweeps 0..=1023.
- Dark-room auto preview: `exposure=4761`, `analogue_gain=1984` (with
  preview digital lift), 21 fps median frame interval 50.1 ms; snapshot
  brightness mean 0.2007 vs 0.2128 before the cap.
- Tap focus sweep: focus changed 1023→0→128→256→384→512→640→768→896→1023
  in ~0.88 s, then fine sweep; focus settled at 352 in ~1.4 s and the
  resulting 4208x3120 JPEG was sharper than the previous 0/1023 results.
- Low-light photo capture in the dark room remains several seconds by
  design (8-frame long group + shorter groups); normal light is much
  faster.

## Rollback

The previous `braun 2026.12.23.r17-1` package remains in
`/srv/y900-local-repo` / pacman cache and can be reinstalled with
`pacman -U`; `/etc/braun/*.toml` are backup files. A temporary candidate
backup is at `/var/lib/tb522fu/camera-perf-test-20261223/` (remove after
final acceptance).
