// SSD2683 four-color sequence adapted from the NOTE4C reference firmware.
// Board source revision and license are in README.md and licenses/.
#include "note4c.h"
#include "screen.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "esp_sleep.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <limits.h>
#include <string.h>

enum { POWER_HOLD=17, PANEL_POWER=6, BUSY=8, RESET=9, DC=10, CS=11, CLK=12, MOSI=13 };
#ifdef CONFIG_HKG_BOARD_NOTE4_MONO
enum { POWER_LED=3, NFC_POWER=21, AUDIO_POWER=42, AUDIO_PA=46 };
enum { FRAME_CHUNK = 10 * (SCREEN_W / 4), BUSY_TIMEOUT_MS = 15000 };
#else
enum { FRAME_CHUNK = 10 * (SCREEN_W / 4), BUSY_TIMEOUT_MS = 45000 };
#endif
static const enum button all_buttons[] = { BTN_FRONT, BTN_DOWN, BTN_UP };

static spi_device_handle_t spi;
static adc_oneshot_unit_handle_t battery_adc;
static adc_cali_handle_t battery_cal;
static volatile TaskHandle_t button_waiter;
static volatile TaskHandle_t busy_waiter;

static void pause_ms(unsigned ms) { vTaskDelay(pdMS_TO_TICKS(ms) + 1); }

static void button_isr(void *unused) {
    (void)unused;
    for (unsigned i = 0; i < sizeof(all_buttons) / sizeof(all_buttons[0]); ++i)
        gpio_intr_disable((gpio_num_t)all_buttons[i]);
    TaskHandle_t task = button_waiter;
    if (task) {
        BaseType_t woken = pdFALSE;
        vTaskNotifyGiveFromISR(task, &woken);
        if (woken) portYIELD_FROM_ISR();
    }
}

static void busy_isr(void *unused) {
    (void)unused;
    gpio_intr_disable(BUSY);
    TaskHandle_t task = busy_waiter;
    if (task) {
        BaseType_t woken = pdFALSE;
        vTaskNotifyGiveFromISR(task, &woken);
        if (woken) portYIELD_FROM_ISR();
    }
}

static void park_panel_pins(void) {
    gpio_intr_disable(BUSY);
    gpio_wakeup_disable(BUSY);
    gpio_set_pull_mode(BUSY, GPIO_FLOATING);
    gpio_config_t low_outs = {
        .pin_bit_mask = (1ULL << RESET) | (1ULL << DC) | (1ULL << CS) | (1ULL << CLK) | (1ULL << MOSI),
        .mode = GPIO_MODE_OUTPUT,
    };
    gpio_config(&low_outs);
    gpio_set_level(RESET, 0);
    gpio_set_level(DC, 0);
    gpio_set_level(CS, 0);
    gpio_set_level(CLK, 0);
    gpio_set_level(MOSI, 0);
    gpio_set_level(PANEL_POWER, 0);
}

static void battery_init(void) {
    adc_oneshot_unit_init_cfg_t unit = {.unit_id = ADC_UNIT_1};
    adc_oneshot_chan_cfg_t channel = {.atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_12};
    adc_cali_curve_fitting_config_t calibration = {
        .unit_id = ADC_UNIT_1, .chan = ADC_CHANNEL_3,
        .atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_12
    };
    if (adc_oneshot_new_unit(&unit, &battery_adc) != ESP_OK) return;
    if (adc_oneshot_config_channel(battery_adc, ADC_CHANNEL_3, &channel) != ESP_OK ||
        adc_cali_create_scheme_curve_fitting(&calibration, &battery_cal) != ESP_OK) {
        adc_oneshot_del_unit(battery_adc);
        battery_adc = NULL;
    }
}

