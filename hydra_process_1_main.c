/* 
 * This program is free software: you can redistribute it and/or modify  
 * it under the terms of the GNU General Public License as published by  
 * the Free Software Foundation, version 3.
 *
 * This program is distributed in the hope that it will be useful, but 
 * WITHOUT ANY WARRANTY; without even the implied warranty of 
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU 
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License 
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 *
 * Project : A_os
*/
/*
 * hydra_process_1_main.c
 *
 *  Created on: Sep 28, 2026
 *      Author: fil
 */
#include "main.h"
#include "A_os_includes.h"

#ifndef	SAMPLE_PROCESSES_ENABLED
#include "hydra.h"

uint16_t ws2812_work_buf[WS2812_DMA_BUF_SIZE];
LED_Frame_Struct_t		LED_Frame[WS2812_NUM_LEDS];
WS2812_DriverStruct_t	WS2812_Drv =
{
	.wakeup_id 			 = WAKEUP_FROM_TIM_IRQ,
	.ws2812_timer        = &htim17,
	.hdma                = &hdma_tim17_ch1,
	.tim_instance        = TIM17,
	.dma_instance        = DMA1,
	.tim_channel         = TIM_CHANNEL_1,
	.tim_dma_cc_id       = TIM_DMA_CC1,
	.num_leds            = WS2812_NUM_LEDS,
	.dma_buf_size        = WS2812_DMA_BUF_SIZE,
	.dma_pwm_buffer      = ws2812_work_buf,
	.led_strip_data		 = LED_Frame,
	.brightness			 = 0x3f,
};

uint32_t prescaler = 960;
void stepper_callback(uint32_t value)
{
	stepper_set_prescaler(&Stepper_Control,prescaler);
}

void hydra_process_1_main_init(uint32_t process_id)
{
	ws2812_register(&WS2812_Drv);
}

uint8_t 	timbuf[32],rs485_uart=0;
uint32_t	easy_result=0;
LED_Frame_Struct_t	pattern;
uint32_t	ledlit=0,bright=0;

void ws2812_process(void)
{
	if (WS2812_Drv.transmitting == 0 )
	{
		LED_Frame[(ledlit-1) & 0x07] = (LED_Frame_Struct_t){0, 0, 0}; // Clear last pixel
		LED_Frame[ledlit] = pattern; // Set first pixel Blue
		ws2812_Show_Frame(&WS2812_Drv);
		ledlit++;
		if ( ledlit == WS2812_NUM_LEDS)
			ledlit = 0;
		if ( bright )
		{
			WS2812_Drv.brightness++;
			if( WS2812_Drv.brightness == 255 )
			{
				bright = 0;
			}
		}
		else
		{
			WS2812_Drv.brightness--;
			if( WS2812_Drv.brightness == 1 )
			{
				bright = 1;
				if ( pattern.R == 255 )
				{
					pattern.R = 0;
					pattern.G = 255;
					pattern.B = 0;
				}
				else if ( pattern.G == 255 )
				{
					pattern.R = 0;
					pattern.G = 0;
					pattern.B = 255;
				}
				else if ( pattern.B == 255 )
				{
					pattern.R = 255;
					pattern.G = 0;
					pattern.B = 0;
				}
			}
		}
	}
}

