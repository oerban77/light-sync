/* usb_led.cpp - Wrapper C untuk mbed USBHID (vendor HID 64 byte).
 * Urutan init USB disalin dari usb_hid.cpp kl25z-hid-joy v62 yang
 * terbukti enumerasi di board ini (USBREGEN + clock USB dulu,
 * placement-new karena startup tidak menjalankan konstruktor statis,
 * connect non-blocking). */
#include <new>
#include <string.h>
#include "usb_led.h"
#include "kl25z.h"
#include "USBHID.h"

extern "C" {
volatile uint8_t usb_configured = 0;
volatile uint8_t usb_pll_ok = 0;
volatile uint8_t usb_error_seen = 0;   /* diisi USBHAL_KL25Z */
volatile uint32_t usb_rx_reports = 0;
}

static uint8_t hid_storage[sizeof(USBHID)];
static USBHID *hid = 0;

extern "C" void usb_led_init(void)
{
    SIM->SOPT1CFG |= SIM_SOPT1CFG_URWE_MASK;
    SIM->SOPT1 |= SIM_SOPT1_USBREGEN_MASK;
    for (volatile uint32_t d = 0; d < 100000; d++) { }
    SIM->SOPT2 |= (SIM_SOPT2_USBSRC_MASK | SIM_SOPT2_PLLFLLSEL_MASK);
    SIM->SCGC4 |= SIM_SCGC4_USBOTG_MASK;
    for (volatile uint32_t d = 0; d < 100000; d++) { }

    usb_pll_ok = ((MCG_S & 0x0Cu) == 0x0Cu) ? 1 : 0;

    /* output 64 (host->device), input 64 (device->host) */
    hid = new (hid_storage) USBHID(64, 64, 0x15A2, 0xA010, 0x0100, false);
    hid->connect(false);
}

extern "C" void usb_led_poll(void)
{
    if (hid) usb_configured = hid->configured() ? 1 : 0;
}

extern "C" uint8_t usb_led_read(uint8_t *buf64)
{
    if (!hid || !hid->configured()) return 0;
    HID_REPORT report;
    memset(&report, 0, sizeof(report));
    if (!hid->readNB(&report)) return 0;
    uint8_t n = report.length > 64 ? 64 : (uint8_t)report.length;
    memcpy(buf64, report.data, n);
    usb_rx_reports++;
    return n;
}

extern "C" void usb_led_send_status(uint16_t leds, uint32_t frames)
{
    if (!hid || !hid->configured()) return;
    HID_REPORT report;
    memset(&report, 0, sizeof(report));
    report.data[0] = 'S';
    report.data[1] = 'L';
    report.data[2] = 8;                 /* versi protokol */
    report.data[3] = usb_configured;
    report.data[4] = (uint8_t)(leds & 0xFF);
    report.data[5] = (uint8_t)(leds >> 8);
    report.data[6] = (uint8_t)(frames & 0xFF);
    report.data[7] = (uint8_t)((frames >> 8) & 0xFF);
    report.data[8] = (uint8_t)((frames >> 16) & 0xFF);
    report.data[9] = (uint8_t)((frames >> 24) & 0xFF);
    report.data[10] = (uint8_t)(usb_rx_reports & 0xFF);
    report.data[11] = (uint8_t)((usb_rx_reports >> 8) & 0xFF);
    report.data[12] = (uint8_t)((usb_rx_reports >> 16) & 0xFF);
    report.data[13] = (uint8_t)((usb_rx_reports >> 24) & 0xFF);
    report.length = 64;
    hid->sendNB(&report);
}
