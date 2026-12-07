/* capteur.c - Tache 2 : simulation du capteur de temperature */
#include <stdlib.h>
#include "capteur.h"

#define TEMP_MIN_PHYSIQUE -20.0f
#define TEMP_MAX_PHYSIQUE  80.0f
#define EFFET_ACTIONNEUR    1.5f   /* degres gagnes/perdus par mesure */
#define AMPLITUDE_PIC       7.0f

float capteur_lire(float temp_precedente, Actionneur act, int mode_fixe, float valeur_fixe)
{
    float variation, t;

    if (mode_fixe)
        return valeur_fixe;

    /* 1. petite variation aleatoire entre -1.5 et +1.5 */
    variation = ((rand() % 301) - 150) / 100.0f;

    /* 2. une fois sur 12 : pic soudain de +/- 7 degres */
    if (rand() % 12 == 0)
        variation += (rand() % 2) ? AMPLITUDE_PIC : -AMPLITUDE_PIC;

    /* 3. effet de l'actionneur (boucle de regulation) */
    if (act == ACT_VENTILATION) variation -= EFFET_ACTIONNEUR;
    if (act == ACT_CHAUFFAGE)   variation += EFFET_ACTIONNEUR;

    /* 4. on reste dans des limites physiques realistes */
    t = temp_precedente + variation;
    if (t < TEMP_MIN_PHYSIQUE) t = TEMP_MIN_PHYSIQUE;
    if (t > TEMP_MAX_PHYSIQUE) t = TEMP_MAX_PHYSIQUE;
    return t;
}
