/**
 * @file    gpio.c
 * @brief
 *
 * DAPLink Interface Firmware
 * Copyright (c) 2009-2016, ARM Limited, All Rights Reserved
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the "License"); you may
 * not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "hc32f4xx.h"
#include "DAP_config.h"
#include "gpio.h"
#include "daplink.h"
#include "util.h"

static void busy_wait(uint32_t cycles)
{
    volatile uint32_t i;
    i = cycles;

    while (i > 0) {
        i--;
    }
}


void gpio_init(void)
{
    volatile uint16_t *POSRx;
    volatile uint16_t *PCRx;

    /* Register write enable for some required peripherals. */
    WRITE_REG16(CM_GPIO->PWPR, GPIO_REG_UNLOCK_KEY);

    /* Configure Runing LED */
    POSRx = &POSR_REG(RUNNING_LED_PORT);
    SET_REG_BIT(*POSRx, RUNNING_LED_PIN);
    PCRx = &PCR_REG(RUNNING_LED_PORT, RUNNING_LED_Bit);
    WRITE_REG16(*PCRx, GPIO_PCR_DRV | GPIO_PCR_POUTE | GPIO_PCR_POUT);
    
    /* Configure Connected LED */
    POSRx = &POSR_REG(CONNECTED_LED_PORT);
    SET_REG_BIT(*POSRx, CONNECTED_LED_PIN);
    PCRx = &PCR_REG(CONNECTED_LED_PORT, CONNECTED_LED_PIN_Bit);
    WRITE_REG16(*PCRx, GPIO_PCR_DRV | GPIO_PCR_POUTE | GPIO_PCR_POUT);

    /* Configure CDC LED */
    POSRx = &POSR_REG(PIN_CDC_LED_PORT);
    SET_REG_BIT(*POSRx, PIN_CDC_LED);
    PCRx = &PCR_REG(PIN_CDC_LED_PORT, PIN_CDC_LED_Bit);
    WRITE_REG16(*PCRx, GPIO_PCR_DRV | GPIO_PCR_POUTE | GPIO_PCR_POUT);

    /* Configure MSC LED */
    POSRx = &POSR_REG(PIN_MSC_LED_PORT);
    SET_REG_BIT(*POSRx, PIN_MSC_LED);
    PCRx = &PCR_REG(PIN_MSC_LED_PORT, PIN_MSC_LED_Bit);
    WRITE_REG16(*PCRx, GPIO_PCR_DRV | GPIO_PCR_POUTE | GPIO_PCR_POUT); 

    // reset button configured as gpio open drain output with a pullup
    POSRx = &POSR_REG(nRESET_PIN_PORT);
    SET_REG_BIT(*POSRx, nRESET_PIN);
    PCRx = &PCR_REG(nRESET_PIN_PORT, nRESET_PIN_Bit);
    WRITE_REG16(*PCRx, GPIO_PCR_DRV | GPIO_PCR_NOD | GPIO_PCR_POUTE | GPIO_PCR_POUT);

    // UF2 button configured as gpio open drain output with a pullup
    POSRx = &POSR_REG(BOOTUF2_PIN_PORT);
    SET_REG_BIT(*POSRx, BOOTUF2_PIN);
    PCRx = &PCR_REG(BOOTUF2_PIN_PORT, BOOTUF2_PIN_Bit);
    WRITE_REG16(*PCRx, 0x0000); 

    /* Register write protected for some required peripherals. */
    WRITE_REG16(CM_GPIO->PWPR, GPIO_REG_LOCK_KEY);

    // Let the voltage rails stabilize.  This is especailly important
    // during software resets, since the target's 3.3v rail can take
    // 20-50ms to drain.  During this time the target could be driving
    // the reset pin low, causing the bootloader to think the reset
    // button is pressed.
    // Note: With optimization set to -O2 the value 1000000 delays for ~85ms
    busy_wait(1000000);
}

void gpio_set_hid_led(gpio_led_state_t state)
{
    volatile GPIO_REG_TYPE *POx;
    if( state ) {
        // LED is active high
        POx = &POSR_REG(PIN_HID_LED_PORT);
        SET_REG_BIT(*POx, (GPIO_REG_TYPE)PIN_HID_LED);
    } else {
        POx = &PORR_REG(PIN_HID_LED_PORT);
        SET_REG_BIT(*POx, (GPIO_REG_TYPE)PIN_HID_LED);
    }
}

void gpio_set_cdc_led(gpio_led_state_t state)
{
    volatile GPIO_REG_TYPE *POx;
    if( state ) {
        // LED is active high
        POx = &POSR_REG(PIN_CDC_LED_PORT);
        SET_REG_BIT(*POx, (GPIO_REG_TYPE)PIN_CDC_LED);
    } else {
        POx = &PORR_REG(PIN_CDC_LED_PORT);
        SET_REG_BIT(*POx, (GPIO_REG_TYPE)PIN_CDC_LED);
    }
}

void gpio_set_msc_led(gpio_led_state_t state)
{
    volatile GPIO_REG_TYPE *POx;
    if( state ) {
        // LED is active high
        POx = &POSR_REG(PIN_MSC_LED_PORT);
        SET_REG_BIT(*POx, (GPIO_REG_TYPE)PIN_MSC_LED);
    } else {
        POx = &PORR_REG(PIN_MSC_LED_PORT);
        SET_REG_BIT(*POx, (GPIO_REG_TYPE)PIN_MSC_LED);
    }
}

uint8_t gpio_get_reset_btn_no_fwrd(void)
{
    //Button press is high level, realse state is low
    return (READ_REG(PIDR_REG(BOOTUF2_PIN_PORT)) & (BOOTUF2_PIN)) ?  1 : 0;
}

uint8_t gpio_get_reset_btn_fwrd(void)
{
    return 0;
}


uint8_t GPIOGetButtonState(void)
{
    return 0;
}

void target_forward_reset(bool assert_reset)
{
    // Do nothing - reset is forwarded in gpio_get_sw_reset
}

void gpio_set_board_power(bool powerEnabled)
{
}
