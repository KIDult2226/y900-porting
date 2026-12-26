# WowType 0.7.18+npu local build recipe

Upstream: https://github.com/Gloridust/WowType.git
Base commit: de0aa92619f48c1554c863f4f54fbba7308b5b28
Source snapshot: source/wowtype-0.7.18-npu-source.tar.zst (includes modified tracked files + untracked NPU/streaming files; excludes target/build dirs)
Tracked diff: patches/tracked-changes-vs-de0aa926.patch
Changed/untracked file hashes: patches/changed-files.sha256
Installed artifacts from this source:
- /usr/lib/fcitx5/libwowtype.so sha256 b307e90c4f82327b83486821d2da1dc539cc3de3e3784a8f65832d634410cc95
- local package wowtype-npu-0.7.18.npu1-1-aarch64.pkg.tar.zst sha256 033986c2b71ac7bcab9e83dd11692b76d26d26cedb0f91b8e40312aceb0ae8a9
- package staging tar sha256 2b798472846e93d746b4cfd30148b8b20e146d53de0696ec22cc602560867df6

Build on aarch64 tablet (tested):
1. Extract source snapshot into an isolated directory.
2. Rust core staticlib + addon:
   cargo build --release --locked -p wowtype-core --lib
   cmake -S fcitx5-addon -B build-npu -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr -DWOWTYPE_VERSION=0.7.18+npu
   cmake --build build-npu -j"$(nproc)"
   Output: build-npu/libwowtype.so (install as /usr/lib/fcitx5/libwowtype.so).
3. Optional CLI tools: build the WowType workspace binaries with cargo (wowtype-check/wowtype-show/wowtype-sync/wowtype-config) as packaged by upstream CMake/scripts.
4. Stage package tree:
   DESTDIR="$PWD/stage" cmake --install build-npu --prefix /usr
   Add existing CLI binaries (wowtype-check/show/sync) and the vendor NPU runtime tree /usr/local/lib/wowtype-npu/{qnn,dsp,ort} as included in the earlier local package. The NPU runtime/model are not part of the GPL/MIT source tree; they come from the tablet's prior QNN/gallery runtime and the official WeChat ASR model unpacked under ~/.local/share/wowtype/wtlocal.
   Create tar.zst of stage/usr and point packaging/PKGBUILD sha256sums at it; run makepkg on aarch64.
5. NPU model notes:
   - Runtime env defaults in voice/src/wtlocal/npu.rs: WOWTYPE_NPU_DIR=/usr/local/lib/wowtype-npu, WOWTYPE_NPU_MODEL=<user wtlocal>/npu/wowtype_asr_masked.onnx, WOWTYPE_NPU_QNN=<root>/qnn, WOWTYPE_NPU_DSP=<root>/dsp, WOWTYPE_NPU_ORT=<root>/ort/libonnxruntime.so, WOWTYPE_NPU_PERF=burst.
   - Graph exporter tool: tools/npu_export_onnx.py (fixed 20s shape: 2000 frames -> 400 tokens masked+argmax for QNN ONNX Runtime QNN EP).
   - Voice streaming addon env controls: WOWTYPE_VOICE_STREAM defaults on (set 0 to disable); WOWTYPE_VOICE_WAV + WOWTYPE_VOICE_WAV_PACE_MS only for isolated synthetic testing.
6. Official WowType data archive: /home/kidult226/wowtype-build/data/wowtype-data-rime-ice-2026.12.04.8.tar.gz (SHA256SUMS in data/ and copied here).
