#!/usr/bin/env bash
# Publish a Y900 loom10 kernel release built on the maintainer workstation.
#
# Use this only when the GitHub-hosted loom10-build.yml cannot be used (for
# example Actions unavailable or a kernel/environment limitation). It packages
# an existing y900/build-kernel.sh artifacts directory with the SAME release
# contract as loom10-build.yml and uploads a complete GitHub release that the
# Y900 board can consume through self-update.sh.
#
# Y900 must never run this script or compile. Run it on the maintainer host
# after y900/build-kernel.sh succeeds and the commit is pushed.
#
# Example:
#   bash flash/arch/board/publish-host-kernel-release.sh \
#     --linux-repo ~/Y900/private/work/consolidate/linux-loom10-update \
#     --artifacts  ~/Y900/private/work/consolidate/linux-loom10-update/artifacts \
#     --release-tag y900-loom10-$(date +%Y%m%d)-universal \
#     --changelog "- 修复内容 1"
#
# Optional: --base-boot-b PATH (defaults to newest existing release boot_b),
# --changelog-file PATH, --repo KIDult2226/linux, --target REF,
# --droidloom-repo PATH, --dry-run.
set -euo pipefail

usage() {
  sed -n '2,22p' "$0" | sed 's/^# \{0,1\}//'
  exit "${1:-0}"
}

die() {
  echo "publish-host-kernel-release: $*" >&2
  exit 1
}

PORTING_REPO=$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)
LINUX_REPO=${LINUX_REPO:-}
ARTIFACTS=${ARTIFACTS:-}
TAG=${RELEASE_TAG:-}
CHANGELOG=${CHANGELOG:-}
CHANGELOG_FILE=${CHANGELOG_FILE:-}
BASE_BOOT=${BASE_BOOT_B:-}
GH_REPO=${GITHUB_REPO:-KIDult2226/linux}
TARGET=${TARGET_REF:-}
DROIDLOOM_REPO=${DROIDLOOM_REPO:-"$PORTING_REPO/../droidloom"}
DRY_RUN=${DRY_RUN:-0}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --linux-repo) LINUX_REPO=${2:?}; shift 2 ;;
    --artifacts) ARTIFACTS=${2:?}; shift 2 ;;
    --release-tag) TAG=${2:?}; shift 2 ;;
    --changelog) CHANGELOG=${2:?}; shift 2 ;;
    --changelog-file) CHANGELOG_FILE=${2:?}; shift 2 ;;
    --base-boot-b) BASE_BOOT=${2:?}; shift 2 ;;
    --repo) GH_REPO=${2:?}; shift 2 ;;
    --target) TARGET=${2:?}; shift 2 ;;
    --droidloom-repo) DROIDLOOM_REPO=${2:?}; shift 2 ;;
    --dry-run) DRY_RUN=1; shift ;;
    -h|--help) usage 0 ;;
    *) die "unknown argument: $1 (use --help)" ;;
  esac
done

[[ -n $LINUX_REPO ]] || die "--linux-repo PATH is required"
[[ -d $LINUX_REPO ]] || die "linux repo not found: $LINUX_REPO"
[[ -n $ARTIFACTS ]] || ARTIFACTS="$LINUX_REPO/artifacts"
[[ -d $ARTIFACTS ]] || die "artifacts directory not found: $ARTIFACTS (run y900/build-kernel.sh first)"
[[ -n $TAG ]] || die "--release-tag TAG is required"
[[ $TAG =~ ^[A-Za-z0-9._-]+$ ]] || die "release tag contains unsupported characters: $TAG"
[[ -n $CHANGELOG_FILE ]] && CHANGELOG=$(cat "$CHANGELOG_FILE")

for f in Image Image.gz modules.tar.gz sm8750-lenovo-y900-acm.dtb SHA256SUMS; do
  [[ -f "$ARTIFACTS/$f" ]] || die "missing build artifact: $ARTIFACTS/$f"
done

# Remember the artifact hashes produced by build-kernel.sh before adding the
# release-only assets.
(
  cd "$ARTIFACTS"
  sha256sum -c SHA256SUMS
)

if [[ -z $TARGET ]]; then
  TARGET=$(git -C "$LINUX_REPO" rev-parse HEAD)
fi
BRANCH=$(git -C "$LINUX_REPO" rev-parse --abbrev-ref HEAD 2>/dev/null || true)
echo "publish-host-kernel-release: linux repo $LINUX_REPO branch=${BRANCH:-unknown} commit=$TARGET"
git -C "$LINUX_REPO" status --short | sed 's/^/  dirty: /' || true

tmp=$(mktemp -d "${TMPDIR:-/tmp}/y900-host-release.XXXXXX")
cleanup() { rm -rf "$tmp"; }
trap cleanup EXIT

