/*
 * Test etimer avec le processeur occupe.
 *
 * Deux processus tournent en meme temps :
 *   - "led"    : la LED rouge change d'etat toutes les 500 ms (etimer),
 *                et on mesure chaque intervalle avec le rtimer ;
 *   - "calcul" : fait sans arret un bloc de calcul (une boucle de
 *                ITERATIONS tours), puis rend la main.
 *
 * Contiki ne peut pas interrompre un processus : quand l'etimer de la LED
 * arrive a son terme pendant un bloc de calcul, la LED doit attendre la fin
 * du bloc. Les intervalles ne font donc plus exactement 500 ms.
 *
 * Le temps d'un bloc depend de la vitesse du processeur :
 *   - vraie carte : 32 MHz ;
 *   - Renode      : reglage $mips dans le fichier .resc.
 * On compare la duree d'un bloc et l'irregularite des intervalles.
 */
#include "contiki.h"
#include "dev/leds.h"
#include "sys/rtimer.h"
#include <stdio.h>

#define NB_MESURES 50

/* Taille d'un bloc de calcul (modifiable : gmake ITERATIONS=50000) */
#ifndef ITERATIONS
#define ITERATIONS 100000
#endif

/* Conversion des ticks rtimer (32768 par seconde) en microsecondes
 * (calcul sur 64 bits pour ne pas depasser la capacite d'un nombre 32 bits) */
#define TICKS_EN_US(t) ((unsigned long)((unsigned long long)(t) * 15625ULL / 512ULL))

/* Partage entre les deux processus */
static int fini = 0;                  /* mis a 1 par "led" a la fin du test */
static unsigned long nb_blocs = 0;    /* nombre de blocs de calcul faits */
static unsigned long duree_blocs = 0; /* temps total passe a calculer (ticks rtimer) */

PROCESS(led_process, "led");
PROCESS(calcul_process, "calcul");
AUTOSTART_PROCESSES(&led_process, &calcul_process);

/*---------------------------------------------------------------------------*/
/* Un bloc de calcul : une boucle qui occupe le processeur.
 * "volatile" empeche le compilateur de supprimer la boucle. */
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

    /* On rend la main : les autres processus (dont "led") peuvent tourner */
    PROCESS_PAUSE();
  }

  PROCESS_END();
}
/*---------------------------------------------------------------------------*/
PROCESS_THREAD(led_process, ev, data)
{
  static struct etimer timer;
  static rtimer_clock_t instants[NB_MESURES];
  static int i;
  static unsigned long ecart, ecart_min, ecart_max, total;

  PROCESS_BEGIN();

  printf("CONFIG : LED toutes les 500 ms, %d mesures, bloc de calcul de %lu tours\n",
         NB_MESURES, (unsigned long)ITERATIONS);

  etimer_set(&timer, CLOCK_SECOND / 2);   /* 500 ms */

  /* 1) On fait clignoter la LED et on note l'heure (rtimer) a chaque fois */
  for(i = 0; i < NB_MESURES; i++) {
    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&timer));
    instants[i] = RTIMER_NOW();
    leds_toggle(LEDS_RED);
    etimer_reset(&timer);
  }

  /* On arrete le processus de calcul */
  fini = 1;

  /* 2) On affiche chaque intervalle */
  printf("Intervalles mesures (attendu : 500000 us)\n");

  ecart_min = 0xFFFFFFFF;
  ecart_max = 0;
  for(i = 1; i < NB_MESURES; i++) {
    ecart = instants[i] - instants[i - 1];
    printf("Intervalle %d : %lu ticks rtimer = %lu us\n", i, ecart, TICKS_EN_US(ecart));

    if(ecart < ecart_min) {
      ecart_min = ecart;
    }
    if(ecart > ecart_max) {
      ecart_max = ecart;
    }
  }

  /* 3) Le bilan */
  total = instants[NB_MESURES - 1] - instants[0];
  printf("BILAN : bloc de calcul %lu us en moyenne (%lu blocs), "
         "intervalle moyenne %lu us, min %lu us, max %lu us, ecart max-min %lu us\n",
         nb_blocs ? TICKS_EN_US(duree_blocs) / nb_blocs : 0,
         nb_blocs,
         TICKS_EN_US(total) / (NB_MESURES - 1),
         TICKS_EN_US(ecart_min),
         TICKS_EN_US(ecart_max),
         TICKS_EN_US(ecart_max - ecart_min));

  printf("Fin du test\n");

  PROCESS_END();
}
