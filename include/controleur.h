/* controleur.h - le "cerveau" : enchaine toutes les etapes d'une mesure.
 * Utilise par la console (main.c) ET par l'interface graphique (gui.c). */
#ifndef CONTROLEUR_H
#define CONTROLEUR_H

#include "config.h"
#include "decision.h"
#include "stats.h"

/* Etat qui doit etre memorise d'une mesure a la suivante */
typedef struct {
    float      temp;         /* derniere temperature                  */
    Actionneur act;          /* actionneur actuellement allume        */
    int        consecutifs;  /* mesures hors seuil d'affilee          */
} EtatControleur;

/* Resultat d'une mesure, a afficher par l'interface */
typedef struct {
    float      temp;
    int        brut;         /* niveau d'apres la seule mesure        */
    int        confirme;     /* niveau d'alerte reellement declenche  */
    int        consecutifs;
    Actionneur act;
} Mesure;

void   controleur_init(EtatControleur *e, const Config *c);

/* 1 capteur -> 2 niveau -> 3 confirmation -> 4 actionneur -> 5 journal -> 6 stats */
Mesure etape_mesure(EtatControleur *e, const Config *c, Stats *s,
                    int mode_fixe, float valeur_fixe);

#endif
