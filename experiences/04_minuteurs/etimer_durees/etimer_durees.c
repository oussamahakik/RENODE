/*
 * Test etimer avec plusieurs durees : 1 tic, 10 ms, 100 ms, 1 s et 5 s.
 *
 * Pour chaque duree, la LED rouge change d'etat NB_MESURES fois et on mesure
 * chaque intervalle avec le rtimer (32768 ticks par seconde).
 *
 * L'horloge systeme compte 128 tics par seconde (1 tic = 7812,5 us).
 * Une duree qui ne tombe pas juste sur un nombre entier de tics est arrondie :
 *   - CLOCK_SECOND / 100 = 1 tic   -> 7812 us au lieu de 10 ms
 *   - CLOCK_SECOND / 10  = 12 tics -> 93750 us au lieu de 100 ms
 * On verifie que Renode fait le meme arrondi que la vraie carte.
 *
 * Le meme programme tourne sur la vraie carte et dans Renode :
 * on compare ensuite les lignes DUREE des deux logs.
 */
#include "contiki.h"
#include "dev/leds.h"
#include "sys/rtimer.h"
#include <stdio.h>

#define NB_MESURES 10

/* Conversion des ticks rtimer (32768 par seconde) en microsecondes
 * (calcul sur 64 bits pour ne pas depasser la capacite d'un nombre 32 bits) */
#define TICKS_EN_US(t) ((unsigned long)((unsigned long long)(t) * 15625ULL / 512ULL))

/* Conversion des tics systeme (128 par seconde) en microsecondes */
#define TICS_EN_US(t) ((unsigned long)(t) * 15625UL / 2UL)

/* Les durees testees, dans l'ordre */
static const struct {
  clock_time_t tics;   /* duree donnee a l'etimer, en tics systeme */
  const char *nom;     /* ce qu'on a demande, pour l'affichage */
} durees[] = {
  { 1,                "1 tic" },
  { CLOCK_SECOND / 100, "10 ms" },
  { CLOCK_SECOND / 10,  "100 ms" },
  { CLOCK_SECOND,       "1 s" },
  { CLOCK_SECOND * 5,   "5 s" },
};
#define NB_DUREES (sizeof(durees) / sizeof(durees[0]))

PROCESS(durees_process, "etimer durees");
AUTOSTART_PROCESSES(&durees_process);

PROCESS_THREAD(durees_process, ev, data)
{
  static struct etimer timer;
  static int d, i;
  static rtimer_clock_t precedent, maintenant;
  static unsigned long ecart, ecart_min, ecart_max, total;

  PROCESS_BEGIN();

  printf("CONFIG : %d durees, %d mesures par duree\n", (int)NB_DUREES, NB_MESURES);

  for(d = 0; d < NB_DUREES; d++) {

    /* 1) Point de depart : on attend une premiere fin d'etimer.
     *    La toute premiere attente peut etre plus courte, car on demarre
     *    au milieu d'un tic : on ne la compte pas. */
    etimer_set(&timer, durees[d].tics);
    PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&timer));
    precedent = RTIMER_NOW();
    etimer_reset(&timer);

    /* 2) Les mesures : rien n'est affiche pendant ce temps */
    ecart_min = 0xFFFFFFFF;
    ecart_max = 0;
    total = 0;
    for(i = 0; i < NB_MESURES; i++) {
      PROCESS_WAIT_EVENT_UNTIL(etimer_expired(&timer));
      maintenant = RTIMER_NOW();
      leds_toggle(LEDS_RED);
      etimer_reset(&timer);

      ecart = maintenant - precedent;
      precedent = maintenant;

      total += ecart;
      if(ecart < ecart_min) {
        ecart_min = ecart;
      }
      if(ecart > ecart_max) {
        ecart_max = ecart;
      }
    }

    /* 3) Une ligne par duree, facile a comparer entre Renode et la carte */
    printf("DUREE %s : etimer = %lu tics = %lu us attendus, "
           "mesure moyenne %lu us, min %lu us, max %lu us\n",
           durees[d].nom,
           (unsigned long)durees[d].tics,
           TICS_EN_US(durees[d].tics),
           TICKS_EN_US(total) / NB_MESURES,
           TICKS_EN_US(ecart_min),
           TICKS_EN_US(ecart_max));
  }

  printf("Fin du test\n");

  PROCESS_END();
}
