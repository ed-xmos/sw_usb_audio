// Copyright 2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.
/**
 * @file main.xc
 * @brief Tile topology only: which task runs where, and the channels between
 *        them. All application logic is in app.c.
 *
 *   tile[0]: XUD | Endpoint 0 | USB buffer (2 threads) | DFU server | codec I2C
 *   tile[1]: I2S audio hub
 */
#include <platform.h>
#include <xscope.h>
#include "dfu_usb_server.h"
#include "xk_evk_xu316/board.h"
#include "app.h"

void xscope_user_init()
{
    xscope_register(0, 0, "", 0, "");
    xscope_config_io(XSCOPE_IO_BASIC);
}

int main()
{
    chan c_ep_out[APP_EP_COUNT_OUT];
    chan c_ep_in[APP_EP_COUNT_IN];
    chan c_sof;
    chan c_stream_ctl;      /* Endpoint 0 -> USB buffer: rate / stream changes */
    chan c_audio;           /* USB buffer <-> audio hub: samples */
    chan c_board;           /* Audio hub -> codec I2C on tile 0 */
    interface i_dfu dfu;

    par
    {
        on tile[0]:
        par
        {
            [[distribute]] dfu_usb_server(dfu);
            app_xud(c_ep_out, APP_EP_COUNT_OUT, c_ep_in, APP_EP_COUNT_IN, c_sof);
            app_usb_buffer(c_ep_out[APP_EP_OUT_AUDIO], c_ep_in[APP_EP_IN_AUDIO],
                           c_ep_in[APP_EP_IN_FEEDBACK], c_sof, c_stream_ctl, c_audio);
            app_endpoint0(c_ep_out[0], c_ep_in[0], c_stream_ctl, dfu);
            xk_evk_xu316_AudioHwRemote(c_board);
        }

        on tile[1]: app_audio(c_audio, c_board);
    }
    return 0;
}
