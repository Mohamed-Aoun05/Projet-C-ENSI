/*
 * Controleur Intelligent de Temperature (IOT) - ENSI C avance 2025-2026
 *
 * Taches couvertes :
 *  1. Gestion de la configuration (config.txt)
 *  2. Simulation de capteur (aleatoire ou valeur fixe)
 *  3. Moteur de decision (comparaison aux seuils)
 *  4. Journalisation avec timestamp (journal.txt)
 *  5. Alertes avancees : 3 niveaux + compteur d'alertes consecutives
 *  6. Statistiques et rapport (rapport_journalier.txt)
 *  + Tache supplementaire : actionneur automatique (chauffage / ventilation)
 *    qui agit sur la temperature simulee (boucle de regulation).
 *
 * Compilation : gcc -Wall -Wextra -o controleur main.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#define ATTENDRE(s) Sleep((s) * 1000)
#else
#include <unistd.h>
#define ATTENDRE(s) sleep(s)
#endif

#define FICHIER_CONFIG  "config.txt"
#define FICHIER_JOURNAL "journal.txt"
#define FICHIER_RAPPORT "rapport_journalier.txt"

/* ------------------------------------------------------------------ */
/*                           STRUCTURES                                */
/* ------------------------------------------------------------------ */

typedef struct {
    float seuil_min;
    float seuil_max;
    int   intervalle_mesure;   /* en secondes */
    float ecart_niveau2;       /* depassement >= : alerte moderee */
    float ecart_niveau3;       /* depassement >= : alerte critique */
    int   nb_consecutif;       /* mesures hors seuil avant de confirmer niveau 1/2 */
} Config;

typedef struct {
    int    nb_mesures;
    double somme;
    float  min;
    float  max;
    int    nb_alertes[4];      /* index 1..3 = niveau */
    long   duree_alerte;       /* secondes (simulees) en etat d'alerte */
    int    consecutifs;        /* mesures consecutives hors seuil */
} Stats;

typedef enum { ACT_AUCUN = 0, ACT_CHAUFFAGE, ACT_VENTILATION } Actionneur;

/* ------------------------------------------------------------------ */
/*                           UTILITAIRES                               */
/* ------------------------------------------------------------------ */

static void horodatage(char *buf, size_t taille, const char *format)
{
    time_t t = time(NULL);
    strftime(buf, taille, format, localtime(&t));
}

static int lire_int(const char *invite)
{
    char ligne[64];
    int v;
    for (;;) {
        printf("%s", invite);
        if (!fgets(ligne, sizeof ligne, stdin)) return 0;
        if (sscanf(ligne, "%d", &v) == 1) return v;
        printf("Entree invalide, reessayez.\n");
    }
}

static float lire_float(const char *invite)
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

/* ------------------------------------------------------------------ */
/*                  TACHE 1 : GESTION DE LA CONFIGURATION              */
/* ------------------------------------------------------------------ */

static void config_defaut(Config *c)
{
    c->seuil_min = 18.0f;
    c->seuil_max = 26.0f;
    c->intervalle_mesure = 1;
    c->ecart_niveau2 = 3.0f;
    c->ecart_niveau3 = 6.0f;
    c->nb_consecutif = 3;
}

static int config_valide(const Config *c)
{
    return c->seuil_min < c->seuil_max
        && c->intervalle_mesure > 0
        && c->ecart_niveau2 > 0
        && c->ecart_niveau3 > c->ecart_niveau2
        && c->nb_consecutif >= 1;
}

static int config_sauvegarder(const Config *c)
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

