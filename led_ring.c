/*
 * led_ring.c
 *
 * Animazioni della corona WS2812 (WS2812_NUM_LEDS LED) per assistente vocale.
 *
 *   RING_IDLE    attesa:   base blu tenue fissa + worm blu che gira lento
 *   RING_LISTEN  ascolto:  verde, tutta la corona "respira" + worm che gira veloce
 *   RING_SPEAK   risposta: viola, la luce si allarga dal punto di partenza in base
 *                          al volume della voce (led_ring_set_level) o alle parole
 *                          (led_ring_word); il punto di partenza ruota piano
 *
 * Scrive solo in LED_Frame[] (R, G, B). La visualizzazione la fa il chiamante.
 *
 * Uso:
 *   led_ring_set_state(RING_IDLE);
 *   ogni 20 ms:  led_ring_update();  poi la tua visualizzazione di LED_Frame
 *   parola chiave riconosciuta:  led_ring_set_state(RING_LISTEN);
 *   inizio risposta:             led_ring_set_state(RING_SPEAK);
 *   durante la risposta:         led_ring_set_level(volume)  e/o  led_ring_word()
 *   fine risposta:               led_ring_set_state(RING_IDLE);
 */

#include "main.h"
#include "A_os_includes.h"

#ifndef	SAMPLE_PROCESSES_ENABLED
#include "hydra.h"
#include "led_ring.h"

#ifndef WS2812_NUM_LEDS
#define WS2812_NUM_LEDS		45
#endif

extern LED_Frame_Struct_t	LED_Frame[WS2812_NUM_LEDS];

/* ------------------------------------------------------------------ */
/*  Parametri (luminosita' "percepite" 0-255, la gamma le corregge)    */
/* ------------------------------------------------------------------ */
#define LED_RING_TICK_MS	20		/* intervallo di chiamata di led_ring_update */
#define WORM_LEN			8		/* LED del worm, intensita' da 8/8 a 1/8 */

/* attesa */
#define IDLE_R				0
#define IDLE_G				0
#define IDLE_B				255		/* colore del worm */
#define IDLE_BASE			60		/* base fissa: 60/255 del colore */
#define IDLE_STEP_TICKS		3		/* worm avanza ogni 3 tick = 60 ms, un giro ~2,7 s */

/* ascolto */
#define LISTEN_R			0
#define LISTEN_G			255
#define LISTEN_B			0
#define LISTEN_BASE_MIN		20		/* respiro della base: minimo */
#define LISTEN_BASE_MAX		90		/* respiro della base: massimo */
#define LISTEN_BREATH_TICKS	50		/* periodo del respiro: 50 tick = 1 s */
#define LISTEN_STEP_TICKS	1		/* worm avanza ogni tick = 20 ms, un giro ~0,9 s */
#define WAKE_TICKS			12		/* flash di risveglio: 12 tick = 240 ms */
#define WAKE_R				255		/* colore del flash */
#define WAKE_G				255
#define WAKE_B				255

/* risposta */
#define SPEAK_R				160
#define SPEAK_G				0
#define SPEAK_B				255
#define SPEAK_BASE			40		/* base tenue sempre accesa */
#define SPEAK_ROT_TICKS		4		/* il punto di partenza ruota ogni 80 ms */
#define SPEAK_MAX			255		/* luminosita' massima con la voce piu' forte */

/*
 * Come reagisce RING_SPEAK alla voce:
 *   SPEAK_MODE_BRIGHT  tutta la corona cambia luminosita' (da SPEAK_BASE a SPEAK_MAX)
 *   SPEAK_MODE_SPREAD  la luce si allarga dal punto di partenza (piu' forte = piu' LED)
 *   SPEAK_MODE_BOTH    tutte e due
 */
#define SPEAK_MODE_BRIGHT	0
#define SPEAK_MODE_SPREAD	1
#define SPEAK_MODE_BOTH		2
#ifndef SPEAK_MODE
#define SPEAK_MODE			SPEAK_MODE_BRIGHT
#endif
#define SPEAK_DECAY_SHIFT	4		/* rilascio: il livello cala di 1/16 a ogni tick (~0,2 s a meta') */

