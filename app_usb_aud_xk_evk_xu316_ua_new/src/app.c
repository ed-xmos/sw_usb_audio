// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
/**
 * @file app.c
 * @brief XK-EVK-XU316 USB Audio 2.0 device using the C lib_xua API.
 *
 * Everything that configures the device is in this file:
 *   - app_config:   audio / buffering / clocking / I2S settings
 *   - uac2_config:  what the host sees (channels, formats, rates, names)
 *   - device:       the USB device, composed of a UAC2 and a DFU function
 */
#include <stdbool.h>
#include <stdint.h>
#include <xs1.h>
#include <xcore/assert.h>

#include "xud.h"
#include "xua_config.h"
#include "xua_buffer.h"
#include "xua_audiohub.h"
#include "xua_usb_device.h"
#include "xua_uac2_function.h"
#include "xua_uac1_function.h"
#include "xua_dfu_function.h"
#include "xua_ep0.h"
#include "xk_evk_xu316/board.h"
#include "app.h"

/* APP_UAC1: USB Audio Class 1.0, full-speed, 44.1/48kHz (else UAC2) */
#ifndef APP_UAC1
#define APP_UAC1                    (0)
#endif

#ifndef APP_SINGLE_THREAD_BUFFER
#define APP_SINGLE_THREAD_BUFFER    (0)
#endif

/* ------------------------------------------------------------ sizing */

/* USB channels each way. The board has one stereo DAC and ADC: USB channels
 * 1-2 go to/come from the codec, any others are carried end to end over USB
 * (silence to the host, discarded from the host). */
#ifndef APP_USB_CHANS
#define APP_USB_CHANS   (2)
#endif
#define CHANS_OUT       APP_USB_CHANS
#define CHANS_IN        APP_USB_CHANS
#if APP_UAC1
#define MAX_RATE        (48000)     /* UAC1 is full-speed only */
#elif APP_SINGLE_THREAD_BUFFER
#define MAX_RATE        (96000)     /* Single-thread buffer keeps up to 96kHz on this board */
#else
#define MAX_RATE        (192000)
#endif
#define MAX_RATE_FS     (48000)
#define MAX_SUBSLOT     (4)

/* Largest isochronous packet: one extra sample per (micro)frame of headroom */
#define PKT_BYTES(rate, fps, chans)     ((((rate) + (fps) - 1) / (fps) + 1) * (chans) * MAX_SUBSLOT)
#define MAX(a, b)                       ((a) > (b) ? (a) : (b))
#define MAX_PKT_OUT     MAX(PKT_BYTES(MAX_RATE, 8000, CHANS_OUT), PKT_BYTES(MAX_RATE_FS, 1000, CHANS_OUT))
#define MAX_PKT_IN      MAX(PKT_BYTES(MAX_RATE, 8000, CHANS_IN), PKT_BYTES(MAX_RATE_FS, 1000, CHANS_IN))

/* ------------------------------------------------------------ board hooks */

XUA_HW_HOOK static void board_init(void)
{
    /* MCLK comes from the application PLL (clock.mclk_from_app_pll) */
    const xk_evk_xu316_config_t board_cfg = {.default_mclk = 0};
    xk_evk_xu316_AudioHwInit(&board_cfg);
}

XUA_HW_CONFIG_HOOK static void board_config(unsigned rate, unsigned mclk, unsigned dsd_mode,
                                            unsigned dac_res, unsigned adc_res)
{
    (void)mclk;
    xk_evk_xu316_AudioHwConfig(rate, 0, dsd_mode, dac_res, adc_res);
}

/* ------------------------------------------------------------ configuration */

static const xua_config_t app_config = {
    .usb = {
        .chans_out = CHANS_OUT,
        .chans_in = CHANS_IN,
        .sync_mode = XUA_SYNC_ASYNC,
        .feedback_source = XUA_FEEDBACK_FRAME_TIMING,   /* No MCLK on tile 0 on this board */
        .high_speed = !APP_UAC1,
        .uac1 = APP_UAC1,
        .out_prefill_pkts = 2,
        .out_max_pkts = 6,                      /* Bound OUT latency if the audio side stalls */
        .in_start_pkts = 2,
        .in_max_pkts = 4,
        .max_pkt_bytes_out = MAX_PKT_OUT,
        .max_pkt_bytes_in = MAX_PKT_IN,
        .volume_out = true,
        .volume_in = true,
        .single_thread_buffer = APP_SINGLE_THREAD_BUFFER,
    },
    .clock = {
        .default_rate = 48000,
        .min_rate = 44100,
        .max_rate = MAX_RATE,
        .mclk_44k1 = 512 * 44100,
        .mclk_48k = 512 * 48000,
        .mclk_from_app_pll = true,
    },
    .i2s = {
        .master = true,
        .format = XUA_PCM_I2S,
        .slot_bits = 32,
        .slots_per_frame = 2,
        .dac_chans = 2,
        .adc_chans = 2,
    },
    .hw = {
        .init = board_init,
        .config = board_config,
    },
};