/* Charge config.txt ; s'il n'existe pas ou est invalide, valeurs par defaut. */
static void config_charger(Config *c)
{
    char ligne[128], cle[64];
    float val;
    FILE *f;

    config_defaut(c);
    f = fopen(FICHIER_CONFIG, "r");
    if (!f) {
        printf("config.txt introuvable : creation avec valeurs par defaut.\n");
        config_sauvegarder(c);
        return;
    }
    while (fgets(ligne, sizeof ligne, f)) {
        if (sscanf(ligne, "%63[^=]=%f", cle, &val) != 2) continue;
        if      (strcmp(cle, "seuil_min") == 0)         c->seuil_min = val;
        else if (strcmp(cle, "seuil_max") == 0)         c->seuil_max = val;
        else if (strcmp(cle, "intervalle_mesure") == 0) c->intervalle_mesure = (int)val;
        else if (strcmp(cle, "ecart_niveau2") == 0)     c->ecart_niveau2 = val;
        else if (strcmp(cle, "ecart_niveau3") == 0)     c->ecart_niveau3 = val;
        else if (strcmp(cle, "nb_consecutif") == 0)     c->nb_consecutif = (int)val;
    }
    fclose(f);

    if (!config_valide(c)) {
        printf("Configuration invalide dans %s : valeurs par defaut utilisees.\n",
               FICHIER_CONFIG);
        config_defaut(c);
        config_sauvegarder(c);
    }
}

static void config_afficher(const Config *c)
{
    printf("\n--- Configuration ---\n");
    printf("seuil_min         : %.2f C\n", c->seuil_min);
    printf("seuil_max         : %.2f C\n", c->seuil_max);
    printf("intervalle_mesure : %d s\n", c->intervalle_mesure);
    printf("ecart niveau 2    : %.2f C\n", c->ecart_niveau2);
    printf("ecart niveau 3    : %.2f C\n", c->ecart_niveau3);
    printf("nb consecutif     : %d mesures\n", c->nb_consecutif);
}

static void config_modifier(Config *c)
{
    Config n = *c;
    config_afficher(c);
    printf("\nNouvelles valeurs :\n");
    n.seuil_min = lire_float("seuil_min : ");
    n.seuil_max = lire_float("seuil_max : ");
    n.intervalle_mesure = lire_int("intervalle_mesure (s) : ");
    n.ecart_niveau2 = lire_float("ecart niveau 2 (C) : ");
    n.ecart_niveau3 = lire_float("ecart niveau 3 (C) : ");
    n.nb_consecutif = lire_int("nb alertes consecutives pour confirmer : ");

    if (!config_valide(&n)) {
        printf("Valeurs incoherentes (min<max, ecart3>ecart2>0, intervalle>0, nb>=1). Annule.\n");
        return;
    }
    *c = n;
    if (config_sauvegarder(c)) printf("Configuration sauvegardee dans %s.\n", FICHIER_CONFIG);
}

/* ------------------------------------------------------------------ */
/*                  TACHE 2 : SIMULATION DE CAPTEUR                    */
/* ------------------------------------------------------------------ */

/* mode_fixe != 0 : renvoie valeur_fixe (tests).
 * Sinon marche aleatoire + pics occasionnels, corrigee par l'actionneur. */
static float capteur_lire(float temp_precedente, Actionneur act,
                          int mode_fixe, float valeur_fixe)
{
    float t, variation;

    if (mode_fixe) return valeur_fixe;

    variation = ((rand() % 301) - 150) / 100.0f;      /* [-1.5 ; +1.5] */
    if (rand() % 12 == 0)                               /* pic soudain */
        variation += (rand() % 2) ? 7.0f : -7.0f;

    if (act == ACT_VENTILATION) variation -= 1.5f;      /* effet de l'actionneur */
    if (act == ACT_CHAUFFAGE)   variation += 1.5f;

    t = temp_precedente + variation;
    if (t < -20.0f) t = -20.0f;
    if (t > 80.0f)  t = 80.0f;
    return t;
}

/* ------------------------------------------------------------------ */
/*        TACHE 3 + 5 : MOTEUR DE DECISION ET ALERTES AVANCEES         */
/* ------------------------------------------------------------------ */

/* Niveau brut selon l'ecart par rapport aux seuils (0 = normal). */
static int niveau_brut(const Config *c, float t)
{
    float ecart = 0.0f;
    if (t > c->seuil_max)      ecart = t - c->seuil_max;
    else if (t < c->seuil_min) ecart = c->seuil_min - t;

    if (ecart <= 0.0f)            return 0;
    if (ecart >= c->ecart_niveau3) return 3;
    if (ecart >= c->ecart_niveau2) return 2;
    return 1;
}

static Actionneur decider_actionneur(const Config *c, float t)
{
    if (t > c->seuil_max) return ACT_VENTILATION;
    if (t < c->seuil_min) return ACT_CHAUFFAGE;
    return ACT_AUCUN;
}