/* elaborazione */
#define THINK_R				0
#define THINK_G				180
#define THINK_B				255
#define THINK_BASE			15		/* base tenue */
#define THINK_LEN			6		/* lunghezza di ogni cometa */
#define THINK_STEP_TICKS	1		/* le comete avanzano ogni 20 ms */

/* microfono disattivato */
#define MUTE_R				255
#define MUTE_G				0
#define MUTE_B				0
#define MUTE_LEVEL			120		/* rosso fisso, non abbagliante */

/* errore */
#define ERROR_R				255
#define ERROR_G				80
#define ERROR_B				0
#define ERROR_LEVEL			200
#define ERROR_BLINK_TICKS	50		/* lampeggio: periodo 1 s, acceso meta' */

/* volume */
#define VOL_R				255
#define VOL_G				255
#define VOL_B				255
#define VOL_BASE			15		/* LED fuori dall'arco: tenui */
#define VOL_SHOW_TICKS		100		/* resta visibile 2 s */

/* gamma: metti 0 se la tua visualizzazione la applica gia' */
#ifndef WS2812_USE_GAMMA
#define WS2812_USE_GAMMA	1
#endif

/* ------------------------------------------------------------------ */

static const uint8_t ring_gamma[256] =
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

static ring_state_t	ring_state = RING_OFF;
static uint32_t		ring_tick;			/* tick dall'ultimo cambio di stato */
static uint16_t		ring_head;			/* testa del worm / punto di partenza */
static uint8_t		ring_env;			/* inviluppo voce 0-255 */
static uint8_t		frame[WS2812_NUM_LEDS][3];	/* frame lineare (prima della gamma) */
static ring_dir_t	ring_dir = RING_DIR_CW;		/* direzione di rotazione */
static uint16_t		vol_ticks;					/* tick rimanenti del volume */
static uint8_t		vol_percent;				/* volume da mostrare 0-100 */

static void ring_max_led(int16_t led, uint8_t r, uint8_t g, uint8_t b, uint8_t level);

/* rilascio dell'inviluppo audio: cala piano se non arrivano nuovi valori */
static void ring_env_decay(void)
{
	if (ring_env)
		ring_env -= (uint8_t)((ring_env >> SPEAK_DECAY_SHIFT) + 1);
}

/* arco simmetrico attorno a 'center', lungo in proporzione a 'amount' (0-255) */
static void ring_arc(uint16_t center, uint8_t amount, uint8_t r, uint8_t g, uint8_t b)
{
uint16_t	arm, i;
uint8_t		level;

	if (amount == 0)
		return;
	arm = (uint16_t)(((uint32_t)amount * (WS2812_NUM_LEDS / 2)) / 255);
	for (i = 0; i <= arm; i++)
	{
		/* dal centro (100%) verso l'esterno (circa 40%) */
		level = (uint8_t)(255 - (i * 150) / (arm + 1));
		ring_max_led((int16_t)center + i, r, g, b, level);
		ring_max_led((int16_t)center - i, r, g, b, level);
	}
}

/* avanza la testa di un LED nella direzione scelta */
static void ring_advance(void)
{
	ring_head = (uint16_t)(((int16_t)ring_head + ring_dir + WS2812_NUM_LEDS) % WS2812_NUM_LEDS);
}

/* --- funzioni di disegno sul frame lineare --- */

static void ring_fill(uint8_t r, uint8_t g, uint8_t b, uint8_t level)
{
uint16_t	i;
	for (i = 0; i < WS2812_NUM_LEDS; i++)
	{
		frame[i][0] = (uint8_t)((r * level) / 255);
		frame[i][1] = (uint8_t)((g * level) / 255);
		frame[i][2] = (uint8_t)((b * level) / 255);
	}
}