int note4c_battery_mv(void) {
    if (!battery_adc || !battery_cal) return -1;
    // 12 calibrated readings spaced by 200 us, dropping min and max outliers.
    int sum = 0, lo = INT_MAX, hi = INT_MIN;
    for (int i = 0; i < 12; ++i) {
        int raw, mv;
        if (adc_oneshot_read(battery_adc, ADC_CHANNEL_3, &raw) != ESP_OK ||
            adc_cali_raw_to_voltage(battery_cal, raw, &mv) != ESP_OK) return -1;
        int cell = 2 * mv; // GPIO4 reads half of the cell voltage.
        if (cell < lo) lo = cell;
        if (cell > hi) hi = cell;
        sum += cell;
        if (i < 11) esp_rom_delay_us(200);
    }
    int mv = (sum - lo - hi) / 10;
    return (mv < 2500 || mv > 4500) ? -1 : mv;
}

int note4c_percent_from_mv(int mv) {
    if (mv < 2500 || mv > 4500) return -1;
    // Transfer curve from the NOTE4C reference firmware.
    int percent = (mv * (9016 - mv) - 19189000) / 10000;
    return percent < 0 ? 0 : (percent > 100 ? 100 : percent);
}

int note4c_battery_percent(void) {
    return note4c_percent_from_mv(note4c_battery_mv());
}

void note4c_power_off(void) {
    park_panel_pins();
    pause_ms(20);
    gpio_hold_dis(POWER_HOLD);
    gpio_set_level(POWER_HOLD, 0);
    // If USB power keeps the SoC running, halt cleanly in low power.
    for (;;) vTaskDelay(portMAX_DELAY);
}

void note4c_init(void) {
    gpio_hold_dis(POWER_HOLD);
    gpio_set_level(POWER_HOLD, 1);
    gpio_config_t latch = {.pin_bit_mask = 1ULL << POWER_HOLD, .mode = GPIO_MODE_OUTPUT};
    ESP_ERROR_CHECK(gpio_config(&latch));
    gpio_hold_en(POWER_HOLD);
    gpio_sleep_sel_dis(POWER_HOLD);

    gpio_hold_dis(PANEL_POWER);
    gpio_config_t pwr = {.pin_bit_mask = 1ULL << PANEL_POWER, .mode = GPIO_MODE_OUTPUT};
    ESP_ERROR_CHECK(gpio_config(&pwr));
    gpio_set_level(PANEL_POWER, 0);

#ifdef CONFIG_HKG_BOARD_NOTE4_MONO
    // Power down unused NOTE4 peripherals (LED is active-low; audio/PA/NFC are active-high)
    // and hold their states across automatic light sleep to minimize battery drain.
    const gpio_num_t idle_pins[] = { POWER_LED, NFC_POWER, AUDIO_POWER, AUDIO_PA };
    for (unsigned i = 0; i < sizeof(idle_pins) / sizeof(idle_pins[0]); ++i) {
        gpio_hold_dis(idle_pins[i]);
        gpio_config_t cfg = {.pin_bit_mask = 1ULL << idle_pins[i], .mode = GPIO_MODE_OUTPUT};
        ESP_ERROR_CHECK(gpio_config(&cfg));
        gpio_set_level(idle_pins[i], idle_pins[i] == (gpio_num_t)POWER_LED ? 1 : 0);
        gpio_hold_en(idle_pins[i]);
        gpio_sleep_sel_dis(idle_pins[i]);
    }
#endif

    gpio_config_t busy = {.pin_bit_mask = 1ULL << BUSY, .mode = GPIO_MODE_INPUT};
    ESP_ERROR_CHECK(gpio_config(&busy));
    park_panel_pins();

    // Preserve panel pin states cleanly across automatic light sleep.
    const gpio_num_t keep_pins[] = { PANEL_POWER, RESET, DC, CS, CLK, MOSI, BUSY };
    for (unsigned i = 0; i < sizeof(keep_pins) / sizeof(keep_pins[0]); ++i)
        gpio_sleep_sel_dis(keep_pins[i]);

    gpio_config_t keys = {
        .pin_bit_mask = (1ULL << BTN_UP) | (1ULL << BTN_DOWN) | (1ULL << BTN_FRONT),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .intr_type = GPIO_INTR_LOW_LEVEL,
    };
    ESP_ERROR_CHECK(gpio_config(&keys));
    esp_err_t isr_err = gpio_install_isr_service(0);
    if (isr_err != ESP_ERR_INVALID_STATE) ESP_ERROR_CHECK(isr_err);
    for (unsigned i = 0; i < sizeof(all_buttons) / sizeof(all_buttons[0]); ++i) {
        gpio_num_t pin = (gpio_num_t)all_buttons[i];
        gpio_intr_disable(pin);
        gpio_sleep_sel_dis(pin);
        ESP_ERROR_CHECK(gpio_isr_handler_add(pin, button_isr, NULL));
    }
    ESP_ERROR_CHECK(gpio_set_intr_type(BUSY, GPIO_INTR_HIGH_LEVEL));
    gpio_intr_disable(BUSY);
    ESP_ERROR_CHECK(gpio_isr_handler_add(BUSY, busy_isr, NULL));
    ESP_ERROR_CHECK(esp_sleep_enable_gpio_wakeup());

    battery_init();
}

