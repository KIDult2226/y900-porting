# y900-fd-3a

Y900 / TB522FU SM8750 IFE980 FD userspace 3A/calibration helper, route scripts,
multicam switching smoke test, and NV12/YUYV frame comparison tool.

## Requirements

- Kernel `y900/loom10` with the merged camera stack:
  - `qcom-jenc` (`CONFIG_VIDEO_QCOM_JENC=m`)
  - IFE980 FD frontend (`qcom_camss.ife980_fd`)
  - OV13B10 stock BGGR phase (`ov13b10.y900_bggr`)
- Package 0.1.2 ships `/etc/modprobe.d/90-y900-camera-fd.conf` and
  `/etc/systemd/system/y900-camera-broker.service.d/10-fd.conf`, so IFE980 FD is
  the default broker backend after the next reboot. The kernel module parameters
  are still overridable with `ife980_fd=0` / `y900_bggr=0` for debugging.
  After reboot verify:

  ```sh
  cat /sys/module/qcom_camss/parameters/ife980_fd   # Y
  cat /sys/module/ov13b10/parameters/y900_bggr      # Y
  systemctl show y900-camera-broker -p Environment | grep Y900_BROKER_HW_CMD
  ```

  `run_fd_calib.sh` refuses to run with a clear error if either parameter is off.
  Note: on Y900 the rear main sensor is bound by `tb522fu_rear_capture`, which
  always reports stock `SBGGR10`; `ov13b10.y900_bggr` only matters if the
  in-tree `ov13b10` module is used instead. `run_fd_calib.sh` accepts either.
  To return to Braun: remove `90-y900-camera-fd.conf` and `10-fd.conf`, reload
  modules/daemon-reload and reboot.

- Runtime tools used by the scripts: `media-ctl`, `v4l2-ctl` (v4l-utils), and the
  camera services from `braun` / `y900-camera-broker` / `tb522fu-camera-loom10`.
- `compare_frames.py` is for the host and needs Python 3 with `numpy` and
  `Pillow` (optional, only for offline comparison/preview).

## Installed paths

- `/usr/bin/ife980-fd-3a` — capture + 3A + AF helper
- `/usr/lib/y900-fd-3a/run_fd_calib.sh` — media route + 3A capture for one sensor
- `/usr/lib/y900-fd-3a/run_fd_multicam_smoke.sh` — front -> rear main -> rear sub -> front smoke
- `/usr/lib/y900-fd-3a/compare_frames.py` — padded NV12 / YUYV comparison (host)
- `/usr/lib/y900-fd-3a/fd_route.sh` — set/tear down one sensor's FD media route, or change PIX geometry
- `/usr/lib/y900-fd-3a/ife980-fd-hw` — broker FD provider (0.1.9; default via systemd drop-in)
- `/etc/modprobe.d/90-y900-camera-fd.conf` — enables FD + OV13B10 BGGR at boot
- `/etc/systemd/system/y900-camera-broker.service.d/10-fd.conf` — selects FD provider by default
- `/usr/share/doc/y900-fd-3a/README.md` — this file

Source tree in the package recipe also contains `ife980_fd_3a.c`,
`ife980_fd_hw.c`, `y900_fd_calib.h`, and `test_host.sh` (host build/selftest
regression).

## Board commands

All cameras must be idle (`braun`, `y900-camera-broker`, `duxl...` must not be
streaming). Run with a user that has media/video access (or sudo):

```sh
# 4-step switching stability smoke: each step is a fresh process, 20 frames.
sudo /usr/lib/y900-fd-3a/run_fd_multicam_smoke.sh

# Single sensor routes:
sudo /usr/lib/y900-fd-3a/run_fd_calib.sh sc820acs
sudo env AF=1 /usr/lib/y900-fd-3a/run_fd_calib.sh ov13b10
sudo /usr/lib/y900-fd-3a/run_fd_calib.sh ov02b10
```

