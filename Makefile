# Makefile - Controleur Intelligent de Temperature
#   make        -> version console
#   make run    -> compile puis lance la console
#   make gui    -> version graphique Windows
#   make clean  -> supprime les fichiers compiles
#
# Windows : lancer depuis le terminal "MSYS2 UCRT64" (voir README.md)
# Ubuntu  : la cible gui necessite "sudo apt install mingw-w64"

CFLAGS  = -Wall -Wextra -Iinclude
MODULES = src/config.c src/capteur.c src/decision.c src/journal.c \
          src/stats.c src/controleur.c
HEADERS = $(wildcard include/*.h)

ifeq ($(OS),Windows_NT)
    CC     = gcc
    GUI_CC = gcc
    EXE    = .exe
else
    CC     = gcc
    GUI_CC = x86_64-w64-mingw32-gcc
    EXE    =
endif

controleur$(EXE): $(MODULES) src/saisie.c src/main.c $(HEADERS)
	$(CC) $(CFLAGS) -o $@ $(MODULES) src/saisie.c src/main.c

run: controleur$(EXE)
	./controleur$(EXE)

gui: controleur_gui.exe

controleur_gui.exe: $(MODULES) src/gui.c $(HEADERS)
	$(GUI_CC) $(CFLAGS) -o $@ $(MODULES) src/gui.c -mwindows -lgdi32

clean:
	rm -f controleur controleur.exe controleur_gui.exe

.PHONY: run gui clean
