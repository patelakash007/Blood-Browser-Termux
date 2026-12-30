# AGENTS.md

Guide for contributors and AI coding agents working in **`Blood-Browser-Termux`**.

## Purpose

- Build, package, and install **unmodified** [`context-dot-dev/blood-browser`](https://github.com/context-dot-dev/blood-browser) natively in **Termux on Android (`arm64-v8a` / API 28+)** with zero `PRoot`, zero `glibc-runner`, and zero fork of upstream source.
- Compiled binaries are published only to **GitHub Releases**, never committed to Git.

## Repository Layout

| Path | Role |
|---|---|
| `android-api28-compat.c` | Bionic API 28 + Termux shim: 12 wrapped POSIX path calls (`/etc/resolv.conf`, `/etc/hosts` with `/system/etc/hosts` fallback, `/etc/fonts`, `/usr/share/fonts` → `/system/fonts`, `/usr/share/zoneinfo`, `/tmp`), `O_PATH` fallback, strict `faccessat`, and 4 API 28 stubs |
| `.github/workflows/build-android.yml` | Every-6-hours (`30 */6 * * *` UTC) + manual `ubuntu-24.04-arm` workflow (16 GiB RAM + swap, `BLOOD_JOBS=1`, verified NDK `r27c` sysroot & Blood tarball, strict `--frozen` fetch with optional `allow_unlocked_fetch` dispatch override, `packaging/version.mjs` stamping) |
| `.github/workflows/check.yml` | Fast push/PR validation workflow (`clang -Werror...`, `sh -n`, `shellcheck -s sh`, `--wrap` parity, YAML lint) |
| `install.sh` | POSIX `sh` Termux installer: strict tag validation, `--update`/`--version` conflict guard, redirect fallback for GitHub rate limits, SHA-256 verification, `.bak` backup |
| `README.md` | User-facing guide and real Termux vs Chromium benchmarks |
| `LICENSE` | MIT License for this repo's scripts and shim |

## Rules & Invariants

1. **Never fork or patch `context-dot-dev/blood-browser`.** Put Android/Termux fixes in `android-api28-compat.c`.
2. **Never commit binaries or build outputs.**
3. **Keep `android-api28-compat.c` warning-free** under `-O2 -Wall -Wextra -Werror -Wpedantic -Wconversion -Wshadow -fPIC -c`.
4. **Keep `shim/clang` `-Wl,--wrap=...` flags in sync** with every `__wrap_*` function in `android-api28-compat.c` (currently 12: `open`, `openat`, `lstat`, `fstatat`, `mkdir`, `mkdirat`, `unlink`, `unlinkat`, `rmdir`, `renameat`, `readlink`, `faccessat`).
5. **Keep `install.sh` POSIX `sh`, fail-closed on SHA-256, and warning-free** (`sh -n`, `shellcheck -s sh`).
6. **Keep `ubuntu-24.04-arm` + swap + `BLOOD_JOBS=1`** in `.github/workflows/build-android.yml` (compiling peaks at ~17 GiB RAM and takes ~16–27 minutes).
7. **Always verify every built binary** is a stripped `ARM aarch64` ELF with `/system/bin/linker64` and no `libc.so.6` / `ld-linux` dependency.

## Local Verification Commands

```sh
clang -O2 -Wall -Wextra -Werror -Wpedantic -Wconversion -Wshadow -fPIC -c android-api28-compat.c -o "${TMPDIR:-.}/compat-test.o" && rm -f "${TMPDIR:-.}/compat-test.o"
sh -n install.sh
shellcheck -s sh install.sh
```

For full runtime verification on Termux (zero env vars):

```sh
env -u FONTCONFIG_FILE blood-browser version
env -u FONTCONFIG_FILE blood-browser doctor
env -u FONTCONFIG_FILE blood-browser markdown https://example.com
```

## Common User Tasks

- **Update Blood Browser on Termux:**
  `sh ~/Blood-Browser-Termux/install.sh --update`
- **Check if upstream has a newer release:**
  Compare `gh api repos/context-dot-dev/blood-browser/releases/latest --jq '.tag_name'` with `gh release list --repo patelakash007/Blood-Browser-Termux --limit 1`.
- **Trigger a rebuild for the latest upstream tag:**
  `gh workflow run build-android.yml --repo patelakash007/Blood-Browser-Termux -f version=latest -f publish_release=true`
- **Sync this repo locally:**
  `git -C ~/Blood-Browser-Termux pull`

## Known Gotchas

- `blood-browser run` requires `FILE.js` **before** options (`--allow-origin`, `--allow-private-networks`).
- Upstream pushes releases very frequently (sometimes several per day); the 6-hour cron (`30 */6 * * *` UTC) balances freshness against ~16–27 minute ARM64 build times (skipping in ~13s when already published).
- `Intl.DateTimeFormat().resolvedOptions().timeZone` returns `"UTC"` until `pkg install tzdata` is installed on Termux.
- `packaging/version.mjs stamp "$VER"` must run before compilation so `blood-browser version` matches the GitHub Release tag.
