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
 * hydrapen.c
 *
 *  Created on: Jul 25, 2026
 *      Author: MARFIX
 */

#include "main.h"
#include "../A_os_includes.h"
#ifndef	SAMPLE_PROCESSES_ENABLED
#include "../hydra.h"

#include "hydrapen.h"

uint16_t	hydrapen_status=0;
uint16_t	hydrapen_ozone=0;

uint32_t hydrapen_init(void)
{
	return 0;
}

static void hydrapen_reset_ports(void)
{
	HAL_GPIO_WritePin(HYDRAPEN_PUMP_PORT, HYDRAPEN_PUMP_PIN, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(HYDRAPEN_OZONE_PORT, HYDRAPEN_OZONE_PIN, GPIO_PIN_RESET);

	HAL_GPIO_WritePin(HYDRAPEN_PUMP24V_PORT, HYDRAPEN_PUMP24V_PIN, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(HYDRAPEN_EV3_VACUUM_PORT, HYDRAPEN_EV3_VACUUM_PIN, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(HYDRAPEN_BOTTLE_A_PORT, HYDRAPEN_BOTTLE_A_PIN, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(HYDRAPEN_BOTTLE_B_PORT, HYDRAPEN_BOTTLE_B_PIN, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(HYDRAPEN_BOTTLE_C_PORT, HYDRAPEN_BOTTLE_C_PIN, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(HYDRAPEN_BOTTLE_H2O_PORT, HYDRAPEN_BOTTLE_H2O_PIN, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(HYDRAPEN_ELECTRO_H2O_PORT, HYDRAPEN_ELECTRO_H2O_PIN, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(HYDRAPEN_PRODUCT_PORT, HYDRAPEN_PRODUCT_PIN, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(HYDRAPEN_VACUUM_PORT, HYDRAPEN_VACUUM_PIN, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(HYDRAPEN_CHANGE_PORT, HYDRAPEN_CHANGE_PIN, GPIO_PIN_RESET);
}

static uint32_t hydrapen_cleanup_function(uint32_t	val0,uint32_t	val1)
{
	hydrapen_status = 0;
	HYDRA_Struct.global_timer_status = GLOBAL_TIMER_STOP;
	global_timer_stop();
	hydrapen_reset_ports();
	set_gpio_mode(HYDRAPEN_PROP_VACUUM_PORT,HYDRAPEN_PROP_VACUUM_PIN,MODE_OUTPUT);
	set_gpio_mode(HYDRAPEN_PROP_PRODUCT_PORT,HYDRAPEN_PROP_PRODUCT_PIN,MODE_OUTPUT);
	set_gpio_mode(HYDRAPEN_EV3_VACUUM_PORT,HYDRAPEN_EV3_VACUUM_PIN,MODE_OUTPUT);
	set_gpio_mode(HYDRAPEN_PUMP24V_PORT,HYDRAPEN_PUMP24V_PIN,MODE_OUTPUT);
	set_gpio_mode(HYDRAPEN_ELECTRO_H2O_PORT,HYDRAPEN_ELECTRO_H2O_PIN,MODE_OUTPUT);

	set_gpio_mode(HYDRAPEN_PRODUCT_PORT,HYDRAPEN_PRODUCT_PIN,MODE_OUTPUT);
	set_gpio_mode(HYDRAPEN_VACUUM_PORT,HYDRAPEN_VACUUM_PIN,MODE_OUTPUT);
	set_gpio_mode(HYDRAPEN_CHANGE_PORT,HYDRAPEN_CHANGE_PIN,MODE_OUTPUT);

	HYDRA_Struct.global_timer_elapsed_callback = NULL;
	HYDRA_Struct.cleanup_function = NULL;
	HYDRA_Struct.pump_status = 0;
	HYDRA_Struct.hydrapen_running = 0;
	task_delay(50);
	send_numeric_dwin_packet(&Uart3_LCD_Drv,0x0682,HYDRAPEN_VP,0);
	return 	0;
}

static uint32_t hydrapen_timeout_callback(uint32_t	val0,uint32_t	val1)
{
	hydrapen_status = 0;
	HYDRA_Struct.global_timer_status = GLOBAL_TIMER_STOP;
	global_timer_stop();
	hydrapen_reset_ports();
	HYDRA_Struct.pump_status = 0;
	HYDRA_Struct.hydrapen_running = 0;
	task_delay(50);
	send_numeric_dwin_packet(&Uart3_LCD_Drv,0x0682,HYDRAPEN_VP,0);
	return 	0;
}

uint16_t hydrapen_vacuum_table[] =
{
		700, //700
		625, //700
		605, //660
		568, //640
		559, //615
		551, //600
		544, //590
		537, //570
		529, //560
		522, //540
		300, //300
};

uint32_t	hydrapen_set_vacuum(uint16_t	data1_val)
{
uint16_t  pwm_val = 0;
	if ( hydrapen_status == 0 )
		return 0;

	if ( data1_val  < 11 )
	{
		pwm_val = hydrapen_vacuum_table[data1_val];
		pwm_set_width(&Pwm_TIM15_Control,pwm_val,TIM_CHANNEL_1);
		pwm_start(&Pwm_TIM15_Control,TIM_CHANNEL_1);
	}
	else
		pwm_stop(&Pwm_TIM15_Control,TIM_CHANNEL_1);
	return 0;
}

uint16_t hydrapen_product_table[] =
{
		620, //0     chiusa,spenta
		646, //1     inizio apertura
		655, //2
		660, //3
		665, //4
		670, //5
		675, //6
		678, //7
		680, //8
		690, //9
		800, //10    24Volt aperta 100%
};

uint32_t	hydrapen_set_prod(uint16_t	data1_val)
{
uint16_t  pwm_val = 0;
	if ( hydrapen_status == 0 )
		return 0;
	if ( data1_val )
	{
		pwm_val = hydrapen_product_table[data1_val];
		pwm_set_width(&Pwm_TIM15_Control,pwm_val,TIM_CHANNEL_2);
		pwm_start(&Pwm_TIM15_Control,TIM_CHANNEL_2);
	}
	else
		pwm_stop(&Pwm_TIM15_Control,TIM_CHANNEL_2);
	return 0;
}


uint32_t	hydrapen_treatment_sel(uint16_t	data1_val)
{
	switch(data1_val)
	{
	case 1:
		HAL_GPIO_WritePin(HYDRAPEN_BOTTLE_A_PORT, HYDRAPEN_BOTTLE_A_PIN, GPIO_PIN_SET);
		HAL_GPIO_WritePin(HYDRAPEN_BOTTLE_B_PORT, HYDRAPEN_BOTTLE_B_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(HYDRAPEN_BOTTLE_C_PORT, HYDRAPEN_BOTTLE_C_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(HYDRAPEN_BOTTLE_H2O_PORT, HYDRAPEN_BOTTLE_H2O_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(HYDRAPEN_ELECTRO_H2O_PORT, HYDRAPEN_ELECTRO_H2O_PIN, GPIO_PIN_RESET);
		if ( hydrapen_status )
			if ( hydrapen_ozone )
				HAL_GPIO_WritePin(HYDRAPEN_OZONE_PORT, HYDRAPEN_OZONE_PIN, GPIO_PIN_RESET);
		break;
	case 2:
		HAL_GPIO_WritePin(HYDRAPEN_BOTTLE_A_PORT, HYDRAPEN_BOTTLE_A_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(HYDRAPEN_BOTTLE_B_PORT, HYDRAPEN_BOTTLE_B_PIN, GPIO_PIN_SET);
		HAL_GPIO_WritePin(HYDRAPEN_BOTTLE_C_PORT, HYDRAPEN_BOTTLE_C_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(HYDRAPEN_BOTTLE_H2O_PORT, HYDRAPEN_BOTTLE_H2O_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(HYDRAPEN_ELECTRO_H2O_PORT, HYDRAPEN_ELECTRO_H2O_PIN, GPIO_PIN_RESET);
		hydrapen_ozone = 1;
		if ( hydrapen_status )
			HAL_GPIO_WritePin(HYDRAPEN_OZONE_PORT, HYDRAPEN_OZONE_PIN, GPIO_PIN_SET);
		break;
	case 3:
		HAL_GPIO_WritePin(HYDRAPEN_BOTTLE_B_PORT, HYDRAPEN_BOTTLE_B_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(HYDRAPEN_BOTTLE_A_PORT, HYDRAPEN_BOTTLE_A_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(HYDRAPEN_BOTTLE_C_PORT, HYDRAPEN_BOTTLE_C_PIN, GPIO_PIN_SET);
		HAL_GPIO_WritePin(HYDRAPEN_BOTTLE_H2O_PORT, HYDRAPEN_BOTTLE_H2O_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(HYDRAPEN_ELECTRO_H2O_PORT, HYDRAPEN_ELECTRO_H2O_PIN, GPIO_PIN_RESET);
		if ( hydrapen_status )
			if ( hydrapen_ozone )
				HAL_GPIO_WritePin(HYDRAPEN_OZONE_PORT, HYDRAPEN_OZONE_PIN, GPIO_PIN_RESET);
		break;
	case 4:
		HAL_GPIO_WritePin(HYDRAPEN_BOTTLE_B_PORT, HYDRAPEN_BOTTLE_B_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(HYDRAPEN_BOTTLE_A_PORT, HYDRAPEN_BOTTLE_A_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(HYDRAPEN_BOTTLE_C_PORT, HYDRAPEN_BOTTLE_C_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(HYDRAPEN_BOTTLE_H2O_PORT, HYDRAPEN_BOTTLE_H2O_PIN, GPIO_PIN_SET);
		HAL_GPIO_WritePin(HYDRAPEN_ELECTRO_H2O_PORT, HYDRAPEN_ELECTRO_H2O_PIN, GPIO_PIN_SET);
		if ( hydrapen_status )
			if ( hydrapen_ozone )
				HAL_GPIO_WritePin(HYDRAPEN_OZONE_PORT, HYDRAPEN_OZONE_PIN, GPIO_PIN_RESET);
		break;
	case 5:
		HAL_GPIO_WritePin(HYDRAPEN_BOTTLE_A_PORT, HYDRAPEN_BOTTLE_A_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(HYDRAPEN_BOTTLE_B_PORT, HYDRAPEN_BOTTLE_B_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(HYDRAPEN_BOTTLE_C_PORT, HYDRAPEN_BOTTLE_C_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(HYDRAPEN_BOTTLE_H2O_PORT, HYDRAPEN_BOTTLE_H2O_PIN, GPIO_PIN_SET);
		HAL_GPIO_WritePin(HYDRAPEN_ELECTRO_H2O_PORT, HYDRAPEN_ELECTRO_H2O_PIN, GPIO_PIN_RESET);
		hydrapen_ozone = 1;
		if ( hydrapen_status )
			HAL_GPIO_WritePin(HYDRAPEN_OZONE_PORT, HYDRAPEN_OZONE_PIN, GPIO_PIN_SET);
		break;
	default:
		HAL_GPIO_WritePin(HYDRAPEN_BOTTLE_A_PORT, HYDRAPEN_BOTTLE_A_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(HYDRAPEN_BOTTLE_B_PORT, HYDRAPEN_BOTTLE_B_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(HYDRAPEN_BOTTLE_C_PORT, HYDRAPEN_BOTTLE_C_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(HYDRAPEN_BOTTLE_H2O_PORT, HYDRAPEN_BOTTLE_H2O_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(HYDRAPEN_ELECTRO_H2O_PORT, HYDRAPEN_ELECTRO_H2O_PIN, GPIO_PIN_RESET);
		break;
	}
	return 0;
}

uint32_t hydrapen_start(uint32_t level)
{
	if ( level == 1 )
	{
		hydrapen_status = 1;
		task_delay(50);
		send_numeric_dwin_packet(&Uart3_LCD_Drv,0x0682,HYDRAPEN_ALARM_VP,1);
		HYDRA_Struct.running_function = HYDRAPEN_OP;
		HYDRA_Struct.global_timer_status = GLOBAL_TIMER_RUNNING;
		HYDRA_Struct.global_timer_elapsed_callback = hydrapen_timeout_callback;
		HYDRA_Struct.cleanup_function = hydrapen_cleanup_function;
		set_gpio_mode(VORTEX_PROP_PORT,VORTEX_PROP_PIN,MODE_OUTPUT);
		HAL_GPIO_WritePin(HYDRAPEN_PUMP_PORT, HYDRAPEN_PUMP_PIN, GPIO_PIN_SET);
		if ( hydrapen_ozone )
			HAL_GPIO_WritePin(HYDRAPEN_OZONE_PORT, HYDRAPEN_OZONE_PIN, GPIO_PIN_SET);
		else
			HAL_GPIO_WritePin(HYDRAPEN_OZONE_PORT, HYDRAPEN_OZONE_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(HYDRAPEN_PUMP24V_PORT, HYDRAPEN_PUMP24V_PIN, GPIO_PIN_SET);
		HAL_GPIO_WritePin(HYDRAPEN_EV3_VACUUM_PORT, HYDRAPEN_EV3_VACUUM_PIN, GPIO_PIN_SET);

		HAL_GPIO_WritePin(HYDRAPEN_PRODUCT_PORT, HYDRAPEN_PRODUCT_PIN, GPIO_PIN_SET);
		HAL_GPIO_WritePin(HYDRAPEN_VACUUM_PORT, HYDRAPEN_VACUUM_PIN, GPIO_PIN_SET);
		HAL_GPIO_WritePin(HYDRAPEN_CHANGE_PORT, HYDRAPEN_CHANGE_PIN, GPIO_PIN_SET);

		set_gpio_mode(HYDRAPEN_PROP_VACUUM_PORT,HYDRAPEN_PROP_VACUUM_PIN,MODE_AF);
		set_gpio_mode(HYDRAPEN_PROP_PRODUCT_PORT,HYDRAPEN_PROP_PRODUCT_PIN,MODE_AF);
		set_gpio_mode(HYDRAPEN_EV3_VACUUM_PORT,HYDRAPEN_EV3_VACUUM_PIN,MODE_OUTPUT);
		set_gpio_mode(HYDRAPEN_PUMP24V_PORT,HYDRAPEN_PUMP24V_PIN,MODE_OUTPUT);
		set_gpio_mode(HYDRAPEN_ELECTRO_H2O_PORT,HYDRAPEN_ELECTRO_H2O_PIN,MODE_OUTPUT);

		set_gpio_mode(HYDRAPEN_PRODUCT_PORT,HYDRAPEN_PRODUCT_PIN,MODE_OUTPUT);
		set_gpio_mode(HYDRAPEN_VACUUM_PORT,HYDRAPEN_VACUUM_PIN,MODE_OUTPUT);
		set_gpio_mode(HYDRAPEN_CHANGE_PORT,HYDRAPEN_CHANGE_PIN,MODE_OUTPUT);


		HYDRA_Struct.pump_status = 1;
		HYDRA_Struct.hydrapen_running = 1;
		hydrapen_set_vacuum(0);
		hydrapen_set_prod(0);
	}
	else
	{
		hydrapen_status = 0;
		hydrapen_ozone = 0;
		HYDRA_Struct.global_timer_status = GLOBAL_TIMER_STOP;
		global_timer_stop();
		HYDRA_Struct.global_timer_elapsed_callback = NULL;
		HYDRA_Struct.cleanup_function = NULL;
		hydrapen_cleanup_function(0,0);
		HYDRA_Struct.pump_status = 0;
		HYDRA_Struct.hydrapen_running = 0;
		hydrapen_set_vacuum(0);
		hydrapen_set_prod(0);
	}
	return 0;
}

#endif //#ifndef	SAMPLE_PROCESSES_ENABLED
