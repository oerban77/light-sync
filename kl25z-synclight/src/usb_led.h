/* usb_led.h - USB HID vendor (64 byte IN/OUT) untuk SyncLight.
 * VID 0x15A2 / PID 0xA010, produk "KL25Z SyncLight".
 * Protokol report OUT (host -> KL25Z), 64 byte:
 *   cmd 0x01 frame chunk: [1]=seq [2..3]=offset LE [4]=panjang data
 *                         [5]=flags (bit0=PUSH/tampilkan) [6..]=RGB
 *   cmd 0x02 config:      [1..2]=jumlah LED LE [3]=brightness
 *   cmd 0x03 tes pola merah/hijau/biru
 *   cmd 0x04 semua LED mati
 * Report IN (KL25Z -> host): 'S','L',versi,configured,leds LE,frame LE32
 */
#ifndef USB_LED_H
#define USB_LED_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

extern volatile uint8_t usb_configured;
extern volatile uint8_t usb_pll_ok;

void usb_led_init(void);
void usb_led_poll(void);
/* Baca satu report OUT bila ada; kembalikan panjangnya, 0 bila tidak ada. */
uint8_t usb_led_read(uint8_t *buf64);
void usb_led_send_status(uint16_t leds, uint32_t frames);
extern volatile uint32_t usb_rx_reports;

#ifdef __cplusplus
}
#endif

#endif
