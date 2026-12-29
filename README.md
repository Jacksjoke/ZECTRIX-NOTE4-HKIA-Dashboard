# HKIA Flight Info

**English** · [繁體中文](README.zh-HK.md) · [Changelog](CHANGELOG.md)

**Release V3.0.0 for the ZECTRIX NOTE4C (4-color) and ZECTRIX NOTE4 (Monochrome).** Follow live passenger departures and arrivals at Hong Kong International Airport (HKIA), check airline Terminal 1 / Terminal 2 check-in aisles, browse offline Three-Runway System (3RS) gate and Hong Kong public transport maps, and monitor live Hong Kong Observatory (HKO) weather at Chek Lap Kok (`VHHH`). The firmware reads public HKIA and HKO feeds directly over HTTPS — **no API key or account is required**.

Both boards render the same five live/offline `400 × 300` dashboard pages — **NOTE4C** in four-color e-paper (black, white, yellow, red) and **NOTE4** in fast 1bpp monochrome e-paper (SSD2683 OTP ~1.5 s full refresh + ~0.5 s partial refresh) — plus a minimalist **Welcome Index poster** on fresh install and an **on-device interactive Settings menu** (`Hold OK ≥ 10 s`). After Wi-Fi setup, it starts on **PAX DEP** with **Auto-Switch** cycling enabled by default (`PAX DEP → PAX ARR → AIRLINES → WEATHER` every 5 minutes, automatically pausing for 10 minutes after any manual button press; on **NOTE4 Monochrome**, `PAX DEP`, `PAX ARR`, and `AIRLINES` also auto-flip through all their subpages every **30 seconds** using fast partial refresh). All flight and weather timestamps use Hong Kong Time (UTC+8).

| Page | Information |
| --- | --- |
| 1 · **PAX DEP** | Live passenger departures (9 per subpage, up to 30), gate & terminal badges, color-coded boarding / final call / closed / delayed pills |
| 2 · **PAX ARR** | Live passenger arrivals (9 per subpage, up to 30), origin codes, ETA in 24-hour HKT, baggage belt badges, and midnight rollover dividers |
| 3 · **AIRLINES** | Live HKIA carrier check-in directory (up to 36 operating airlines with `T1`/`T2` badges, top check-in aisles, daily departures) plus a 27-airline built-in offline check-in guide |
| 4 · **MAPS** | Two built-in offline graphics: **3RS Boarding Gates** (`07L/25R` North, `07C/25C` Centre & `07R/25L` South runways, **T2 Concourse `Upcoming`** + dashed APM tunnel, Y-shaped T1, Sky Bridge, and **L4 Bus Gates `511–515` & `520–524`**) and **Hong Kong Public Transport** (`Airport Express`, `GTC L3` buses, `24h` taxis, `SkyPier E2`) |
| 5 · **WEATHER** | Live HKO Chek Lap Kok (`VHHH`) instrument view: temperature bar, 10-block humidity gauge, dynamic 16-point wind compass with `RWY 07/25` axis, and `0–60 km/h` wind/gust bar |
| **Welcome & Settings** | First-time install **Chek Lap Kok skyline index poster** (Wi-Fi OFF light sleep until any key is pressed) and **on-device Settings menu** (`Hold OK ≥ 10 s`) for Auto-Switch, intervals, instant sync, Wi-Fi status, and launching the Wi-Fi QR portal |

![All NOTE4C V3.0.0 dashboard pages](previews/flight-pages.png)

![Welcome Index Poster and On-Device Settings Menu](previews/welcome-settings.png)

![ZECTRIX NOTE4 Monochrome V3.0.0 preview](previews/note4-mono-preview.png)

