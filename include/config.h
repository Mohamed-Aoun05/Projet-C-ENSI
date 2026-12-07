/* config.h - Tache 1 : parametres du controleur (fichier data/config.txt) */
#ifndef CONFIG_H
#define CONFIG_H

#define FICHIER_CONFIG  "data/config.txt"

typedef struct {
    float seuil_min;          /* temperature minimale normale (C)            */
    float seuil_max;          /* temperature maximale normale (C)            */
    int   intervalle_mesure;  /* secondes entre deux mesures                */
    float ecart_niveau2;      /* depassement a partir duquel : niveau 2      */
    float ecart_niveau3;      /* depassement a partir duquel : niveau 3      */
    int   nb_consecutif;      /* mesures hors seuil pour confirmer l'alerte  */
} Config;

void config_defaut(Config *c);
int  config_valide(const Config *c);          /* 1 si coherente, 0 sinon   */
void config_charger(Config *c);               /* lit le fichier ou defaut  */
int  config_sauvegarder(const Config *c);     /* 1 si OK                   */
void config_afficher(const Config *c);

#endif