#define CHANNEL_NAMES {"Analogue 1", "Analogue 2", "Digital 3", "Digital 4", "Digital 5", \
                       "Digital 6", "Digital 7", "Digital 8", "Digital 9", "Digital 10"}
_Static_assert(APP_USB_CHANS <= 10, "Extend CHANNEL_NAMES");

#if !APP_UAC1
static const xua_uac2_config_t uac2_config = {
    .out = {
        .chans = CHANS_OUT,
        .n_formats = 2,
        .formats = {{4, 24}, {2, 16}},
        .channel_config = 0x3,                  /* Front left, front right */
        .terminal_type = 0x0301,                /* Speaker */
        .volume = true,
        .interface_name = "XMOS xCORE UA new",
        .terminal_name = "XMOS xCORE UA new",
        .channel_names = CHANNEL_NAMES,
    },
    .in = {
        .chans = CHANS_IN,
        .n_formats = 1,
        .formats = {{4, 24}},
        .terminal_type = 0x0201,                /* Microphone */
        .volume = true,
        .interface_name = "XMOS xCORE UA new",
        .terminal_name = "XMOS xCORE UA new",
        .channel_names = CHANNEL_NAMES,
    },
    .min_rate = 44100,
    .max_rate = MAX_RATE,
    .max_rate_fs = MAX_RATE_FS,
    .default_rate = 48000,
    .async = true,
    .feedback_ep = true,
    .function_name = "XMOS xCORE UA new",
    .clock_selector_name = "XMOS Clock Selector",
    .clock_source_name = "XMOS Internal Clock",
    .vol_min = 0x8100,                          /* -127 dB */
    .vol_max = 0x0000,                          /* 0 dB */
    .vol_res = 0x0100,                          /* 1 dB */
};
#endif

#define VID                 (0x20B1)
#define PID                 (APP_UAC1 ? 0x0019 : 0x0018)
#define PID_DFU             (APP_UAC1 ? 0xD019 : 0xD018)
#define DFU_WINUSB_GUID     "{89C14132-D389-4FF7-944E-2E33379BB59D}"
#define MSOS_VENDOR_CODE    (0x20)

#if APP_UAC1
/* UAC1 variant: full-speed, 3-byte samples, discrete rates */
static const xua_uac1_config_t uac1_config = {
    .out = {
        .chans = CHANS_OUT,
        .n_formats = 1,
        .formats = {{3, 24}},
        .channel_config = 0x3,
        .terminal_type = 0x0301,                /* Speaker */
        .volume = true,
        .interface_name = "XMOS xCORE UA new (UAC1)",
        .terminal_name = "XMOS xCORE UA new (UAC1)",
        .channel_names = CHANNEL_NAMES,
    },
    .in = {
        .chans = CHANS_IN,
        .n_formats = 1,
        .formats = {{3, 24}},
        .channel_config = 0x3,
        .terminal_type = 0x0201,                /* Microphone */
        .volume = true,
        .interface_name = "XMOS xCORE UA new (UAC1)",
        .terminal_name = "XMOS xCORE UA new (UAC1)",
        .channel_names = CHANNEL_NAMES,
    },
    .min_rate = 44100,
    .max_rate = 48000,
    .default_rate = 48000,
    .async = true,
    .feedback_ep = true,
    .function_name = "XMOS xCORE UA new (UAC1)",
    .vol_min = 0x8100,
    .vol_max = 0x0000,
    .vol_res = 0x0100,
};
static xua_uac1_function_t audio;
#else
static xua_uac2_function_t audio;
#endif
static xua_dfu_function_t dfu_runtime;      /* Alongside audio in normal operation */
static xua_dfu_function_t dfu_mode;         /* On its own once in DFU mode */

static xua_usb_function_t *const runtime_functions[] = {&audio.fn, &dfu_runtime.fn};
static xua_usb_function_t *const dfu_mode_functions[] = {&dfu_mode.fn};