bool note4c_pressed(enum button button) { return !gpio_get_level((gpio_num_t)button); }

void note4c_wait_button_press(void) {
    button_waiter = xTaskGetCurrentTaskHandle();
    xTaskNotifyStateClear(NULL);
    for (unsigned i = 0; i < sizeof(all_buttons) / sizeof(all_buttons[0]); ++i) {
        gpio_num_t pin = (gpio_num_t)all_buttons[i];
        gpio_wakeup_enable(pin, GPIO_INTR_LOW_LEVEL);
        gpio_intr_enable(pin);
    }
    bool already = note4c_pressed(BTN_FRONT) || note4c_pressed(BTN_UP) || note4c_pressed(BTN_DOWN);
    if (!already) ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    for (unsigned i = 0; i < sizeof(all_buttons) / sizeof(all_buttons[0]); ++i) {
        gpio_num_t pin = (gpio_num_t)all_buttons[i];
        gpio_intr_disable(pin);
        gpio_wakeup_disable(pin);
    }
    button_waiter = NULL;
}

static bool ready(void) {
    // Allow SSD2683 a brief window to assert BUSY low after high-speed SPI commands.
    esp_rom_delay_us(200);
    busy_waiter = xTaskGetCurrentTaskHandle();
    xTaskNotifyStateClear(NULL);
    gpio_wakeup_enable(BUSY, GPIO_INTR_HIGH_LEVEL);
    gpio_intr_enable(BUSY);
    bool ok = gpio_get_level(BUSY) != 0;
    if (!ok) {
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(BUSY_TIMEOUT_MS));
        ok = gpio_get_level(BUSY) != 0;
    }
    gpio_intr_disable(BUSY);
    gpio_wakeup_disable(BUSY);
    busy_waiter = NULL;
    return ok;
}

#ifdef CONFIG_HKG_BOARD_NOTE4_MONO

/* --- ZECTRIX NOTE4 Monochrome SSD2683 OTP full + fast partial refresh driver ---
 * Command sequence adapted from Zectrix Lab's MIT-licensed zectrix_epd component
 * (https://github.com/itopinion/zectrix-note4-epd-demo, licenses/ZECTRIX-NOTE4-EPD.txt).
 */

/* Map 4 packed 2-bit NOTE4C inks (BLACK=00, WHITE=01, YELLOW=10, RED=11) into 4 packed
 * SSD2683 1bpp OTP pixels (BLACK/RED -> 00 black, WHITE/YELLOW -> 01 white). */
static inline uint8_t bw_pack4(uint8_t b) {
    return (uint8_t)((b ^ (b >> 1)) & 0x55);
}

