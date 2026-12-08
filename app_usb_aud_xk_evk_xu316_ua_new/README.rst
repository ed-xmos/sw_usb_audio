app_usb_aud_xk_evk_xu316_ua_new
===============================

USB Audio 2.0 device for the XK-EVK-XU316 written against the C (lib_xcore)
lib_xua API on the ``feature/c_rewrite`` branch of lib_xua.

Compared with ``app_usb_aud_xk_evk_xu316`` everything the application
configures is in ``src/app.c`` instead of ``xua_conf.h`` defines:

* ``app_config`` - an ``xua_config_t``: channels, buffering, sync mode and
  feedback source, sample rates and MCLKs, I2S format, codec callbacks.
* ``uac2_config`` - what the host sees: channel counts, stream formats
  (alternate settings), terminal types, names, volume range.
* ``runtime_device`` / ``dfu_device`` - the USB device composed of functions
  (UAC2 audio + DFU). Adding e.g. a vendor control interface is a matter of
  appending another ``xua_usb_function_t`` to the list.

``src/main.xc`` only describes the tile topology. ``src/xua_conf.h`` keeps the
few build-time values the libraries still need (USB tile, DFU flash/PID).

Build configurations
--------------------

``2AMi2o2``
    Asynchronous, I2S master, 2 in / 2 out, 44.1-192 kHz, 16/24-bit.
    USB buffering in two threads.

``2AMi2o2_lite``
    As above with the USB buffering in a single thread (one thread fewer),
    limited to 44.1-96 kHz.

``1AMi2o2``
    USB Audio Class 1.0 (full-speed), 2 in / 2 out, 44.1/48 kHz, 24-bit.
    Shows the UAC1 function in place of the UAC2 one.

``10AMi10o10``
    10 USB channels each way at 44.1-192 kHz (1000-byte packets every
    125 us). USB channels 1-2 go to the codec; 3-10 are carried end to end
    (silence to the host, discarded from the host). High-speed only. Test with
    ``ACTIVE=2 run_smoke.sh <card> 10 --loopback``.

Building and testing
--------------------

::

    cmake -G "Unix Makefiles" -B build
    xmake -C build
    xrun bin/2AMi2o2/app_usb_aud_xk_evk_xu316_ua_new_2AMi2o2.xe

With headphone output looped back to the line input,
``lib_xua/tests/hw_smoke/run_smoke.sh <card> 2 --loopback`` checks every rate
and format (about -71 dB THD+N on this board), the volume controls and the
feedback.
