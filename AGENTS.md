# AGENTS.md

Guidelines for contributors and coding agents working in **`Blood-Browser-Termux`**.

## What This Repo Is

- A minimal build, packaging, and installer repository for running **unmodified** [`context-dot-dev/blood-browser`](https://github.com/context-dot-dev/blood-browser) directly in **Termux on Android (`arm64-v8a` / API 28+)** without `PRoot`, `glibc-runner`, or a fork of Blood Browser.
- Compiled binaries are **never** committed to Git; they are built on GitHub Actions and published to **GitHub Releases**.

## Repository Layout

| Path | Purpose |
|---|---|
| `android-api28-compat.c` | Single-file Bionic API 28 + Termux shim (12 wrapped path calls for `/tmp`, `/etc/resolv.conf`, `/etc/hosts`, `/etc/fonts`, `/usr/share/fonts`, `/usr/share/zoneinfo`, plus `/data` `O_PATH`, strict `faccessat`, 4 API 28 symbols) |
| `.github/workflows/build-android.yml` | Daily + manual `ubuntu-24.04-arm` workflow (16 GiB RAM + swap, `BLOOD_JOBS=1`, NDK `r27c` sysroot) |
| `install.sh` | POSIX Termux installer with strict tag validation and SHA-256 verification |
| `README.md` | User-facing documentation |
| `LICENSE` | MIT License for this repo's scripts and shim |

## Rules & Invariants

1. **Do not fork or patch `context-dot-dev/blood-browser` source.** Put Android/Termux compatibility fixes in `android-api28-compat.c`.
2. **Never commit binaries or build artifacts.**
3. **Keep `android-api28-compat.c` warning-free** (`clang -O2 -Wall -Wextra -Werror -Wpedantic -Wconversion -Wshadow -fPIC -c`).
4. **Keep `install.sh` POSIX `sh`, fail-closed on SHA-256, and safe** (`sh -n`, `shellcheck -s sh`).
5. **Use `ubuntu-24.04-arm` + swap + `BLOOD_JOBS=1`** in `.github/workflows/build-android.yml` because compiling `blood-browser` peaks at ~17 GiB RAM.
6. **Verify every release binary** is an `ARM aarch64` ELF using `/system/bin/linker64` with no `libc.so.6` / `ld-linux` dependency.

## Common User Tasks

- **Install or update Blood Browser on Termux:**
  `sh ~/Blood-Browser-Termux/install.sh --update`
- **Check for a newer upstream release and trigger a build:**
  Compare `gh api repos/context-dot-dev/blood-browser/releases/latest --jq '.tag_name'` with `gh release list --repo patelakash007/Blood-Browser-Termux --limit 1`. If newer, run:
  `gh workflow run build-android.yml --repo patelakash007/Blood-Browser-Termux -f version=latest -f publish_release=true`
- **Sync this recipe repo only:**
  `git -C ~/Blood-Browser-Termux pull`
