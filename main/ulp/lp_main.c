/*
 * SPDX-FileCopyrightText: 2023 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Unlicense OR CC0-1.0
 */
#include "..\app_common.h"
 
#include <stdint.h>
#include <stdbool.h>
#include "ulp_lp_core.h"
#include "ulp_lp_core_utils.h"
#include "ulp_lp_core_gpio.h"
#include "ulp_lp_core_interrupts.h"
#include "ulp_lp_core_print.h"
#include "ulp_lp_core_uart.h"
#include "riscv/csr.h"


/* this variable will be exported as a public symbol, visible from main CPU: */

#ifdef WAKEUP_PIN_LEFT
static int debounce_count_left;
bool gpio_level_left = false;
bool gpio_level_left_previous = false;
uint32_t pulse_counter_left=0;
#endif

#ifdef WAKEUP_PIN_RIGHT
static int debounce_count_right;
bool gpio_level_right = false;
bool gpio_level_right_previous = false;
uint32_t pulse_counter_right=0;
#endif

static uint32_t loops=0;
static uint32_t cycles=0;


int main (void)
{
	cycles = RV_READ_CSR(mcycle);	
	if(loops==0)
	{
#ifdef APP_LP_UART_SUPPORT
		lp_core_printf("LP,core init\r\n");
		lp_core_uart_tx_flush(0);
#endif		
	}
	else
	{
		if((loops%500)==0)
		{
#ifdef APP_LP_UART_SUPPORT
			lp_core_printf("LP,loops:%d\r\n",loops);
			lp_core_uart_tx_flush(0);
			
			static int wakeup_counter;
			
			if(wakeup_counter<10)
			{
				wakeup_counter++;
			}			
			else
			{
				wakeup_counter=0;
				ulp_lp_core_wakeup_main_processor();
			}
#endif			
		}
	}
	
	loops++;
	
#ifdef WAKEUP_PIN_LEFT
    gpio_level_left = (bool)ulp_lp_core_gpio_get_level(WAKEUP_PIN_LEFT);
        
    /* Debounce the input, only trigger a wakeup if the changed value is stable for DEBOUNCE_SAMPLES samples */
    if (gpio_level_left != gpio_level_left_previous)
    {
        debounce_count_left++;
    } else {
        debounce_count_left = 0;
    }
    
    if(debounce_count_left >= DEBOUNCE_SAMPLES)
    {
		if(gpio_level_left_previous != gpio_level_left)
		{
			gpio_level_left_previous = gpio_level_left;
			
	        if(gpio_level_left==0)
	        {
				pulse_counter_left++;
				
				if((pulse_counter_left%10)==0)
				{
			        ulp_lp_core_wakeup_main_processor();
				}
			}
		}        
    }
#endif

#ifdef WAKEUP_PIN_RIGHT
    gpio_level_right = (bool)ulp_lp_core_gpio_get_level(WAKEUP_PIN_RIGHT);

    if (gpio_level_right_previous != gpio_level_right)
    {        
	    if(debounce_count_right >= DEBOUNCE_SAMPLES)
	    {
			gpio_level_right_previous = gpio_level_right;
			
	        if(gpio_level_right==0)
	        {
				pulse_counter_right++;
				
				if((pulse_counter_right%10)==0)
				{
#ifdef APP_LP_UART_SUPPORT					
					lp_core_printf("LP,pulse_counter_right:%d,loops:%d,CVS:%d\r\n", pulse_counter_right,loops,cycles);
					lp_core_uart_tx_flush(0);
#endif					
					ulp_lp_core_wakeup_main_processor();								
				}
			}
	    }
	    else
	    {
			debounce_count_right++;
		}        
    }

    /* Wakes up the main CPU if pin changed its state */
#endif

    /* ulp_lp_core_halt() is called automatically when main exits */
    return 0;
}