**Downloads:** [NOTE4C 4-Color (`NOTE4C-HKG-v3.0.0.bin`)](firmware/NOTE4C-HKG-v3.0.0.bin?raw=1) · [NOTE4 Monochrome (`NOTE4-HKG-v3.0.0.bin`)](firmware/NOTE4-HKG-v3.0.0.bin?raw=1) · [Welcome & Settings UI](previews/welcome-settings.png) · [NOTE4 Monochrome preview](previews/note4-mono-preview.png) · [Airlines check-in page](previews/airlines-page.png) · [3RS airfield & public transport maps](previews/airport-maps.png) · [Wi-Fi setup on device](previews/wifi-setup-example.png) · [Wi-Fi setup on phone](previews/wifi-network-picker.png)

## Install the supplied firmware

> **Important:** **NOTE4C (4-color)** and **NOTE4 (Monochrome)** use different SSD2683 panel waveforms and firmware images. **Do not mix them** — flash `NOTE4C-HKG-v3.0.0.bin` only to NOTE4C and `NOTE4-HKG-v3.0.0.bin` only to NOTE4.

Supports both **ZECTRIX NOTE4C Dev Kit (4-color, PCB v1.0)** and **ZECTRIX NOTE4 Dev Kit (Monochrome, PCB v1.0)** — both ESP32-S3 N16R8 with 16 MiB flash and 4.2" `400 × 300` SSD2683 e-paper. Installation replaces the running firmware and partition layout. Back up the full 16 MiB flash before your first install. [NOTE4C quick start](https://wiki.zectrix.com/en/hardware/note4c/quick-start) · [NOTE4 development guide](https://wiki.zectrix.com/en/software/note4-development-guide)

1. Connect a USB-C **data** cable. With `esptool` installed, replace `PORT` below with your serial port (e.g. `/dev/cu.usbmodem…` on macOS or `COM4` on Windows).
2. Read and verify a full backup before flashing (keep the 16,777,216-byte image for recovery):

   ```sh
   python3 -m esptool --chip esp32s3 --port PORT read-flash 0x0 0x1000000 note4-original.bin
   python3 -m esptool --chip esp32s3 --port PORT verify-flash 0x0 note4-original.bin
   ```

