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
 * vortex.c
 *
 *  Created on: Jul 21, 2026
 *      Author: MARFIX
 */

#include "main.h"
#include "../A_os_includes.h"
#ifndef	SAMPLE_PROCESSES_ENABLED
#include "../hydra.h"
#include "vortex.h"
#include "common.h"


uint32_t vortex_init(void)
{
	return 0;
}

uint16_t	last_stepper_speed=0;
uint16_t	last_motor_speed=0;
uint16_t	vortex_status=0;
uint16_t	vortex_peri_not_std=0;
uint32_t	vortex_set_dose_OLD(uint16_t	data1_val)
{
	switch ( data1_val )
	{
	case 0:
		stepper_stop(&Stepper_Control,TIM_CHANNEL_1);
		break;
	case 1:
		stepper_set_prescaler(&Stepper_Control,VORTEX_SPEED_MIN);
		break;
	case 2:
		stepper_set_prescaler(&Stepper_Control,VORTEX_SPEED_MED);
		break;
	case 3:
		stepper_set_prescaler(&Stepper_Control,VORTEX_SPEED_MAX);
		break;
	}
	if (( last_stepper_speed == 0 ) && (vortex_status == 1 ))
		stepper_start(&Stepper_Control,TIM_CHANNEL_1,0,STEPPER_DIRECTION_FORWARD);

	last_stepper_speed = data1_val;
	return 0;
}

#define	STEP_FROM_VP	3
uint16_t vortex_vacuum_dose_table[] =
{
		700,
		600,
		560,
		300,
};

uint32_t	vortex_set_vacuum(uint16_t	data1_val)
{
uint16_t  pwm_val = 0;
	if ( vortex_status == 0 )
		return 0;

	if ( data1_val  < 4 )
	{
		pwm_val = vortex_vacuum_dose_table[data1_val];
		pwm_set_width(&Pwm_TIM15_Control,pwm_val,TIM_CHANNEL_1);
		pwm_start(&Pwm_TIM15_Control,TIM_CHANNEL_1);
	}
	else
		pwm_stop(&Pwm_TIM15_Control,TIM_CHANNEL_1);
	set_gpio_mode(VORTEX_PROP_PORT,VORTEX_PROP_PIN,MODE_AF);
	return 0;
}


uint32_t	vortex_set_dose(uint16_t	data1_val)
{
uint16_t  pwm_val = 0;
	if ( vortex_status == 0 )
		return 0;

	if ( data1_val  < 4 )
	{
		pwm_val = vortex_vacuum_dose_table[3-data1_val];
		pwm_set_width(&Pwm_TIM15_Control,pwm_val,TIM_CHANNEL_2);
		pwm_start(&Pwm_TIM15_Control,TIM_CHANNEL_2);
	}
	else
		pwm_stop(&Pwm_TIM15_Control,TIM_CHANNEL_2);
	set_gpio_mode(VORTEX_PROP_PRODUCT_PORT,VORTEX_PROP_PRODUCT_PIN,MODE_AF);
	return 0;
}

uint32_t	vortex_speed_m(uint16_t	data1_val)
{
	if ( vortex_status == 0 )
		return 0;
	switch(data1_val)
	{
	case 0 :
		pwm_stop(&Pwm_TIM3_Control,TIM_CHANNEL_2);
		last_motor_speed = 0;
		return 0;
		break;
	default:
		pwm_set_width(&Pwm_TIM3_Control,((Pwm_TIM3_Control.period/STEP_FROM_VP)*data1_val),TIM_CHANNEL_2);
		last_motor_speed = ((Pwm_TIM3_Control.period/10)*data1_val);
		break;
	}
	set_gpio_mode(VORTEX_MOTORPWM_PORT,VORTEX_MOTORPWM_PIN,MODE_AF);
	pwm_stop(&Pwm_TIM3_Control,TIM_CHANNEL_2);
	pwm_start(&Pwm_TIM3_Control,TIM_CHANNEL_2);
	vortex_peri_not_std = 1;
	return 0;
}


