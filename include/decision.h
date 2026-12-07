/* decision.h - Taches 3 et 5 : niveau d'alerte et choix de l'actionneur */
#ifndef DECISION_H
#define DECISION_H

#include "config.h"

typedef enum { ACT_AUCUN = 0, ACT_CHAUFFAGE, ACT_VENTILATION } Actionneur;

/* 0 = normal, 1 = avertissement, 2 = alerte moderee, 3 = alerte critique */
int niveau_brut(const Config *c, float temp);

/* Alerte confirmee : niveau 3 immediat, niveaux 1-2 apres N mesures de suite */
int niveau_confirme(const Config *c, int brut, int consecutifs);

Actionneur  decider_actionneur(const Config *c, float temp);
const char *nom_actionneur(Actionneur a);

#endif
