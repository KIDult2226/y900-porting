#!/usr/bin/env bash

set -euo pipefail

timeout_sec=30
poll_interval=0.05

clipboard_hash() {
    { wl-paste 2>/dev/null || true; } | sha1sum | cut -d' ' -f1
}

has_image_clipboard() {
    local types
    types=$(wl-paste --list-types 2>/dev/null || true)
    [[ $types == *image/* ]]
}

start_hash="$(clipboard_hash)"
start_time="$(date +%s)"

pkill -f -USR1 screenshot-sound.sh >/dev/null 2>&1 || true
# 使用 /tmp 目录存放临时截图，避免堆满文件夹
temp_path="/tmp/niri-screenshot-$(date +%s).png"
niri msg action screenshot --show-pointer false --path "$temp_path"

while :; do
    current_hash="$(clipboard_hash)"
    now="$(date +%s)"

    if [[ "$current_hash" != "$start_hash" ]] && has_image_clipboard; then
        wl-paste | satty -f -
        exit 0
    fi

    if (( now - start_time >= timeout_sec )); then
        notify-send "Satty" "未检测到新的截图，已取消打开编辑器。"
        exit 1
    fi

    sleep "$poll_interval"
done
