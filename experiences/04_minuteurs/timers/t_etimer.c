/*
 * Test du minuteur etimer (event timer).
 *
 * L'etimer compte en tics de l'horloge systeme (128 par seconde).
 * Quand l'attente est finie, Contiki envoie un evenement au processus,
 * qui se reveille. Le processus dort pendant l'attente.
 *
 * Protocole commun : voir mesure.h.
 */
#include "contiki.h"
#include "dev/leds.h"
#include "mesure.h"
#include "charge.h"
#include <stdio.h>

PROCESS(test_process, "test etimer");
AUTOSTART_PROCESSES(&test_process);

PROCESS_THREAD(test_process, ev, data)
{
  static struct etimer et;
  static int d, i;
  static unsigned long tics;

  PROCESS_BEGIN();

  mesure_config("etimer", "tics");
  charge_demarrer();

  /* 1) DUREES */
  for(d = 0; d < nb_durees; d++) {
    tics = EN_UNITES(durees[d], CLOCK_SECOND);
    mesure_debut(durees[d].nom, tics, UNITES_EN_US(tics, CLOCK_SECOND));

    etimer_set(&et, tics);
    for(i = 0; i <= NB_MESURES; i++) {
      PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&et));   /* dormir */
      mesure_instant();
      leds_toggle(LEDS_RED);
      etimer_reset(&et);   /* prochaine echeance = echeance precedente + tics */
    }
    mesure_fin();
  }

  /* 2) DERIVE : NB_DERIVE attentes de 1 s a la suite */
  mesure_debut("derive", CLOCK_SECOND, 1000000UL);
  etimer_set(&et, CLOCK_SECOND);
  for(i = 0; i <= NB_DERIVE; i++) {
    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&et));
    mesure_instant();
    leds_toggle(LEDS_RED);
    etimer_reset(&et);
  }
  mesure_fin_derive();

  charge_arreter();
  printf("Fin du test\n");

  PROCESS_END();
}
