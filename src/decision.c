/* decision.c - Taches 3, 5 et bonus : niveaux d'alerte et actionneur */
#include "decision.h"

int niveau_brut(const Config *c, float temp)
{
    float ecart = 0.0f;                         /* distance hors de la plage */
    if (temp > c->seuil_max)      ecart = temp - c->seuil_max;
    else if (temp < c->seuil_min) ecart = c->seuil_min - temp;

    if (ecart <= 0.0f)             return 0;
    if (ecart >= c->ecart_niveau3) return 3;
    if (ecart >= c->ecart_niveau2) return 2;
    return 1;
}

int niveau_confirme(const Config *c, int brut, int consecutifs)
{
    if (brut == 3)                          return 3;     /* danger : immediat  */
    if (brut > 0 && consecutifs >= c->nb_consecutif)
                                            return brut;  /* confirme           */
    return 0;                               /* normal ou en observation         */
}

Actionneur decider_actionneur(const Config *c, float temp)
{
    if (temp > c->seuil_max) return ACT_VENTILATION;
    if (temp < c->seuil_min) return ACT_CHAUFFAGE;
    return ACT_AUCUN;
}

const char *nom_actionneur(Actionneur a)
{
    switch (a) {
        case ACT_CHAUFFAGE:   return "CHAUFFAGE ON";
        case ACT_VENTILATION: return "VENTILATION ON";
        default:              return "AUCUNE";
    }
}
