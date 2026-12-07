/* saisie.c - lecture securisee au clavier */
#include <stdio.h>
#include "saisie.h"

int lire_int(const char *invite)
{
    char ligne[64];
    int v;
    for (;;) {
        printf("%s", invite);
        if (!fgets(ligne, sizeof ligne, stdin)) return 0;    /* fin d'entree */
        if (sscanf(ligne, "%d", &v) == 1) return v;
        printf("Entree invalide, reessayez.\n");
    }
}

float lire_float(const char *invite)
{
    char ligne[64];
    float v;
    for (;;) {
        printf("%s", invite);
        if (!fgets(ligne, sizeof ligne, stdin)) return 0;
        if (sscanf(ligne, "%f", &v) == 1) return v;
        printf("Entree invalide, reessayez.\n");
    }
}
