/*
 * Test du minuteur timer (minuteur "passif").
 *
 * Le timer compte en tics de l'horloge systeme (128 par seconde), mais il ne
 * previent personne quand l'attente est finie. C'est au programme de
 * demander regulierement "est-ce fini ?" avec timer_expired().
 * Ici le processus pose la question, rend la main (PROCESS_PAUSE) puis
 * recommence, jusqu'a ce que la reponse soit oui.
 *
 * Protocole commun : voir mesure.h.
 */
#include "contiki.h"
#include "dev/leds.h"
#include "sys/timer.h"
#include "mesure.h"
#include "charge.h"
#include <stdio.h>

PROCESS(test_process, "test timer");
AUTOSTART_PROCESSES(&test_process);

PROCESS_THREAD(test_process, ev, data)
{
  static struct timer t;
  static int d, i;
  static unsigned long tics;

  PROCESS_BEGIN();

  mesure_config("timer", "tics");
  charge_demarrer();

  /* 1) DUREES */
  for(d = 0; d < nb_durees; d++) {
    tics = EN_UNITES(durees[d], CLOCK_SECOND);
    mesure_debut(durees[d].nom, tics, UNITES_EN_US(tics, CLOCK_SECOND));

    timer_set(&t, tics);
    for(i = 0; i <= NB_MESURES; i++) {
      while(!timer_expired(&t)) {   /* "est-ce fini ?" */
        PROCESS_PAUSE();             /* non : on rend la main et on redemande */
      }
      mesure_instant();
      leds_toggle(LEDS_RED);
      timer_reset(&t);   /* prochaine echeance = echeance precedente + tics */
    }
    mesure_fin();
  }

  /* 2) DERIVE */
  mesure_debut("derive", CLOCK_SECOND, 1000000UL);
  timer_set(&t, CLOCK_SECOND);
  for(i = 0; i <= NB_DERIVE; i++) {
    while(!timer_expired(&t)) {
      PROCESS_PAUSE();
    }
    mesure_instant();
    leds_toggle(LEDS_RED);
    timer_reset(&t);
  }
  mesure_fin_derive();

  charge_arreter();
  printf("Fin du test\n");

  PROCESS_END();
}
