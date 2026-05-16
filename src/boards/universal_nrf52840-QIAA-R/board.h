/*
 * The MIT License (MIT)
 *
 * Copyright (c) 2026 Zevatronics
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */

#ifndef _UNIVERSAL_NRF52840_QIAA_R_H
#define _UNIVERSAL_NRF52840_QIAA_R_H

/*------------------------------------------------------------------*/
/* LED
 *------------------------------------------------------------------*/
// USR_LED: single green LED, common-anode to VDD_MCU via R10 (sinks on GPIO low)
#define LEDS_NUMBER          1
#define LED_PRIMARY_PIN      PINNUM(0, 6)
#define LED_STATE_ON         0

// USR_RGB_*: XL-1615 common-anode RGB, each cathode sinks via its series resistor
#define LED_RGB_RED_PIN      PINNUM(0, 8)
#define LED_RGB_GREEN_PIN    PINNUM(1, 9)
#define LED_RGB_BLUE_PIN     PINNUM(0, 12)
#define BOARD_RGB_BRIGHTNESS 0x202020

/*------------------------------------------------------------------*/
/* BUTTON
 *------------------------------------------------------------------*/
// SW1 is wired to nRESET only - no GPIO button. DFU entry via double-tap reset.
#define BUTTON_DFU     PINNUM(0, 18) // RESET pin, not usable as GPIO
#define BUTTON_DFU_OTA PINNUM(0, 19) // no connection
#define BUTTON_PULL    NRF_GPIO_PIN_PULLUP

//--------------------------------------------------------------------+
// BLE OTA
//--------------------------------------------------------------------+
#define BLEDIS_MANUFACTURER "Zevatronics"
#define BLEDIS_MODEL        "Universal nRF Dongle"

//--------------------------------------------------------------------+
// USB
//--------------------------------------------------------------------+

// Shared VID/PID with Adafruit MDK nRF52840 Dongle - bring-up only.
// Assign a unique PID before distributing the hardware.
#define USB_DESC_VID          0x239A
#define USB_DESC_UF2_PID      0x0029
#define USB_DESC_CDC_ONLY_PID 0x0029

#define UF2_PRODUCT_NAME      "Universal nRF Dongle"
#define UF2_VOLUME_LABEL      "UNIVNRFBOOT"
#define UF2_BOARD_ID          "nRF52840-Universal-v1"
#define UF2_INDEX_URL         "https://zevatronics.com/"

#endif // _UNIVERSAL_NRF52840_QIAA_R_H