`run_fd_calib.sh` writes `$OUT/<sensor>.nv12`, `$OUT/run.log` and
`$OUT/media-after-cleanup.txt`, then disables all dynamic CSIPHY -> CSID and
CSID -> VFE links (the boot/default graph; Braun re-enables its own route when
it opens a camera). Check that `media-after-cleanup.txt` has no dynamic
`[ENABLED]` links.

### Sensors / routes

| Sensor | Role | CSIPHY -> CSID -> VFE | Input -> output | Notes |
|---|---|---|---|---|
| `sc820acs` | front | CSIPHY3 -> CSID1 -> VFE1 (`/dev/video8`) | 3264x2448 -> 1632x1224 | mirrors handled by clients (Braun broker mirrors) |
| `ov13b10` | rear main | CSIPHY2 -> CSID0 -> VFE0 (`/dev/video4`) | 4208x3120 -> 1402x1040 | `tb522fu_rear_capture` enumerates only full-res mode; GT9772B VCM AF via `--af` (lens 0..512) |
| `ov02b10` | rear sub / macro | CSIPHY5 -> CSID2 -> VFE2 (`/dev/video12`) | 1600x1200 -> 800x600 | physically upside down; script defaults `ROTATE=180`; stock module metadata `back_macro_pmic_flash` = fixed-focus macro |

### Environment knobs (`run_fd_calib.sh`)

| Variable | Default | Meaning |
|---|---|---|
| `OUT` | `/tmp/fd-calib-<sensor>` | output directory |
| `FRAMES` | 90 (130 for `AF=1`) | capture frames |
| `AF` | 0 | `1` runs GT9772B coarse/fine sharpness sweep (OV13B10) |
| `MAX_EXP_MS` | 50 | extend VBLANK-driven exposure up to this (0 disables) |
| `Y_TARGET` | 2200 | target AE luma (e.g. 2000) |
| `LIFT`, `CONTRAST`, `ABF` | dynamic | fixed GLUT/GLUT contrast/ABF strength for IQ sweeps; `LIFT` accepts negative values, `ABF` 0..100 |
| `ROTATE` | 0 (180 for `ov02b10`) | 180 rotates saved NV12 (Y and interleaved UV) |
| `IN_W`, `IN_H`, `OUT_W`, `OUT_H` | per sensor | override sizes |
| `TOOL_LOCAL` | `/usr/bin/ife980-fd-3a` | helper binary override |

The helper expands VTS via `V4L2_CID_VBLANK` when the sensor exposes it
(SC820ACS `exp_max` 2496 -> 3864, OV13B10 4762, OV02B12 1843 in tested runs),
aligns AE exposure to the nearest 10 ms half-period, uses the stock AWB locus /
8-point CCM / 4-level 17x13 LSC mesh compiled into `y900_fd_calib.h` with 150 K
LSC index hysteresis, and logs per-point AF sharpness FOM.

### Image pipeline notes

- IFE980 FD output is NV12 with the VFE write-master row padding; detect stride
  with `compare_frames.py` (1664 for 1632, 1408 for 1402, 832 for 800).
- CST120 output is BT.601 full-range; `compare_frames.py` defaults to full-range
  and has a `limited` option.
- FD frontend blocks: LSC502, ABF451 (strength 0..100, 16 default in helper),
  CC131, GLUT160, CST120. There is no ASF/GTM/LTM in FD (those are IPE blocks);
  the 0.1.6 provider replaces that gap in userspace with an embodiment of the
  same three operations: coring luma unsharp (ASF-like), local tone mapping
  from a low-pass luma base (LTM-like) and a shadow-lift/highlight-rolloff
  curve (GTM-like). Preview and full-resolution still post-processing both run
  on the Freedreno GPU when EGL is available (still writes NV12 back for
  qcom-jenc); CPU fallback exists only for systems without EGL/debug.
- Stock calibration data is derived from the Y900 stock tuned `.bin` tables and
  compiled as constants; no vendor `.so` or model blobs are shipped.
