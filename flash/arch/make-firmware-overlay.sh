#!/usr/bin/env bash
# Lay out TB522FU firmware from the owner's own stock Android dump into an
# overlay directory. make-rootfs.sh merges this overlay into the Arch rootfs.
#
# Usage: make-firmware-overlay.sh VENDOR_DIR TB522FU_UEFI_DIR OUTPUT_DIR
#   VENDOR_DIR       extracted "vendor/" tree (contains firmware/, firmware_mnt/,
#                    bt_firmware/); on the reference machine:
#                    ~/Y900/private/firmware/extracted/vendor
#   TB522FU_UEFI_DIR clone of https://github.com/oxygen-pure/TB522FU-UEFI
#                    (needs repro/audio/TB522FU-tplg.bin)
#   OUTPUT_DIR       overlay root; files are written under usr/lib/firmware/
set -euo pipefail

vendor=${1:?usage: $0 VENDOR_DIR TB522FU_UEFI_DIR OUTPUT_DIR}
uefi=${2:?usage: $0 VENDOR_DIR TB522FU_UEFI_DIR OUTPUT_DIR}
out=${3:?usage: $0 VENDOR_DIR TB522FU_UEFI_DIR OUTPUT_DIR}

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

# Bluetooth
for f in brhbtfw20.tlv brhbtnv20.bin; do
    copy "$vendor/bt_firmware/image/$f" "usr/lib/firmware/lenovo/tb522fu/$f"
done

# Wi-Fi (WCN7850 / WCN7861 lookup paths use the same PEACH files)
for d in ath12k/WCN7850/hw2.0 ath12k/WCN7861/hw2.0; do
    copy "$vendor/firmware_mnt/image/peach/amss20.bin" "usr/lib/firmware/$d/amss.bin"
    copy "$vendor/firmware_mnt/image/peach/phy_ucode20.elf" "usr/lib/firmware/$d/m3.bin"
    copy "$vendor/firmware_mnt/image/peach/aux_ucode20.elf" "usr/lib/firmware/$d/aux_ucode.bin"
    copy "$vendor/firmware_mnt/image/peach/bdwlan.elf" "usr/lib/firmware/$d/bdwlan.bin"
    copy "$vendor/firmware_mnt/image/peach/regdb.bin" "usr/lib/firmware/$d/regdb.bin"
    copy "$vendor/firmware_mnt/image/tmel_peach_20.elf" "usr/lib/firmware/$d/tmel.bin"
    copy "$vendor/firmware_mnt/image/peach/qdss_trace_config_v2.cfg" "usr/lib/firmware/$d/qdss_trace_config_v2.cfg"
done

# Audio ACF + topology, VPU
copy "$vendor/firmware/aw882xx_acf.bin" usr/lib/firmware/qcom/sm8750/lenovo/tb522fu/aw88461_acf.bin
copy "$uefi/repro/audio/TB522FU-tplg.bin" usr/lib/firmware/qcom/sm8750/TB522FU-tplg.bin
copy "$uefi/repro/audio/TB522FU-tplg.bin" usr/lib/firmware/qcom/sm8750/lenovo/tb522fu/tb522fu-speakers.tplg
copy "$vendor/firmware/vpu35_4v.mbn" usr/lib/firmware/qcom/vpu/vpu35_p4.mbn

echo "firmware overlay: $out"
find "$out/usr/lib/firmware" -type f | wc -l
