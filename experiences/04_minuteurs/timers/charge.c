/*
 * Charge du processeur : voir charge.h.
 */
#include "contiki.h"
#include "sys/rtimer.h"
#include "charge.h"
#include "mesure.h"
#include <stdio.h>

#if CHARGE

static int fini = 0;
static unsigned long nb_blocs = 0;
static unsigned long duree_blocs = 0;   /* ticks rtimer */

PROCESS(calcul_process, "calcul");
/*---------------------------------------------------------------------------*/
/* Un bloc de calcul ("volatile" empeche le compilateur de supprimer la boucle) */
static void
bloc_de_calcul(void)
{
  volatile unsigned long somme = 0;
  unsigned long k;

  for(k = 0; k < ITERATIONS; k++) {
    somme += k;
  }
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(calcul_process, ev, data)
{
  static rtimer_clock_t debut;

  PROCESS_BEGIN();

  while(!fini) {
    debut = RTIMER_NOW();
    bloc_de_calcul();
    duree_blocs += RTIMER_NOW() - debut;
    nb_blocs++;

    /* On rend la main : les autres processus peuvent tourner */
    PROCESS_PAUSE();
  }

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
void
charge_demarrer(void)
{
  process_start(&calcul_process, NULL);
}
/*---------------------------------------------------------------------------*/
void
charge_arreter(void)
{
  fini = 1;
  printf("CHARGE | bloc de calcul de %lu tours | %lu us en moyenne | %lu blocs\n",
         (unsigned long)ITERATIONS,
         nb_blocs ? UNITES_EN_US(duree_blocs, RTIMER_SECOND) / nb_blocs : 0,
         nb_blocs);
}

#else /* CHARGE */

void charge_demarrer(void) {}
void charge_arreter(void) {}

#endif /* CHARGE */