if [[ -z $BASE_BOOT ]]; then
  echo "publish-host-kernel-release: locating base boot_b from existing releases"
  read -r base_tag base_asset < <(
    gh api "repos/$GH_REPO/releases?per_page=100" | python3 -c '
import json, sys
for rel in json.load(sys.stdin):
    if rel.get("draft"):
        continue
    boots = sorted(a["name"] for a in rel.get("assets", [])
                   if a["name"].startswith("boot_b-") and a["name"].endswith(".img"))
    if boots:
        print(rel["tag_name"], boots[0])
        break
'
  )
  [[ -n ${base_tag:-} && -n ${base_asset:-} ]] || die "no previous release boot_b-*.img found; pass --base-boot-b PATH (stock/previous 96MiB boot_b)"
  echo "publish-host-kernel-release: downloading $base_tag/$base_asset"
  gh release download "$base_tag" -R "$GH_REPO" -p "$base_asset" -D "$tmp/base" --clobber
  BASE_BOOT="$tmp/base/$base_asset"
fi
[[ -f $BASE_BOOT ]] || die "base boot_b not found: $BASE_BOOT"

# Keep base boot_b outside the artifact upload set.
bash "$PORTING_REPO/flash/arch/make-bootimg.sh" \
  "$BASE_BOOT" "$ARTIFACTS/Image" "$ARTIFACTS/boot_b-$TAG.img"

if [[ -z ${DROIDLOOM_MEMORY_PRESSURE:-} ]]; then
  DROIDLOOM_MEMORY_PRESSURE="$DROIDLOOM_REPO/contrib/y900/memory-pressure/droidloom-memory-pressure"
fi
[[ -f $DROIDLOOM_MEMORY_PRESSURE ]] || die "droidloom-memory-pressure not found: $DROIDLOOM_MEMORY_PRESSURE; pass --droidloom-repo PATH or set DROIDLOOM_MEMORY_PRESSURE"
DROIDLOOM_MEMORY_PRESSURE=$DROIDLOOM_MEMORY_PRESSURE \
  bash "$PORTING_REPO/flash/arch/board/make-userspace-release.sh" \
  "$ARTIFACTS/y900-userspace-$TAG.tar.gz"

cp "$PORTING_REPO/flash/arch/board/self-update.sh" "$ARTIFACTS/self-update.sh"
chmod 0755 "$ARTIFACTS/self-update.sh"

(
  cd "$ARTIFACTS"
  python3 - "$TAG" <<'PY'
import pathlib, sys
tag = sys.argv[1]
names = {f"boot_b-{tag}.img", f"y900-userspace-{tag}.tar.gz", "self-update.sh"}
p = pathlib.Path("SHA256SUMS")
keep = []
for line in p.read_text().splitlines():
    parts = line.split(None, 1)
    name = parts[1].lstrip("*") if len(parts) == 2 else ""
    if name and name in names:
        continue
    keep.append(line)
p.write_text("\n".join(keep).rstrip() + "\n")
PY
  sha256sum "boot_b-$TAG.img" "y900-userspace-$TAG.tar.gz" self-update.sh >> SHA256SUMS
  sha256sum -c SHA256SUMS
)

mkdir -p "$tmp/notes"
cat > "$tmp/notes/release-notes.md" <<EOF
# Y900 loom10 kernel ($TAG)

## Changelog

$(printf '%s\n' "${CHANGELOG:-- No changelog provided.}")

## Assets

- \`boot_b-$TAG.img\`: portable root-id boot_b (unlocked bootloader)
- \`y900-userspace-$TAG.tar.gz\`: regular files only, root:root (safe for root extraction with \`--no-same-owner --no-overwrite-dir\`)
- \`Image\`, \`modules.tar.gz\`, \`sm8750-lenovo-y900-acm.dtb\`, NPU/IRIS/AON/PM3/camera companions, \`SHA256SUMS\`
- Optional Route D camera ICP assets (when present): \`60-persistent-v4l.rules\`, \`90-y900-cam-icp.rules\`, \`90-y900-cam-icp.conf\`, \`y900-camera-icp-fw.tar.zst\`
- \`self-update.sh\`: board self-update script

Built on the maintainer workstation (GitHub-hosted fallback); Y900 never compiles.
Commit: \`$TARGET\`
EOF

if [[ $DRY_RUN == 1 ]]; then
  echo "publish-host-kernel-release: dry-run complete; package contents are in $ARTIFACTS"
  ls -lh "$ARTIFACTS"
  exit 0
fi

command -v gh >/dev/null || die "gh CLI is required for publishing"
if ! gh release view "$TAG" --repo "$GH_REPO" >/dev/null 2>&1; then
  gh release create "$TAG" --repo "$GH_REPO" --target "$TARGET" \
    --title "$TAG" --notes-file "$tmp/notes/release-notes.md"
else
  gh release edit "$TAG" --repo "$GH_REPO" --notes-file "$tmp/notes/release-notes.md"
fi

for f in "$ARTIFACTS"/*; do
  [[ -f $f ]] || continue
  ok=0
  for attempt in 1 2 3 4; do
    if gh release upload "$TAG" "$f" --repo "$GH_REPO" --clobber; then
      ok=1
      break
    fi
    echo "publish-host-kernel-release: upload retry $attempt for $f" >&2
    sleep 5
  done
  [[ $ok == 1 ]] || die "failed to upload $f"
done

gh release view "$TAG" --repo "$GH_REPO" --json tagName,assets \
  --jq '{tag:.tagName,assetCount:(.assets|length)}'
echo "publish-host-kernel-release: published $TAG; board can run self-update.sh --plan and install it"
