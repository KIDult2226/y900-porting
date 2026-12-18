#!/usr/bin/bash
# Build the three private StockDAX profile packs from private firmware inputs.
set -euo pipefail
cd "$(dirname "$(realpath "$0")")"
umask 077
: "${Y900_AUDIO_PRIVATE:?set Y900_AUDIO_PRIVATE to the private Y900 project root}"
for spec in 'speaker_landscape Music landscape' 'speaker_portrait Music portrait' 'speaker_game game game'; do
    set -- $spec
    tuning=$1 profile=$2 name=$3
    echo "=== build $name ($tuning/$profile) ==="
    ./build.sh "$tuning" "$profile"
    rm -rf "pack/$name"
    install -d -m700 "pack/$name"
    cp -p build/arm64/y900_stockdax.so build/arm64/media.irs \
          build/arm64/stockdax.conf build/profile.json "pack/$name/"
    (cd "pack/$name" && sha256sum y900_stockdax.so media.irs stockdax.conf profile.json > SHA256SUMS && sha256sum -c SHA256SUMS)
done
./build.sh speaker_landscape Music >/dev/null
echo "PACK_READY: pack/{landscape,portrait,game}"