void hydra_process_1_main(uint32_t process_id)
{
uint32_t	wakeup,flags;
uint32_t	count=0;

	pattern.R = 255;
	pattern.G = 0;
	pattern.B = 0;
	WS2812_Drv.brightness = 0;

	hydra_register_devices();
	create_timer(TIMER_ID_0,TIM_TICK,TIMERFLAGS_FOREVER | TIMERFLAGS_ENABLED);
	adc_start(&ADC_Drv);
	uart_start_receive(&Uart3_LCD_Drv);
	uart_start_receive(&Uart4_RS485_Drv);
	global_timer_init();
	while(1)
	{
		wait_event(EVENT_TIMER | EVENT_ADC1_IRQ | EVENT_UART3_IRQ | EVENT_I2C1_IRQ | EVENT_SW_MODULES);
		get_wakeup_flags(&wakeup,&flags);
		if (( wakeup & WAKEUP_FROM_TIMER) == WAKEUP_FROM_TIMER)
		{
			ws2812_process();

			process_led();
			jetpeel_timer_call();
			if ( HYDRA_Struct.running_function == PRESSO_OP )
				presso_sequencer_sm();
			count++;
			if ( HAL_GPIO_ReadPin(FLOATER_GPIO_Port, FLOATER_Pin) == 0 )
			{
				HAL_GPIO_WritePin(BT_KEY_GPIO_Port, BT_KEY_Pin, GPIO_PIN_RESET);
			}
			else
			{
				HAL_GPIO_WritePin(BT_KEY_GPIO_Port, BT_KEY_Pin, GPIO_PIN_SET);
			}
			if (( count == 5 ) || ( count == 10 ))
			{
				if ( count == 10 )
				{
					global_timer_run();
					count=0;
				}
				else
				{
					if ( HYDRA_Struct.pump_status == 1 )
					{
						if ( HAL_GPIO_ReadPin(YF_S401_IN_GPIO_Port, YF_S401_IN_Pin) )
						{
							HAL_GPIO_WritePin(AC_CMD0_GPIO_Port, AC_CMD0_Pin, GPIO_PIN_RESET);
							HAL_GPIO_WritePin(PIN_TIM1_CH2_GPIO_Port, PIN_TIM1_CH2_Pin, GPIO_PIN_RESET);
						}
						else
						{
							HAL_GPIO_WritePin(AC_CMD0_GPIO_Port, AC_CMD0_Pin, GPIO_PIN_SET);
							HAL_GPIO_WritePin(PIN_TIM1_CH2_GPIO_Port, PIN_TIM1_CH2_Pin, GPIO_PIN_SET);
						}
						if (( HYDRA_Struct.hydrapen_running == 1 ) || (HYDRA_Struct.vortex_running == 1 ))
						{
							if ( HAL_GPIO_ReadPin(FLOATER_GPIO_Port, FLOATER_Pin) == 0 )
							{
								HAL_GPIO_WritePin(AC_CMD0_GPIO_Port, AC_CMD0_Pin, GPIO_PIN_RESET);
								HYDRA_Struct.global_timer_status = GLOBAL_TIMER_STOP;
								task_delay(50);
								if ( HYDRA_Struct.hydrapen_running == 1 )
									send_numeric_dwin_packet(&Uart3_LCD_Drv,0x0682,HYDRAPEN_ALARM_VP,0);
								if ( HYDRA_Struct.vortex_running == 1 )
									send_numeric_dwin_packet(&Uart3_LCD_Drv,0x0682,VORTEX_ALARM_VP,0);
							}
							else
							{
								HAL_GPIO_WritePin(AC_CMD0_GPIO_Port, AC_CMD0_Pin, GPIO_PIN_SET);
								if ( HYDRA_Struct.global_timer_status == GLOBAL_TIMER_STOP )
								{
									HYDRA_Struct.global_timer_status = GLOBAL_TIMER_RUNNING;
									task_delay(50);
									if ( HYDRA_Struct.hydrapen_running == 1 )
										send_numeric_dwin_packet(&Uart3_LCD_Drv,0x0682,HYDRAPEN_ALARM_VP,0);
									if ( HYDRA_Struct.vortex_running == 1 )
										send_numeric_dwin_packet(&Uart3_LCD_Drv,0x0682,VORTEX_ALARM_VP,0);
								}
							}
						}
					}
				}
			}

			if ((HYDRA_Struct.stepper_running == 1) && (HYDRA_Struct.pump_status == 0))
			{
				if ( HYDRA_Struct.stepper_running_timeout )
				{
					HYDRA_Struct.stepper_running_timeout--;
					if ( HYDRA_Struct.stepper_running_timeout == 0 )
					{
						stepper_stop(&Stepper_Control,TIM_CHANNEL_1);
						HYDRA_Struct.stepper_running = 0;
					}
				}
			}
		}
		if (( wakeup & WAKEUP_FROM_ADC1_IRQ) == WAKEUP_FROM_ADC1_IRQ)
		{
			get_adc_values();
		}
		if (( wakeup & WAKEUP_FROM_LCD_UART_IRQ) == WAKEUP_FROM_LCD_UART_IRQ)
		{
			if ( uart_get_rxlen(&Uart3_LCD_Drv) > 2)
				lcd_parser(&Uart3_LCD_Drv);
		}
		if (( wakeup & WAKEUP_FROM_RS485_UART_IRQ) == WAKEUP_FROM_RS485_UART_IRQ)
		{
			if (( flags & WAKEUP_FLAGS_UART_RX) == WAKEUP_FLAGS_UART_RX )
				rs485_uart++;
		}
		if (( wakeup & WAKEUP_FROM_SW_MODULES_IRQ) == WAKEUP_FROM_SW_MODULES_IRQ)
		{
			if ( (Stepper_Control.status & STEPPER_CHANNEL_STARTED) == 0)
			{
				HYDRA_Struct.stepper_running = 0;
				HYDRA_Struct.stepper_running_timeout = 0;
			}
		}
	}
}
#endif //#ifdef SAMPLE_PROCESSES_ENABLED







