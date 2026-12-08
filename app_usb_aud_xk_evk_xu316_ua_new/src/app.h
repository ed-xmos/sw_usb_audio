// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
/**
 * @file app.h
 * @brief Entry points called from main.xc. Everything except the tile
 *        topology is written in C (app.c).
 */
#ifndef APP_H
#define APP_H

#include <xccompat.h>

/* USB endpoint numbers. The UAC2 function allocates its endpoints in this
 * order (OUT data, IN data, IN feedback) starting from 1. */
#define APP_EP_COUNT_OUT        (2)     /* 0: control, 1: audio */
#define APP_EP_COUNT_IN         (3)     /* 0: control, 1: audio, 2: feedback */
#define APP_EP_OUT_AUDIO        (1)
#define APP_EP_IN_AUDIO         (1)
#define APP_EP_IN_FEEDBACK      (2)

#ifdef __XC__
#include "dfu_interface.h"
#endif

/** XUD: the USB device layer. */
void app_xud(chanend c_ep_out[], unsigned n_out, chanend c_ep_in[], unsigned n_in, chanend c_sof);

/** USB audio buffering (one or two threads). */
void app_usb_buffer(chanend c_ep_out, chanend c_ep_in, chanend c_ep_fb, chanend c_sof,
                    chanend c_stream_ctl, chanend c_audio);

/** Endpoint 0: descriptors and control requests. */
#ifdef __XC__
void app_endpoint0(chanend c_ep0_out, chanend c_ep0_in, chanend c_stream_ctl,
                   client interface i_dfu dfu);
#else
void app_endpoint0(chanend c_ep0_out, chanend c_ep0_in, chanend c_stream_ctl, unsigned dfu);
#endif

/** I2S audio hub (tile 1). @p c_board talks to the I2C task on tile 0. */
void app_audio(chanend c_audio, chanend c_board);

#endif /* APP_H */