static const char *nom_actionneur(Actionneur a)
{
    switch (a) {
        case ACT_CHAUFFAGE:   return "CHAUFFAGE ON";
        case ACT_VENTILATION: return "VENTILATION ON";
        default:              return "AUCUNE";
    }
}

/* ------------------------------------------------------------------ */
/*                    TACHE 4 : JOURNALISATION                         */
/* ------------------------------------------------------------------ */

static void journaliser(float temp, int niveau, int brut, int consecutifs, Actionneur act)
{
    char ts[32];
    FILE *f = fopen(FICHIER_JOURNAL, "a");
    if (!f) {
        printf("Erreur : impossible d'ecrire %s\n", FICHIER_JOURNAL);
        return;
    }
    horodatage(ts, sizeof ts, "%Y-%m-%d %H:%M:%S");
    fprintf(f, "[%s] Temp=%.2f C | Niveau confirme=%d | Niveau brut=%d | Consecutifs=%d | Action=%s\n",
            ts, temp, niveau, brut, consecutifs, nom_actionneur(act));
    fclose(f);
}

static void afficher_journal(void)
{
    char ligne[256];
    FILE *f = fopen(FICHIER_JOURNAL, "r");
    if (!f) {
        printf("Aucun journal pour le moment.\n");
        return;
    }
    printf("\n--- Journal ---\n");
    while (fgets(ligne, sizeof ligne, f)) printf("%s", ligne);
    fclose(f);
}

/* ------------------------------------------------------------------ */
/*                      TACHE 6 : STATISTIQUES                         */
/* ------------------------------------------------------------------ */

static void stats_init(Stats *s)
{
    memset(s, 0, sizeof *s);
}

static void stats_ajouter(Stats *s, float temp, int niveau_confirme, int intervalle)
{
    if (s->nb_mesures == 0) { s->min = temp; s->max = temp; }
    if (temp < s->min) s->min = temp;
    if (temp > s->max) s->max = temp;
    s->somme += temp;
    s->nb_mesures++;
    if (niveau_confirme > 0) {
        s->nb_alertes[niveau_confirme]++;
        s->duree_alerte += intervalle;
    }
}

static void stats_ecrire(const Stats *s, FILE *out)
{
    if (s->nb_mesures == 0) {
        fprintf(out, "Aucune mesure disponible.\n");
        return;
    }
    fprintf(out, "Nombre de mesures        : %d\n", s->nb_mesures);
    fprintf(out, "Temperature moyenne      : %.2f C\n", s->somme / s->nb_mesures);
    fprintf(out, "Temperature minimale     : %.2f C\n", s->min);
    fprintf(out, "Temperature maximale     : %.2f C\n", s->max);
    fprintf(out, "Alertes niveau 1 (avert.): %d\n", s->nb_alertes[1]);
    fprintf(out, "Alertes niveau 2 (moder.): %d\n", s->nb_alertes[2]);
    fprintf(out, "Alertes niveau 3 (crit.) : %d\n", s->nb_alertes[3]);
    fprintf(out, "Duree totale en alerte   : %ld s (%ld min %ld s)\n",
            s->duree_alerte, s->duree_alerte / 60, s->duree_alerte % 60);
}

static void generer_rapport(const Stats *s, const Config *c)
{
    char date[32];
    FILE *f = fopen(FICHIER_RAPPORT, "w");
    if (!f) {
        printf("Erreur : impossible d'ecrire %s\n", FICHIER_RAPPORT);
        return;
    }
    horodatage(date, sizeof date, "%Y-%m-%d %H:%M:%S");
    fprintf(f, "===== RAPPORT JOURNALIER =====\n");
    fprintf(f, "Genere le : %s\n", date);
    fprintf(f, "Seuils    : [%.2f ; %.2f] C\n\n", c->seuil_min, c->seuil_max);
    stats_ecrire(s, f);
    fclose(f);
    printf("Rapport genere dans %s\n", FICHIER_RAPPORT);
}

/* ------------------------------------------------------------------ */
/*                       BOUCLE DE SIMULATION                          */
/* ------------------------------------------------------------------ */

