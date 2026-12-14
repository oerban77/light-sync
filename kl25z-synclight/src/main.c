/* KL25Z SyncLight v0.1 - USB HID vendor untuk LED strip WS2812B.
 * Board dicolok ke port USB TARGET, kabel ke Android Box (host).
 * APK SyncLight Box mendeteksinya (VID 0x15A2 PID 0xA010,
 * "KL25Z SyncLight") dan mengirim frame warna tepi layar.
 * Data strip: PTD4 (J1 pin 6 / D2) -> 74AHCT125 -> resistor 330 -> DIN.
 * LED onboard: merah = belum USB, biru = USB configured,
 * hijau kedip = frame warna mengalir. */
#include <string.h>
#include "kl25z.h"
#include "rgb.h"
#include "rgb_pwm.h"
#include "uart.h"
#include "usb_led.h"
#include "ws2812.h"

static volatile uint32_t ms_ticks = 0;
static volatile uint8_t tick_div = 0;
void SysTick_Handler(void)
{
    /* SysTick 50 us: PWM LED onboard + ms_ticks tiap 20 tick. */
    rgb_pwm_tick();
    if (++tick_div >= 20) { tick_div = 0; ms_ticks++; }
}

static void cop_disable(void) { SIM_COPC = 0x00u; }

static uint32_t clock_init(void)
{
    uint32_t i;
    SIM_SCGC5 |= SIM_SCGC5_PORTA | SIM_SCGC5_PORTB | SIM_SCGC5_PORTD;
    /* 1. Divider DULU — ini perbaikan root cause v1-v18. */
    SIM_CLKDIV1 = 0x10010000u;   /* OUTDIV1=1 (/2), OUTDIV4=1 (/2) */
    /* 2. FBE. */
    OSC_CR = 0x89u;              /* ERCLKEN=1 */
    MCG_C2 = 0x24u;              /* RANGE=2, EREFS=1, LP=0, HGO=0 */
    MCG_C1 = 0x9Au;              /* FBE: CLKS=2, FRDIV=3, IRCLKEN=1 */
    MCG_C4 &= ~0xE0u;            /* DRS=0, DMX32=0 */
    MCG_C5 = 0x01u;              /* PRDIV=1: ref 8/2 = 4 MHz */
    MCG_C6 = 0x00u;              /* PLLS=0 di FBE */
    for (i = 0; i < 20000u; i++) {
        if ((MCG_S & 0x10u) == 0) break;      /* IREFST=0 (ext ref) */
    }
    for (i = 0; i < 20000u; i++) {
        if ((MCG_S & 0x0Cu) == 0x08u) break;  /* CLKST=ext */
    }
    if ((MCG_S & 0x0Cu) != 0x08u) {
        /* Kristal gagal -> fallback FLL internal (IRC 32,768 kHz). */
        MCG_C1 = 0x04u;
        MCG_C4 = 0xA0u;
        for (i = 0; i < 20000u; i++) {
            if ((MCG_S & 0x0Cu) == 0x04u) break;
        }
        return 47972352u;
    }
    /* 3. PBE: PLL 96 MHz, tunggu LOCK0. */
    MCG_C6 = 0x40u;              /* PLLS=1, VDIV=0 -> 4 MHz * 24 = 96 MHz */
    for (i = 0; i < 20000u; i++) {
        if ((MCG_S & 0x0Cu) == 0x08u) break;
    }
    for (i = 0; i < 80000u; i++) {
        if (MCG_S & 0x40u) break;             /* LOCK0 */
    }
    if (!(MCG_S & 0x40u)) {
        return 40000000u;        /* PLL tidak lock, tetap FBE */
    }
    /* 4. PEE: system clock = PLL. */
    MCG_C1 = 0x1Au;              /* CLKS=0, FRDIV=3, IRCLKEN=1 */
    for (i = 0; i < 80000u; i++) {
        if ((MCG_S & 0x0Cu) == 0x0Cu) break;  /* CLKST=PLL */
    }
    if ((MCG_S & 0x0Cu) != 0x0Cu) {
        return 40000000u;
    }
    return 48000000u;
}


static uint8_t frame[WS2812_MAX_LEDS * 3];
static uint8_t shown[WS2812_MAX_LEDS * 3];
static uint16_t cfg_leds = 144;
static uint8_t cfg_bright = 160;
static uint32_t frames = 0;
static uint32_t last_frame_ms = 0;
static uint8_t onboard_test = 0;   /* 1 = LED onboard menampilkan warna tes dari APK */

static void show_smoothed(void)
{
    for (uint16_t i = 0; i < cfg_leds * 3; i++) {
        int diff = (int)frame[i] - (int)shown[i];
        shown[i] = (uint8_t)((int)shown[i] + diff / 2);
    }
    ws2812_show(shown, cfg_leds, cfg_bright);
}

static int pattern_step = -1;
static uint32_t pattern_until = 0;
static const uint8_t pattern_cols[3][3] = {{255,0,0},{0,255,0},{0,0,255}};