static bool mono_spi_open(bool receive) {
    spi_bus_config_t bus = {
        .mosi_io_num = receive ? -1 : MOSI,
        .miso_io_num = receive ? MOSI : -1,
        .sclk_io_num = CLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = FRAME_CHUNK,
    };
    spi_device_interface_config_t dev = {
        .clock_speed_hz = receive ? 8000000 : 20000000,
        .mode = 0,
        .spics_io_num = -1, // Manual CS control matching zectrix_epd
        .queue_size = 1,
    };
    if (spi_bus_initialize(SPI3_HOST, &bus, SPI_DMA_CH_AUTO) != ESP_OK) return false;
    if (spi_bus_add_device(SPI3_HOST, &dev, &spi) != ESP_OK) {
        spi_bus_free(SPI3_HOST);
        return false;
    }
    return true;
}

static void mono_spi_close(void) {
    if (spi) {
        spi_bus_remove_device(spi);
        spi = NULL;
    }
    spi_bus_free(SPI3_HOST);
}

static bool mono_send_byte(bool data, uint8_t b) {
    gpio_set_level(DC, data);
    gpio_set_level(CS, 0);
    spi_transaction_t tx = {.flags = SPI_TRANS_USE_TXDATA, .length = 8, .tx_data = {b}};
    esp_err_t err = spi_device_transmit(spi, &tx);
    gpio_set_level(CS, 1);
    return err == ESP_OK;
}

static bool mono_send_bytes(bool data, const uint8_t *buf, size_t len) {
    gpio_set_level(DC, data);
    gpio_set_level(CS, 0);
    spi_transaction_t tx = {.length = len * 8, .tx_buffer = buf};
    esp_err_t err = spi_device_transmit(spi, &tx);
    gpio_set_level(CS, 1);
    return err == ESP_OK;
}

static bool mono_cmd(uint8_t c) { return mono_send_byte(false, c); }
static bool mono_arg(uint8_t b) { return mono_send_byte(true, b); }

static bool mono_set_temp_otp(void) {
    uint8_t temp = 25;
    if (mono_cmd(0x40) && ready()) {
        mono_spi_close();
        if (mono_spi_open(true)) {
            gpio_set_level(DC, 1);
            gpio_set_level(CS, 0);
            spi_transaction_t rx = {.flags = SPI_TRANS_USE_RXDATA, .length = 8};
            if (spi_device_transmit(spi, &rx) == ESP_OK) temp = rx.rx_data[0];
            gpio_set_level(CS, 1);
            mono_spi_close();
        }
        if (!mono_spi_open(false)) return false;
    }
    uint8_t encoded = 244;
    if (temp <= 5) encoded = 232;
    else if (temp <= 10) encoded = 235;
    else if (temp <= 20) encoded = 238;
    else if (temp <= 30) encoded = 241;
    bool ok = mono_cmd(0xE0) && mono_arg(0x02)
           && mono_cmd(0xE6) && mono_arg(encoded)
           && mono_cmd(0xA5) && ready();
    if (ok) pause_ms(10);
    return ok;
}

static bool mono_hw_begin(void) {
    gpio_set_level(PANEL_POWER, 1);
    pause_ms(10);
    gpio_set_pull_mode(BUSY, GPIO_PULLUP_ONLY);
    gpio_set_level(CS, 1);
    gpio_set_level(DC, 1);
    if (!mono_spi_open(false)) {
        park_panel_pins();
        return false;
    }
    gpio_set_level(RESET, 1); pause_ms(10);
    gpio_set_level(RESET, 0); pause_ms(20);
    gpio_set_level(RESET, 1); pause_ms(10);
    bool ok = ready() && mono_cmd(0x00) && mono_arg(0x2F) && mono_arg(0x0E)
           && mono_cmd(0xE9) && mono_arg(0x01) && ready();
    if (!ok) {
        mono_spi_close();
        park_panel_pins();
    }
    return ok;
}

