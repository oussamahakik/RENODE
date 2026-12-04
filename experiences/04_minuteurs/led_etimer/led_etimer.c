/*
 * Test LED + etimer : la LED rouge change d'etat toutes les 500 ms.
 *
 * A chaque changement, on note l'heure avec les DEUX horloges de la carte :
 *   - l'horloge systeme (clock_time) : 128 tics par seconde,
 *     c'est elle qui fait fonctionner l'etimer ;
 *   - le rtimer (RTIMER_NOW) : 32768 ticks par seconde, plus precis.
 *
 * Entre deux changements, on attend donc :
 *   - 64 tics systeme    (0,5 s x 128)
 *   - 16384 ticks rtimer (0,5 s x 32768)
 *
 * Le meme programme tourne sur la vraie carte et dans Renode :
 * on compare ensuite les deux logs.
 */
#include "contiki.h"
#include "dev/leds.h"
#include "sys/rtimer.h"
#include <stdio.h>

#define NB_MESURES 50

/* Conversion des ticks rtimer (32768 par seconde) en microsecondes et en ms */
/* (calcul sur 64 bits pour ne pas depasser la capacite d'un nombre 32 bits) */
#define TICKS_EN_US(t) ((unsigned long)((unsigned long long)(t) * 15625ULL / 512ULL))
#define TICKS_EN_MS(t) ((unsigned long)(t) * 1000UL / RTIMER_SECOND)

PROCESS(led_process, "LED etimer");
AUTOSTART_PROCESSES(&led_process);

PROCESS_THREAD(led_process, ev, data)
{
  static struct etimer timer;
  static clock_time_t heure_systeme[NB_MESURES];
  static rtimer_clock_t heure_rtimer[NB_MESURES];
  static int i;

  /* Pour le bilan (en ticks rtimer) */
  static unsigned long ecart, ecart_min, ecart_max, total;

  PROCESS_BEGIN();

  printf("CONFIG : LED toutes les 500 ms, %d mesures\n", NB_MESURES);

  etimer_set(&timer, CLOCK_SECOND / 2);   /* 500 ms */

  /* 1) On fait clignoter la LED et on note l'heure sur les deux horloges.
   *    Rien n'est affiche pendant la mesure, pour ne pas la perturber. */
  for(i = 0; i < NB_MESURES; i++) {
    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&timer));
    leds_toggle(LEDS_RED);
    heure_systeme[i] = clock_time();
    heure_rtimer[i] = RTIMER_NOW();
    etimer_reset(&timer);
  }


  /* 2) A la fin seulement, on affiche chaque intervalle */
  printf("Intervalles mesures (attendu : 64 tics systeme, 16384 ticks rtimer = 500000 us)\n");

  ecart_min = 0xFFFFFFFF;
  ecart_max = 0;
  for(i = 1; i < NB_MESURES; i++) {
    unsigned long tics = heure_systeme[i] - heure_systeme[i - 1];
    ecart = heure_rtimer[i] - heure_rtimer[i - 1];

    printf("Intervalle %d : %lu tics systeme, %lu ticks rtimer = %lu us\n",
           i, tics, ecart, TICKS_EN_US(ecart));

    if(ecart < ecart_min) {
      ecart_min = ecart;
    }
    if(ecart > ecart_max) {
      ecart_max = ecart;
    }
  }

  /* 3) Le bilan : une seule ligne, facile a comparer entre Renode et la carte */
  total = heure_rtimer[NB_MESURES - 1] - heure_rtimer[0];
  printf("BILAN : moyenne %lu us, min %lu us, max %lu us, "
         "total %lu ms (attendu %d ms), total systeme %lu tics (attendu %d)\n",
         TICKS_EN_US(total) / (NB_MESURES - 1),
         TICKS_EN_US(ecart_min),
         TICKS_EN_US(ecart_max),
         TICKS_EN_MS(total), (NB_MESURES - 1) * 500,
         (unsigned long)(heure_systeme[NB_MESURES - 1] - heure_systeme[0]),
         (NB_MESURES - 1) * 64);

  printf("Fin du test\n");

  PROCESS_END();
}
