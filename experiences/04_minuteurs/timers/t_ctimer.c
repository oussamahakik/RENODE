/*
 * Test du minuteur ctimer (callback timer).
 *
 * Le ctimer compte en tics de l'horloge systeme (128 par seconde), comme
 * l'etimer (il est d'ailleurs construit avec un etimer). La difference :
 * a la fin de l'attente, Contiki appelle une fonction ("rappel") au lieu
 * de reveiller le processus.
 *
 * Protocole commun : voir mesure.h.
 */
#include "contiki.h"
#include "dev/leds.h"
#include "mesure.h"
#include "charge.h"
#include <stdio.h>

PROCESS(test_process, "test ctimer");
AUTOSTART_PROCESSES(&test_process);

static struct ctimer ct;
static int cible;   /* nombre d'instants a noter dans la serie */

/* Appelee par Contiki a chaque fin d'attente */
static void
rappel(void *ptr)
{
  mesure_instant();
  leds_toggle(LEDS_RED);

  if(mesure_nb() < cible) {
    ctimer_reset(&ct);              /* prochaine echeance = precedente + duree */
  } else {
    process_poll(&test_process);    /* serie finie : on previent le processus */
  }
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(test_process, ev, data)
{
  static int d;
  static unsigned long tics;

  PROCESS_BEGIN();

  mesure_config("ctimer", "tics");
  charge_demarrer();

  /* 1) DUREES */
  for(d = 0; d < nb_durees; d++) {
    tics = EN_UNITES(durees[d], CLOCK_SECOND);
    mesure_debut(durees[d].nom, tics, UNITES_EN_US(tics, CLOCK_SECOND));

    cible = NB_MESURES + 1;
    ctimer_set(&ct, tics, rappel, NULL);
    PROCESS_WAIT_EVENT_UNTIL(ev == PROCESS_EVENT_POLL);   /* attendre la fin */
    mesure_fin();
  }

  /* 2) DERIVE */
  mesure_debut("derive", CLOCK_SECOND, 1000000UL);
  cible = NB_DERIVE + 1;
  ctimer_set(&ct, CLOCK_SECOND, rappel, NULL);
  PROCESS_WAIT_EVENT_UNTIL(ev == PROCESS_EVENT_POLL);
  mesure_fin_derive();

  charge_arreter();
  printf("Fin du test\n");

  PROCESS_END();
}
