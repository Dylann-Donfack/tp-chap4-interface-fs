# TP Chapitre 4 - Interface utilisateur pour systèmes de fichiers
#   make           : compile les parties 1 et 2
#   make test      : compile, rejoue les scénarios C et lance les tests de la GUI
#   make test-c    : uniquement les scénarios C (écrit partie*/tests/resultat.txt)
#   make clean     : supprime les exécutables

CC      = gcc
CFLAGS  = -Wall -Wextra -std=c99
PYTHON ?= python3

P1 = partie1_cli/mini_shell
P2 = partie2_navigation/mini_shell_nav

all: $(P1) $(P2)

$(P1): $(P1).c
	$(CC) $(CFLAGS) -o $@ $<

$(P2): $(P2).c
	$(CC) $(CFLAGS) -o $@ $<

test-c: all
	./$(P1) < partie1_cli/tests/scenario.txt > partie1_cli/tests/resultat.txt
	./$(P2) < partie2_navigation/tests/scenario.txt > partie2_navigation/tests/resultat.txt
	@echo "Sorties enregistrées dans partie1_cli/tests/resultat.txt et partie2_navigation/tests/resultat.txt"

test-gui:
	cd partie3_gui && $(PYTHON) -m unittest -v test_gestionnaire.py

test: test-c test-gui

clean:
	rm -f $(P1) $(P2) $(P1).exe $(P2).exe
	rm -rf partie3_gui/__pycache__

.PHONY: all test test-c test-gui clean
