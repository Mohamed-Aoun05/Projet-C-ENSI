/*
 * main.c - Interface CONSOLE du Controleur Intelligent de Temperature
 * ENSI - C avance 2025-2026
 *
 * Ce fichier ne contient que le menu et l'affichage.
 * Toute la logique est dans les modules (voir controleur.c).
 */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "config.h"
#include "controleur.h"
#include "journal.h"
#include "saisie.h"
#include "stats.h"

#ifdef _WIN32
#include <windows.h>
#define ATTENDRE(s) Sleep((s) * 1000)
#else
#include <unistd.h>
#define ATTENDRE(s) sleep(s)
#endif

static void config_modifier(Config *c)
{
    Config n = *c;
    config_afficher(c);
    printf("\nNouvelles valeurs :\n");
    n.seuil_min         = lire_float("seuil_min : ");
    n.seuil_max         = lire_float("seuil_max : ");
    n.intervalle_mesure = lire_int("intervalle_mesure (s) : ");
    n.ecart_niveau2     = lire_float("ecart niveau 2 (C) : ");
    n.ecart_niveau3     = lire_float("ecart niveau 3 (C) : ");
    n.nb_consecutif     = lire_int("nb mesures consecutives pour confirmer : ");

    if (!config_valide(&n)) {
        printf("Valeurs incoherentes (min<max, ecart3>ecart2>0, intervalle>0, nb>=1). Annule.\n");
        return;
    }
    *c = n;
    if (config_sauvegarder(c)) printf("Configuration sauvegardee.\n");
}

static void afficher_mesure(int i, const Mesure *m, const Config *c)
{
    const char *cote = (m->temp > c->seuil_max) ? "trop chaud" : "trop froid";

    printf("#%03d  Temp = %6.2f C  | %s\n", i, m->temp, m->brut == 0 ? "OK" : "hors seuils");

    switch (m->confirme) {
        case 1: printf("   [NIVEAU 1] AVERTISSEMENT (%s)\n", cote); break;
        case 2: printf("   [NIVEAU 2] ALERTE MODEREE (%s)\n", cote); break;
        case 3: printf("   [NIVEAU 3] *** ALERTE CRITIQUE *** (%s)\n", cote); break;
        default:
            if (m->brut > 0)
                printf("   (hors seuil %d/%d : en observation)\n",
                       m->consecutifs, c->nb_consecutif);
    }
    if (m->act != ACT_AUCUN)
        printf("   Actionneur : %s\n", nom_actionneur(m->act));
}

static void lancer_simulation(const Config *cfg, Stats *stats)
{
    EtatControleur etat;
    int i, n, mode, temps_reel;
    float valeur_fixe = 0.0f;

    n = lire_int("Nombre de mesures : ");
    if (n <= 0) { printf("Nombre invalide.\n"); return; }
    mode = lire_int("Mode capteur (1 = aleatoire, 2 = valeur fixe) : ");
    if (mode == 2) valeur_fixe = lire_float("Valeur fixe (C) : ");
    temps_reel = lire_int("Pause entre les mesures ? (1 = oui, 0 = non) : ");

    controleur_init(&etat, cfg);
    printf("\n=== Simulation : %d mesures ===\n", n);
    for (i = 1; i <= n; i++) {
        Mesure m = etape_mesure(&etat, cfg, stats, mode == 2, valeur_fixe);
        afficher_mesure(i, &m, cfg);
        if (temps_reel && i < n) ATTENDRE(cfg->intervalle_mesure);
    }
    printf("=== Fin de simulation ===\n");
}

static void afficher_menu(void)
{
    printf("\n========= CONTROLEUR INTELLIGENT DE TEMPERATURE =========\n");
    printf("1. Afficher la configuration\n");
    printf("2. Modifier la configuration\n");
    printf("3. Lancer la simulation\n");
    printf("4. Afficher les statistiques\n");
    printf("5. Generer le rapport journalier\n");
    printf("6. Afficher le journal\n");
    printf("7. Reinitialiser les statistiques\n");
    printf("0. Quitter\n");
}

int main(void)
{
    Config cfg;
    Stats stats;
    int choix;

    srand((unsigned)time(NULL));
    config_charger(&cfg);
    stats_init(&stats);

    do {
        afficher_menu();
        choix = lire_int("Votre choix : ");
        switch (choix) {
            case 1: config_afficher(&cfg); break;
            case 2: config_modifier(&cfg); break;
            case 3: lancer_simulation(&cfg, &stats); break;
            case 4: printf("\n--- Statistiques ---\n"); stats_ecrire(&stats, stdout); break;
            case 5: generer_rapport(&stats, &cfg); break;
            case 6: afficher_journal(); break;
            case 7: stats_init(&stats); printf("Statistiques reinitialisees.\n"); break;
            case 0: printf("Au revoir.\n"); break;
            default: printf("Choix invalide.\n");
        }
    } while (choix != 0);
    return 0;
}