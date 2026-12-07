/* capteur.h - Tache 2 : capteur de temperature simule */
#ifndef CAPTEUR_H
#define CAPTEUR_H

#include "decision.h"

/* Renvoie une nouvelle mesure.
 * mode_fixe = 1 : renvoie toujours valeur_fixe (pour les tests).
 * Sinon : temperature precedente + variation aleatoire + effet de l'actionneur. */
float capteur_lire(float temp_precedente, Actionneur act, int mode_fixe, float valeur_fixe);

#endif
