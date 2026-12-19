/*
 * led_ring.h
 *
 * Animazioni della corona WS2812 per assistente vocale.
 * Scrive solo in LED_Frame[]; la visualizzazione e' a carico del chiamante.
 */

#ifndef LED_RING_H_
#define LED_RING_H_

#include <stdint.h>

typedef enum
{
	RING_OFF = 0,		/* tutto spento */
	RING_IDLE,			/* attesa: base blu tenue + worm blu che gira lento */
	RING_LISTEN,		/* ascolto: flash di risveglio, poi verde che respira + worm veloce;
						   con led_ring_set_level() mostra anche la voce dell'utente (VU) */
	RING_SPEAK,			/* risposta: viola, reagisce al volume/parole */
	RING_THINK,			/* elaborazione: due comete che girano in versi opposti */
	RING_MUTE,			/* microfono disattivato: rosso fisso */
	RING_ERROR			/* errore / nessuna connessione: arancio lampeggiante */
} ring_state_t;

typedef enum
{
	RING_DIR_CW  =  1,	/* verso indici crescenti: LED 0 -> 1 -> 2 ... */
	RING_DIR_CCW = -1	/* verso indici decrescenti: LED 2 -> 1 -> 0 ... */
} ring_dir_t;

/* cambia animazione */
extern void			led_ring_set_state(ring_state_t state);
extern ring_state_t	led_ring_get_state(void);

/* direzione di rotazione (vale per tutti gli stati, si puo' cambiare in qualsiasi momento) */
extern void			led_ring_set_direction(ring_dir_t dir);
extern ring_dir_t	led_ring_get_direction(void);

/* durante RING_LISTEN (microfono) e RING_SPEAK (voce in uscita): livello audio 0-255 */
extern void			led_ring_set_level(uint8_t level);

/* durante RING_SPEAK: impulso a ogni parola (alternativa o in aggiunta al livello) */
extern void			led_ring_word(void);

/* mostra il volume (0-100 %) come arco per 2 secondi, poi torna allo stato in corso */
extern void			led_ring_show_volume(uint8_t percent);

/* da chiamare ogni LED_RING_TICK_MS (20 ms), poi visualizzare LED_Frame */
extern void			led_ring_update(void);

#endif /* LED_RING_H_ */
