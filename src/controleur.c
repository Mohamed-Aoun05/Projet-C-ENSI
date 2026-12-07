/* controleur.c - enchainement des etapes d'une mesure (le coeur du projet) */
#include "controleur.h"
#include "capteur.h"
#include "journal.h"

void controleur_init(EtatControleur *e, const Config *c)
{
    e->temp = (c->seuil_min + c->seuil_max) / 2.0f;   /* on part du milieu */
    e->act = ACT_AUCUN;
    e->consecutifs = 0;
}

Mesure etape_mesure(EtatControleur *e, const Config *c, Stats *s,
                    int mode_fixe, float valeur_fixe)
{
    Mesure m;

    /* 1. Lire le capteur (influence par l'actionneur precedent) */
    e->temp = capteur_lire(e->temp, e->act, mode_fixe, valeur_fixe);

    /* 2. Comparer aux seuils */
    m.brut = niveau_brut(c, e->temp);

    /* 3. Compter les mesures hors seuil d'affilee, puis confirmer l'alerte */
    e->consecutifs = (m.brut > 0) ? e->consecutifs + 1 : 0;
    m.confirme = niveau_confirme(c, m.brut, e->consecutifs);

    /* 4. Choisir l'actionneur (chauffage / ventilation) */
    e->act = decider_actionneur(c, e->temp);

    /* 5. Journaliser, 6. mettre a jour les statistiques */
    journaliser(e->temp, m.confirme, m.brut, e->consecutifs, e->act);
    stats_ajouter(s, e->temp, m.confirme, c->intervalle_mesure);

    m.temp = e->temp;
    m.consecutifs = e->consecutifs;
    m.act = e->act;
    return m;
}
