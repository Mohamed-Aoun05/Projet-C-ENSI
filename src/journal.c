/* journal.c - Tache 4 : journalisation horodatee dans data/journal.txt */
#include <stdio.h>
#include <time.h>
#include "journal.h"

void horodatage(char *buf, size_t taille, const char *format)
{
    time_t t = time(NULL);
    strftime(buf, taille, format, localtime(&t));
}

void journaliser(float temp, int confirme, int brut, int consecutifs, Actionneur act)
{
    char ts[32];
    FILE *f = fopen(FICHIER_JOURNAL, "a");      /* "a" = ajout en fin de fichier */
    if (!f) {
        printf("Erreur : impossible d'ecrire %s\n", FICHIER_JOURNAL);
        return;
    }
    horodatage(ts, sizeof ts, "%Y-%m-%d %H:%M:%S");
    fprintf(f, "[%s] Temp=%.2f C | Niveau confirme=%d | Niveau brut=%d | Consecutifs=%d | Action=%s\n",
            ts, temp, confirme, brut, consecutifs, nom_actionneur(act));
    fclose(f);
}

void afficher_journal(void)
{
    char ligne[256];
    FILE *f = fopen(FICHIER_JOURNAL, "r");
    if (!f) {
        printf("Aucun journal pour le moment.\n");
        return;
    }
    printf("\n--- Journal ---\n");
    while (fgets(ligne, sizeof ligne, f))
        printf("%s", ligne);
    fclose(f);
}
