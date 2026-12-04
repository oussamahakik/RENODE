/*
 * Test du minuteur rtimer (real-time timer).
 *
 * Le rtimer compte en ticks du Sleep Timer (32768 par seconde), bien plus
 * fins que les tics de l'horloge systeme. A la fin de l'attente, la puce
 * declenche une INTERRUPTION : la fonction "rappel" s'execute tout de suite,
 * meme si un autre processus est en train de calculer.
 *
 * Contraintes du rtimer :
 *   - un seul rtimer a la fois ;
 *   - le rappel s'execute dans une interruption : il doit etre tres court
 *     (pas de printf). Il note l'heure et relance le rtimer, c'est tout.
 *
 * Protocole commun : voir mesure.h.
 */
#include "contiki.h"
#include "dev/leds.h"
#include "sys/rtimer.h"
#include "mesure.h"
#include "charge.h"
#include <stdio.h>

PROCESS(test_process, "test rtimer");
AUTOSTART_PROCESSES(&test_process);

static struct rtimer rt;
static rtimer_clock_t periode;     /* duree d'une attente, en ticks */
static rtimer_clock_t echeance;    /* heure prevue de la prochaine fin d'attente */
static int cible;

/* Appelee dans une interruption a chaque fin d'attente */
static void
rappel(struct rtimer *t, void *ptr)
{
  mesure_instant();
  leds_toggle(LEDS_RED);

  if(mesure_nb() < cible) {
    /* Comme etimer_reset : on part de l'echeance prevue, pas de l'heure actuelle */
    echeance += periode;
    rtimer_set(t, echeance, 0, rappel, NULL);
  } else {
    process_poll(&test_process);
  }
}
/*---------------------------------------------------------------------------*/
static void
lancer(rtimer_clock_t ticks, int nb_instants)
{
  periode = ticks;
  cible = nb_instants;
  echeance = RTIMER_NOW() + periode;
  rtimer_set(&rt, echeance, 0, rappel, NULL);
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(test_process, ev, data)
{
  static int d;
  static unsigned long ticks;

  PROCESS_BEGIN();

  mesure_config("rtimer", "ticks");
  charge_demarrer();

  /* 1) DUREES */
  for(d = 0; d < nb_durees; d++) {
    ticks = EN_UNITES(durees[d], RTIMER_SECOND);
    mesure_debut(durees[d].nom, ticks, UNITES_EN_US(ticks, RTIMER_SECOND));

    lancer(ticks, NB_MESURES + 1);
    PROCESS_WAIT_EVENT_UNTIL(ev == PROCESS_EVENT_POLL);
    mesure_fin();
  }

  /* 2) DERIVE */
  mesure_debut("derive", RTIMER_SECOND, 1000000UL);
  lancer(RTIMER_SECOND, NB_DERIVE + 1);
  PROCESS_WAIT_EVENT_UNTIL(ev == PROCESS_EVENT_POLL);
  mesure_fin_derive();

  charge_arreter();
  printf("Fin du test\n");

  PROCESS_END();
}
