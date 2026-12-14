/* MKL25Z4.h — SHIM CMSIS minimal untuk port bare-metal mbed USBDevice.
 * Hanya berisi yang dipakai USBHAL_KL25Z.cpp: struct USB0, SIM,
 * NVIC, mask register, dan USB0_IRQn. Alamat/offset dari KL25
 * Sub-Family Reference Manual Rev.3 (sama dengan usb_hid.h lama).
 * BUKAN file CMSIS asli — jangan timpa dengan CMSIS penuh tanpa cek.
 */
#ifndef MKL25Z4_H
#define MKL25Z4_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---------- NVIC (Cortex-M0+, base 0xE000E100) ---------- */
typedef int32_t IRQn_Type;

typedef struct {
    volatile uint32_t ISER[8];
    uint32_t RESERVED0[24];
    volatile uint32_t ICER[8];
    uint32_t RESERVED1[24];
    volatile uint32_t ISPR[8];
    uint32_t RESERVED2[24];
    volatile uint32_t ICPR[8];
    uint32_t RESERVED3[24];
    volatile uint32_t IABR[8];
    uint32_t RESERVED4[56];
    volatile uint8_t  IP[240];
    uint32_t RESERVED5[644];
    volatile uint32_t STIR;
} NVIC_Type;

#define NVIC ((NVIC_Type *)0xE000E100u)

#define USB0_IRQn 24

static inline void NVIC_EnableIRQ(IRQn_Type IRQn)
{
    NVIC->ISER[((uint32_t)IRQn) >> 5] = (1u << (((uint32_t)IRQn) & 0x1Fu));
}

static inline void NVIC_DisableIRQ(IRQn_Type IRQn)
{
    NVIC->ICER[((uint32_t)IRQn) >> 5] = (1u << (((uint32_t)IRQn) & 0x1Fu));
}

/* Vector table proyek ini ada di FLASH (startup_MKL25Z.s) dan IRQ 24
 * sudah menunjuk USB0_IRQHandler — tidak ada relokasi VTOR ke RAM,
 * jadi SetVector adalah no-op. */
static inline void NVIC_SetVector(IRQn_Type IRQn, uint32_t vector)
{
    (void)IRQn;
    (void)vector;
}

static inline void __enable_irq(void)
{
    __asm volatile ("cpsie i" : : : "memory");
}

static inline void __disable_irq(void)
{
    __asm volatile ("cpsid i" : : : "memory");
}

/* ---------- SIM (SOPT1 base 0x40047000, SOPT2/SCGC di 0x40048000) ---------- */
typedef struct {
    volatile uint32_t SOPT1;     /* 0x40047000 */
    volatile uint32_t SOPT1CFG;  /* 0x40047004 */
    uint8_t RESERVED_0[4092];    /* 0x40047008..0x40048003 */
    volatile uint32_t SOPT2;     /* 0x40048004 */
    uint8_t RESERVED_1[44];      /* 0x40048008..0x40048033 */
    volatile uint32_t SCGC4;     /* 0x40048034 */
} SIM_Type;

#define SIM ((SIM_Type *)0x40047000u)

#define SIM_SOPT1_USBREGEN_MASK  (1u << 31)
#define SIM_SOPT1CFG_URWE_MASK   (1u << 24)
#define SIM_SOPT2_USBSRC_MASK    (1u << 18)
#define SIM_SOPT2_PLLFLLSEL_MASK (1u << 16)
#define SIM_SOPT2_PLLFLLSEL_SHIFT (16u)
#define SIM_SCGC4_USBOTG_MASK    (1u << 18)

/* ---------- USB0 (base 0x40072000) ----------
 * Register 8-bit dengan stride 4 byte (lihat KL25 RM §35.3). */
typedef struct {
    volatile uint8_t ENDPT;
    uint8_t RESERVED[3];
} USB_ENDPOINT_Type;

