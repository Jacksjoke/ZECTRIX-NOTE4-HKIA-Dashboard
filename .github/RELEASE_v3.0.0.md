# HKIA Flight Info V3.0.0

> **Target hardware:** ZECTRIX NOTE4C Dev Kit (4-color SSD2683) **and** ZECTRIX NOTE4 Dev Kit (Monochrome 1bpp SSD2683) · PCB v1.0 · ESP32-S3 N16R8  
> **SDK:** ESP-IDF v5.5.3 · **Updated:** 2026-12-29

> **Important:** **NOTE4C (4-color)** and **NOTE4 (Monochrome)** use different display waveforms and firmware images — **do not mix them**. Flash `NOTE4C-HKG-v3.0.0.bin` only to NOTE4C and `NOTE4-HKG-v3.0.0.bin` only to NOTE4.

## Highlights

- **NEW · ZECTRIX NOTE4 Monochrome Dual-Target Support (`NOTE4-HKG-v3.0.0.bin`):**
  - Preserves the exact `400 × 300` graphic layout with a dedicated SSD2683 1bpp OTP driver (`20 MHz` SPI writes, temperature-compensated ~1.5 s full refresh, and ~0.5 s 8-pixel-aligned windowed partial refresh with anti-ghosting full refresh every 10 partials).
  - **30-second automatic subpage cycling** on `PAX DEP`, `PAX ARR`, and `AIRLINES` in `AUTO` mode using fast partial refresh (plus a 90 s pre-switch poll guard so 30 s wakeups never waste a second HTTPS fetch right before switching main pages).
  - Holds unused NOTE4 rails (`POWER_LED` GPIO3, `NFC_POWER` GPIO21, `AUDIO_POWER` GPIO42, `AUDIO_PA` GPIO46) OFF across light sleep and adapts Weather gauges (clean black temperature fill, solid humidity blocks, hatched wind gust bar) for crisp 1bpp legibility.
- **First-Time Install Welcome Index Poster:** Minimalist double-framed poster displayed once on fresh installation before Wi-Fi is configured, featuring the `[HKG]` aviation wings crest and a custom Chek Lap Kok / Lantau skyline silhouette. Waits in ultra-low-power Wi-Fi-OFF light sleep until any button starts setup.
- **Automatic Live Page Cycling (`AUTO`):** Rotates `PAX DEP → PAX ARR → AIRLINES → WEATHER → PAX DEP` every `5 min` by default (configurable `3 / 5 / 10 / 15 min`), auto-pauses on manual button presses for `10 min` (configurable `5 / 10 / 15 min`), and shows solid/hollow `AUTO` masthead badges.
- **On-Device Interactive Settings Menu (`Hold OK ≥ 10 s`):** Opens live at the 10-second mark (with release disarmed) from any page without needing a RESET pinhole — toggle Auto-Switch ON/OFF, adjust cycle & auto-resume intervals, trigger `Sync HKIA & HKO Data Now`, launch the **Wi-Fi QR Setup AP** directly (cancellable back when Wi-Fi is saved), and inspect live `Connected: <SSID> (<IP>)` / Standby status. All settings persist in NVS.
- **Upgraded 3RS Airfield Gate Map (Map 1):** Adds HKIA's **Third / North Runway (`07L/25R`)**, **T2 Concourse** with **`Upcoming`** badge and underground APM tunnel, plus Terminal 1 East Hall **Level 4 Remote Bus Gates (`511–515` & `520–524`)**.
- **Unified `OK` Controls & Bidirectional Subpage Paging:** Renamed all on-screen `Front` labels to **`OK`**; added **Hold `UP`/`DOWN` `1–5 s`** for previous/next subpage on `PAX DEP`, `PAX ARR`, and `AIRLINES`, and scoped **Hold `OK` `1–5 s`** to HKO Weather live refresh (with safe dead zones for cancelled holds).
- **Network, Gzip & Clock Reliability Fixes:** Fixed intermittent `INVALID AIRPORT DATA` (contiguous PSRAM gzip decompression + automatic retry + `WIFI_PS_MIN_MODEM` during active TLS fetch + midnight/leftover-bucket parser tolerance), fixed HKO `304` keep-alive stalls & shortened weather polling to `5 min` (`60 s` retry if CSVs are staggered mid-publish), added continuous HTTP `Date:` clock alignment against light-sleep RC drift, and enabled `CONFIG_USJ_NO_AUTO_LS_ON_CONNECTION=y` for reliable USB serial access when plugged into a computer.

