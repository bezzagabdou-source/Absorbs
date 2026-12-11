#!/usr/bin/env bash
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"
base=aa66052729ac32ec67b103f24a9e5a57c374bfeb
if [[ -e AlgiersNative ]]; then
  echo 'AlgiersNative already exists; use a clean checkout to avoid overwriting local game files.' >&2
  exit 1
fi
if ! git cat-file -e "$base^{commit}" 2>/dev/null; then
  git fetch --no-tags --depth=1 origin "$base"
fi
git archive "$base" AlgiersNative | tar -xf -
patches=(game-upgrade/rain-and-grip.patch game-upgrade/golden-bay.patch)
git apply --check "${patches[@]}"
git apply "${patches[@]}"
