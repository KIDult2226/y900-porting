#!/usr/bin/bash
# Stage /var/lib/tb522fu/boot-loom10 from a loom9-running board. No reboot.
set -euo pipefail
umask 077
root_dev=$(findmnt -nro SOURCE /)
root_name=${root_dev##*/}
[[ $EUID == 0 && $(</etc/tb522fu/board) == lenovo-tb522fu && -b "$root_dev" && $(grep -cx 'PARTNAME=userdata' "/sys/class/block/$root_name/uevent" || true) == 1 ]]
export PATH=/usr/bin LC_ALL=C
old=loom9
new=loom10
src=${1:-/home/kidult226/.cache/y900-daily/android-linux/loom10/candidate/Image}
[[ $(uname -r) == "7.3.0-tb522fu-$old" ]]
[[ -f "$src" ]]
digest=$(sha256sum "$src" | cut -d' ' -f1)
[[ $digest =~ ^[0-9a-f]{64}$ ]]
# Every kernel update must also stage the matching NPU bundle (same release,
# module compiled by the kernel build) before switching boot_b.
release=7.4.0-rc7-tb522fu-loom10
npu_dir=$(dirname "$src")
npu_installer=$(dirname "$0")/install-npu-bundle.sh
[[ -f "$npu_installer" ]]
bash "$npu_installer" --release "$release" --dir "$npu_dir"
cd /var/lib/tb522fu
previous=$PWD/boot-$old
[[ ! -e boot-$new ]]
(cd "$previous" && sha256sum --strict -c SHA256SUMS)
mkdir -m700 "boot-$new"
cd "boot-$new"
boot=/dev/disk/by-partlabel/boot_b
boot_name=$(basename "$(readlink -e "$boot")")
[[ -n $boot_name && -b $boot && $(blockdev --getsize64 "$boot") == 100663296 ]]
mkdir -m700 old new
dd if="$boot" bs=4M iflag=direct,fullblock status=none | cmp - "$previous/$old.img"
cp "$previous/$old.img" "$old.img"
install -m600 "$src" Image
printf '%s  Image\n' "$digest" | sha256sum -c -
avbtool extract_vbmeta_image --image "$old.img" --output original.avb
printf 'c82349c74bf0fc503a68a91473f32553edb6f7cbd083b956cedfc89346aff3bf  original.avb\n' | sha256sum -c -
unpack_bootimg --boot_img "$old.img" --out old --format mkbootimg
[[ ! -s old/ramdisk ]]
cmp old/kernel "$previous/Image"
pack() {
  mkbootimg --header_version 4 --kernel "$1" --ramdisk old/ramdisk --cmdline '' --output "$2"
  avbtool append_vbmeta_image --image "$2" --partition_size 100663296 --vbmeta_image original.avb
}
pack old/kernel reconstructed.img
cmp "$old.img" reconstructed.img
echo 'Existing boot repacked identically'
pack Image "$new.img"
unpack_bootimg --boot_img "$new.img" --out new --format mkbootimg
cmp Image new/kernel
cmp old/ramdisk new/ramdisk
avbtool extract_vbmeta_image --image "$new.img" --output new/metadata
cmp original.avb new/metadata
python3 - "$new.img" "$old.img" <<'PY'
import struct, sys
from pathlib import Path
p=Path(sys.argv[1]); n=Path('Image').stat().st_size
assert p.stat().st_size==100663296 and 0<n<94*1024**2
with p.open('rb') as f,open(sys.argv[2],'rb') as old:
    header=f.read(4096); ref=old.read(4096)
    assert header[:8]==b'ANDROID!' and header[12:]==ref[12:] and struct.unpack_from('<I',header,8)[0]==n
    f.seek(4096 + 56); assert f.read(4)==b'ARM\x64'
    f.seek(-64,2); magic,major,minor,size,pos,length=struct.unpack('>4sIIQQQ28x',f.read())
    assert (magic,major,minor)==(b'AVBf',1,0) and pos==size==4096+((n+4095)//4096)*4096 and length==2368
    print('v4, payload:',n,'metadata:',pos,length,'(retained, not a signature over the local Linux payload)')
PY
sha256sum "$old.img" "$new.img" >SHA256SUMS
printf '%s\n' "$old" "$new" >pair
install -m700 "$(dirname "$0")/select-kernel.loom10" select-kernel
sync -f .
cat SHA256SUMS
