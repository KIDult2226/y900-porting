# Y900 Dolby DAP3 bridge

Exact stock Android Dolby DAP2 processing for the TB522FU/Y900 internal
speakers under PipeWire on Arch Linux ARM64.

Stock Android runs Dolby's Bionic `libswdapaidl.so` (`Dap2Process`) with the
DMS/DMS tuning from `vendor/etc/dolby/dax-default.xml`. The previous StockDAX
LADSPA plugin implements approximations of audio optimizer, complex EQ,
regulator, MBDRC, virtual bass, dialog enhancer, MI steering, volume leveler
and the surround/limiter path. This directory loads the original DAP2 engine
instead.

## Layout

- `bridge/y900_dap_bridge.c`: glibc LADSPA stereo plugin. It spawns the Bionic
  helper, exchanges fixed 512-frame F32 stereo blocks over a Unix socketpair,
  and reports passthrough if the helper dies.
- `helper/y900_dap_helper.c`: Bionic ARM64 helper source. It loads
  `libswdapaidl.so`, creates `Dap2Process(1,0,1,"Dap2Process")` (same flags as
  `DapSwEffectContext`), applies a DMS parameter dump, and processes 48 kHz
  stereo blocks from stdin/stdout.
- `config/dolby.conf`: PipeWire filter-chain config. Node names remain
  `y900.internal.stockdax` / `y900.internal.stockdax.out` for compatibility
  with existing routing and taps.
- `service/y900-dolby.service`: user service.
- `scripts/y900-dolby-run`: launches PipeWire with the selected profile.
- `scripts/y900-dolby-switch`: event-driven profile selector symlink +
  restart (`landscape`, `portrait`, `game`).

Proprietary runtime inputs (Android linker, helper binary, vendor `.so`
closure, generated profile parameter dumps) are **not** committed. They are
packaged privately via `KIDult2226/y900-local-pkgs` `build-inputs`; the
`y900-local-pkgs` recipe compiles the LADSPA plugin from this source tree.

## Profile parameters

Generated from the stock `dax-default.xml` via the stock DMS parameter path
(`DsContextManager` + `setSelectedProfile` + `setSelectedTuning`):

- `landscape.params`: profile id 2 `Music`, tuning `speaker_landscape`
- `portrait.params`: profile id 2 `Music`, tuning `speaker_portrait`
  (the vendor XML tuning data is identical to landscape; only orientation/id
  metadata differs)
- `game.params`: profile id 8 `game`, tuning `speaker_game`

Two parameters present in the raw DMS dump (`ieid`, `vbon`) are rejected by
`Dap2Process::setParam` with `-2`; they are removed from the packaged dumps.
Output is byte-identical before/after removal and `apply_fail=0`.

## Verification done on the workstation (offline oracle)

- Bionic helper patched to interpreter `/usr/lib/y900-dolby/bin/linker64`
  runs under a staged root with only `LD_LIBRARY_PATH=/usr/lib/y900-dolby/lib64`.
- LADSPA bridge output vs direct helper output on a 2 s stereo noise signal:
  sample-for-sample match after shift **511 frames**, relative error
  `4.6e-7` (float rounding).
- DAP engine itself has 512 frames latency; bridge adds 511 frames, so total
  filter latency is **1023 frames = 21.3 ms at 48 kHz**.
- Tested LADSPA callback sizes 256 and 512 (arbitrary sizes are buffered);
  helper failure switches to passthrough without killing the PipeWire process.
- All three parameter dumps load with `apply_fail=0`; game output differs from
  Music, portrait matches landscape as the XML predicts.

## Build the LADSPA plugin

Host:

```bash
cc -std=gnu11 -O3 -fPIC -shared -Wall -Wextra -Werror \
  bridge/y900_dap_bridge.c -o y900_dap_bridge.so
```

ARM64 (cross compile with an ALARM/glibc aarch64 sysroot):

```bash
Y900_ARCH_SYSROOT=/path/to/aarch64-sysroot ./build.sh
```

Production builds are done by the GitHub-hosted `y900-local-pkgs`
`build-local` workflow inside the native ALARM ARM64 container.

## Runtime requirements on Y900

- ARM64 (Bionic helper/libs are aarch64 only; the LADSPA plugin is compiled
  for ALARM aarch64).
- `libswdapaidl.so` and its vendor dependency closure (including Android
  linker) under `/usr/lib/y900-dolby/lib64` and `/usr/lib/y900-dolby/bin`.
- The helper's `PT_INTERP` is `/usr/lib/y900-dolby/bin/linker64`; Bionic's
  missing `/linkerconfig/ld.config.txt` warning is harmless.
- No Android runtime, Binder service or root is required; DAP2 runs entirely
  in a normal user process.

## Status / boundaries

- Host-side bridge proven; Y900 deployment and listening/route acceptance must
  be done through the `y900-local-pkgs` pacman package, then StockDAX remains
  the rollback target.
- Does not replace the ADSP/hardware speaker protection or VMAX/CALI_RE path.
- Volume leveler/VolMax behavior follows the stock DAP parameters; system
  volume placement relative to the filter is the same as StockDAX
  (`y900.internal.stockdax` sink).