- `fd_gpu_process_dmabuf()` (0.1.7) imports two linear R8 dma-bufs (Y and
  interleaved UV planes) as EGLImages and runs the same GLES2 preview/tone
  pipeline directly, avoiding the CPU NV12 texture upload. Host-verified against
  the CPU-upload path (0 differing bytes on a linear GBM dmabuf test).
- `fd_gpu_process_nv12_dmabuf()` + provider integration (0.1.8): the broker
  child exports each VFE capture buffer with `VIDIOC_EXPBUF` and imports the
  single-plane NV12 dma-buf directly into EGL for preview; export/EGL failure
  falls back to the existing MMAP CPU upload path. Host GBM R8 single-buffer
  offset test (pitch=256, width=250, UV at pitch*h) matches CPU path 0 diff.
- 0.1.9: every fd_gpu entry point binds its own EGL context (`fd_gpu_current`) before GL/EGLImage work. The provider keeps a preview context and a full-still context alive; without rebinding, after the first still capture the still context stayed current and the next session's preview dma-buf import failed (observed on board: first session OK, second session logged `GPU dma-buf preview import failed`). `--gpu-selftest` now also exercises a second live context switch.

## Broker FD provider (`ife980-fd-hw`, 0.1.9, default)

`/usr/lib/y900-fd-3a/ife980-fd-hw` speaks the Braun session protocol over an
inherited `SOCK_SEQPACKET` fd. The system broker (`y900-camera-broker`) spawns it
instead of connecting to the Braun hardware D-Bus service via the packaged
drop-in `/etc/systemd/system/y900-camera-broker.service.d/10-fd.conf`.

The provider reuses the validated 3A core from `ife980_fd_3a.c`, converts NV12
to BGRA into 4 broker slots, handles `Focus` via GT9772B sharpness sweep, and
basic manual exposure/gain `Controls`. For still capture it stops the preview
stream, switches the VFE PIX output to full-resolution (`native-4`), runs 3A,
pads the MNDS 4-pixel margin to the 16-aligned native sensor width, and runs
the whole gain-adaptive post pipeline on the Freedreno GPU (0.1.6): 5x5
bilateral luma denoise + 3x3 chroma denoise + LTM-like local contrast/GTM-like
tone curve (`Y900_FD_LTM` default 0.25, `Y900_FD_TONE` default 0.12) +
gain-scaled luma coring unsharp (`Y900_FD_SHARPEN` default 0.45). The GPU
shader outputs Y/U/V channels and the CPU only copies them into NV12 for the
SM8750 `qcom-jenc` hardware JPEG M2M engine (libjpeg-turbo fallback if absent),
then restores the preview stream. Preview NV12->BGRA runs in an offscreen
EGL/GLES2 pass with the same coring unsharp + local/global tone mapping.
It first opens `/dev/dri/renderD128..135` through optional `libgbm.so.1` and
selects the EGL GBM platform, then falls back to Mesa surfaceless and finally
to the CPU loop. EGL/GLES2/GBM are loaded at runtime with `dlopen`, and software
renderers (llvmpipe/swrast) are rejected unless `Y900_FD_GPU_FORCE=1`;
`Y900_FD_GPU_SURFACELESS=1` skips the GBM attempt. The CPU still/preview
fallback is retained for non-EGL/debug (`Y900_FD_GPU=0`), not as the default
board path. Verified full-resolution JPEGs (0.1.2-0.1.5):
`ov13b10` 4208x3120, `sc820acs` 3264x2448, `ov02b10` 1600x1200.

Optional provider env:
- `Y900_FD_DENOISE` (default 0.85; gain-adaptive 5x5 bilateral luma; 0 disables)
- `Y900_FD_CHROMA_NR` (default 0.80; 3x3 chroma denoise; 0 disables)
- `Y900_FD_SHARPEN` (default 0.45; 0 disables luma sharpening; scaled down at high gain)
- `Y900_FD_SHARPEN_THRESH` (default 2.0 coring threshold)
- `Y900_FD_LTM` (default 0.25 local tone mapping/local contrast gain; 0 disables)
- `Y900_FD_TONE` (default 0.12 GTM shadow-lift/highlight-rolloff curve; 0 disables)
- `Y900_FD_GPU=0` disables GPU preview/still post-processing; `Y900_FD_GPU_FORCE=1`
  permits a software EGL renderer for debugging (otherwise llvmpipe/swrast is
  rejected so the CPU path is used); `Y900_FD_GPU_SURFACELESS=1` skips the GBM
  render-node attempt and uses Mesa surfaceless directly
