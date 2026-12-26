# y900-audio-firmware

Installs the TB522FU stock low-latency speaker topology firmware used by the
`y900/audio-chains` kernel:

`/usr/lib/firmware/qcom/sm8750/TB522FU-skt-tplg.bin`
(also visible at `/lib/firmware/qcom/sm8750/TB522FU-skt-tplg.bin`)

## Asset

- File: `TB522FU-skt-tplg.bin`
- Size: 26,184 bytes
- SHA-256: `c6bcf81236c6b6acf84763164cc27a5b0b416ac21098fdf76ad2c964f73a1db2`
- Public source: <https://github.com/KIDult2226/y900-porting/blob/main/audio/firmware/TB522FU-skt-tplg.bin>
  (also release `y900-device-support-20261226` → `y900-audio-firmware.tar.zst`;
  Y900/TB522FU-only, no per-unit serial/calibration; see
  `audio/firmware/README.md`). The PKGBUILD now fetches this public raw source
  instead of carrying the blob only in this private repo.
- Derived from the guarded audio chain (`SKT DST 0x4057` fix + `vol_ctrl`/`SP_RX`);
  `aw88461_acf.bin`, `sp-bank.bin`, `sp-re.bin` are published alongside it.

## Why this package

The merged `loom10` kernel and `y900-dolby-dap` service expect the SKT
topology with `vol_ctrl`/`SP_RX`. A board whose unowned
`/lib/firmware/qcom/sm8750/TB522FU-skt-tplg.bin` is the older 22,344-byte
baseline (`73042073…`) fails every PCM open with `No graph found with id 40`
(`APM_CMD_GRAPH_OPEN` error 18) and WirePlumber exposes no Speaker sink.

## Installation

The old topology was previously an unowned file, so the first install must
overwrite that exact path with the release helper (or `--overwrite` for this
path only):

```bash
sudo python3 safe_pacman_install.py y900-audio-firmware-*.pkg.tar.zst
```

After installation, reload the audio stack or reboot once in the next batch
window; the currently running kernel has firmware cached per module load.
Rollback: reinstall the prior firmware / kernel batch. Do not hand-edit
ownership of other `/usr/lib/firmware` files.