static bool mono_hw_finish(bool ok) {
    ok = ok && mono_cmd(0x04) && ready()
            && mono_cmd(0x12) && mono_arg(0x00) && ready()
            && mono_cmd(0x02) && mono_arg(0x00) && ready();
    if (ok) {
        pause_ms(10);
        ok = mono_cmd(0x07) && mono_arg(0xA5);
    }
    mono_spi_close();
    park_panel_pins();
    if (!ok) ESP_LOGE("NOTE4", "Mono display transaction or BUSY timeout; panel rail off");
    return ok;
}

static bool mono_full_refresh(const uint8_t *frame) {
    uint8_t *chunk = heap_caps_malloc(FRAME_CHUNK, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA | MALLOC_CAP_8BIT);
    if (!chunk) return false;
    if (!mono_hw_begin()) { free(chunk); return false; }

    bool ok = mono_set_temp_otp() && mono_cmd(0x10);
    const int stride = SCREEN_W / 4;
    for (int y = 0; ok && y < SCREEN_H; y += 10) {
        int rows = (y + 10 <= SCREEN_H) ? 10 : (SCREEN_H - y);
        for (int r = 0; r < rows; ++r) {
            const uint8_t *src = frame + (y + r) * stride;
            uint8_t *dst = chunk + r * stride;
            for (int i = 0; i < stride; ++i)
                dst[i] = bw_pack4(src[i]);
        }
        ok = mono_send_bytes(true, chunk, (size_t)(rows * stride));
    }
    free(chunk);
    return mono_hw_finish(ok);
}

static bool mono_partial_refresh(const uint8_t *frame, const uint8_t *prev) {
    const int stride = SCREEN_W / 4;
    int min_bx = stride, max_bx = -1, min_y = SCREEN_H, max_y = -1;
    for (int y = 0; y < SCREEN_H; ++y) {
        const uint8_t *cur = frame + y * stride;
        const uint8_t *old = prev + y * stride;
        for (int bx = 0; bx < stride; ++bx) {
            if (bw_pack4(cur[bx]) != bw_pack4(old[bx])) {
                if (bx < min_bx) min_bx = bx;
                if (bx > max_bx) max_bx = bx;
                if (y < min_y) min_y = y;
                if (y > max_y) max_y = y;
            }
        }
    }
    if (max_bx < min_bx) return true; // Identical in 1bpp mono; skip refresh completely.

    // Align horizontal window to 8-pixel boundaries (2 packed bytes per 8 pixels).
    int bx_start = min_bx & ~1;
    int bx_end = (max_bx | 1) + 1;
    if (bx_end > stride) bx_end = stride;
    int x0 = bx_start * 4;
    int x1 = bx_end * 4 - 1;
    int y0 = min_y, y1 = max_y;
    int row_bytes = bx_end - bx_start;

    uint8_t *line = heap_caps_malloc((size_t)row_bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA | MALLOC_CAP_8BIT);
    if (!line) return false;
    if (!mono_hw_begin()) { free(line); return false; }

    bool ok = mono_cmd(0x50) && mono_arg(0x77)
           && mono_cmd(0xE0) && mono_arg(0x00)
           && mono_cmd(0xA5) && ready();
    if (ok) pause_ms(10);
    const uint8_t win[9] = {
        (uint8_t)((x0 >> 8) & 0x03), (uint8_t)x0,
        (uint8_t)((x1 >> 8) & 0x03), (uint8_t)x1,
        (uint8_t)((y0 >> 8) & 0x03), (uint8_t)y0,
        (uint8_t)((y1 >> 8) & 0x03), (uint8_t)y1,
        0x01,
    };
    ok = ok && mono_cmd(0x83);
    for (int i = 0; ok && i < 9; ++i) ok = mono_arg(win[i]);
    ok = ok && mono_cmd(0x10) && ready();

    for (int y = y0; ok && y <= y1; ++y) {
        const uint8_t *cur = frame + y * stride + bx_start;
        const uint8_t *old = prev + y * stride + bx_start;
        for (int i = 0; i < row_bytes; ++i)
            line[i] = (uint8_t)((bw_pack4(old[i]) << 1) | bw_pack4(cur[i]));
        ok = mono_send_bytes(true, line, (size_t)row_bytes);
    }
    free(line);
    return mono_hw_finish(ok);
}