![ZECTRIX NOTE4 Monochrome V3.0.0 Preview](https://raw.githubusercontent.com/Jacksjoke/ZECTRIX-NOTE4C-HKIA-Dashboard/main/previews/note4-mono-preview.png)

![NOTE4C V3.0.0 Welcome Index and Settings UI](https://raw.githubusercontent.com/Jacksjoke/ZECTRIX-NOTE4C-HKIA-Dashboard/main/previews/welcome-settings.png)

![NOTE4C V3.0.0 dashboard pages](https://raw.githubusercontent.com/Jacksjoke/ZECTRIX-NOTE4C-HKIA-Dashboard/main/previews/flight-pages.png)

## Firmware Downloads & Checksums

| Target Board | File | Flash Address | Size | SHA-256 |
| --- | --- | --- | ---: | --- |
| **ZECTRIX NOTE4C (4-Color)** | `NOTE4C-HKG-v3.0.0.bin` (`NOTE4C-HKG.bin`) | `0x0000` (merged full image) | `1,080,976` bytes (`1,055.6 KB`) | `d2c6f9522c3aa0c4788ff036119db7f413e7719839f501272306cb980e97fe30` |
| **ZECTRIX NOTE4 (Monochrome)** | `NOTE4-HKG-v3.0.0.bin` (`NOTE4-HKG.bin`) | `0x0000` (merged full image) | `1,082,656` bytes (`1,057.3 KB`) | `18f9c42b4e370e6d8958f68ee44a5fec1e08e75c85dde4c64880426941213c3e` |

### Quick Flash

- **Web Updater:** Open [ZECTRIX Firmware Updater](https://www.zectrix.com/en/firmware-updater.html) in desktop Chrome or Edge, select the matching file (`NOTE4C-HKG-v3.0.0.bin` for NOTE4C 4-color or `NOTE4-HKG-v3.0.0.bin` for NOTE4 Monochrome), clear *Keep device settings* on first install, confirm address **`0x0000`**, and flash.
- **CLI (`esptool`):**
  ```sh
  # ZECTRIX NOTE4C (4-Color)
  python3 -m esptool --chip esp32s3 --port PORT --baud 460800 write-flash 0x0 NOTE4C-HKG-v3.0.0.bin

  # ZECTRIX NOTE4 (Monochrome)
  python3 -m esptool --chip esp32s3 --port PORT --baud 460800 write-flash 0x0 NOTE4-HKG-v3.0.0.bin
  ```

## Controls Quick Reference

| Action | `PAX DEP` / `PAX ARR` / `AIRLINES` | `MAPS` | `WEATHER` | `Settings` |
| --- | --- | --- | --- | --- |
| **Tap `UP` / `DOWN`** | Previous / Next main page | Previous / Next page | Previous / Next page | Move cursor |
| **Hold `UP` / `DOWN` (`1–5 s`)** | **Previous / Next subpage** (9 rows, wraps) | — | — | Move cursor |
| **Tap `OK`** | Next subpage | Toggle **Map 1 ↔ Map 2** | — | Select / toggle |
| **Hold `OK` (`1–5 s`)** | — | — | **Refresh HKO Weather** | **Save & Back** |
| **Hold `OK` (`≥ 10 s`)** | **Open Settings** *(fires live at 10 s)* | **Open Settings** | **Open Settings** | Save & Back |

## Estimated Battery Life (24 h Discrete-Event Simulation · 2,000+ mAh LiPo)

| Target & Mode | Daily Updates (Full / Partial / HTTP) | Estimated Runtime |
| --- | --- | ---: |
| **NOTE4 Mono · `V3.0.0` Auto-Switch (5 min + 30 s subpages)** | `288 / 1,944 / 216` | **~9.7 – 16.7 days** |
| **NOTE4 Mono · Manual `PAX DEP` / `PAX ARR`** | `33 / 327 / 360` | **~9.7 – 16.9 days** |
| **NOTE4 Mono · Offline `MAPS`** (Wi-Fi OFF) | `1 / 0 / 0` | **~30.8 – 51.4 days** |
| **NOTE4C 4-Color · `V3.0.0` Auto-Switch (5 min default)** | `288 / 0 / 216` | **~8.9 – 15.5 days** |
| **NOTE4C 4-Color · Manual `PAX DEP` / `PAX ARR`** | `187 / 0 / 358` | **~9.3 – 15.4 days** |

## Verification Status

- [x] Dual-target `idf.py build` passes with zero warnings in `main/` (`NOTE4C` & `NOTE4 Monochrome`, `hkg_board 3.0.0`, ESP-IDF `v5.5.3`, 34% app partition free)
- [x] Merged `.bin` sizes and SHA-256 checksums verified for both targets
- [x] Exhaustive host sanitizer tests pass (`-Wall -Wextra -Werror -fsanitize=address,undefined`): JSON/gzip parser, key FSM, NOTE4 1bpp packer/partial transition/alignment (`145,992` cases), and 30 s subpage auto-switch FSM
- [x] All 13 rendered `400 × 300` screens visually inspected pixel-by-pixel in both 4-color and 1bpp monochrome
- [x] Security & privacy audit confirms zero API keys, tokens, credentials, or personal/local paths in repo, previews, and `.bin` files

## 繁體中文摘要

- **新增 ZECTRIX NOTE4 黑白單色版支援（`NOTE4-HKG-v3.0.0.bin`）：** 保留原有 `400 × 300` 排版，實作 SSD2683 OTP `20 MHz` SPI 驅動（溫度補償 ~1.5 秒全刷 + ~0.5 秒局部快刷、每 10 次局刷自動全刷防殘影）、`PAX DEP`／`PAX ARR`／`AIRLINES` 每 **30 秒自動子頁輪播**、90 秒換頁前防重複抓網保護，以及輕度睡眠關閉閒置電源軌（`LED`/`NFC`/`Audio`/`PA`）；**請勿與 NOTE4C 四色版韌體混刷**。
- **首次安裝歡迎封面頁與機身互動設定（`Hold OK ≥ 10 s`）：** 全新安裝顯示赤鱲角天際線封面；長按 **OK 鍵 10 秒** 開啟設定選單調整自動輪播、立即同步及免戳 RESET 啟動 Wi-Fi QR 配網。
- **三跑道（3RS）機場閘口圖與操作升級：** 新增北跑道 `07L/25R`、T2 客運廊（`Upcoming`）及東大堂 L4 巴士閘口 `511–515`／`520–524`；全機按鍵統一標示為 `OK`，支援長按 `UP`/`DOWN` `1–5 秒` 雙向翻閱子頁、長按 `OK` `1–5 秒` 即時重新整理天文台天氣。
- **數據更新穩定性與校時修正：** PSRAM 連續 gzip 解壓與自動重試杜絕偶發 `INVALID AIRPORT DATA`；修正天文台 `304` 連線並縮短至 5 分鐘更新；HTTPS `Date:` 標頭自動校正時鐘漂移，插線時保持 USB 序列埠連線。

**Full Changelog:** https://github.com/Jacksjoke/ZECTRIX-NOTE4C-HKIA-Dashboard/compare/V2.0.0...V3.0.0
