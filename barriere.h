#ifndef BARRIERE_H
#define BARRIERE_H

#include <stdbool.h>
#include <allegro5/allegro.h>
#include "portillon.h"

#define MAX_BARRIERES 8


// Une barrière verticale pleine : elle bloque le joueur sur toute sa surface
typedef struct
{
    float x, y;             // coin haut-gauche, dans la carte agrandie
    float largeur, hauteur;
} Barriere;


typedef struct
{
    Barriere liste[MAX_BARRIERES];
    int nb;                         // 0 = la carte n'a pas de barrières
    ALLEGRO_BITMAP *image;          // la même image pour toutes les barrières
} Barrieres;


// Pose une barrière verticale de chaque côté de la rangée de portillons : elles sont collées
// aux deux portillons des extrémités, et descendent de yHaut à yBas (en pixels de l'image d'origine
// de la carte). La largeur s'en déduit : l'image de la barrière n'est jamais déformée.
// Ne fait rien si la carte n'a pas de portillons.
void chargerBarrieres(Barrieres *barrieres, const Portillons *portillons, float yHaut, float yBas, float echelle);
void libererBarrieres(Barrieres *barrieres);

// Le rectangle (x, y, largeur, hauteur) de la carte agrandie ne touche-t-il aucune barrière ?
bool barrieresLibres(const Barrieres *barrieres, float x, float y, float largeur, float hauteur);

void afficherBarrieres(const Barrieres *barrieres, float camX, float camY);

// Mode debug : dessine la zone qui bloque le joueur
void afficherBarrieresDebug(const Barrieres *barrieres, float camX, float camY);

#endif