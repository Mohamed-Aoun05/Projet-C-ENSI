# Contrôleur Intelligent de Température (IoT)

Projet de **C avancé**, ENSI, 1re année du cycle ingénieur, 2026–2027.

Le programme simule un thermostat intelligent :

- un **capteur** virtuel produit des températures ;
- un **moteur de décision** les compare à des seuils réglables et déclenche des **alertes sur 3 niveaux** ;
- un **actionneur** (chauffage ou ventilation) ramène la température dans la plage normale ;
- chaque mesure est **journalisée**, et un **rapport statistique** peut être généré.

Le projet propose deux interfaces qui partagent exactement la même logique :

- une **console** (menu texte), portable ;
- une **fenêtre graphique** Windows.

---

## 1. Installation sous Windows

### 1.1 Installer les outils (une seule fois)

1. **Git** : télécharger et installer <https://git-scm.com/download/win> (options par défaut).
2. **MSYS2**, qui fournit le compilateur `gcc` et `make` : télécharger et installer <https://www.msys2.org/> (options par défaut).
3. Ouvrir le terminal **« MSYS2 UCRT64 »** depuis le menu Démarrer, puis taper :

   ```bash
   pacman -Syu
   ```

   Si le terminal se ferme, le rouvrir, puis taper :

   ```bash
   pacman -S --needed mingw-w64-ucrt-x86_64-gcc make git
   ```

4. Vérifier l'installation :

   ```bash
   gcc --version
   make --version
   ```

> ⚠️ Toutes les commandes qui suivent se tapent dans le terminal **MSYS2 UCRT64**, pas dans `cmd` ni dans PowerShell.

### 1.2 Récupérer le projet

```bash
cd /c/Users/$USER/Desktop
git clone <URL_DU_DEPOT_GITHUB>
cd <NOM_DU_DOSSIER>
```

Pour récupérer plus tard les dernières modifications :

```bash
git pull
```

### 1.3 Compiler et lancer

| Commande     | Effet                                                  |
|--------------|--------------------------------------------------------|
| `make`       | compile la version console, `controleur.exe`           |
| `make run`   | compile puis lance la console                          |
| `make gui`   | compile la version graphique, `controleur_gui.exe`     |
| `make clean` | supprime les exécutables                               |

Pour lancer l'interface graphique :

```bash
make gui
./controleur_gui.exe
```

**Avec VS Code :** ouvrir le dossier du projet, puis appuyer sur `Ctrl+Shift+B`. La tâche « make (console) » compile le projet. Les autres tâches se trouvent dans *Terminal → Exécuter la tâche*.

> Lancez toujours le programme **depuis le dossier du projet** : il lit et écrit ses fichiers dans `data/`.

---

## 2. Organisation du code

```
├── Makefile
├── include/            interfaces (.h) : structures et prototypes
│   ├── config.h
│   ├── capteur.h
│   ├── decision.h
│   ├── journal.h
│   ├── stats.h
│   ├── controleur.h
│   └── saisie.h
├── src/
│   ├── config.c        Tâche 1 : configuration (lecture, validation, sauvegarde)
│   ├── capteur.c       Tâche 2 : capteur simulé
│   ├── decision.c      Tâches 3 et 5 + bonus : niveaux d'alerte et actionneur
│   ├── journal.c       Tâche 4 : journal horodaté
│   ├── stats.c         Tâche 6 : statistiques et rapport
│   ├── controleur.c    le cœur du projet : etape_mesure()
│   ├── saisie.c        saisie clavier sécurisée
│   ├── main.c          interface console (menu)
│   └── gui.c           interface graphique Windows
└── data/
    ├── config.txt              paramètres (modifiables)
    ├── journal.txt             généré : historique des mesures
    └── rapport_journalier.txt  généré : rapport statistique
```

### Dépendances entre modules

```
 main.c (console)   gui.c (fenêtre)        ← affichage uniquement
          \           /
           controleur.c                     ← enchaîne les étapes
      /      |       |       \
 capteur  decision  journal   stats         ← une tâche par module
      \      |       |       /
             config.c                       ← paramètres
```

Chaque interface appelle **seulement** `controleur`. Ajouter une nouvelle interface (web, Arduino…) ne demanderait donc aucune modification de la logique.

---

## 3. Fonctionnement : une mesure pas à pas

Tout se passe dans `etape_mesure()` (`src/controleur.c`) :

1. **Lire le capteur.** La nouvelle température vaut l'ancienne, plus une variation aléatoire de ±1,5 °C. Une fois sur 12, un pic de ±7 °C s'ajoute, ainsi que l'effet de l'actionneur (±1,5 °C).
2. **Comparer aux seuils.** On obtient le *niveau brut* : 0 = normal, 1 = léger, 2 = important (≥ `ecart_niveau2`), 3 = critique (≥ `ecart_niveau3`).
3. **Confirmer l'alerte (anti-fausses alarmes).** Les niveaux 1 et 2 ne sont déclenchés qu'après `nb_consecutif` mesures hors seuil d'affilée. Le niveau 3 est déclenché **immédiatement**.
4. **Choisir l'actionneur.** Au-dessus du seuil max, la **ventilation** s'allume ; en dessous du seuil min, le **chauffage**. Il agit sur la mesure suivante : c'est une **boucle de régulation**.
5. **Journaliser** la mesure dans `data/journal.txt`.
6. **Mettre à jour les statistiques** : moyenne, min, max, nombre d'alertes et durée en alerte.

### Configuration (`data/config.txt`)

```
seuil_min=18.00          plage normale : 18 à 26 °C
seuil_max=26.00
intervalle_mesure=1      secondes entre deux mesures
ecart_niveau2=3.00       au-delà de 3 °C hors plage : alerte modérée
ecart_niveau3=6.00       au-delà de 6 °C hors plage : alerte critique
nb_consecutif=3          mesures d'affilée pour confirmer une alerte
```

Le programme vérifie la cohérence de ces valeurs (`min < max`, `écart3 > écart2 > 0`, etc.). Si une valeur est incohérente, il revient aux valeurs par défaut.

---

## 4. Scénario de démonstration

1. **Console :** `make run`.
   - Choix **1** : afficher la configuration.
   - Choix **3** : 4 mesures en **valeur fixe 30 °C**. Les mesures 1 et 2 sont « en observation », puis l'alerte de niveau 2 est confirmée à la 3e. C'est la démonstration du système anti-fausses alarmes.
   - Choix **3** : 4 mesures en **valeur fixe 35 °C**. L'alerte critique de niveau 3 se déclenche immédiatement.
   - Choix **3** : 30 mesures en **mode aléatoire**. On observe les pics et la régulation par l'actionneur.
   - Choix **4** puis **5** : afficher les statistiques, puis générer `data/rapport_journalier.txt`.
2. **Interface graphique :** `make gui` puis `./controleur_gui.exe`. Cliquer sur **Démarrer**, modifier un seuil, cliquer sur **Enregistrer la configuration**, puis générer le rapport.
3. Ouvrir `data/journal.txt` pour montrer l'historique horodaté.

---

## 5. Limites et améliorations possibles

- Le journal grossit indéfiniment ; on pourrait ajouter une rotation par jour.
- La durée en alerte est calculée à partir de l'intervalle configuré, pas de l'heure réelle.
- Les paramètres entiers (`intervalle_mesure`, `nb_consecutif`) sont lus comme des réels puis tronqués.
- L'interface graphique ne fonctionne que sous Windows.
- Le capteur est simulé : on pourrait brancher un vrai capteur, par exemple sur une Raspberry Pi.

---

Licence MIT, voir [LICENSE](LICENSE).