typedef struct {
    volatile uint8_t PERID;      /* 0x00 */
    uint8_t RESERVED_0[3];
    volatile uint8_t IDCOMP;     /* 0x04 */
    uint8_t RESERVED_1[3];
    volatile uint8_t REV;        /* 0x08 */
    uint8_t RESERVED_2[3];
    volatile uint8_t ADDINFO;    /* 0x0C */
    uint8_t RESERVED_3[3];
    volatile uint8_t OTGISTAT;   /* 0x10 */
    uint8_t RESERVED_4[3];
    volatile uint8_t OTGIC;      /* 0x14 */
    uint8_t RESERVED_5[3];
    volatile uint8_t OTGSTAT;    /* 0x18 */
    uint8_t RESERVED_6[3];
    volatile uint8_t OTGCTL;     /* 0x1C */
    uint8_t RESERVED_7[99];      /* 0x1D..0x7F — v46 FIX: dulu [96]
     * sehingga ISTAT jatuh di 0x7D (3 byte terlalu rendah) dan
     * SEMUA register USB sesudahnya (INTEN/CTL/CONTROL/USBTRC0/
     * BDTPAGE) ditulis ke alamat salah — terbukti di disassembly
     * v45: connect() tulis CTL ke 0x40072091 (harusnya 0x94) dan
     * CONTROL ke 0x40072105 (harusnya 0x108). Itu sebabnya pull-up
     * tidak pernah aktif dan device tidak terdeteksi. */
    volatile uint8_t ISTAT;      /* 0x80 */
    uint8_t RESERVED_8[3];
    volatile uint8_t INTEN;      /* 0x84 */
    uint8_t RESERVED_9[3];
    volatile uint8_t ERRSTAT;    /* 0x88 */
    uint8_t RESERVED_10[3];
    volatile uint8_t ERREN;      /* 0x8C */
    uint8_t RESERVED_11[3];
    volatile uint8_t STAT;       /* 0x90 */
    uint8_t RESERVED_12[3];
    volatile uint8_t CTL;        /* 0x94 */
    uint8_t RESERVED_13[3];
    volatile uint8_t ADDR;       /* 0x98 */
    uint8_t RESERVED_14[3];
    volatile uint8_t BDTPAGE1;   /* 0x9C */
    uint8_t RESERVED_15[3];
    volatile uint8_t FRMNUML;    /* 0xA0 */
    uint8_t RESERVED_16[3];
    volatile uint8_t FRMNUMH;    /* 0xA4 */
    uint8_t RESERVED_17[3];
    volatile uint8_t TOKEN;      /* 0xA8 */
    uint8_t RESERVED_18[3];
    volatile uint8_t SOFTHLD;    /* 0xAC */
    uint8_t RESERVED_19[3];
    volatile uint8_t BDTPAGE2;   /* 0xB0 */
    uint8_t RESERVED_20[3];
    volatile uint8_t BDTPAGE3;   /* 0xB4 */
    uint8_t RESERVED_21[3];
    uint8_t RESERVED_22[8];      /* 0xB8..0xBF */
    USB_ENDPOINT_Type ENDPOINT[16]; /* 0xC0..0xFF */
    volatile uint8_t USBCTRL;    /* 0x100 */
    uint8_t RESERVED_23[3];
    volatile uint8_t OBSERVE;    /* 0x104 */
    uint8_t RESERVED_24[3];
    volatile uint8_t CONTROL;    /* 0x108 */
    uint8_t RESERVED_25[3];
    volatile uint8_t USBTRC0;    /* 0x10C */
} USB_Type;

#define USB0 ((USB_Type *)0x40072000u)

/* ISTAT / INTEN */
#define USB_ISTAT_USBRST_MASK  (1u << 0)
#define USB_ISTAT_ERROR_MASK   (1u << 1)
#define USB_ISTAT_SOFTOK_MASK  (1u << 2)
#define USB_ISTAT_TOKDNE_MASK  (1u << 3)
#define USB_ISTAT_SLEEP_MASK   (1u << 4)
#define USB_ISTAT_RESUME_MASK  (1u << 5)
#define USB_ISTAT_STALL_MASK   (1u << 7)
#define USB_INTEN_USBRSTEN_MASK  (1u << 0)
#define USB_INTEN_ERROREN_MASK   (1u << 1)
#define USB_INTEN_SOFTOKEN_MASK  (1u << 2)
#define USB_INTEN_TOKDNEEN_MASK  (1u << 3)
#define USB_INTEN_SLEEPEN_MASK   (1u << 4)
#define USB_INTEN_RESUMEEN_MASK  (1u << 5)
#define USB_INTEN_STALLEN_MASK   (1u << 7)
/* CTL */
#define USB_CTL_USBENSOFEN_MASK        (1u << 0)
#define USB_CTL_ODDRST_MASK            (1u << 1)
#define USB_CTL_RESUME_MASK            (1u << 2)
#define USB_CTL_HOSTMODEEN_MASK        (1u << 3)
#define USB_CTL_RESET_MASK             (1u << 4)
#define USB_CTL_TXSUSPENDTOKENBUSY_MASK (1u << 5)
#define USB_CTL_SE0_MASK               (1u << 6)
#define USB_CTL_JSTATE_MASK            (1u << 7)
/* USBCTRL */
#define USB_USBCTRL_PDE_MASK   (1u << 6)
#define USB_USBCTRL_SUSP_MASK  (1u << 7)
/* CONTROL */
#define USB_CONTROL_DPPULLUPNONOTG_MASK (1u << 4)
/* ENDPT */
#define USB_ENDPT_EPHSHK_MASK   (1u << 0)
#define USB_ENDPT_EPSTALL_MASK  (1u << 1)
#define USB_ENDPT_EPTXEN_MASK   (1u << 2)
#define USB_ENDPT_EPRXEN_MASK   (1u << 3)
#define USB_ENDPT_EPCTLDIS_MASK (1u << 4)
/* USBTRC0 */
#define USB_USBTRC0_USBRESET_MASK (1u << 7)

#ifdef __cplusplus
}
#endif

#endif /* MKL25Z4_H */
