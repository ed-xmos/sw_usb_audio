cmake_minimum_required(VERSION 3.21)
include($ENV{XMOS_CMAKE_PATH}/xcommon.cmake)
project(app_usb_aud_xk_evk_xu316_ua_new)

# USB Audio 2.0 for the XK-EVK-XU316 using the C (lib_xcore) lib_xua API:
# configuration in a struct, USB device composed from functions, own main.

set(APP_HW_TARGET XK-EVK-XU316)
include(${CMAKE_CURRENT_LIST_DIR}/../deps.cmake)

set(APP_FLAGS ${EXTRA_BUILD_FLAGS} -fcomment-asm
                                   -Wall
                                   -O3
                                   -report
                                   -lquadflash
                                   -g
                                   -fxscope
                                   -DBOARD_SUPPORT_BOARD=XK_EVK_XU316)

# Async, I2S master, 2 in / 2 out, up to 192kHz. USB buffering in two threads.
set(APP_COMPILER_FLAGS_2AMi2o2 ${APP_FLAGS})

# As above with the USB buffering in a single thread, limited to 96kHz
set(APP_COMPILER_FLAGS_2AMi2o2_lite ${APP_FLAGS} -DAPP_SINGLE_THREAD_BUFFER=1)

# 10 channels each way at up to 192kHz (1000 byte packets). USB channels 1-2
# go to the codec, 3-10 are carried end to end. High-speed only.
set(APP_COMPILER_FLAGS_10AMi10o10 ${APP_FLAGS} -DAPP_USB_CHANS=10)

# USB Audio Class 1.0 (full-speed), 2 in / 2 out, 44.1/48kHz
set(APP_COMPILER_FLAGS_1AMi2o2 ${APP_FLAGS} -DAPP_UAC1=1)

set(APP_INCLUDES src)
set(XMOS_SANDBOX_DIR ${CMAKE_CURRENT_LIST_DIR}/../..)

XMOS_REGISTER_APP()
