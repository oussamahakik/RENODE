/*
 * Partie commune aux cinq programmes de test des minuteurs (timers).
 *
 * Chaque programme utilise un type de minuteur different (etimer, ctimer,
 * rtimer, timer, stimer) mais suit exactement le meme protocole :
 *
 *   1) DUREES : pour chaque duree de la liste "durees" ci-dessous, la LED
 *      change d'etat a chaque fin d'attente et on mesure NB_MESURES
 *      intervalles avec le chronometre (rtimer, 32768 ticks par seconde).
 *      -> exactitude, gigue, quantification
 *
 *   2) DERIVE : NB_DERIVE intervalles de 1 s a la suite. On compare la duree
 *      totale mesuree a la duree attendue.
 *      -> derive
 *
 *   3) Avec CHARGE=1 (option du Makefile), un processus de calcul occupe le
 *      processeur pendant tout le test.
 *      -> influence de la charge
 *
 * Les resultats sont des lignes faciles a comparer :
 *   RESULTAT etimer | 100 ms | 12 tics | attendu 93750 us | moyenne ... | gigue ...
 *   DERIVE   etimer | 60 x 1 s | total ... | ecart ... | horloge systeme ...
 */
#ifndef MESURE_H_
#define MESURE_H_

#include "contiki.h"
#include "sys/rtimer.h"

#define NB_MESURES 10   /* intervalles mesures pour chaque duree */
#define NB_DERIVE  60   /* intervalles de 1 s pour la derive */

/*
 * Les durees testees, ecrites comme dans un vrai programme : une fraction de
 * seconde (mult / div). Chaque programme la convertit dans l'unite de son
 * minuteur avec une division entiere, par exemple pour un etimer :
 *   CLOCK_SECOND * 1 / 100  ->  128 / 100 = 1 tic
 * C'est cette division qui montre la quantification de chaque minuteur.
 */
struct duree {
  unsigned long mult;
  unsigned long div;
  const char *nom;
};
extern const struct duree durees[];
extern const int nb_durees;

/* Convertit une duree en unites d'un minuteur (par_seconde unites par s) */
#define EN_UNITES(d, par_seconde) \
  ((unsigned long)((unsigned long long)(par_seconde) * (d).mult / (d).div))

/* Duree reelle (en us) de n unites d'un minuteur */
#define UNITES_EN_US(n, par_seconde) \
  ((unsigned long)((unsigned long long)(n) * 1000000ULL / (par_seconde)))

/* A appeler une fois au debut : affiche la ligne CONFIG */
void mesure_config(const char *timer, const char *unite);

/* Debut d'une serie : on donne le nom de la duree, sa valeur dans l'unite
 * du minuteur et la duree attendue en microsecondes */
void mesure_debut(const char *nom, unsigned long unites, unsigned long attendu_us);

/* A appeler a chaque fin d'attente (juste avant de changer la LED).
 * Ne fait que noter l'heure : peut etre appelee dans une interruption. */
void mesure_instant(void);

/* Nombre d'instants deja notes dans la serie en cours */
int mesure_nb(void);

/* Fin d'une serie de DUREES : affiche la ligne RESULTAT */
void mesure_fin(void);

/* Fin de la serie DERIVE : affiche la ligne DERIVE */
void mesure_fin_derive(void);

#endif /* MESURE_H_ */
