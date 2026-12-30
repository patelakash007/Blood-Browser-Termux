#!/usr/bin/env sh
# Termux installer for Blood Browser (patelakash007/Blood-Browser-Termux).
# Downloads unmodified context-dot-dev/blood-browser cross-compiled for
# android-arm64, verifies SHA-256, and installs ~/.local/bin/blood-browser.
set -eu

REPO="${BLOOD_BROWSER_TERMUX_REPO:-patelakash007/Blood-Browser-Termux}"
BIN_DIR="${BLOOD_BROWSER_BIN_DIR:-$HOME/.local/bin}"
VERSION="latest"
HAS_UPDATE=0
HAS_VERSION=0

say() { printf '%s\n' "$*"; }
err() { printf 'blood-browser-termux: %s\n' "$*" >&2; }
die() { err "$*"; exit 1; }

usage() {
  cat <<'EOF'
Usage: install.sh [options]
  --version TAG   Install exact release tag (e.g. v0.1.12; default: latest)
  --update        Install the latest release
  -h, --help      Show this help

Environment variables:
  BLOOD_BROWSER_BIN_DIR       Install directory (default: ~/.local/bin)
  BLOOD_BROWSER_TERMUX_REPO   GitHub repo owner/name (default: patelakash007/Blood-Browser-Termux)

Existing binaries at $BLOOD_BROWSER_BIN_DIR/blood-browser are backed up to .bak before overwrite.
EOF
}

is_valid_tag() {
  tag="$1"
  case "$tag" in
    ""|*..*|*[!A-Za-z0-9._-]*) return 1 ;;
  esac
  printf '%s\n' "$tag" | grep -Eq '^v[0-9]+\.[0-9]+\.[0-9]+([.-][0-9A-Za-z._-]+)?$'
}

is_valid_repo() {
  repo="$1"
  case "$repo" in
    ""|*..*|*[!A-Za-z0-9._/-]*) return 1 ;;
  esac
  printf '%s\n' "$repo" | grep -Eq '^[A-Za-z0-9._-]+/[A-Za-z0-9._-]+$'
}

while [ "$#" -gt 0 ]; do
  case "$1" in
    --version)
      [ "$#" -ge 2 ] || die "--version needs a tag (e.g. v0.1.12)"
      VERSION="$2"
      HAS_VERSION=1
      shift 2
      ;;
    --version=*)
      VERSION="${1#--version=}"
      HAS_VERSION=1
      shift
      ;;
    --update)
      HAS_UPDATE=1
      shift
      ;;
    -h|--help)
      usage
      exit 0
      ;;
    *)
      die "Unknown option: $1 (try --help)"
      ;;
  esac
done

if [ "$HAS_UPDATE" -eq 1 ] && [ "$HAS_VERSION" -eq 1 ]; then
  die "Cannot combine --update with --version."
fi

is_valid_repo "$REPO" || die "Invalid repository: $REPO"

case "$(uname -m)" in
  aarch64|arm64) ;;
  *) die "This installer is for arm64/aarch64 Android devices (detected: $(uname -m))." ;;
esac

for cmd in curl sha256sum mktemp; do
  command -v "$cmd" >/dev/null 2>&1 || die "Missing required tool: $cmd"
done

if [ "$VERSION" = "latest" ]; then
  TAG=""
  if command -v gh >/dev/null 2>&1 && gh auth status >/dev/null 2>&1; then
    TAG="$(gh api "repos/${REPO}/releases/latest" --jq '.tag_name' 2>/dev/null || true)"
  fi
  if [ -z "$TAG" ]; then
    TAG="$(curl -fsSL --connect-timeout 20 --max-time 30 "https://api.github.com/repos/${REPO}/releases/latest" 2>/dev/null | sed -n 's/.*"tag_name":[[:space:]]*"\([^"]*\)".*/\1/p' | head -n 1 || true)"
  fi
  if [ -z "$TAG" ]; then
    LOC="$(curl -fsSI --connect-timeout 20 --max-time 30 "https://github.com/${REPO}/releases/latest" 2>/dev/null | awk 'tolower($1)=="location:"{print $2}' | tr -d '\r' | tail -n 1 || true)"
    TAG="${LOC##*/}"
  fi
  [ -n "$TAG" ] || die "Could not determine latest release tag from ${REPO}."
else
  case "$VERSION" in
    v*) TAG="$VERSION" ;;
    *) TAG="v$VERSION" ;;
  esac
fi

is_valid_tag "$TAG" || die "Invalid release tag: $TAG"

BASE_URL="https://github.com/${REPO}/releases/download/${TAG}"
WORK_BASE="${TMPDIR:-$HOME/.cache}"
mkdir -p "$WORK_BASE"
TMP="$(mktemp -d "$WORK_BASE/blood-browser-termux.XXXXXX")"
STAGE_NEW=""
BAK_NEW=""
cleanup() {
  rm -rf "$TMP" || true
  if [ -n "$STAGE_NEW" ]; then rm -f "$STAGE_NEW" || true; fi
  if [ -n "$BAK_NEW" ]; then rm -f "$BAK_NEW" || true; fi
}
trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM

say "Installing Blood Browser ${TAG} for Termux (android-arm64)..."

download() {
  name="$1"
  say "  Downloading ${name}..."
  curl -fsSL --retry 3 --connect-timeout 20 -o "$TMP/$name" "${BASE_URL}/${name}" \
    || die "Failed to download ${name} from ${BASE_URL}/${name}"
}

download "SHA256SUMS.txt"
download "blood-browser-android-arm64"

expected="$(awk '{ sub(/\r$/, ""); if ($2 == "blood-browser-android-arm64" || $2 == "*blood-browser-android-arm64") { print $1; exit } }' "$TMP/SHA256SUMS.txt")"
[ -n "$expected" ] || die "Missing checksum for blood-browser-android-arm64 in SHA256SUMS.txt"
actual="$(sha256sum "$TMP/blood-browser-android-arm64" | awk '{ print $1 }')"
[ "$expected" = "$actual" ] || die "SHA-256 mismatch! Expected ${expected}, got ${actual}"

mkdir -p "$BIN_DIR"
STAGE_NEW="$(mktemp "$BIN_DIR/.blood-browser.new.XXXXXX")"
cp -f "$TMP/blood-browser-android-arm64" "$STAGE_NEW"
chmod 755 "$STAGE_NEW"

if ! VER_OUT="$("$STAGE_NEW" version 2>&1)"; then
  die "Downloaded binary failed to run: ${VER_OUT}"
fi

if [ -f "$BIN_DIR/blood-browser" ]; then
  BAK_NEW="$(mktemp "$BIN_DIR/.blood-browser.bak.XXXXXX")"
  cp -f "$BIN_DIR/blood-browser" "$BAK_NEW"
  chmod 755 "$BAK_NEW"
  mv -f "$BAK_NEW" "$BIN_DIR/blood-browser.bak"
  BAK_NEW=""
fi
mv -f "$STAGE_NEW" "$BIN_DIR/blood-browser"
STAGE_NEW=""

say ""
say "Done! Installed:"
say "$VER_OUT"

case ":${PATH}:" in
  *":${BIN_DIR}:"*) ;;
  *)
    say ""
    say "Note: ${BIN_DIR} is not on your PATH yet. Add this to ~/.bashrc or ~/.zshrc:"
    say "  export PATH=\"${BIN_DIR}:\$PATH\""
    ;;
esac
