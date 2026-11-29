#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0
set -euo pipefail

readonly REPO="BoumedineBillal/esp32-pie-asr-kroko-en"
readonly REVISION="d97c28a8e35790899e391cce9399829f319dd034"
readonly FILE_NAME="kroko-en-q24-v1.bin"
readonly SHA256="52673e74be9b44948640c6652ce8fd5b2b1b1faa4a66f3f8e43105405a38ce9f"

SCRIPT_DIR="$(dirname "$(readlink -f "${BASH_SOURCE[0]}")")"
REPO_ROOT="$(cd -- "$SCRIPT_DIR/.." >/dev/null && pwd)"
readonly SCRIPT_DIR REPO_ROOT
readonly MODELS_DIR="$REPO_ROOT/models"
readonly TARGET="$MODELS_DIR/$FILE_NAME"
readonly URL="https://huggingface.co/$REPO/resolve/$REVISION/$FILE_NAME"

temp_path=""
trap 'rm -f -- "$temp_path"' EXIT

verify_sha256() {
  local path="$1"
  local actual
  actual="$(sha256sum < "$path" | cut -d' ' -f1)"
  [[ "$actual" == "$SHA256" ]]
}

download_verified() {
  temp_path="$(mktemp "$MODELS_DIR/$FILE_NAME.XXXXXX.part")"
  curl -fL --proto '=https' --tlsv1.2 --retry 3 --connect-timeout 15 \
    --progress-bar -o "$temp_path" "$URL"
  if ! verify_sha256 "$temp_path"; then
    echo "SHA-256 mismatch for $URL" >&2
    exit 1
  fi
  chmod 644 "$temp_path"
  mv "$temp_path" "$TARGET"
}

reject_arguments() {
  if (( $# > 0 )); then
    echo "Usage: $(basename "$0")" >&2
    exit 2
  fi
}

main() {
  reject_arguments "$@"
  mkdir -p "$MODELS_DIR"
  if [[ -f "$TARGET" ]] && verify_sha256 "$TARGET"; then
    echo "Already present and verified."
  else
    download_verified
  fi
  echo "Model: $TARGET -- copy it to the microSD card's top folder."
}

main "$@"
