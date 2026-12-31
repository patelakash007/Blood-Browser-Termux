# Blood-Browser-Termux

Run [`context-dot-dev/blood-browser`](https://github.com/context-dot-dev/blood-browser) directly in **Termux on Android (`arm64-v8a`)** — no `PRoot`, no `glibc-runner`, and no fork of Blood Browser.

Each release is cross-compiled from unmodified upstream source on GitHub Actions using the Android NDK `r27c` sysroot (API 28) plus a small compatibility shim ([`android-api28-compat.c`](android-api28-compat.c)).

---

## Requirements

- Android 9+ (`API 28+`), 64-bit ARM (`arm64-v8a` / `aarch64`)
- [Termux](https://termux.dev)
- `curl` and `sha256sum` to install (no compiler needed)

---

## Install

```sh
curl -fsSL https://raw.githubusercontent.com/patelakash007/Blood-Browser-Termux/main/install.sh | sh
```

This downloads the latest `blood-browser-android-arm64` (~24 MiB), checks its SHA-256 hash against `SHA256SUMS.txt`, and installs it to `~/.local/bin/blood-browser`.

If Termux prints `blood-browser: command not found`, add `~/.local/bin` to your `PATH`:

```sh
echo 'export PATH="$HOME/.local/bin:$PATH"' >> ~/.bashrc
source ~/.bashrc
```

### Update, Pin, or Remove

```sh
# Update to the latest release (keeps your previous copy as ~/.local/bin/blood-browser.bak)
curl -fsSL https://raw.githubusercontent.com/patelakash007/Blood-Browser-Termux/main/install.sh | sh -s -- --update

# Install a specific release tag (cannot be combined with --update)
curl -fsSL https://raw.githubusercontent.com/patelakash007/Blood-Browser-Termux/main/install.sh | sh -s -- --version v0.1.12

# Remove from your phone
rm -f ~/.local/bin/blood-browser ~/.local/bin/blood-browser.bak
```

---

## Quick Start

```sh
# Check version, fonts, TLS roots, and memory
blood-browser version
blood-browser doctor

# Screenshots (live HTTPS, local pages, mobile, full-page, or one element)
blood-browser screenshot --viewport 1280x720 -o page.png https://example.com
blood-browser screenshot --viewport 412x915 -o mobile.png https://example.com
blood-browser screenshot --full-page -o full.png https://example.com
blood-browser screenshot --selector "#main" -o crop.png http://127.0.0.1:8080/

# PDF, Markdown, links, tables, and structured JSON extraction
blood-browser pdf --paper A4 --print-background -o page.pdf https://example.com
blood-browser markdown https://news.ycombinator.com
blood-browser links https://example.com
blood-browser tables --format csv http://127.0.0.1:8080/
blood-browser extract --spec '{"items":{"all":true,"selector":".item","fields":{"title":".title","price":".price"}}}' http://127.0.0.1:8080/

# JavaScript, interactive automation, and MCP server (for AI agents)
blood-browser eval --script "1 + 2" "data:text/html,<h1>hi</h1>"
blood-browser run script.js --allow-origin http://127.0.0.1:8080 --allow-private-networks
blood-browser mcp
```

> **Tip:** With `blood-browser run`, place `script.js` **before** options like `--allow-origin` and `--allow-private-networks`.

---

## Real Termux Benchmarks vs Chromium

Measured on a real Android phone in Termux (`arm64-v8a`, 7 cores, 5.3 GiB RAM) with **zero extra environment variables**, comparing native **`blood-browser 0.1.8`** against Termux's **`Chromium 159.0.8154.112`**. *(Current release `v0.1.12` keeps the same native build setup and ships ~24 MiB.)*

### Methodology

- Timed with a small C wrapper using `CLOCK_MONOTONIC` (wall time) and `wait4` (`user + sys` CPU time and peak RSS).
- Medians of **3 runs** for fast `blood-browser` tasks; **1–2 runs** for slower Chromium and live-internet tasks.
- Local pages ran over `http://127.0.0.1`; live sites used real Android HTTPS.
- **RAM caveat:** `wait4` reports the single largest process only, so **Chromium's true multi-process memory usage is higher** than the peak RSS listed below.

### Disk Size

| Browser | Size on Termux | Difference |
|---|---:|---:|
| **`blood-browser`** | **`24.0 MiB`** (`25.2 MB`) | — |
| **`Chromium 159`** | **`653.2 MiB`** (`668,892 KiB` package) | **27.2× larger** |

### Head-to-Head

| Test | `blood-browser` | `Chromium 159` | Comparison |
|---|---:|---:|---:|
| **Startup** (`version` / `--version`) | **`13.6 ms`** · `12.2 ms` CPU · **`5.5 MiB`** | `150.1 ms` · `139.0 ms` CPU · `55.6 MiB` | **11.0× faster · 10.1× less RAM** |
| **Art gallery (`1280×720` PNG)**<br>CSS Grid, gradients, shadows, inline SVG, `-4°` transform, Hindi, Japanese, Arabic RTL, `₹`, math, emoji | **`213.0 ms`** · `209.7 ms` CPU · **`63.6 MiB`** (`569 KB`) | `2,756.6 ms` · `3,138.7 ms` CPU · `199.6 MiB` (`422 KB`) | **12.9× faster · 15.0× less CPU** |
| **2× Retina (`2560×1440` PNG)** | **`353.3 ms`** · `340.2 ms` CPU · **`76.4 MiB`** (`1.67 MB`) | `2,604.6 ms` · `3,192.0 ms` CPU · `228.2 MiB` (`1.19 MB`) | **7.4× faster · 3.0× less RAM** |
| **Dashboard desktop (`1280×720`)** | **`69.4 ms`** · `57.3 ms` CPU · **`27.2 MiB`** (`54 KB`) | `1,535.9 ms` · `2,470.2 ms` CPU · `195.6 MiB` (`45 KB`) | **22.1× faster · 7.2× less RAM** |
| **Dashboard mobile (`412×915`)** | **`59.0 ms`** · `50.4 ms` CPU · **`25.6 MiB`** (`59 KB`) | `1,628.2 ms` · `2,640.8 ms` CPU · `189.6 MiB` (`49 KB`) | **27.6× faster · 7.4× less RAM** |
| **Multilingual page (`900×600`)** | **`136.0 ms`** · `132.8 ms` CPU · **`60.5 MiB`** (`59 KB`) | `1,937.1 ms` · `2,964.5 ms` CPU · `193.0 MiB` (`49 KB`) | **14.2× faster · 3.2× less RAM** |
| **Canvas 2D spiral** (120 HSL arcs) | **`71.6 ms`** · `65.9 ms` CPU · **`28.0 MiB`** (`33 KB`) | `1,622.9 ms` · `2,751.7 ms` CPU · `188.7 MiB` (`30 KB`) | **22.7× faster · 41.8× less CPU** |
| **Tall A4 PDF** (6 pages) | **`59.5 ms`** · `54.4 ms` CPU · **`24.9 MiB`** (`44.9 KB`, PDF 1.7) | `1,837.9 ms` · `2,719.5 ms` CPU · `190.5 MiB` (`67.3 KB`, PDF 1.4) | **30.9× faster · 33% smaller PDF** |
| **JS stress test (end-to-end)**<br>200k sieve + 5k JSON + 300 DOM nodes | **`149.3 ms`** · `137.9 ms` CPU · **`27.4 MiB`** | `1,812.7 ms` · `2,836.6 ms` CPU · `190.0 MiB` | **12.1× faster total** *(exact match)* |
| **↳ Inside JS engine only** | `90 ms` | **`10 ms`** (V8 JIT) | **Chromium 9× faster inside JS** |
| **Live HTTPS `example.com` (`1024×600`)** | **`703.5 ms`** · `249.5 ms` CPU · **`61.4 MiB`** (`80 KB`) | `2,987.6 ms` · `3,163.6 ms` CPU · `189.4 MiB` (`60 KB`) | **4.2× faster · 12.7× less CPU** |
| **Live HTTPS `blood-lang.org` (`1280×720`)** | `18.9 s` settled / `12.2 s` (`--animations freeze --wait-until load`) · **`147.2 MiB`** | **`8.1 s`** · `5.8 s` CPU · `185.5 MiB` | **Chromium faster**, BB lower RSS |

### Extra `blood-browser` Tools (Same Phone)

| Task | Time | Peak RSS | Output |
|---|---:|---:|---:|
| Full-page scroll (`1024×5332` PNG) | **`114.7 ms`** | `45.5 MiB` | `530.7 KB` |
| Selector crop (`#hero-svg`, `447×276` PNG) | **`114.4 ms`** | `59.3 MiB` | `68.0 KB` |
| JPEG `q80` (`1280×720`) | `230.2 ms` | `63.0 MiB` | `130.8 KB` *(4.3× smaller than PNG)* |
| 20 KB article → Markdown | **`44.0 ms`** | `19.0 MiB` | `20.4 KB` |
| Links JSON | **`51.2 ms`** | `19.7 MiB` | `163 B` |
| Tables → JSON / CSV | **`47.2 ms` / `44.2 ms`** | `20.1 MiB` | Structured rows |
| CSS `extract --spec` | **`29.9 ms`** | `20.3 MiB` | Exact JSON with `₹0` |
| 20-URL `markdown` (`-j 1` / `-j 4` / `-j 8`) | `241.2` / **`164.2`** / `178.4 ms` | `19.5–19.8 MiB` | `417 KB` total (`-j 4` fastest) |
| Live `news.ycombinator.com` → Markdown | `2.32 s` | `21.4 MiB` | `12.9 KB` |
| Form automation (`run`: fill + click + read) | `1.03 s` | `58.3 MiB` | Exact DOM result |
| MCP server (`initialize` + `tools/list`) | **`19.7 ms`** | — | `24` tools |

### Visual Quality & Trade-Offs

- **Visual parity:** gradients, CSS Grid, shadows, rotated transforms, inline SVG, Canvas 2D (pixel-identical 120-dot spiral), web fonts on `blood-lang.org`, Hindi (`हिंदी`), Japanese (`日本語`), Arabic RTL (`العربية`), `₹`, math symbols, and color emoji (`🌍🚀🔥✅`) all match Chromium closely.
- **Where Chromium still wins:** heavy raw JS compute inside V8 (`10 ms` vs `90 ms`), live pages with heavy ongoing animations (`blood-lang.org`: `8.1 s` vs `12.2–18.9 s`), and ~15–28% smaller PNG files on smooth gradients.

---

## How It Works

Building `blood-browser` from source peaks around ~17 GiB of RAM, so GitHub Actions (`ubuntu-24.04-arm`, 16 GiB RAM + swap, `BLOOD_JOBS=1`) handles compiling (~16–27 minutes). The finished binary runs directly on your phone using only Android's native linker (`/system/bin/linker64`) and standard system libraries (`libc.so`, `libm.so`, `libdl.so`).

### Automatic Android Path Remapping ([`android-api28-compat.c`](android-api28-compat.c))

Android puts config files, fonts, and temp storage in different places than desktop Linux. The shim wraps 12 POSIX path calls (`open`, `openat`, `lstat`, `fstatat`, `mkdir`, `mkdirat`, `unlink`, `unlinkat`, `rmdir`, `renameat`, `readlink`, `faccessat`) and redirects them automatically:

| Linux path | Termux / Android path | Purpose |
|---|---|---|
| `/etc/resolv.conf` | `$PREFIX/etc/resolv.conf` | Live DNS & HTTPS |
| `/etc/hosts` | `$PREFIX/etc/hosts` *(fallback: `/system/etc/hosts`)* | Local hostnames |
| `/etc/fonts` | `$PREFIX/etc/fonts` | Loads Termux `fonts.conf` (`295` system fonts) |
| `/usr/share/fonts` | `/system/fonts` | Works even without `fontconfig` (`273` system fonts) |
| `/usr/share/zoneinfo` | `$PREFIX/share/zoneinfo` | Named JS IANA timezones *(install `pkg install tzdata`)* |
| `/tmp` | `$TMPDIR` | Termux temp files |

It caches `PREFIX`/`TMPDIR` once at startup (keeping wrapped syscalls async-signal-safe), includes a read-only `O_PATH` directory-open fallback, restricts `faccessat` retries to unsupported-flag errors (`EINVAL` / `EOPNOTSUPP` / `ENOSYS`), preserves `errno` on fallbacks, resolves `copy_file_range`, `memfd_create`, and `getloadavg` via `dlsym(RTLD_NEXT, ...)` (returning `ENOSYS` safely on older Android versions instead of triggering seccomp `SIGSYS`), and stubs `dlinfo`.

- **TLS certificates:** `119` trusted roots are already built inside `blood-browser`.
- **JS timezones:** `Intl.DateTimeFormat().resolvedOptions().timeZone` returns `"UTC"` unless `pkg install tzdata` is installed.

---

## Automatic Updates & Maintenance

- **Upstream pace:** `context-dot-dev/blood-browser` ships rapidly (often multiple releases per day).
- **6-hour build check:** [`.github/workflows/build-android.yml`](.github/workflows/build-android.yml) checks every 6 hours (`00:30, 06:30, 12:30, 18:30 UTC`) and builds automatically if a newer upstream release exists (skips in seconds if already published).
- **Manual build:** open **Actions → Build Blood Browser for Termux → Run workflow** and enter `latest` or any release tag (e.g. `v0.1.12`).
- **Interrupted uploads:** releases stay draft until the binary and checksum upload successfully. Scheduled checks rebuild draft or incomplete releases. `python3 scripts/test-release.py` checks recovery offline (requires PyYAML and jq).
- **Installer env vars:** `install.sh` supports `BLOOD_BROWSER_BIN_DIR` and `BLOOD_BROWSER_TERMUX_REPO`.

---

## License & Credits

- Scripts and [`android-api28-compat.c`](android-api28-compat.c) in this repo are licensed under the [MIT License](LICENSE).
- `blood-browser` is built unmodified from [`context-dot-dev/blood-browser`](https://github.com/context-dot-dev/blood-browser) (MIT).
