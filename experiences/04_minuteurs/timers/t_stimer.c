/*
 * Test du minuteur stimer (minuteur en secondes).
 *
 * Le stimer compte en SECONDES entieres (horloge clock_seconds()). Comme le
 * timer, il est passif : le programme doit demander lui-meme
 * "est-ce fini ?" avec stimer_expired().
 * Il est fait pour les longues durees : les durees de moins d'une seconde
 * deviennent 0 s (quantification).
 *
 * Protocole commun : voir mesure.h.
 */
#include "contiki.h"
#include "dev/leds.h"
#include "sys/stimer.h"
#include "mesure.h"
#include "charge.h"
#include <stdio.h>

PROCESS(test_process, "test stimer");
AUTOSTART_PROCESSES(&test_process);

PROCESS_THREAD(test_process, ev, data)
{
  static struct stimer st;
  static int d, i;
  static unsigned long secondes;

  PROCESS_BEGIN();

  mesure_config("stimer", "s");
  charge_demarrer();

  /* 1) DUREES */
  for(d = 0; d < nb_durees; d++) {
    secondes = EN_UNITES(durees[d], 1);
    mesure_debut(durees[d].nom, secondes, UNITES_EN_US(secondes, 1));

    stimer_set(&st, secondes);
    for(i = 0; i <= NB_MESURES; i++) {
      while(!stimer_expired(&st)) {
        PROCESS_PAUSE();
      }
      mesure_instant();
      leds_toggle(LEDS_RED);
      stimer_reset(&st);   /* prochaine echeance = echeance precedente + duree */
    }
    mesure_fin();
  }

  /* 2) DERIVE */
  mesure_debut("derive", 1, 1000000UL);
  stimer_set(&st, 1);
  for(i = 0; i <= NB_DERIVE; i++) {
    while(!stimer_expired(&st)) {
      PROCESS_PAUSE();
    }
    mesure_instant();
    leds_toggle(LEDS_RED);
    stimer_reset(&st);
  }
  mesure_fin_derive();

  charge_arreter();
  printf("Fin du test\n");

  PROCESS_END();
}
