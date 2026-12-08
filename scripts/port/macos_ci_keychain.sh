#!/usr/bin/env bash
# The CI signing keychain for the macOS package (MAC-006 Task 4,
# scripts/port/macos_mac_006.md). Run only on a push to main, from step env:
#
#   macos_ci_keychain.sh import    needs RUNNER_TEMP, GITHUB_ENV,
#                                  MACOS_DEVELOPER_ID_P12 (base64 of the .p12),
#                                  MACOS_DEVELOPER_ID_P12_PASSWORD, MACOS_NOTARY_KEY
#   macos_ci_keychain.sh cleanup   needs RUNNER_TEMP; safe to run twice
#
# import makes a keychain under $RUNNER_TEMP with a random password, imports
# the Developer ID certificate into it for codesign alone, puts it first in the
# user's search list, writes the notary key to a .p8 readable by the runner's
# user alone, and appends MACOS_SIGNING_IDENTITY (the certificate's SHA-1) and
# MACOS_NOTARY_KEY_PATH to $GITHUB_ENV. It never prints a secret, and refuses
# a .p12 that holds anything but one Developer ID Application identity.
# cleanup deletes the keychain, restores the search list and removes the key.
set -euo pipefail

die() { printf 'macos_ci_keychain: %s\n' "$1" >&2; exit 1; }

require() {
  local name
  for name in "$@"; do
    [[ -n "${!name:-}" ]] || die "$name is not set"
  done
}

folder() { printf '%s/iron-sights-signing' "$RUNNER_TEMP"; }
keychain() { printf '%s/signing.keychain-db' "$(folder)"; }

import() {
  require RUNNER_TEMP GITHUB_ENV MACOS_DEVELOPER_ID_P12 MACOS_DEVELOPER_ID_P12_PASSWORD MACOS_NOTARY_KEY
  local dir kc password p12 identities developer_ids sha1
  dir=$(folder)
  kc=$(keychain)
  [[ ! -e "$kc" ]] || die "$kc exists: run cleanup first"
  mkdir -p "$dir"
  chmod 700 "$dir"
  password=$(openssl rand -hex 24)
  p12="$dir/developer-id.p12"
  printf '%s' "$MACOS_DEVELOPER_ID_P12" | base64 --decode > "$p12" || die "MACOS_DEVELOPER_ID_P12 is not base64"
  chmod 600 "$p12"
  security list-keychains -d user | tr -d '"' | sed 's/^ *//' > "$dir/search-list"
  security create-keychain -p "$password" "$kc"
  # Six hours: longer than any job, so the keychain never locks mid-step.
  security set-keychain-settings -lut 21600 "$kc"
  security unlock-keychain -p "$password" "$kc"
  security import "$p12" -k "$kc" -P "$MACOS_DEVELOPER_ID_P12_PASSWORD" -T /usr/bin/codesign >/dev/null \
    || die "the certificate did not import: check MACOS_DEVELOPER_ID_P12_PASSWORD"
  rm -f "$p12"
  # Lets codesign use the key without a dialog no runner can answer.
  security set-key-partition-list -S apple-tool:,apple:,codesign: -s -k "$password" "$kc" >/dev/null
  # shellcheck disable=SC2046  # one keychain path per line, none with a space
  security list-keychains -d user -s "$kc" $(cat "$dir/search-list")
  identities=$(security find-identity -v -p codesigning "$kc" | grep -c '^ *[0-9][0-9]*)' || true)
  developer_ids=$(security find-identity -v -p codesigning "$kc" | grep '"Developer ID Application:' || true)
  if [[ "$identities" != 1 || -z "$developer_ids" ]]; then
    die "the certificate holds $identities identities, not one Developer ID Application identity"
  fi
  sha1=$(printf '%s\n' "$developer_ids" | awk '{print $2}')
  printf '%s\n' "$MACOS_NOTARY_KEY" > "$dir/AuthKey.p8"
  chmod 600 "$dir/AuthKey.p8"
  {
    printf 'MACOS_SIGNING_IDENTITY=%s\n' "$sha1"
    printf 'MACOS_NOTARY_KEY_PATH=%s\n' "$dir/AuthKey.p8"
  } >> "$GITHUB_ENV"
  printf 'macos_ci_keychain: imported the Developer ID identity %s\n' "$sha1"
}

cleanup() {
  require RUNNER_TEMP
  local dir kc
  dir=$(folder)
  kc=$(keychain)
  if [[ -f "$dir/search-list" ]]; then
    # shellcheck disable=SC2046  # one keychain path per line, none with a space
    security list-keychains -d user -s $(cat "$dir/search-list")
  fi
  if [[ -e "$kc" ]]; then
    security delete-keychain "$kc"
  fi
  rm -rf "$dir"
  printf 'macos_ci_keychain: the signing keychain and key are gone\n'
}

case "${1:-}" in
  import) import ;;
  cleanup) cleanup ;;
  *) die "usage: macos_ci_keychain.sh import|cleanup" ;;
esac