/* somma un LED tenendo il valore piu' alto per canale (il worm "sopra" la base) */
static void ring_max_led(int16_t led, uint8_t r, uint8_t g, uint8_t b, uint8_t level)
{
uint8_t		v;
	while (led < 0)
		led += WS2812_NUM_LEDS;
	led %= WS2812_NUM_LEDS;

	v = (uint8_t)((r * level) / 255);	if (v > frame[led][0]) frame[led][0] = v;
	v = (uint8_t)((g * level) / 255);	if (v > frame[led][1]) frame[led][1] = v;
	v = (uint8_t)((b * level) / 255);	if (v > frame[led][2]) frame[led][2] = v;
}

/* worm: testa al 100%, coda che cala fino a 1/8, sempre dietro la testa */
static void ring_worm(uint16_t head, uint8_t r, uint8_t g, uint8_t b)
{
uint8_t		k;
	for (k = 0; k < WORM_LEN; k++)
		ring_max_led((int16_t)head - (int16_t)k * ring_dir, r, g, b,
				(uint8_t)((255 * (WORM_LEN - k)) / WORM_LEN));
}

/* onda triangolare 0..255..0 su 'period' tick */
static uint8_t ring_triangle(uint32_t tick, uint32_t period)
{
uint32_t	ph = tick % period;
	if (ph < period / 2)
		return (uint8_t)((ph * 510) / period);
	return (uint8_t)(((period - ph) * 510) / period > 255 ? 255 : ((period - ph) * 510) / period);
}

/* copia il frame in LED_Frame applicando la gamma */
static void ring_output(void)
{
uint16_t	i;
	for (i = 0; i < WS2812_NUM_LEDS; i++)
	{
#if WS2812_USE_GAMMA
		LED_Frame[i].R = ring_gamma[frame[i][0]];
		LED_Frame[i].G = ring_gamma[frame[i][1]];
		LED_Frame[i].B = ring_gamma[frame[i][2]];
#else
		LED_Frame[i].R = frame[i][0];
		LED_Frame[i].G = frame[i][1];
		LED_Frame[i].B = frame[i][2];
#endif
	}
}

/* --- animazioni --- */

static void ring_anim_idle(void)
{
	ring_fill(IDLE_R, IDLE_G, IDLE_B, IDLE_BASE);
	ring_worm(ring_head, IDLE_R, IDLE_G, IDLE_B);
	if ((ring_tick % IDLE_STEP_TICKS) == 0)
		ring_advance();
}

static void ring_anim_listen(void)
{
uint8_t		base;

	base = LISTEN_BASE_MIN +
		   (uint8_t)(((LISTEN_BASE_MAX - LISTEN_BASE_MIN) * ring_triangle(ring_tick, LISTEN_BREATH_TICKS)) / 255);
	ring_fill(LISTEN_R, LISTEN_G, LISTEN_B, base);
	ring_worm(ring_head, LISTEN_R, LISTEN_G, LISTEN_B);

	/* VU: arco che segue la voce dell'utente (led_ring_set_level dal microfono) */
	ring_arc(ring_head, ring_env, LISTEN_R, LISTEN_G, LISTEN_B);
	ring_env_decay();

	/* flash di risveglio all'ingresso nello stato, che si spegne in WAKE_TICKS */
	if (ring_tick < WAKE_TICKS)
	{
	uint16_t	i;
	uint8_t		f = (uint8_t)((255 * (WAKE_TICKS - ring_tick)) / WAKE_TICKS);
		for (i = 0; i < WS2812_NUM_LEDS; i++)
			ring_max_led((int16_t)i, WAKE_R, WAKE_G, WAKE_B, f);
	}

	if ((ring_tick % LISTEN_STEP_TICKS) == 0)
		ring_advance();
}

static void ring_anim_speak(void)
{
#if (SPEAK_MODE == SPEAK_MODE_BRIGHT) || (SPEAK_MODE == SPEAK_MODE_BOTH)
	/* luminosita' di tutta la corona: segue la voce */
	ring_fill(SPEAK_R, SPEAK_G, SPEAK_B,
			  (uint8_t)(SPEAK_BASE + ((uint16_t)ring_env * (SPEAK_MAX - SPEAK_BASE)) / 255));
#else
	ring_fill(SPEAK_R, SPEAK_G, SPEAK_B, SPEAK_BASE);
#endif

#if (SPEAK_MODE == SPEAK_MODE_SPREAD) || (SPEAK_MODE == SPEAK_MODE_BOTH)
	/* la luce si allarga dal punto di partenza in base alla voce */
	ring_arc(ring_head, ring_env, SPEAK_R, SPEAK_G, SPEAK_B);
#endif

	ring_env_decay();

	if ((ring_tick % SPEAK_ROT_TICKS) == 0)
		ring_advance();
}

