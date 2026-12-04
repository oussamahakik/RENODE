/*
 * Partie commune : prise des mesures et affichage des resultats.
 * Voir mesure.h pour le protocole.
 */
#include "mesure.h"
#include <stdio.h>

/* Les durees testees (voir mesure.h) */
const struct duree durees[] = {
  { 1, 1000, "1 ms" },
  { 1, 128,  "7,8 ms" },   /* exactement 1 tic de l'horloge systeme */
  { 1, 100,  "10 ms" },
  { 1, 10,   "100 ms" },
  { 1, 1,    "1 s" },
  { 5, 1,    "5 s" },
};
const int nb_durees = sizeof(durees) / sizeof(durees[0]);

/* Conversion des ticks du chronometre (rtimer) en microsecondes */
#define TICKS_EN_US(t) UNITES_EN_US(t, RTIMER_SECOND)

#define NB_MAX (NB_DERIVE + 1)

static const char *nom_timer;
static const char *nom_unite;

/* Serie en cours */
static const char *nom_duree;
static unsigned long unites_serie;
static unsigned long attendu_serie_us;
static rtimer_clock_t instants[NB_MAX];   /* heures du chronometre */
static clock_time_t systeme_debut, systeme_fin;
static volatile int nb;
/*---------------------------------------------------------------------------*/
void
mesure_config(const char *timer, const char *unite)
{
  nom_timer = timer;
  nom_unite = unite;
  printf("CONFIG : timer %s, %d mesures par duree, derive %d x 1 s, charge %s\n",
         nom_timer, NB_MESURES, NB_DERIVE, CHARGE ? "oui" : "non");
}
/*---------------------------------------------------------------------------*/
void
mesure_debut(const char *nom, unsigned long unites, unsigned long attendu_us)
{
  nom_duree = nom;
  unites_serie = unites;
  attendu_serie_us = attendu_us;
  nb = 0;
}
/*---------------------------------------------------------------------------*/
void
mesure_instant(void)
{
  if(nb < NB_MAX) {
    instants[nb] = RTIMER_NOW();
    if(nb == 0) {
      systeme_debut = clock_time();
    }
    systeme_fin = clock_time();
    nb++;
  }
}
/*---------------------------------------------------------------------------*/
int
mesure_nb(void)
{
  return nb;
}
/*---------------------------------------------------------------------------*/
void
mesure_fin(void)
{
  int i;
  unsigned long ecart, ecart_min = 0xFFFFFFFF, ecart_max = 0, total;

  /* Le premier instant sert de point de depart : nb instants = nb-1 intervalles */
  for(i = 1; i < nb; i++) {
    ecart = instants[i] - instants[i - 1];
    if(ecart < ecart_min) {
      ecart_min = ecart;
    }
    if(ecart > ecart_max) {
      ecart_max = ecart;
    }
  }
  total = instants[nb - 1] - instants[0];

  printf("RESULTAT %s | %s | %lu %s | attendu %lu us | moyenne %lu us | "
         "min %lu us | max %lu us | gigue %lu us\n",
         nom_timer, nom_duree, unites_serie, nom_unite, attendu_serie_us,
         TICKS_EN_US(total) / (nb - 1),
         TICKS_EN_US(ecart_min), TICKS_EN_US(ecart_max),
         TICKS_EN_US(ecart_max - ecart_min));
}
/*---------------------------------------------------------------------------*/
void
mesure_fin_derive(void)
{
  unsigned long total_us = TICKS_EN_US(instants[nb - 1] - instants[0]);
  unsigned long attendu_us = (unsigned long)(nb - 1) * 1000000UL;
  unsigned long systeme = (unsigned long)(systeme_fin - systeme_debut);

  /* ecart signe entre la duree mesuree et la duree attendue */
  long ecart_us = (long)total_us - (long)attendu_us;

  printf("DERIVE %s | %d x 1 s | total %lu us | attendu %lu us | ecart %ld us | "
         "horloge systeme %lu tics (attendu %lu)\n",
         nom_timer, nb - 1, total_us, attendu_us, ecart_us,
         systeme, (unsigned long)(nb - 1) * CLOCK_SECOND);
}
