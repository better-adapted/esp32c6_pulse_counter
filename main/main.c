/*
 * SPDX-FileCopyrightText: 2023-2024 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Unlicense OR CC0-1.0
 */
/* LP core gpio example

   This example code is in the Public Domain (or CC0 licensed, at your option.)

   Unless required by applicable law or agreed to in writing, this
   software is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR
   CONDITIONS OF ANY KIND, either express or implied.
*/

#include <stdio.h>
#include "esp_sleep.h"
#include "driver/gpio.h"
#include "driver/rtc_io.h"
#include "hal/rtc_io_types.h"
#include "ulp_lp_core.h"
#include "ulp_main.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "ulp_lp_core.h"
#include "ulp_main.h"
#include "lp_core_uart.h"


extern const uint8_t ulp_main_bin_start[] asm("_binary_ulp_main_bin_start");
extern const uint8_t ulp_main_bin_end[]   asm("_binary_ulp_main_bin_end");

static void init_ulp_program(void);


#define GPIO_LP_TX			5

#define WAKEUP_PIN_RIGHT	3
//#define WAKEUP_PIN_LEFT		2

void app_main(void)
{
    /* If user is using USB-serial-jtag then idf monitor needs some time to
    *  re-connect to the USB port. We wait 1 sec here to allow for it to make the reconnection
    *  before we print anything. Otherwise the chip will go back to sleep again before the user
    *  has time to monitor any output.
    */
    vTaskDelay(pdMS_TO_TICKS(1000));

    /* Initialize selected GPIO as RTC IO, enable input, disable pullup and pulldown */
#ifdef WAKEUP_PIN_LEFT    
    rtc_gpio_init(WAKEUP_PIN_LEFT);
    rtc_gpio_set_direction(WAKEUP_PIN_LEFT, RTC_GPIO_MODE_INPUT_ONLY);
    rtc_gpio_pulldown_dis(WAKEUP_PIN_LEFT);
    rtc_gpio_pullup_dis(WAKEUP_PIN_LEFT);
#endif    

    rtc_gpio_init(WAKEUP_PIN_RIGHT);
    rtc_gpio_set_direction(WAKEUP_PIN_RIGHT, RTC_GPIO_MODE_INPUT_ONLY);
    rtc_gpio_pulldown_dis(WAKEUP_PIN_RIGHT);
    rtc_gpio_pullup_dis(WAKEUP_PIN_RIGHT);

#ifdef  GPIO_LP_TX
    rtc_gpio_init(GPIO_LP_TX);
    rtc_gpio_set_direction(GPIO_LP_TX, RTC_GPIO_MODE_OUTPUT_ONLY);
    rtc_gpio_set_level(GPIO_LP_TX,1);
#endif    

    esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
    /* not a wakeup from ULP, load the firmware */
    if (cause != ESP_SLEEP_WAKEUP_ULP) {
        printf("Not a ULP wakeup, initializing it! \n");
        init_ulp_program();
    }

    /* ULP read and detected a change in GPIO_0, prints */
    if (cause == ESP_SLEEP_WAKEUP_ULP) {
        printf("ULP woke up the main CPU! \n");
        printf("ULP io is: %d\r\n",(int)ulp_gpio_level_right);
    }

    /* Go back to sleep, only the ULP will run */
    printf("Entering in deep sleep\n\n");

    /* Small delay to ensure the messages are printed */

    ESP_ERROR_CHECK( esp_sleep_enable_ulp_wakeup());

    esp_deep_sleep_start();
}

static void init_ulp_program(void)
{
    lp_core_uart_cfg_t uart_cfg = LP_CORE_UART_DEFAULT_CONFIG();
    ESP_ERROR_CHECK(lp_core_uart_init(&uart_cfg));
    	
    esp_err_t err = ulp_lp_core_load_binary(ulp_main_bin_start, (ulp_main_bin_end - ulp_main_bin_start));
    ESP_ERROR_CHECK(err);

    /* Start the program */
    ulp_lp_core_cfg_t cfg = {
        .wakeup_source = ULP_LP_CORE_WAKEUP_SOURCE_LP_TIMER,
        .lp_timer_sleep_duration_us = 10000,
    };

    err = ulp_lp_core_run(&cfg);
    ESP_ERROR_CHECK(err);
}