static uint32_t vortex_cleanup_function(uint32_t	val0,uint32_t	val1)
{
	vortex_status = 0;
	vortex_peri_not_std = 0;

	HAL_GPIO_WritePin(VORTEX_PUMP_PORT, VORTEX_PUMP_PIN, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(VORTEX_PUMP24V_PORT, VORTEX_PUMP24V_PIN, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(VORTEX_EV3V_VACUUM_PORT, VORTEX_EV3V_VACUUM_PIN, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(VORTEX_EV3V_HYDRA_PORT, VORTEX_EV3V_HYDRA_PIN, GPIO_PIN_RESET);

	HAL_GPIO_WritePin(VORTEX_PRODUCT_BOTTLE_PORT, VORTEX_PRODUCT_BOTTLE_PIN, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(VORTEX_PREPRODUCT_BOTTLE_PORT, VORTEX_PREPRODUCT_BOTTLE_PIN, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(VORTEX_EV2V_VACUUM_PORT, VORTEX_EV2V_VACUUM_PIN, GPIO_PIN_RESET);

	pwm_stop(&Pwm_TIM15_Control,TIM_CHANNEL_1);

	set_gpio_mode(VORTEX_PROP_PORT,VORTEX_PROP_PIN,MODE_OUTPUT);
	set_gpio_mode(VORTEX_MOTORPWM_PORT,VORTEX_MOTORPWM_PIN,MODE_OUTPUT);

	HAL_GPIO_WritePin(VORTEX_PROP_PORT, VORTEX_PROP_PIN, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(VORTEX_MOTORPWM_PORT, VORTEX_MOTORPWM_PIN, GPIO_PIN_RESET);

	pwm_stop(&Pwm_TIM3_Control,TIM_CHANNEL_2);
	last_motor_speed = 0;

	stepper_stop(&Stepper_Control,TIM_CHANNEL_1);
	stepper_set_prescaler(&Stepper_Control,VORTEX_SPEED_RECOVERY);
	stepper_start(&Stepper_Control,TIM_CHANNEL_1,VORTEX_STEPPER_BACK,STEPPER_DIRECTION_REVERSE);

	last_stepper_speed = 0;
	task_delay(50);
	send_numeric_dwin_packet(&Uart3_LCD_Drv,0x0682,VORTEX_VP_START_PERI,0);
	task_delay(50);

	send_numeric_dwin_packet(&Uart3_LCD_Drv,0x0682,VORTEX_VP_START_PROP,0);
	task_delay(50);
	send_numeric_dwin_packet(&Uart3_LCD_Drv,0x0682,VORTEX_DOSE_PERI_VP,0);
	task_delay(50);
	send_numeric_dwin_packet(&Uart3_LCD_Drv,0x0682,VORTEX_VACUUM_VP,0);
	task_delay(50);
	send_numeric_dwin_packet(&Uart3_LCD_Drv,0x0682,VORTEX_DOSE_PROP_VP,0);
	task_delay(50);
	HYDRA_Struct.pump_status = 0;
	return 0;
}

static uint32_t vortex_timeout_callback(uint32_t	val0,uint32_t	val1)
{
	vortex_status = 0;
	HYDRA_Struct.global_timer_status = GLOBAL_TIMER_STOP;
	global_timer_stop();
	vortex_cleanup_function(0,0);
	HYDRA_Struct.pump_status = 0;
	HYDRA_Struct.vortex_running = 0;
	return 	0;
}

uint32_t vortex_start_prop(uint32_t level)
{
	if ( level )
	{
		HAL_GPIO_WritePin(VORTEX_PUMP_PORT, VORTEX_PUMP_PIN, GPIO_PIN_SET);
		HAL_GPIO_WritePin(VORTEX_EV3V_VACUUM_PORT, VORTEX_EV3V_VACUUM_PIN, GPIO_PIN_SET);
		HAL_GPIO_WritePin(VORTEX_EV3V_HYDRA_PORT, VORTEX_EV3V_HYDRA_PIN, GPIO_PIN_SET);
		HAL_GPIO_WritePin(VORTEX_PUMP24V_PORT, VORTEX_PUMP24V_PIN, GPIO_PIN_SET);

		HAL_GPIO_WritePin(VORTEX_PRODUCT_BOTTLE_PORT, VORTEX_PRODUCT_BOTTLE_PIN, GPIO_PIN_SET);
		HAL_GPIO_WritePin(VORTEX_PREPRODUCT_BOTTLE_PORT, VORTEX_PREPRODUCT_BOTTLE_PIN, GPIO_PIN_SET);
		HAL_GPIO_WritePin(VORTEX_EV2V_VACUUM_PORT, VORTEX_EV2V_VACUUM_PIN, GPIO_PIN_SET);

		HYDRA_Struct.cleanup_function = vortex_cleanup_function;
		HYDRA_Struct.running_function = VORTEX_OP;
		HYDRA_Struct.global_timer_status = GLOBAL_TIMER_RUNNING;
		HYDRA_Struct.global_timer_elapsed_callback = vortex_timeout_callback;

		set_gpio_mode(VORTEX_PROP_PORT,VORTEX_PROP_PIN,MODE_AF);
		set_gpio_mode(VORTEX_MOTORPWM_PORT,VORTEX_MOTORPWM_PIN,MODE_AF);

		vortex_status = 1;
		HYDRA_Struct.vortex_running = 1;

		vortex_set_vacuum(0);
		vortex_set_dose(0);
		HYDRA_Struct.pump_status = 1;
	}
	else
	{
		HAL_GPIO_WritePin(VORTEX_PUMP_PORT, VORTEX_PUMP_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(VORTEX_EV3V_VACUUM_PORT, VORTEX_EV3V_VACUUM_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(VORTEX_EV3V_HYDRA_PORT, VORTEX_EV3V_HYDRA_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(VORTEX_PUMP24V_PORT, VORTEX_PUMP24V_PIN, GPIO_PIN_RESET);

		HAL_GPIO_WritePin(VORTEX_PRODUCT_BOTTLE_PORT, VORTEX_PRODUCT_BOTTLE_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(VORTEX_PREPRODUCT_BOTTLE_PORT, VORTEX_PREPRODUCT_BOTTLE_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(VORTEX_EV2V_VACUUM_PORT, VORTEX_EV2V_VACUUM_PIN, GPIO_PIN_RESET);

		HYDRA_Struct.global_timer_status = GLOBAL_TIMER_STOP;

		HAL_GPIO_WritePin(VORTEX_PROP_PORT, VORTEX_PROP_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(VORTEX_MOTORPWM_PORT, VORTEX_MOTORPWM_PIN, GPIO_PIN_RESET);
		pwm_stop(&Pwm_TIM3_Control,TIM_CHANNEL_2);

		vortex_status = 0;
		HYDRA_Struct.vortex_running = 0;

		HYDRA_Struct.pump_status = 0;
		vortex_cleanup_function(0,0);
	}
	return 0;
}

uint32_t vortex_start_peri(uint32_t level)
{
	if ( level )
	{
		if ( HYDRA_Struct.stepper_running == 1 )
		{
			task_delay(50);
			send_numeric_dwin_packet(&Uart3_LCD_Drv,0x0682,VORTEX_VP_START_PERI,0);
			return 0;
		}
		HAL_GPIO_WritePin(VORTEX_PUMP_PORT, VORTEX_PUMP_PIN, GPIO_PIN_SET);
		HAL_GPIO_WritePin(VORTEX_EV3V_VACUUM_PORT, VORTEX_EV3V_VACUUM_PIN, GPIO_PIN_SET);
		HAL_GPIO_WritePin(VORTEX_EV3V_HYDRA_PORT, VORTEX_EV3V_HYDRA_PIN, GPIO_PIN_SET);
		HAL_GPIO_WritePin(VORTEX_PUMP24V_PORT, VORTEX_PUMP24V_PIN, GPIO_PIN_SET);

		HAL_GPIO_WritePin(VORTEX_PRODUCT_BOTTLE_PORT, VORTEX_PRODUCT_BOTTLE_PIN, GPIO_PIN_SET);
		HAL_GPIO_WritePin(VORTEX_PREPRODUCT_BOTTLE_PORT, VORTEX_PREPRODUCT_BOTTLE_PIN, GPIO_PIN_SET);
		HAL_GPIO_WritePin(VORTEX_EV2V_VACUUM_PORT, VORTEX_EV2V_VACUUM_PIN, GPIO_PIN_SET);

		HYDRA_Struct.cleanup_function = vortex_cleanup_function;
		HYDRA_Struct.running_function = VORTEX_OP;
		HYDRA_Struct.global_timer_status = GLOBAL_TIMER_RUNNING;

		vortex_status = 1;
		switch ( last_stepper_speed )
		{
		case 1:
			stepper_set_prescaler(&Stepper_Control,VORTEX_SPEED_MIN);
			stepper_start(&Stepper_Control,TIM_CHANNEL_1,0,STEPPER_DIRECTION_FORWARD);
			break;
		case 2:
			stepper_set_prescaler(&Stepper_Control,VORTEX_SPEED_MED);
			stepper_start(&Stepper_Control,TIM_CHANNEL_1,0,STEPPER_DIRECTION_FORWARD);
			break;
		case 3:
			stepper_set_prescaler(&Stepper_Control,VORTEX_SPEED_MAX);
			stepper_start(&Stepper_Control,TIM_CHANNEL_1,0,STEPPER_DIRECTION_FORWARD);
			break;
		default:
			stepper_stop(&Stepper_Control,TIM_CHANNEL_1);
			break;
		}
		set_gpio_mode(VORTEX_PROP_PORT,VORTEX_PROP_PIN,MODE_AF);
		set_gpio_mode(VORTEX_MOTORPWM_PORT,VORTEX_MOTORPWM_PIN,MODE_AF);
		HYDRA_Struct.pump_status = 1;
		HYDRA_Struct.stepper_running = 1;
		HYDRA_Struct.stepper_running_timeout = VORTEX_STEPPER_TOUT;
	}
	else
	{
		HAL_GPIO_WritePin(VORTEX_PUMP_PORT, VORTEX_PUMP_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(VORTEX_EV3V_VACUUM_PORT, VORTEX_EV3V_VACUUM_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(VORTEX_EV3V_HYDRA_PORT, VORTEX_EV3V_HYDRA_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(VORTEX_PUMP24V_PORT, VORTEX_PUMP24V_PIN, GPIO_PIN_RESET);

		HAL_GPIO_WritePin(VORTEX_PRODUCT_BOTTLE_PORT, VORTEX_PRODUCT_BOTTLE_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(VORTEX_PREPRODUCT_BOTTLE_PORT, VORTEX_PREPRODUCT_BOTTLE_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(VORTEX_EV2V_VACUUM_PORT, VORTEX_EV2V_VACUUM_PIN, GPIO_PIN_RESET);

		HYDRA_Struct.global_timer_status = GLOBAL_TIMER_STOP;

		stepper_stop(&Stepper_Control,TIM_CHANNEL_1);
		stepper_set_prescaler(&Stepper_Control,VORTEX_SPEED_RECOVERY);
		stepper_start(&Stepper_Control,TIM_CHANNEL_1,50,STEPPER_DIRECTION_REVERSE);

		set_gpio_mode(VORTEX_PROP_PORT,VORTEX_PROP_PIN,MODE_OUTPUT);
		set_gpio_mode(VORTEX_MOTORPWM_PORT,VORTEX_MOTORPWM_PIN,MODE_OUTPUT);

		HAL_GPIO_WritePin(VORTEX_PROP_PORT, VORTEX_PROP_PIN, GPIO_PIN_RESET);
		HAL_GPIO_WritePin(VORTEX_MOTORPWM_PORT, VORTEX_MOTORPWM_PIN, GPIO_PIN_RESET);
		pwm_stop(&Pwm_TIM3_Control,TIM_CHANNEL_2);

		vortex_status = 0;
		HYDRA_Struct.pump_status = 0;
		vortex_peri_not_std = 0;
	}
	return 0;
}

#endif //#ifndef	SAMPLE_PROCESSES_ENABLED
