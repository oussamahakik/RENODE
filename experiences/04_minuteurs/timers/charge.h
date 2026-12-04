/*
 * Charge du processeur (option CHARGE=1 du Makefile).
 *
 * Un processus "calcul" repete sans arret un bloc de calcul (une boucle de
 * ITERATIONS tours) puis rend la main, comme dans le test etimer_charge.
 * Avec CHARGE=0 ces fonctions ne font rien.
 */
#ifndef CHARGE_H_
#define CHARGE_H_

void charge_demarrer(void);   /* lance le processus de calcul */
void charge_arreter(void);    /* l'arrete et affiche la ligne CHARGE */

#endif /* CHARGE_H_ */
