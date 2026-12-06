#ifndef PORTILLON_H
#define PORTILLON_H

#include <stdbool.h>
#include <allegro5/allegro.h>

#define MAX_PORTILLONS 30


typedef struct
{
    float x, y;             // coin haut-gauche de l'image, dans la carte agrandie
    float largeur, hauteur;
    bool ouvert;
    int delai;              // frames restantes avant que le portillon se referme
} Portillon;


// Une rangée de portillons côte à côte (un seul portillon ne suffirait pas à fermer le passage)
typedef struct
{
    Portillon liste[MAX_PORTILLONS];
    int nb;                         // 0 = la carte n'a pas de portillons
    ALLEGRO_BITMAP *imageFerme;
    ALLEGRO_BITMAP *imageOuvert;
} Portillons;


// Pose une rangée de portillons qui va de xGauche à xDroite, dont le bas de l'image est à yBase.
// Ces 3 valeurs sont en pixels de l'image d'origine de la carte. Le nombre de portillons est calculé
// pour remplir exactement la largeur, à partir de la largeur souhaitée pour un portillon (aussi en pixels d'origine).
void chargerPortillons(Portillons *portillons, float xGauche, float xDroite, float yBase, float largeurSouhaitee, float echelle);
void libererPortillons(Portillons *portillons);

// Le rectangle (x, y, largeur, hauteur) de la carte agrandie ne touche-t-il aucun portillon ?
bool portillonsLibres(const Portillons *portillons, float x, float y, float largeur, float hauteur);

// Le portillon FERMÉ devant lequel se trouve le rectangle (les pieds du joueur), ou NULL
Portillon *portillonProche(Portillons *portillons, float x, float y, float largeur, float hauteur);

void ouvrirPortillon(Portillon *portillon);
void fermerPortillons(Portillons *portillons);

// À appeler à chaque frame : les portillons ouverts se referment au bout de quelques secondes
// (sauf si le joueur est dedans). Le rectangle est celui des pieds du joueur.
void mettreAJourPortillons(Portillons *portillons, float x, float y, float largeur, float hauteur);

// Dessine les portillons qui sont derrière le joueur (avantJoueur = true, à appeler avant de dessiner
// le joueur) ou ceux qui sont devant lui (avantJoueur = false, après le joueur). piedsY = bas du joueur.
void afficherPortillons(const Portillons *portillons, float camX, float camY, float piedsY, bool avantJoueur);

// Mode debug : dessine les parties des portillons qui bloquent le joueur
void afficherPortillonsDebug(const Portillons *portillons, float camX, float camY);

#endif