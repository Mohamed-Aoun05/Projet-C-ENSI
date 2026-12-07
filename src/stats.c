/* stats.c - Tache 6 : statistiques et rapport journalier */
#include <string.h>
#include "stats.h"
#include "journal.h"   /* horodatage() */

void stats_init(Stats *s)
{
    memset(s, 0, sizeof *s);
}

void stats_ajouter(Stats *s, float temp, int confirme, int intervalle)
{
    if (s->nb_mesures == 0) s->min = s->max = temp;   /* premiere mesure */
    if (temp < s->min) s->min = temp;
    if (temp > s->max) s->max = temp;
    s->somme += temp;
    s->nb_mesures++;

    if (confirme > 0) {
        s->nb_alertes[confirme]++;
        s->duree_alerte += intervalle;
    }
}

void stats_ecrire(const Stats *s, FILE *sortie)
{
    if (s->nb_mesures == 0) {
        fprintf(sortie, "Aucune mesure disponible.\n");
        return;
    }
    fprintf(sortie, "Nombre de mesures        : %d\n", s->nb_mesures);
    fprintf(sortie, "Temperature moyenne      : %.2f C\n", s->somme / s->nb_mesures);
    fprintf(sortie, "Temperature minimale     : %.2f C\n", s->min);
    fprintf(sortie, "Temperature maximale     : %.2f C\n", s->max);
    fprintf(sortie, "Alertes niveau 1 (avert.): %d\n", s->nb_alertes[1]);
    fprintf(sortie, "Alertes niveau 2 (moder.): %d\n", s->nb_alertes[2]);
    fprintf(sortie, "Alertes niveau 3 (crit.) : %d\n", s->nb_alertes[3]);
    fprintf(sortie, "Duree totale en alerte   : %ld s (%ld min %ld s)\n",
            s->duree_alerte, s->duree_alerte / 60, s->duree_alerte % 60);
}

void generer_rapport(const Stats *s, const Config *c)
{
    char date[32];
    FILE *f = fopen(FICHIER_RAPPORT, "w");
    if (!f) {
        printf("Erreur : impossible d'ecrire %s\n", FICHIER_RAPPORT);
        return;
    }
    horodatage(date, sizeof date, "%Y-%m-%d %H:%M:%S");
    fprintf(f, "===== RAPPORT JOURNALIER =====\n");
    fprintf(f, "Genere le : %s\n", date);
    fprintf(f, "Seuils    : [%.2f ; %.2f] C\n\n", c->seuil_min, c->seuil_max);
    stats_ecrire(s, f);           /* meme fonction que pour l'ecran */
    fclose(f);
    printf("Rapport genere dans %s\n", FICHIER_RAPPORT);
}