3. **Web Updater:** Open the [ZECTRIX firmware updater](https://www.zectrix.com/en/firmware-updater.html) in desktop Chrome or Edge, select the matching image (**`firmware/NOTE4C-HKG-v3.0.0.bin`** for NOTE4C 4-color, or **`firmware/NOTE4-HKG-v3.0.0.bin`** for NOTE4 Monochrome), clear **Keep device settings** for a fresh install, leave the updater's Wi-Fi fields empty, confirm address **`0x0000`**, install, and restart.
4. **CLI (`esptool`):** Alternatively, flash the matching merged image directly at `0x0`:

   ```sh
   # ZECTRIX NOTE4C (4-Color)
   python3 -m esptool --chip esp32s3 --port PORT --baud 460800 write-flash 0x0 firmware/NOTE4C-HKG-v3.0.0.bin

   # ZECTRIX NOTE4 (Monochrome)
   python3 -m esptool --chip esp32s3 --port PORT --baud 460800 write-flash 0x0 firmware/NOTE4-HKG-v3.0.0.bin
   ```

If the port does not appear, hold the round **front OK (BOOT)** button, tap the left **RESET** pinhole, release OK, and re-select the port. A normal reset returns to the dashboard. [Espressif flash commands](https://docs.espressif.com/projects/espressif-esptool/en/latest/esp32s3/esptool/basic-commands.html)

| Target Board | File | Flash Address | Size | SHA-256 |
| --- | --- | --- | ---: | --- |
| **ZECTRIX NOTE4C (4-Color)** | [`firmware/NOTE4C-HKG-v3.0.0.bin`](firmware/NOTE4C-HKG-v3.0.0.bin?raw=1) (`NOTE4C-HKG.bin`) | `0x0000` (merged full image) | `1,080,976` bytes (`1,055.6 KB`) | `d2c6f9522c3aa0c4788ff036119db7f413e7719839f501272306cb980e97fe30` |
| **ZECTRIX NOTE4 (Monochrome)** | [`firmware/NOTE4-HKG-v3.0.0.bin`](firmware/NOTE4-HKG-v3.0.0.bin?raw=1) (`NOTE4-HKG.bin`) | `0x0000` (merged full image) | `1,082,656` bytes (`1,057.3 KB`) | `18f9c42b4e370e6d8958f68ee44a5fec1e08e75c85dde4c64880426941213c3e` |
| *NOTE4C (previous)* | [`firmware/NOTE4C-HKG-v2.0.0.bin`](firmware/NOTE4C-HKG-v2.0.0.bin?raw=1) | `0x0000` (merged full image) | `1,074,112` bytes (`1,048.9 KB`) | `af28c393f19d3e6a9aabba6040c297aff175c54b54f33d2989e444f4a8e29fcc` |

## First boot & connect to Wi-Fi

1. **First-Time Welcome Poster:** On a clean install (no saved Wi-Fi credentials), the NOTE4C displays the minimalist **HKIA Flight Info · V3.0.0** Chek Lap Kok skyline poster and waits in ultra-low-power light sleep (Wi-Fi OFF). Press **any button** (`UP`, `DOWN`, or `OK`) to launch the Wi-Fi setup hotspot.
2. **Scan QR Code:** Scan the **Wi-Fi QR code on the NOTE4C** with your phone camera and accept the prompt to join the temporary **HKG-Board-xxxx** WPA2 setup network (a fresh random 16-character password is generated per session).
3. **Automatic Captive Portal:** The firmware runs a lightweight UDP port-53 DNS responder and HTTP 404 redirect so iOS, Android, macOS, and Windows automatically open the setup page without typing an IP address. You can also open `http://192.168.4.1` manually.
4. **Instant Network List:** Visible **2.4 GHz** networks are pre-scanned in STA mode before AP startup and listed strongest-first. Tap your network, enter the password if prompted, and choose **Save and restart** (handled cleanly on the main task after the HTTP response completes).
5. **Re-entering Wi-Fi Setup Later:**
   - **From Settings (no pinhole needed):** Hold **OK** for **10 s** → select **Launch Wi-Fi QR Setup AP** (`Hold OK 1–5 s` on the QR screen cancels back to your saved Wi-Fi dashboard).
   - **Hardware recovery:** Hold the **upper side button (`UP`)**, tap `RESET`, and keep holding `UP` until the Wi-Fi setup screen appears.

## Use the board

| Button Action | `PAX DEP` / `PAX ARR` / `AIRLINES` | `MAPS` | `WEATHER` | `Settings` |
| --- | --- | --- | --- | --- |
| **Tap `UP`** (`< 1 s`) | Previous main page | Previous main page | Previous main page | Move cursor up |
| **Tap `DOWN`** (`< 1 s`) | Next main page | Next main page | Next main page | Move cursor down |
| **Hold `UP`** (`1–5 s`) | **Previous subpage** (prev 9 rows, wraps) | — | — | Move cursor up |
| **Hold `DOWN`** (`1–5 s`) | **Next subpage** (next 9 rows, wraps) | — | — | Move cursor down |
| **Tap `OK`** (`< 1 s`) | Next subpage (next 9 rows) | Toggle **Map 1 ↔ Map 2** | — | Select / toggle row |
| **Hold `OK`** (`1–5 s`) | — | — | **Refresh HKO Weather** | **Save & Back** |
| **Hold `OK`** (`≥ 10 s`) | **Open Settings** *(fires live at 10 s)* | **Open Settings** | **Open Settings** | Save & Back |

- **Live 10-second Settings feedback:** Holding `OK` continuously triggers Settings right at the 10-second mark while still held (so the e-paper immediately begins refreshing) and disarms the release event. Releasing `OK` between `5 s` and `10 s` (or `UP`/`DOWN` past `5 s`) is safely ignored so cancelled holds never trigger an unintended action.
- **Auto-Switch live cycling (`AUTO`):** Rotates through `PAX DEP → PAX ARR → AIRLINES → WEATHER → PAX DEP` automatically (`MAPS` stays manual-only). On **NOTE4 Monochrome**, `PAX DEP`, `PAX ARR`, and `AIRLINES` also auto-flip through all their subpages every **30 seconds** using fast ~0.5 s partial refresh (paused automatically on any manual press). The masthead badge shows solid **`AUTO`** when active, hollow bordered **`AUTO`** during a manual pause, or hides when disabled. Enable/disable Auto-Switch, change the cycle interval (`3 / 5 / 10 / 15 min`), adjust manual pause auto-resume (`5 / 10 / 15 min`), or run **Sync HKIA & HKO Data Now** from the **Settings** menu (`Hold OK ≥ 10 s`). All preferences are persisted in NVS.

### Flight boards (`PAX DEP` & `PAX ARR`)

Both passenger boards display up to 30 upcoming flights from the current Hong Kong minute through the next 24 hours, 9 rows per subpage with pagination dots and high-contrast status pills:

- **Visual hierarchy:** Active gates and belts highlight in yellow pills; **Boarding** appears as a bordered yellow pill; **Final Call**, **Gate Closed**, **Cancelled**, and **Diverted** stand out as solid red pills with white text. When flights cross midnight, a yellow date badge (`05 Dec`) marks the rollover row.
- **Smart timing & expiry:** The large 24-hour HKT clock shows HKIA's revised estimate when available, otherwise the scheduled time. Confirmed departures (`Dep`/`Departed`), arrivals (`Landed`/`At gate`), and elapsed minutes are automatically pruned by the device clock even while offline.
- **Polling & bandwidth:** Polls the active board every **240 seconds (4 minutes)** using HTTP `Accept-Encoding: gzip` (decompressed on the fly via ESP32-S3 ROM `tinfl_decompress`, cutting ~177 KB JSON down to ~21 KB) and `If-None-Match` (`304 Not Modified`) to skip unchanged payloads. Coinciding flight expiry, poll deadlines, and upcoming Auto-Switch flips (within a 90 s guard window) coalesce to prevent wasted e-paper refreshes.

### Airlines (`AIRLINES`)

The Airlines page summarizes operating carriers and their check-in locations at HKIA:

- **Zero extra traffic:** Live airline summaries (`T1`/`T2` primary terminal, top 3 most-used check-in aisles such as `A/C/D`, `U`, `Q/R`, and daily departure counts) are extracted directly during the existing `PAX DEP` streaming parse.
- **Clear terminal warnings:** Hong Kong's four home carriers (`CX`, `UO`, `HX`, `HB`) use solid black/yellow code badges; **Terminal 2** carriers (`UO`, `HX`, `HB`, `5J`, `AK`, etc.) display bold **red `T2`** badges so passengers immediately spot T2 check-in counters; check-in aisles sit in high-contrast yellow pills.
- **Offline Check-in Guide & Wi-Fi sleep:** If `PAX DEP` has not been fetched yet or the network is unavailable, a curated 27-airline HKIA check-in directory displays automatically (`GUIDE` badge). When parked manually (or with Auto-Switch paused/off), `AIRLINES` suspends Wi-Fi to save power.

### Airport Maps (`MAPS`)

Both maps are rendered entirely offline from firmware primitives and **suspend Wi-Fi (`esp_wifi_stop`)** while displayed to maximize battery life:

1. **Map 1 · 3RS Boarding gates:** Complete HKIA **Three-Runway System** tarmac runways (**North `07L/25R`**, **Centre `07C/25C`**, and **South `07R/25L`**) with threshold markings and dashed centerlines, red-tipped aviation North compass, **T2 Concourse** with solid red **`Upcoming`** badge and red dashed underground APM tunnel, chamfered concourses (`Midfield 201–230`, `Satellite 13–21`, `T2 Security`), 14-vertex Y-shaped **Terminal 1** (`T1 West 40–80` & `T1 East 1–12 / 22–36`), **Level 4 Remote Bus Gates (`511–515` & `520–524`)**, elevated yellow **Sky Bridge** (`~5m walk`) spanning a taxiway with a taxiing jet silhouette, and the red **APM** spine with circular station hubs.
2. **Map 2 · Public transport:** Full-width **Airport Express (MTR)** 4-station route graph (`Airport → Tsing Yi 14m → Kowloon 21m → Central 24m`, `05:54–00:48`, `EVERY 10m`), **Public Buses (`GTC L3`)** covering `A11-A47` (`HK, Kln & NT`, `45–60m`), `S1 / S64` (`Tung Chung MTR`, `12m`), night buses `N / NA` (`00–05h`), and `B4` (`HZMB Port`, `24h`), color-coded **24h HK Taxis** (`Urban`, `NT`, `Lantau`), and **SkyPier `E2`** (`Macau / GBA ferry`).

[HKIA official map](https://www.hongkongairport.com/en/map/) · [HKIA passenger access guide](https://www.hongkongairport.com/en/passenger-guide/airport-facilities-services/special-needs-access) · [HKIA Terminal 2 access](https://www.hongkongairport.com/en/media-centre/news-stories-updates/HKIA_T2_Departure)

### Airport Weather (`WEATHER`)

Reads three Hong Kong Observatory regional datasets directly over a **single keep-alive HTTPS session** (with `If-None-Match` 304 support) every **5 minutes** (with a 60 s quick retry if HKO's three CSVs are staggered mid-publish, or immediately via `Hold OK 1–5 s`) for the **Chek Lap Kok (`VHHH`)** station:

- **Visual instruments:** Temperature card with thermal bar, Relative Humidity card with 10-block meter, and a 16-point meteorological wind compass overlaid with HKIA's **RWY 07/25** axis plus a `0–60 km/h` mean wind + red peak gust bar.
- **Long-term TLS trust:** Uses Espressif's common CA bundle plus `Hongkong Post Root CA 3` ([`certs/hkpost_root_ca3.pem`](certs/hkpost_root_ca3.pem)) to ensure reliable HKO certificate verification.

[HKO temperature](https://data.weather.gov.hk/weatherAPI/hko_data/regional-weather/latest_1min_temperature.csv) · [HKO humidity](https://data.weather.gov.hk/weatherAPI/hko_data/regional-weather/latest_1min_humidity.csv) · [HKO wind and gusts](https://data.weather.gov.hk/weatherAPI/hko_data/regional-weather/latest_10min_wind.csv) · [HKO open data catalogue](https://www.hko.gov.hk/en/abouthko/opendata_intro.htm)

## Hardware, power & optimizations

- **ESP-IDF Power Management:** Enables FreeRTOS tickless idle (`CONFIG_FREERTOS_USE_TICKLESS_IDLE=y`) and **automatic light sleep** (`esp_pm_configure`: 240 MHz active / 40 MHz min, `light_sleep_enable = true`) paired with `WIFI_PS_MAX_MODEM` (`listen_interval = 10`).
- **Interrupt-driven buttons & display BUSY:** Uses level-triggered GPIO wakeup interrupts on `BTN_FRONT` (`GPIO0` / OK), `BTN_DOWN` (`GPIO18`), `BTN_UP` (`GPIO39`), and panel `BUSY` (`GPIO8`, 45 s timeout) with `gpio_sleep_sel_dis()` so the SoC sleeps deeply between presses and during ~12 s e-paper refreshes.
- **Panel & SPI power hygiene:** The 30,000-byte framebuffer is allocated in internal DMA RAM (`MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA`), transmitted via interrupt-driven `spi_device_transmit()`. On **NOTE4 Monochrome**, the SSD2683 runs at 20 MHz SPI with on-panel temperature-compensated OTP full refreshes (~1.5 s), 8-pixel-aligned windowed 1bpp partial refreshes (~0.5 s) with anti-ghosting full refreshes every 10 partials, and explicitly holds unused rails (`POWER_LED` GPIO3 = HIGH/OFF, `NFC_POWER` GPIO21 = LOW, `AUDIO_POWER` GPIO42 = LOW, `AUDIO_PA` GPIO46 = LOW) across light sleep. After each refresh on both boards, the panel enters deep sleep, SPI3 is torn down, `RESET`/`DC`/`CS`/`CLK`/`MOSI` are parked LOW (eliminating GPIO back-feeding), and the panel power rail switches off.
- **Zero-DOM streaming JSON & contiguous PSRAM ROM gzip:** Streaming RFC 8259 JSON state machine (~6 KB working heap, zero DOM tree, no `cJSON`) fed by ESP32-S3 ROM `tinfl_decompress` + `esp_rom_crc32_le` over the full ~21 KB compressed PSRAM payload (eliminating chunk-boundary rewind errors) with 1 automatic retry and temporary `WIFI_PS_MIN_MODEM` during active TLS transfers.
- **Battery telemetry & protection:** Uses a 12-sample trimmed-mean calibrated ADC reading on `GPIO4` (dropping min/max outliers). If voltage falls below `3250 mV` twice consecutively or below `3150 mV` once, the board renders `0%`, suspends Wi-Fi, and cleanly latches off `GPIO17` (`POWER_HOLD`) to protect the LiPo cell.
- **Drift-free wall clock & USB serial convenience:** Boots directly into the live dashboard without a blocking 12-second "Connecting" pre-paint, syncs across `stdtime.gov.hk`, `hk.pool.ntp.org`, and `pool.ntp.org`, continuously aligns `time(NULL)` from every HKIA/HKO HTTPS `Date:` header (preventing RC-oscillator light-sleep drift), and enables `CONFIG_USJ_NO_AUTO_LS_ON_CONNECTION` so USB serial monitoring/flashing stays alive when plugged into a computer while retaining full light sleep on battery.

## Estimated battery life

The table below reports **24-hour discrete-event power simulation estimates** on the **2,000+ mAh / 3.7 V LiPo cell** (~1,850 mAh usable down to `3.25 V`, replayed against 902 real HKIA daily flights across typical and noisy 2.4 GHz APs). **Physical discharge runtime on hardware has not yet been measured.**

| Target & Mode | Daily Updates (Full / Partial / HTTP) | Estimated Runtime (2,000 mAh cell) | Notes |
| --- | --- | ---: | --- |
| **NOTE4 Mono · `V3.0.0` Auto-Switch (5 min + 30 s subpages)** | `288 / 1,944 / 216` | **~9.7 – 16.7 days** | Fast ~0.5 s partial flips + 90 s pre-switch poll guard |
| **NOTE4 Mono · Manual `PAX DEP` / `PAX ARR`** (`AUTO` OFF) | `33 / 327 / 360` | **~9.7 – 16.9 days** | 4-min gzip + ETag poll, partial updates |
| **NOTE4 Mono · Offline `MAPS`** (`AUTO` OFF, Wi-Fi OFF) | `1 / 0 / 0` | **~30.8 – 51.4 days** | Wi-Fi stopped + LED/NFC/Audio/PA rails held OFF |
| **NOTE4C 4-Color · `V3.0.0` Auto-Switch (5 min default)** | `288 / 0 / 216` | **~8.9 – 15.5 days** | 12 s 4-color refresh; 40% fewer HTTPS fetches via 90 s guard |
| **NOTE4C 4-Color · Manual `PAX DEP` / `PAX ARR`** (`AUTO` OFF) | `187 / 0 / 358` | **~9.3 – 15.4 days** | 4-min gzip + ETag poll |

## Build from source

Compiled with **ESP-IDF v5.5.3** for target `esp32s3` (16 MiB flash, octal PSRAM, native USB serial, `-Os` size optimization) from one shared dual-target codebase controlled by `CONFIG_HKG_BOARD_NOTE4_MONO` (`main/Kconfig.projbuild`). [Espressif toolchain setup](https://docs.espressif.com/projects/esp-idf/en/v5.5.3/esp32s3/get-started/linux-macos-setup.html)

```sh
# Build ZECTRIX NOTE4C (4-Color, default)
idf.py build
idf.py merge-bin -o "$(pwd)/firmware/NOTE4C-HKG-v3.0.0.bin"

# Build ZECTRIX NOTE4 (Monochrome 1bpp)
idf.py -B build_note4 -DSDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.defaults.note4" -DSDKCONFIG=build_note4/sdkconfig build
idf.py -B build_note4 -DSDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.defaults.note4" -DSDKCONFIG=build_note4/sdkconfig merge-bin -o "$(pwd)/firmware/NOTE4-HKG-v3.0.0.bin"
```

For development on a kit already using this partition table, run `idf.py -p PORT flash monitor` (`Ctrl+]` exits the monitor; add `-B build_note4` for NOTE4 Monochrome).

## Verification

- **Dual-target ESP-IDF builds:** Both **NOTE4C** (`hkg_board 3.0.0`) and **NOTE4 Monochrome** (`CONFIG_HKG_BOARD_NOTE4_MONO=y`) build cleanly with ESP-IDF `v5.5.3` for `esp32s3` with zero warnings in `main/` and 34% free app partition space.
- **Host differential, driver, key FSM & sanitizer tests (`-Wall -Wextra -Werror -fsanitize=address,undefined`):**
  - Streaming JSON parser & RFC 1952 gzip verified bit-for-bit against `cJSON` across 48 time windows and chunk sizes `1 B`–`4096 B` (`21,107 B → 176,848 B`).
  - NOTE4 Monochrome 1bpp pixel packer (`256` byte cases), 2-bit partial transition encoder (`65,536` byte pairs), 8-pixel dirty-box alignment (`80,200` coordinate pairs), and 30 s subpage auto-switch state machine exhaustively verified.
  - Button state machine & subpage wrap-around unit tests verified across all 9 edge cases (`1–5 s` short holds, `5–10 s` / `> 5 s` safe dead zones, live `10 s` Settings trigger + release disarm, `20 ms` bounce immunity, held-at-boot guard, and `PAX DEP`/`PAX ARR`/`AIRLINES` subpage wrapping).
  - All 13 rendered `400 × 300` screens visually inspected pixel-by-pixel in both 4-color and 1bpp monochrome directly from the compiled C framebuffer.
- **Pending on-device checks:** Physical SSD2683 display refresh on NOTE4 Monochrome, light-sleep wakeup across `GPIO0`/`18`/`39`, real Wi-Fi reconnect/captive portal behavior, and physical LiPo discharge runtime should be verified on the hardware kit.

## Licenses & acknowledgements

- Four-color panel initialization sequence derives from the MIT-licensed [NOTE4C reference firmware](https://github.com/LazyYoun/youn-ink-fourcolor-firmware/tree/8907e59300fde3b77a385dba9f3070b0de17b4c8/firmware/main/boards/zectrix-s3-epaper-4.2) (see `licenses/NOTE4C-reference.txt`).
- Monochrome SSD2683 OTP full and fast partial refresh sequences are adapted from Zectrix Lab's MIT-licensed [`zectrix-note4-epd-demo`](https://github.com/itopinion/zectrix-note4-epd-demo) (`zectrix_epd`, see `licenses/ZECTRIX-NOTE4-EPD.txt`).
- Barlow Semi Condensed glyphs are licensed under the SIL Open Font License (`licenses/Barlow-OFL.txt`).
- QR code generation uses [Project Nayuki QR-Code-generator v1.8.0](https://github.com/nayuki/QR-Code-generator/tree/720f62bddb7226106071d4728c292cb1df519ceb/c) (MIT license in vendored source files).
- Built with ESP-IDF (`licenses/ESP-IDF-Apache-2.0.txt`).
