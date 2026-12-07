/* config.c - Tache 1 : chargement, validation et sauvegarde de la configuration */
#include <stdio.h>
#include <string.h>
#include "config.h"

void config_defaut(Config *c)
{
    c->seuil_min = 18.0f;
    c->seuil_max = 26.0f;
    c->intervalle_mesure = 1;
    c->ecart_niveau2 = 3.0f;
    c->ecart_niveau3 = 6.0f;
    c->nb_consecutif = 3;
}

int config_valide(const Config *c)
{
    return c->seuil_min < c->seuil_max
        && c->intervalle_mesure > 0
        && c->ecart_niveau2 > 0
        && c->ecart_niveau3 > c->ecart_niveau2
        && c->nb_consecutif >= 1;
}

int config_sauvegarder(const Config *c)
{
    FILE *f = fopen(FICHIER_CONFIG, "w");
    if (!f) {
        printf("Erreur : impossible d'ecrire %s\n", FICHIER_CONFIG);
        return 0;
    }
    fprintf(f, "seuil_min=%.2f\n", c->seuil_min);
    fprintf(f, "seuil_max=%.2f\n", c->seuil_max);
    fprintf(f, "intervalle_mesure=%d\n", c->intervalle_mesure);
    fprintf(f, "ecart_niveau2=%.2f\n", c->ecart_niveau2);
    fprintf(f, "ecart_niveau3=%.2f\n", c->ecart_niveau3);
    fprintf(f, "nb_consecutif=%d\n", c->nb_consecutif);
    fclose(f);
    return 1;
}

/* Applique une ligne "cle=valeur" a la configuration */
static void appliquer_ligne(Config *c, const char *cle, float val)
{
    if      (strcmp(cle, "seuil_min") == 0)         c->seuil_min = val;
    else if (strcmp(cle, "seuil_max") == 0)         c->seuil_max = val;
    else if (strcmp(cle, "intervalle_mesure") == 0) c->intervalle_mesure = (int)val;
    else if (strcmp(cle, "ecart_niveau2") == 0)     c->ecart_niveau2 = val;
    else if (strcmp(cle, "ecart_niveau3") == 0)     c->ecart_niveau3 = val;
    else if (strcmp(cle, "nb_consecutif") == 0)     c->nb_consecutif = (int)val;
}

void config_charger(Config *c)
{
    char ligne[128], cle[64];
    float val;
    FILE *f;

    config_defaut(c);
    f = fopen(FICHIER_CONFIG, "r");
    if (!f) {                                   /* pas de fichier : on le cree */
        printf("%s introuvable : creation avec valeurs par defaut.\n", FICHIER_CONFIG);
        config_sauvegarder(c);
        return;
    }
    while (fgets(ligne, sizeof ligne, f))
        if (sscanf(ligne, "%63[^=]=%f", cle, &val) == 2)
            appliquer_ligne(c, cle, val);
    fclose(f);

    if (!config_valide(c)) {                    /* fichier incoherent : defaut */
        printf("Configuration invalide : valeurs par defaut utilisees.\n");
        config_defaut(c);
        config_sauvegarder(c);
    }
}

void config_afficher(const Config *c)
{
    printf("\n--- Configuration ---\n");
    printf("seuil_min         : %.2f C\n", c->seuil_min);
    printf("seuil_max         : %.2f C\n", c->seuil_max);
    printf("intervalle_mesure : %d s\n", c->intervalle_mesure);
    printf("ecart niveau 2    : %.2f C\n", c->ecart_niveau2);
    printf("ecart niveau 3    : %.2f C\n", c->ecart_niveau3);
    printf("nb consecutif     : %d mesures\n", c->nb_consecutif);
}
