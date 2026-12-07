/* journal.h - Tache 4 : historique horodate des mesures */
#ifndef JOURNAL_H
#define JOURNAL_H

#include <stddef.h>
#include "decision.h"

#define FICHIER_JOURNAL "data/journal.txt"

/* Ecrit la date/heure courante dans buf selon format (strftime) */
void horodatage(char *buf, size_t taille, const char *format);

void journaliser(float temp, int confirme, int brut, int consecutifs, Actionneur act);
void afficher_journal(void);

#endif