bool note4c_show(const uint8_t *frame) {
    return mono_full_refresh(frame);
}

bool note4c_show_update(const uint8_t *frame, const uint8_t *prev, bool full_refresh) {
    if (full_refresh || !prev) return mono_full_refresh(frame);
    return mono_partial_refresh(frame, prev);
}

bool note4c_frame_differs(const uint8_t *a, const uint8_t *b) {
    for (size_t i = 0; i < FRAME_BYTES; ++i) {
        if (bw_pack4(a[i]) != bw_pack4(b[i])) return true;
    }
    return false;
}

#else

static bool send_byte(bool data, uint8_t byte) {
    gpio_set_level(DC, data);
    spi_transaction_t tx = {.flags = SPI_TRANS_USE_TXDATA, .length = 8, .tx_data = {byte}};
    return spi_device_transmit(spi, &tx) == ESP_OK;
}
static bool send_bytes(bool data, const uint8_t *bytes, size_t len) {
    gpio_set_level(DC, data);
    spi_transaction_t tx = {.length = len * 8, .tx_buffer = bytes};
    return spi_device_transmit(spi, &tx) == ESP_OK;
}
static bool command(uint8_t c) { return send_byte(false, c); }
static bool argument(uint8_t b) { return send_byte(true, b); }

bool note4c_show(const uint8_t *frame) {
    gpio_set_level(PANEL_POWER, 1);
    pause_ms(10);
    gpio_set_pull_mode(BUSY, GPIO_PULLUP_ONLY);

    spi_bus_config_t bus = {
        .mosi_io_num = MOSI, .miso_io_num = -1, .sclk_io_num = CLK,
        .quadwp_io_num = -1, .quadhd_io_num = -1, .max_transfer_sz = FRAME_CHUNK,
    };
    spi_device_interface_config_t dev = {
        .clock_speed_hz = 8000000, .mode = 0, .spics_io_num = CS, .queue_size = 1,
    };
    if (spi_bus_initialize(SPI3_HOST, &bus, SPI_DMA_CH_AUTO) != ESP_OK) {
        park_panel_pins();
        return false;
    }
    if (spi_bus_add_device(SPI3_HOST, &dev, &spi) != ESP_OK) {
        spi_bus_free(SPI3_HOST);
        park_panel_pins();
        return false;
    }

    gpio_set_level(RESET, 1); pause_ms(10);
    gpio_set_level(RESET, 0); pause_ms(20);
    gpio_set_level(RESET, 1); pause_ms(10);

    bool ok = ready() && command(0xE9) && argument(0x01) && command(0x10) && ready();
    for (size_t offset = 0; ok && offset < FRAME_BYTES; offset += FRAME_CHUNK) {
        size_t remaining = FRAME_BYTES - offset;
        ok = send_bytes(true, frame + offset, remaining < FRAME_CHUNK ? remaining : FRAME_CHUNK);
    }
    ok = ok && command(0x04) && ready() && command(0x12) && argument(0) && ready()
            && command(0x02) && argument(0) && ready();
    if (ok) {
        pause_ms(20);
        ok = command(0x07) && argument(0xA5);
    }

    spi_bus_remove_device(spi);
    spi = NULL;
    spi_bus_free(SPI3_HOST);
    park_panel_pins();

    if (!ok) ESP_LOGE("NOTE4C", "Display transaction or BUSY timeout; panel rail switched off");
    return ok;
}

bool note4c_show_update(const uint8_t *frame, const uint8_t *prev, bool full_refresh) {
    (void)prev;
    (void)full_refresh;
    return note4c_show(frame);
}

bool note4c_frame_differs(const uint8_t *a, const uint8_t *b) {
    return memcmp(a, b, FRAME_BYTES) != 0;
}

#endif
