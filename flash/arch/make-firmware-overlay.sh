#!/usr/bin/env bash
# Lay out TB522FU vendor firmware from the owner's own stock Android dump
# into an overlay directory. make-rootfs.sh merges this overlay with
# flash/arch/overlay (which already carries the audio topology and UCM files).
#
# Usage: make-firmware-overlay.sh VENDOR_DIR OUTPUT_DIR
#   VENDOR_DIR  extracted "vendor/" tree (contains firmware/, firmware_mnt/,
#               bt_firmware/); on the reference machine:
#               ~/Y900/private/firmware/extracted/vendor
#   OUTPUT_DIR  overlay root; files are written under usr/lib/firmware/
set -euo pipefail

vendor=${1:?usage: $0 VENDOR_DIR OUTPUT_DIR}
out=${2:?usage: $0 VENDOR_DIR OUTPUT_DIR}
repo_root=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
audio_public="$repo_root/audio/firmware"
npu_public="$repo_root/firmware/npu"

copy() {
    local src=$1 dst=$2
    [[ -f $src ]] || { echo "missing input: $src" >&2; exit 1; }
    install -Dm644 "$src" "$out/$dst"
}

# Touch controller firmware
copy "$vendor/firmware/novatek_ts_38_new_fw.bin" usr/lib/firmware/novatek_ts_38_new_fw.bin

# GPU / GMU / ZAP
for d in qcom qcom/sm8750 qcom/sm8750/lenovo/tb522fu; do
    copy "$vendor/firmware/gen80000_zap.mbn" "usr/lib/firmware/$d/gen80000_zap.mbn"
done
for f in gen80000_gmu.bin gen80000_aqe.fw gen80000_sqe.fw; do
    copy "$vendor/firmware/$f" "usr/lib/firmware/qcom/$f"
    copy "$vendor/firmware/$f" "usr/lib/firmware/qcom/sm8750/lenovo/tb522fu/$f"
done

# ADSP (qcom/sm8750/lenovo/tb522fu/adsp.* and adsp_dtb.*)
for f in "$vendor"/firmware_mnt/image/adsp.* "$vendor"/firmware_mnt/image/adsp_dtb.*; do
    copy "$f" "usr/lib/firmware/qcom/sm8750/lenovo/tb522fu/$(basename "$f")"
done

# Bluetooth: btqca/hci_qca prefix the DTS firmware-name entries with "qca/",
# so the main patch and NVM must live under qca/. WCN7861 also loads the
# peripheral firmware/NVM and TME image from qca/ before the main firmware.
copy "$vendor/bt_firmware/image/brhbtfw20.tlv" usr/lib/firmware/qca/brhbtfw20.tlv
copy "$vendor/bt_firmware/image/brhbtnv20.bin" usr/lib/firmware/qca/lenovo/tb522fu/brhbtnv20.bin
copy "$vendor/bt_firmware/image/brhperifw20.tlv" usr/lib/firmware/qca/brhperifw20.tlv
copy "$vendor/bt_firmware/image/brhperinv20.bin" usr/lib/firmware/qca/brhperinv20.bin
copy "$vendor/firmware_mnt/image/tmel_peach_20.elf" usr/lib/firmware/qca/tmel_peach_20.elf

# Wi-Fi: the y900/loom10 ath12k peach hw2.0 entry uses .dir = "PEACH/hw2.0"
# and .board_api1_only = true, so it loads board.bin (never board-2.bin)
# and qdss_trace_config.bin (download_tme_lite).
wifi=usr/lib/firmware/ath12k/PEACH/hw2.0
copy "$vendor/firmware_mnt/image/peach/amss20.bin" "$wifi/amss.bin"
copy "$vendor/firmware_mnt/image/peach/phy_ucode20.elf" "$wifi/m3.bin"
copy "$vendor/firmware_mnt/image/peach/aux_ucode20.elf" "$wifi/aux_ucode.bin"
copy "$vendor/firmware_mnt/image/peach/regdb.bin" "$wifi/regdb.bin"
copy "$vendor/firmware_mnt/image/tmel_peach_20.elf" "$wifi/tmel.bin"
copy "$vendor/firmware_mnt/image/peach/qdss_trace_config_v2.cfg" "$wifi/qdss_trace_config.bin"

# board.bin is the raw BDF payload: the single LOAD/.data segment of
# bdwlan.elf at file offset 0x400, length 0x1e2d0 (123600 bytes).
bdf="$vendor/firmware_mnt/image/peach/bdwlan.elf"
[[ -f $bdf ]] || { echo "missing input: $bdf" >&2; exit 1; }
[[ $(stat -c %s "$bdf") -eq 125420 ]] || { echo "unexpected bdwlan.elf size: $(stat -c %s "$bdf") (expected 125420)" >&2; exit 1; }
install -d "$out/$wifi"
dd if="$bdf" of="$out/$wifi/board.bin" bs=1 skip=1024 count=123600 status=none
chmod 644 "$out/$wifi/board.bin"

# Audio ACF (public copy in this repo; fallback to owner's stock dump) + VPU.
# audio topology/UCM files live in flash/arch/overlay.
acf="$audio_public/aw88461_acf.bin"
[[ -f $acf ]] || acf="$vendor/firmware/aw882xx_acf.bin"
install -Dm644 "$acf" "$out/usr/lib/firmware/qcom/sm8750/lenovo/tb522fu/aw88461_acf.bin"
copy "$vendor/firmware/vpu35_4v.mbn" usr/lib/firmware/qcom/vpu/vpu35_p4.mbn

# CDSP / NPU firmware (20 files, public copies in firmware/npu/; the same
# hash list as linux/y900/npu/fw.sha256). Y900/TB522FU-specific, not generic.
for f in "$npu_public"/cdsp.* "$npu_public"/cdsp_dtb.*; do
    [[ -f $f ]] || continue
    install -Dm644 "$f" "$out/usr/lib/firmware/qcom/sm8750/lenovo/tb522fu/$(basename "$f")"
done

echo "firmware overlay: $out"
count=$(find "$out/usr/lib/firmware" -type f | wc -l)
echo "$count firmware files generated"

# Verify the generated tree against firmware-manifest.tsv (size + SHA-256).
# The manifest lives next to this script; the generated tree is authoritative.
manifest=${MANIFEST:-$(cd "$(dirname "$0")" && pwd)/firmware-manifest.tsv}
[[ -f $manifest ]] || { echo "missing manifest: $manifest" >&2; exit 1; }
expected=0
while IFS=$'\t' read -r target bytes sha source; do
    [[ -z $target || $target == target ]] && continue
    expected=$((expected + 1))
    file="$out/usr/lib/firmware/$target"
    [[ -f $file ]] || { echo "manifest target missing: $file" >&2; exit 1; }
    actual_bytes=$(stat -c %s "$file")
    [[ $actual_bytes == "$bytes" ]] || {
        echo "size mismatch for $target: got $actual_bytes expected $bytes" >&2
        exit 1
    }
    actual_sha=$(sha256sum "$file" | awk '{print $1}')
    [[ $actual_sha == "$sha" ]] || {
        echo "sha256 mismatch for $target: got $actual_sha expected $sha" >&2
        exit 1
    }
done < "$manifest"
[[ $count -eq $expected ]] || {
    echo "firmware file count mismatch: generated $count, manifest $expected" >&2
    exit 1
}
echo "firmware manifest verified: $expected files (bytes + sha256)"
