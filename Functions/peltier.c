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
 * peltier.c
 *
 *  Created on: Nov 29, 2026
 *      Author: fil
 */
#include "main.h"
#include "../A_os_includes.h"
#ifndef	SAMPLE_PROCESSES_ENABLED
#include "../hydra.h"
#include "airpen.h"

uint32_t peltier_init(void)
{
	return 0;
}

static uint32_t peltier_timeout_callback(uint32_t	val0,uint32_t	val1)
{

	HYDRA_Struct.global_timer_status = GLOBAL_TIMER_STOP;
	sprintf((char *)uart4_RS485_tx_buffer,"< P 0 0 0 >");
	uart_send(&Uart4_RS485_Drv,uart4_RS485_tx_buffer,strlen((char *)uart4_RS485_tx_buffer));
	task_delay(50);
	sprintf((char *)uart4_RS485_tx_buffer,"< P 0 1 0 >");
	uart_send(&Uart4_RS485_Drv,uart4_RS485_tx_buffer,strlen((char *)uart4_RS485_tx_buffer));
	task_delay(50);
	send_numeric_dwin_packet(&Uart3_LCD_Drv,0x0682,PELTIER_1_VP,0);
	task_delay(50);
	send_numeric_dwin_packet(&Uart3_LCD_Drv,0x0682,PELTIER_2_VP,0);
	task_delay(50);
	global_timer_stop();
	HYDRA_Struct.airpen_enable = 0;
	HYDRA_Struct.pump_status = 0;
	return 0;
}


static uint32_t peltier_cleanup_function(uint32_t	val0,uint32_t	val1)
{
	peltier_timeout_callback(0,0);
	return 0;
}


uint32_t	peltier_1_intensity(uint16_t	data1_val)
{
	sprintf((char *)uart4_RS485_tx_buffer,"< P 0 0 %d >",(int )data1_val);
	uart_send(&Uart4_RS485_Drv,uart4_RS485_tx_buffer,strlen((char *)uart4_RS485_tx_buffer));
	return 0;
}

uint32_t	peltier_2_intensity(uint16_t	data1_val)
{
	sprintf((char *)uart4_RS485_tx_buffer,"< P 0 1 %d >",(int )data1_val);
	uart_send(&Uart4_RS485_Drv,uart4_RS485_tx_buffer,strlen((char *)uart4_RS485_tx_buffer));
	return 0;
}


uint32_t peltier_1_start(uint32_t level)
{
	if ( level )
	{
		HYDRA_Struct.global_timer_status = GLOBAL_TIMER_RUNNING;
		set_gpio_mode(AIRPEN_PUMP24V_PORT,AIRPEN_PUMP24V_PIN,MODE_OUTPUT);
		HYDRA_Struct.global_timer_elapsed_callback = peltier_timeout_callback;
		HYDRA_Struct.cleanup_function = peltier_cleanup_function;
		HYDRA_Struct.peltier_enable = 1;
		HYDRA_Struct.running_function = PELTIER_OP;
		sprintf((char *)uart4_RS485_tx_buffer,"< P 0 0 %d >",(int )level);
		uart_send(&Uart4_RS485_Drv,uart4_RS485_tx_buffer,strlen((char *)uart4_RS485_tx_buffer));
	}
	else
	{
		HYDRA_Struct.global_timer_status = GLOBAL_TIMER_STOP;
		global_timer_stop();
		HYDRA_Struct.global_timer_elapsed_callback = NULL;
		HYDRA_Struct.cleanup_function = NULL;
		HYDRA_Struct.peltier_enable = 0;
		HYDRA_Struct.running_function = GLOBAL_STOPPED;
		sprintf((char *)uart4_RS485_tx_buffer,"< P 0 0 0 >");
		uart_send(&Uart4_RS485_Drv,uart4_RS485_tx_buffer,strlen((char *)uart4_RS485_tx_buffer));
	}
	return 0;
}

uint32_t peltier_2_start(uint32_t level)
{
	if ( level )
	{
		HYDRA_Struct.global_timer_status = GLOBAL_TIMER_RUNNING;
		set_gpio_mode(AIRPEN_PUMP24V_PORT,AIRPEN_PUMP24V_PIN,MODE_OUTPUT);
		HYDRA_Struct.global_timer_elapsed_callback = peltier_timeout_callback;
		HYDRA_Struct.cleanup_function = peltier_cleanup_function;
		HYDRA_Struct.peltier_enable = 1;
		HYDRA_Struct.running_function = PELTIER_OP;
		sprintf((char *)uart4_RS485_tx_buffer,"< P 0 1 %d >",(int )level);
		uart_send(&Uart4_RS485_Drv,uart4_RS485_tx_buffer,strlen((char *)uart4_RS485_tx_buffer));
	}
	else
	{
		HYDRA_Struct.global_timer_status = GLOBAL_TIMER_STOP;
		global_timer_stop();
		HYDRA_Struct.global_timer_elapsed_callback = NULL;
		HYDRA_Struct.cleanup_function = NULL;
		HYDRA_Struct.peltier_enable = 0;
		HYDRA_Struct.running_function = GLOBAL_STOPPED;
		sprintf((char *)uart4_RS485_tx_buffer,"< P 0 1 0 >");
		uart_send(&Uart4_RS485_Drv,uart4_RS485_tx_buffer,strlen((char *)uart4_RS485_tx_buffer));
	}
	return 0;
}

#endif //#ifndef	SAMPLE_PROCESSES_ENABLED




