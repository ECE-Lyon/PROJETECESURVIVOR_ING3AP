#ifndef ECRANACCEUIL_H
#define ECRANACCEUIL_H

#include <allegro5/allegro.h>
#include "jeu.h"

void afficherEcranAccueil(Jeu *jeu);
void gererEcranAccueil(Jeu *jeu, ALLEGRO_EVENT *event);

void enregistrerScore(const char *nom, int secondes);
void afficherScores(const Jeu *jeu);
void afficherRegles(const Jeu *jeu);
void sauvegarderPartie(const Jeu *jeu);

#endif