- `Y900_FD_LIFT` / `Y900_FD_CONTRAST` / `Y900_FD_ABF` (fixed GLUT/ABF tuning)
- `Y900_FD_JPEG=cpu` forces CPU JPEG fallback for debugging; `Y900_JPEG_DEVICE`
  overrides the qcom-jenc node; `Y900_FD_ROUTE` overrides `fd_route.sh`.

FD preview/still has no ASF/GTM/LTM hardware block (those are IPE); 0.1.6 adds
the userspace GPU preview/still equivalents so preview and stills share the
same detail and tone treatment without CPU hard-compute. Future IPE support
can replace these stages once the stock CamX UMD can generate valid
striping/IQ/CDM artifacts without changing the broker protocol.

## Host tooling

```sh
python3 /usr/lib/y900-fd-3a/compare_frames.py \
  fd.nv12 braun.yuyv 1280 720 out_prefix [full|limited] --rotate 180 --sharpen 0.8 --sigma 1.2
```

`--sharpen` is an offline luma-only unsharp evaluation helper (not applied by
the capture helper). `test_host.sh` in the source recipe runs host compile,
`--selftest`, aarch64 cross-build (when the cross wrapper exists) and padded
NV12/full-range regression.

## Verified / pending-board

Verified on Y900 candidate kernels and merged batch kernel (CP455-CP479):
- front 45-frame FD capture, LSC S_EXT_CTRLS success, AE/AWB/CCT convergence;
- rear main full-res 4208x3120 -> 1402x1040, GT9772B AF single peak
  (merged batch: best=360 at 130 frames);
- rear sub 1600x1200 -> 800x600 and 180-degree rotation;
- 4-step multicam switching smoke (fresh process per step, 20 frames) PASS with
  links clean on the merged batch kernel `y900-loom10-20261225-batch`;
- VBLANK low-light exposure extension and LSC probe warning fix;
- negative lift/contrast and ABF sweep on sc820acs (D=0/1.0/16 best gradient);
- host selftest, padded NV12 comparisons and aarch64 cross-build of both CLI and provider;
- `y900-fd-3a 0.1.0-1` GitHub-hosted release + pacman install on Y900 (0 altered);
- CP513: Freedreno preview (`using GBM render node`, Adreno 830, 20 fps) + provider CPU 1.2-1.6%; three-camera full-res still rc=0;
- CP514: bright-light three-camera FD stills vs same-scene Braun baseline; FD still was visibly softer/lower-contrast (CPU still post path), driving 0.1.6 GPU still pipeline.
- `.23` broker FD provider: Dux Camera CLI/GUI, v4l2loopback `/dev/video42`,
  DroidLoom shared camera path, and Braun fallback verified (CP477);
- full-resolution stills via `duxcamera photo` on CP479: ov13b10 4208x3120,
  sc820acs 3264x2448, ov02b10 1600x1200, all hardware qcom-jenc JPEG, orientation/color
  correct, repeated ov13b10 capture and preview restore verified.

Still pending-board (tracked in `y900-porting/docs/CAMERA-IFE980-FD.md`):
- `0.1.6` GPU still pipeline (full-res Adreno still shader compile, capture/encode timing, bright visual/Braun comparison);
- OV02B10 close-up macro focus check (5-15 cm);
- WeMeet/DroidLoom logged-in app camera checks;
- future IPE ASF/GTM/LTM replacement of the userspace post-processing (FRAME_PROCESS blocked on stock CamX UMD striping/IQ/CDM artifacts; zero-filled frame triggers hardware reset, do not retry without valid artifacts).