static void pattern_show(int k)
{
    for (uint16_t i = 0; i < cfg_leds; i++) {
        frame[i*3] = pattern_cols[k][0];
        frame[i*3+1] = pattern_cols[k][1];
        frame[i*3+2] = pattern_cols[k][2];
    }
    memcpy(shown, frame, cfg_leds * 3);
    rgb_pwm_set(pattern_cols[k][0], pattern_cols[k][1], pattern_cols[k][2]);
    ws2812_show(shown, cfg_leds, cfg_bright);
}

static void test_pattern(void)
{
    /* Non-blocking: langkah berikutnya dijalankan main loop,
     * report HID tetap dibaca selama pola berjalan. */
    onboard_test = 1;
    pattern_step = 0;
    pattern_show(0);
    pattern_until = ms_ticks + 400;
}

static void pattern_poll(void)
{
    if (pattern_step < 0 || ms_ticks < pattern_until) return;
    pattern_step++;
    if (pattern_step < 3) {
        pattern_show(pattern_step);
        pattern_until = ms_ticks + 400;
    } else {
        pattern_step = -1;
        memset(frame, 0, sizeof(frame));
        memset(shown, 0, sizeof(shown));
        ws2812_off(cfg_leds);
        onboard_test = 0;
    }
}

static void handle_report(const uint8_t *r, uint8_t n)
{
    if (n < 1) return;
    if (r[0] == 0x01 && n >= 6) {              /* frame chunk */
        uint16_t offset = (uint16_t)(r[2] | (r[3] << 8));
        uint8_t len = r[4];
        if (len > 58) len = 58;
        if (offset + len <= WS2812_MAX_LEDS * 3 && 6 + len <= n)
            memcpy(frame + offset, r + 6, len);
        if (r[5] & 0x01) {                     /* PUSH */
            frames++;
            last_frame_ms = ms_ticks;
            show_smoothed();
        }
    } else if (r[0] == 0x02 && n >= 4) {       /* config */
        uint16_t leds = (uint16_t)(r[1] | (r[2] << 8));
        if (leds >= 1 && leds <= WS2812_MAX_LEDS) cfg_leds = leds;
        cfg_bright = r[3];
        uart_puts("CFG leds="); uart_put_u32(cfg_leds);
        uart_puts(" bright="); uart_put_u32(cfg_bright); uart_puts("\r\n");
    } else if (r[0] == 0x03) {
        test_pattern();
    } else if (r[0] == 0x05 && n >= 4) {       /* warna LED onboard */
        onboard_test = 1;
        rgb_pwm_set(r[1], r[2], r[3]);
    } else if (r[0] == 0x06) {                 /* LED onboard kembali status */
        onboard_test = 0;
    } else if (r[0] == 0x04) {
        memset(frame, 0, sizeof(frame));
        memset(shown, 0, sizeof(shown));
        ws2812_off(cfg_leds);
    }
}

int main(void)
{
    cop_disable();
    uint32_t sysclk = clock_init();
    rgb_init();
    rgb_pwm_init();
    ws2812_init();
    rgb_set(1, 0, 0);

    if (sysclk == 48000000u) uart_init(48000000u, 3u);
    else uart_init(sysclk, 1u);
    uart_puts("KL25Z SyncLight v0.8 boot SYS=");
    uart_put_u32(sysclk);
    uart_puts("\r\n");

    SYST_RVR = (sysclk / 20000u) - 1u; /* 50 us */
    SYST_CVR = 0u;
    SYST_CSR = 0x07u;

    test_pattern();

    usb_led_init();
    uart_puts("USB HID init, pll_ok=");
    uart_put_u32(usb_pll_ok);
    uart_puts("\r\n");

    uint32_t last_status = 0;
    uint32_t last_led = 0;
    while (1) {
        usb_led_poll();
        uint8_t report[64];
        uint8_t n;
        while ((n = usb_led_read(report)) > 0) handle_report(report, n);
        pattern_poll();

        if (ms_ticks - last_status >= 500) {
            last_status = ms_ticks;
            usb_led_send_status(cfg_leds, frames);
        }
        if (ms_ticks - last_led >= 100) {
            last_led = ms_ticks;
            if (onboard_test) {
                /* warna tes dikendalikan APK lewat cmd 0x05 */
            } else if (sysclk != 48000000u) {
                if ((ms_ticks / 100) & 1) rgb_pwm_set(255,0,0); else rgb_pwm_set(0,0,0);
            } else if (!usb_configured) {
                rgb_pwm_set(255, 0, 0);
            } else if (ms_ticks - last_frame_ms < 1000 && frames > 0) {
                if ((ms_ticks / 250) & 1) rgb_pwm_set(0,255,0); else rgb_pwm_set(0,0,0);
            } else {
                rgb_pwm_set(0, 0, 255);
            }
        }
        /* Frame berhenti >3 dtk: fade ke mati. */
        if (frames > 0 && ms_ticks - last_frame_ms > 3000) {
            memset(frame, 0, sizeof(frame));
            show_smoothed();
            last_frame_ms = ms_ticks - 2900;
        }
    }
}
