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
 * process_3.c
 *
 *  Created on: Oct 5, 2026
 *      Author: fil
 */

#include "main.h"
#include "A_os_includes.h"

#ifndef	SAMPLE_PROCESSES_ENABLED
#include "hydra.h"
#include "led_ring.h"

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
	.t1h_duty = 192,
	.t0h_duty = 96,
};

uint8_t 	timbuf[32];
LED_Frame_Struct_t	pattern;
uint32_t	ledlit=0,bright=0;

void ws2812_process(void)
{
	if (WS2812_Drv.transmitting == 0 )
	{
		if ( ledlit == 0 )
			LED_Frame[WS2812_NUM_LEDS-1] = (LED_Frame_Struct_t){0, 0, 0}; // Clear last pixel
		else
			LED_Frame[ledlit-1] = (LED_Frame_Struct_t){0, 0, 0}; // Clear last pixel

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

/* WORM */
#define WORM_LEN			16		/* LED del worm */

/*
 * Correzione gamma (2.2): converte la luminosita' "percepita" (0-255)
 * nel valore da mandare al LED. Cosi' 1/8 sembra davvero 1/8.
 * Ogni valore diverso da 0 resta almeno 1, per non spegnere la coda.
 * Metti WS2812_USE_GAMMA a 0 per disattivarla.
 */
#ifndef WS2812_USE_GAMMA
#define WS2812_USE_GAMMA	1
#endif

static const uint8_t ws2812_gamma[256] =
{
	  0,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,   1,
	  1,   1,   1,   1,   1,   1,   1,   1,   1,   2,   2,   2,   2,   2,   2,   2,
	  3,   3,   3,   3,   3,   4,   4,   4,   4,   5,   5,   5,   5,   6,   6,   6,
	  6,   7,   7,   7,   8,   8,   8,   9,   9,   9,  10,  10,  11,  11,  11,  12,
	 12,  13,  13,  13,  14,  14,  15,  15,  16,  16,  17,  17,  18,  18,  19,  19,
	 20,  20,  21,  22,  22,  23,  23,  24,  25,  25,  26,  26,  27,  28,  28,  29,
	 30,  30,  31,  32,  33,  33,  34,  35,  35,  36,  37,  38,  39,  39,  40,  41,
	 42,  43,  43,  44,  45,  46,  47,  48,  49,  49,  50,  51,  52,  53,  54,  55,
	 56,  57,  58,  59,  60,  61,  62,  63,  64,  65,  66,  67,  68,  69,  70,  71,
	 73,  74,  75,  76,  77,  78,  79,  81,  82,  83,  84,  85,  87,  88,  89,  90,
	 91,  93,  94,  95,  97,  98,  99, 100, 102, 103, 105, 106, 107, 109, 110, 111,
	113, 114, 116, 117, 119, 120, 121, 123, 124, 126, 127, 129, 130, 132, 133, 135,
	137, 138, 140, 141, 143, 145, 146, 148, 149, 151, 153, 154, 156, 158, 159, 161,
	163, 165, 166, 168, 170, 172, 173, 175, 177, 179, 181, 182, 184, 186, 188, 190,
	192, 194, 196, 197, 199, 201, 203, 205, 207, 209, 211, 213, 215, 217, 219, 221,
	223, 225, 227, 229, 231, 234, 236, 238, 240, 242, 244, 246, 248, 251, 253, 255,
};

/* imposta un LED nel frame, applicando la gamma */
static void worm_set_led(uint16_t led, uint8_t r, uint8_t g, uint8_t b)
{
#if WS2812_USE_GAMMA
	r = ws2812_gamma[r];
	g = ws2812_gamma[g];
	b = ws2812_gamma[b];
#endif
	LED_Frame[led].R = r;
	LED_Frame[led].G = g;
	LED_Frame[led].B = b;
}

/*
 * Scrive il worm in LED_Frame con la testa nella posizione 'head' (0..WS2812_NUM_LEDS-1).
 * r, g, b = colore alla massima intensita'.
 * Il worm "gira" in tondo: passata la fine, la coda riparte dall'inizio.
 */
void ws2812_worm_draw(uint16_t head, uint8_t r, uint8_t g, uint8_t b)
{
uint16_t	i;
int16_t		pos;
uint8_t		k, level;

	/* tutti spenti */
	for (i = 0; i < WS2812_NUM_LEDS; i++)
	{
		LED_Frame[i].R = 0;
		LED_Frame[i].G = 0;
		LED_Frame[i].B = 0;
	}

	/* worm: k = 0 testa ... k = 7 coda */
	for (k = 0; k < WORM_LEN; k++)
	{
		pos = (int16_t)head - k;
		if (pos < 0)
			pos += WS2812_NUM_LEDS;			/* giro in tondo */

		level = WORM_LEN - k;				/* 8, 7, 6 ... 1  (ottavi) */
		worm_set_led(pos,
				(uint8_t)((r * level) / WORM_LEN),
				(uint8_t)((g * level) / WORM_LEN),
				(uint8_t)((b * level) / WORM_LEN));
	}
}

/*
 * Un passo dell'animazione: scrive il worm in LED_Frame e avanza la testa.
 * Chiamala a intervallo fisso (es. ogni 30-50 ms), poi la tua visualizzazione.
 */
void ws2812_worm_step(uint8_t r, uint8_t g, uint8_t b)
{
static uint16_t	head = 0;

	ws2812_worm_draw(head, r, g, b);
	head++;
	if (head >= WS2812_NUM_LEDS)
		head = 0;
	ws2812_Show_Frame(&WS2812_Drv);
}

/* WORM END */
void process_3_init(uint32_t process_id)
{
	ws2812_register(&WS2812_Drv);
}

void process_3(uint32_t process_id)
{
uint32_t	wakeup,flags;
uint32_t	count=0;
uint8_t 	up=1;

	pattern.R = 255;
	pattern.G = 0;
	pattern.B = 0;
	WS2812_Drv.brightness = 255;

	create_timer(TIMER_ID_0,20,TIMERFLAGS_FOREVER | TIMERFLAGS_ENABLED);
	while(1)
	{
		wait_event(EVENT_TIMER);
		get_wakeup_flags(&wakeup,&flags);
		if (( wakeup & WAKEUP_FROM_TIMER) == WAKEUP_FROM_TIMER)
		{
			//ws2812_process();
			/*
			ws2812_worm_step(0,0,255);
			if ( up )
			{
				WS2812_Drv.brightness ++;
				if ( WS2812_Drv.brightness == 255 )
					up = 0;
			}
			else
			{
				WS2812_Drv.brightness --;
				if ( WS2812_Drv.brightness == 10 )
					up = 1;
			}
			*/
			count++;
			switch ( count )
			{
			case 1 :
				led_ring_set_state(RING_IDLE);
				break;
			case 250 :
				led_ring_set_state(RING_LISTEN);
				break;
			case 550 :
				led_ring_set_state(RING_THINK);
				break;
			case 700 :
				led_ring_set_state(RING_SPEAK);
				break;
			case 1200 :
				led_ring_set_state(RING_IDLE);
				break;
			case 1500 :
				count = 0;
				break;
			}
			led_ring_update();
			ws2812_Show_Frame(&WS2812_Drv);

		}

	}
}
#endif // #ifndef	SAMPLE_PROCESSES_ENABLED