static const xua_usb_device_config_t runtime_device = {
    .vid = VID, .pid = PID, .bcd_device = 0x0100,
    .manufacturer = "XMOS", .product = "XMOS xCORE UA new",
    .max_power_ma = 500,
    .misc_class = !APP_UAC1,                    /* UAC2 uses an IAD; UAC1 does not */
    .msos_vendor_code = MSOS_VENDOR_CODE,
    .functions = runtime_functions,
    .n_functions = 2,
};

static const xua_usb_device_config_t dfu_device = {
    .vid = VID, .pid = PID_DFU, .bcd_device = 0x0100,
    .manufacturer = "XMOS", .product = "XMOS xCORE UA new",
    .max_power_ma = 500,
    .msos_vendor_code = MSOS_VENDOR_CODE,
    .functions = dfu_mode_functions,
    .n_functions = 1,
};

/* Buffer memory; vol_out / vol_in are shared with the UAC2 feature units */
XUA_BUFFER_MEM_DECLARE(buffer_mem, CHANS_OUT, CHANS_IN, MAX_PKT_OUT, MAX_PKT_IN);

/* ------------------------------------------------------------ tile 0 */

void app_xud(chanend c_ep_out[], unsigned n_out, chanend c_ep_in[], unsigned n_in, chanend c_sof)
{
    static XUD_EpType types_out[APP_EP_COUNT_OUT] = {
        XUD_EPTYPE_CTL | XUD_STATUS_ENABLE,     /* Control */
        XUD_EPTYPE_ISO,                         /* Audio OUT */
    };
    static XUD_EpType types_in[APP_EP_COUNT_IN] = {
        XUD_EPTYPE_CTL | XUD_STATUS_ENABLE,     /* Control */
        XUD_EPTYPE_ISO,                         /* Audio IN */
        XUD_EPTYPE_ISO,                         /* Feedback */
    };
    XUD_Main(c_ep_out, n_out, c_ep_in, n_in, c_sof, types_out, types_in, APP_UAC1 ? XUD_SPEED_FS : XUD_SPEED_HS, XUD_PWR_BUS);
}

void app_usb_buffer(chanend c_ep_out, chanend c_ep_in, chanend c_ep_fb, chanend c_sof,
                    chanend c_stream_ctl, chanend c_audio)
{
    const xua_buffer_conn_t conn = {
        .c_ep_out = c_ep_out,
        .c_ep_in = c_ep_in,
        .c_ep_fb = c_ep_fb,
        .c_sof = c_sof,
        .c_ep0 = c_stream_ctl,
        .c_audio = c_audio,
    };
    xua_buffer_task(&app_config, &buffer_mem, &conn);
}

void app_endpoint0(chanend c_ep0_out, chanend c_ep0_in, chanend c_stream_ctl, unsigned dfu)
{
#if APP_UAC1
    xua_uac1_function_init(&audio, &uac1_config, c_stream_ctl, buffer_mem.vol_out, buffer_mem.vol_in);
#else
    xua_uac2_function_init(&audio, &uac2_config, c_stream_ctl, buffer_mem.vol_out, buffer_mem.vol_in);
#endif
    xua_dfu_function_init(&dfu_runtime, "XMOS DFU", DFU_WINUSB_GUID, c_stream_ctl, dfu, false);
    xua_dfu_function_init(&dfu_mode, "XMOS DFU", DFU_WINUSB_GUID, 0, dfu, true);

    const xua_ep0_config_t ep0_config = {
        .runtime = &runtime_device,
        .dfu_mode = &dfu_device,
        .dfu_interface = dfu,
    };
    xua_ep0_task(&ep0_config, c_ep0_out, c_ep0_in);
}

/* ------------------------------------------------------------ tile 1 */

void app_audio(chanend c_audio, chanend c_board)
{
    static const xua_i2s_resources_t i2s = {
        .p_mclk = XS1_PORT_1D,
        .p_bclk = XS1_PORT_1C,
        .p_lrclk = XS1_PORT_1B,
        .p_dac = {XS1_PORT_1A},
        .p_adc = {XS1_PORT_1N},
        .clk_bclk = XS1_CLKBLK_3,
    };

    xk_evk_xu316_AudioHwChanInit(c_board);      /* Codec I2C is on tile 0 */
    xua_audiohub_task(&app_config, &i2s, c_audio);
}
