
/*
 * Test LED + etimer :
 * La LED change de couleur toutes les 500 ms.
 */
#include "contiki.h"
#include "dev/leds.h"
#include "sys/rtimer.h"
#include <stdio.h>

#define NB_MESURES 50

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
  static int couleur = 0;

  static unsigned long ecart, ecart_min, ecart_max, total;

  PROCESS_BEGIN();

  printf("CONFIG : changement de couleur toutes les 500 ms, %d mesures\n",
         NB_MESURES);

  etimer_set(&timer, CLOCK_SECOND / 2);

  for(i = 0; i < NB_MESURES; i++) {

    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&timer));

    /* Éteindre toutes les couleurs */
    leds_off(LEDS_ALL);

    /* Changer de couleur à chaque clignotement */
    switch(couleur) {
      case 0:
        leds_on(LEDS_RED);
        break;

      case 1:
        leds_on(LEDS_GREEN);
        break;

      case 2:
        leds_on(LEDS_BLUE);
        break;
    }

    couleur = (couleur + 1) % 3;

    /* Mesure des deux horloges */
    heure_systeme[i] = clock_time();
    heure_rtimer[i] = RTIMER_NOW();

    etimer_reset(&timer);
  }

  printf("Intervalles mesures (attendu : 64 tics systeme, "
         "16384 ticks rtimer = 500000 us)\n");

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
