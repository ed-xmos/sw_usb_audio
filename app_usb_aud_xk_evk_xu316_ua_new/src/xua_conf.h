// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
/**
 * @file xua_conf.h
 * @brief Build-time settings still read by the libraries.
 *
 * Run-time behaviour is configured in app.c. This file only carries what
 * lib_xud (USB tile), lib_dfu (flash, DFU PID) and the remaining build-time
 * parts of lib_xua need. Keep the channel counts in step with app.c.
 */
#ifndef XUA_CONF_H
#define XUA_CONF_H

/* This application supplies its own main */
#define EXCLUDE_USB_AUDIO_MAIN  (1)

#define XUA_XUD_TILE_NUM        (0)
#define XUA_AUDIO_IO_TILE_NUM   (1)

#ifndef APP_USB_CHANS
#define APP_USB_CHANS           (2)
#endif
#define NUM_USB_CHAN_OUT        APP_USB_CHANS
#define NUM_USB_CHAN_IN         APP_USB_CHANS
#define I2S_CHANS_DAC           (2)
#define I2S_CHANS_ADC           (2)
#define MIN_FREQ                (44100)
#define MAX_FREQ                (192000)
#define MCLK_441                (512 * 44100)
#define MCLK_48                 (512 * 48000)

#define VENDOR_ID               (0x20B1)
#define PID_AUDIO_2             (0x0018)
#define DFU_PID                 (0xD018)

/* Flash on the XK-EVK-XU316, for DFU */
#define FL_QUADDEVICE_AT25FF321A \
{ \
    0,                      /* UNKNOWN */ \
    256,                    /* page size */ \
    16384,                  /* num pages */ \
    3,                      /* address size */ \
    3,                      /* log2 clock divider */ \
    0x9F,                   /* QSPI_RDID */ \
    0,                      /* id dummy bytes */ \
    3,                      /* id size in bytes */ \
    0x1F4708,               /* device id */ \
    0x20,                   /* QSPI_SE */ \
    4096,                   /* Sector erase is always 4KB */ \
    0x06,                   /* QSPI_WREN */ \
    0x04,                   /* QSPI_WRDI */ \
    PROT_TYPE_SR,           /* Protection via SR */ \
    {{0x3C,0x00},{0,0}},    /* QSPI_SP, QSPI_SU */ \
    0x02,                   /* QSPI_PP */ \
    0xEB,                   /* QSPI_READ_FAST */ \
    1,                      /* 1 read dummy byte */ \
    SECTOR_LAYOUT_REGULAR,  /* mad sectors */ \
    {4096,{0,{0}}},         /* regular sector sizes */ \
    0x05,                   /* QSPI_RDSR */ \
    0x01,                   /* QSPI_WRSR */ \
    0x01,                   /* QSPI_WIP_BIT_MASK */ \
}
#define DFU_FLASH_DEVICE FL_QUADDEVICE_AT25FF321A

#endif /* XUA_CONF_H */