static void ring_anim_think(void)
{
uint8_t		k, level;
int16_t		h1, h2;

	ring_fill(THINK_R, THINK_G, THINK_B, THINK_BASE);

	/* due comete: una nella direzione scelta, l'altra al contrario */
	h1 = (int16_t)ring_head;
	h2 = (int16_t)(WS2812_NUM_LEDS - 1) - (int16_t)ring_head;
	for (k = 0; k < THINK_LEN; k++)
	{
		level = (uint8_t)((255 * (THINK_LEN - k)) / THINK_LEN);
		ring_max_led(h1 - (int16_t)k * ring_dir, THINK_R, THINK_G, THINK_B, level);
		ring_max_led(h2 + (int16_t)k * ring_dir, THINK_R, THINK_G, THINK_B, level);
	}

	if ((ring_tick % THINK_STEP_TICKS) == 0)
		ring_advance();
}

static void ring_anim_mute(void)
{
	ring_fill(MUTE_R, MUTE_G, MUTE_B, MUTE_LEVEL);
}

static void ring_anim_error(void)
{
	if ((ring_tick % ERROR_BLINK_TICKS) < (ERROR_BLINK_TICKS / 2))
		ring_fill(ERROR_R, ERROR_G, ERROR_B, ERROR_LEVEL);
	else
		ring_fill(0, 0, 0, 0);
}

/* volume: arco dal LED 0 nella direzione scelta, lungo in proporzione al volume */
static void ring_anim_volume(void)
{
uint16_t	n, i;

	ring_fill(VOL_R, VOL_G, VOL_B, VOL_BASE);
	n = (uint16_t)(((uint32_t)vol_percent * WS2812_NUM_LEDS + 50) / 100);
	for (i = 0; i < n; i++)
		ring_max_led((int16_t)i * ring_dir, VOL_R, VOL_G, VOL_B, 255);
}

/* --- interfaccia --- */

void led_ring_set_state(ring_state_t state)
{
	if (state == ring_state)
		return;
	ring_state = state;
	ring_tick = 0;
	ring_env = 0;
}

ring_state_t led_ring_get_state(void)
{
	return ring_state;
}

void led_ring_set_direction(ring_dir_t dir)
{
	ring_dir = (dir == RING_DIR_CCW) ? RING_DIR_CCW : RING_DIR_CW;
}

ring_dir_t led_ring_get_direction(void)
{
	return ring_dir;
}

void led_ring_set_level(uint8_t level)
{
	if (level > ring_env)			/* attacco immediato */
		ring_env = level;
}

void led_ring_word(void)
{
	ring_env = 255;					/* impulso pieno, poi cala da solo */
}

void led_ring_show_volume(uint8_t percent)
{
	vol_percent = (percent > 100) ? 100 : percent;
	vol_ticks = VOL_SHOW_TICKS;			/* ogni nuova chiamata riparte da 2 s */
}

void led_ring_update(void)
{
	switch (ring_state)
	{
	case RING_IDLE:		ring_anim_idle();					break;
	case RING_LISTEN:	ring_anim_listen();					break;
	case RING_SPEAK:	ring_anim_speak();					break;
	case RING_THINK:	ring_anim_think();					break;
	case RING_MUTE:		ring_anim_mute();					break;
	case RING_ERROR:	ring_anim_error();					break;
	default:			ring_fill(0, 0, 0, 0);				break;
	}

	/* il volume si disegna sopra lo stato in corso, che intanto continua */
	if (vol_ticks)
	{
		ring_anim_volume();
		vol_ticks--;
	}

	ring_output();
	ring_tick++;
}

#endif //#ifndef	SAMPLE_PROCESSES_ENABLED
