/* stats.h - Tache 6 : statistiques et rapport journalier */
#ifndef STATS_H
#define STATS_H

#include <stdio.h>
#include "config.h"

#define FICHIER_RAPPORT "data/rapport_journalier.txt"

typedef struct {
    int    nb_mesures;
    double somme;           /* pour calculer la moyenne              */
    float  min, max;
    int    nb_alertes[4];   /* indices 1, 2, 3 = niveaux d'alerte    */
    long   duree_alerte;    /* secondes passees en alerte confirmee  */
} Stats;

void stats_init(Stats *s);
void stats_ajouter(Stats *s, float temp, int confirme, int intervalle);
void stats_ecrire(const Stats *s, FILE *sortie);       /* ecran ou fichier */
void generer_rapport(const Stats *s, const Config *c);

#endif
