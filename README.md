# Blood-Browser-Termux

Run [`context-dot-dev/blood-browser`](https://github.com/context-dot-dev/blood-browser) directly in **Termux on Android (`arm64-v8a`)** — no `PRoot`, no `glibc-runner`, and no fork of Blood Browser.

Every release is cross-compiled on GitHub Actions (`ubuntu-24.04-arm`, 16 GiB RAM + swap) from unmodified upstream source using the Android NDK r27c sysroot (API 28) plus a small compatibility shim ([`android-api28-compat.c`](android-api28-compat.c)).

---

## Requirements

- Android 9+ (`API 28+`), 64-bit ARM (`arm64-v8a` / `aarch64`)
- [Termux](https://termux.dev)
- No compiler needed to run — just `curl` and `sha256sum`

---

## Install

```sh
curl -fsSL https://raw.githubusercontent.com/patelakash007/Blood-Browser-Termux/main/install.sh | sh
```

This downloads `blood-browser-android-arm64` (~24 MB), verifies it against `SHA256SUMS.txt`, and installs it to `~/.local/bin/blood-browser`.

If Termux says `blood-browser: command not found`, add `~/.local/bin` to your `PATH`:

```sh
echo 'export PATH="$HOME/.local/bin:$PATH"' >> ~/.bashrc
```

### Update or Pin a Version

```sh
# Update to the latest release (keeps previous binary at ~/.local/bin/blood-browser.bak)
curl -fsSL https://raw.githubusercontent.com/patelakash007/Blood-Browser-Termux/main/install.sh | sh -s -- --update

# Pin a specific tag
curl -fsSL https://raw.githubusercontent.com/patelakash007/Blood-Browser-Termux/main/install.sh | sh -s -- --version v0.1.8
```

---

## Quick Start

```sh
blood-browser version
blood-browser doctor
blood-browser screenshot --viewport 1280x720 -o page.png http://127.0.0.1:8080/
blood-browser screenshot --viewport 412x915 -o mobile.png http://127.0.0.1:8080/
blood-browser markdown http://127.0.0.1:8080/article.html
blood-browser links http://127.0.0.1:8080/
blood-browser eval --script "1 + 2" "data:text/html,<h1>hi</h1>"
blood-browser mcp
```

---

## Real Phone Benchmarks (Android `arm64-v8a` Termux)

Measured against local HTTP pages and Chromium 159 on the same phone:

| Task | `blood-browser` (`24 MiB`) | `Chromium 159` (`~668 MB`) |
|---|---:|---:|
| Desktop screenshot (`1280×720`) | **`54.3 ms` · `24.7 MiB`** | `2,509.1 ms` · `195.3 MiB` |
| Mobile screenshot (`412×915`) | **`61.5 ms` · `22.6 MiB`** | `2,404.8 ms` · `174.3 MiB` |
| 20 KB article → Markdown | **`26.1 ms` · `19.3 MiB`** | — |
| JS DOM (200 elements) | **`52.1 ms` · `21.8 MiB`** | `2,994.0 ms` · `169.5 MiB` |
| 20-page local crawl (`-j 4`) | **`179.5 ms` · `19.7 MiB`** | — |
| MCP server (`24` tools) | **`18.4 ms` startup** | — |

---

## Current Android Notes

- **DNS, fonts, and timezones:** [`android-api28-compat.c`](android-api28-compat.c) remaps Linux paths natively with zero env vars needed:
  - `/etc/resolv.conf` → `$PREFIX/etc/resolv.conf` (live HTTPS & DNS)
  - `/etc/hosts` → `$PREFIX/etc/hosts` (fallback `/system/etc/hosts`)
  - `/etc/fonts` → `$PREFIX/etc/fonts` (Termux `fonts.conf` already includes `/system/fonts` for Hindi, Japanese, Arabic RTL, `₹`, and color emoji)
  - `/usr/share/fonts` → `/system/fonts` (fallback if `fontconfig` is not installed)
  - `/usr/share/zoneinfo` → `$PREFIX/share/zoneinfo` (optional: run `pkg install tzdata` if you need named IANA timezones in JavaScript)
  - `/tmp` → `$TMPDIR`
- **TLS root certificates:** `blood-browser` bundles `119` trusted roots directly inside the binary.
- **Version string:** The build workflow stamps the release tag via `packaging/version.mjs` before compiling.

---

## How It Works

Building `blood-browser` from source peaks around ~17 GB of RAM, which is why GitHub Actions (`ubuntu-24.04-arm`, 16 GiB RAM + swap, `BLOOD_JOBS=1`) handles the compile. The finished binary itself only uses ~8–25 MiB of RAM on your phone.

[`.github/workflows/build-android.yml`](.github/workflows/build-android.yml) downloads the official Android NDK `r27c` sysroot + compiler-rt builtins, pairs them with Ubuntu's native ARM64 `clang`/`lld`, and links [`android-api28-compat.c`](android-api28-compat.c) (wrapping 12 POSIX path calls to remap `/tmp`, `/etc/resolv.conf`, `/etc/hosts`, `/etc/fonts`, `/usr/share/fonts`, and `/usr/share/zoneinfo`, adding the `/data` `O_PATH` fallback, strict `faccessat`, and 4 missing API 28 C symbols).

---

## Builds & Maintenance

- **Daily schedule:** checks every day at `07:00 UTC` and builds automatically when a new `context-dot-dev/blood-browser` release appears (skips in seconds if already built).
- **Manual run:** open **Actions → Build Blood Browser for Termux → Run workflow** and enter `latest` or any tag (e.g. `v0.1.8`).
- **Installer overrides:** `install.sh` honors `BLOOD_BROWSER_BIN_DIR` and `BLOOD_BROWSER_TERMUX_REPO`.

---

## License & Credits

- Scripts and `android-api28-compat.c` in this repo are licensed under the [MIT License](LICENSE).
- `blood-browser` is built unmodified from [`context-dot-dev/blood-browser`](https://github.com/context-dot-dev/blood-browser) (MIT).