static void afficher_alerte(int niveau, float temp, const Config *c)
{
    const char *cote = (temp > c->seuil_max) ? "trop chaud" : "trop froid";
    switch (niveau) {
        case 1: printf("   [NIVEAU 1] AVERTISSEMENT : depassement leger (%s)\n", cote); break;
        case 2: printf("   [NIVEAU 2] ALERTE MODEREE : depassement important (%s)\n", cote); break;
        case 3: printf("   [NIVEAU 3] *** ALERTE CRITIQUE *** danger immediat (%s) !\n", cote); break;
        default: break;
    }
}

static void simuler(const Config *cfg, Stats *stats, int nb_mesures,
                    int mode_fixe, float valeur_fixe, int temps_reel)
{
    float temp = (cfg->seuil_min + cfg->seuil_max) / 2.0f;
    Actionneur act = ACT_AUCUN;
    int i;

    printf("\n=== Simulation : %d mesures ===\n", nb_mesures);
    for (i = 1; i <= nb_mesures; i++) {
        int brut, confirme;

        temp = capteur_lire(temp, act, mode_fixe, valeur_fixe);   /* Tache 2 */
        brut = niveau_brut(cfg, temp);                            /* Tache 3 */

        /* Tache 5 : compteur d'alertes consecutives (anti fausses alarmes) */
        if (brut > 0) stats->consecutifs++;
        else          stats->consecutifs = 0;

        if (brut == 3)                                    confirme = 3;  /* critique : immediat */
        else if (brut > 0 && stats->consecutifs >= cfg->nb_consecutif) confirme = brut;
        else                                              confirme = 0;

        act = decider_actionneur(cfg, temp);                      /* Tache bonus */

        printf("#%03d  Temp = %6.2f C  | %s\n", i, temp,
               brut == 0 ? "OK" : "hors seuils");
        if (confirme > 0)
            afficher_alerte(confirme, temp, cfg);
        else if (brut > 0)
            printf("   (hors seuil %d/%d : en observation, pas encore d'alerte)\n",
                   stats->consecutifs, cfg->nb_consecutif);
        if (act != ACT_AUCUN)
            printf("   Actionneur : %s\n", nom_actionneur(act));

        journaliser(temp, confirme, brut, stats->consecutifs, act);   /* Tache 4 */
        stats_ajouter(stats, temp, confirme, cfg->intervalle_mesure); /* Tache 6 */

        if (temps_reel && i < nb_mesures) ATTENDRE(cfg->intervalle_mesure);
    }
    printf("=== Fin de simulation ===\n");
}

/* ------------------------------------------------------------------ */
/*                              MENU                                   */
/* ------------------------------------------------------------------ */

static void menu_simulation(const Config *cfg, Stats *stats)
{
    int n, mode, reel;
    float fixe = 0.0f;

    n = lire_int("Nombre de mesures : ");
    if (n <= 0) { printf("Nombre invalide.\n"); return; }
    mode = lire_int("Mode capteur (1 = aleatoire, 2 = valeur fixe) : ");
    if (mode == 2) fixe = lire_float("Valeur fixe (C) : ");
    reel = lire_int("Temps reel avec pause entre mesures ? (1 = oui, 0 = non) : ");
    simuler(cfg, stats, n, mode == 2, fixe, reel);
}

#ifndef GUI_MODE   /* la version graphique (gui.c) a son propre point d'entree */
int main(void)
{
    Config cfg;
    Stats stats;
    int choix;

    srand((unsigned)time(NULL));
    config_charger(&cfg);
    stats_init(&stats);

    do {
        printf("\n========= CONTROLEUR INTELLIGENT DE TEMPERATURE =========\n");
        printf("1. Afficher la configuration\n");
        printf("2. Modifier la configuration\n");
        printf("3. Lancer la simulation\n");
        printf("4. Afficher les statistiques\n");
        printf("5. Generer le rapport journalier\n");
        printf("6. Afficher le journal\n");
        printf("7. Reinitialiser les statistiques\n");
        printf("0. Quitter\n");
        choix = lire_int("Votre choix : ");

        switch (choix) {
            case 1: config_afficher(&cfg); break;
            case 2: config_modifier(&cfg); break;
            case 3: menu_simulation(&cfg, &stats); break;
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
#endif /* GUI_MODE */
