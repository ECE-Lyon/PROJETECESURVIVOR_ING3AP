#ifndef PNJ_H
#define PNJ_H

#include <stdbool.h>
#include <allegro5/allegro.h>

#define MAX_PNJ 4

// Distance maximale (en pixels de la carte agrandie) entre les pieds du joueur
// et les pieds du PNJ pour pouvoir lui parler
#define DISTANCE_PARLER 170


// Un personnage non joueur (PNJ) : il ne bouge pas, on peut juste lui parler
typedef struct
{
    const char *nom;            // affiché dans le dialogue (sans accents)
    ALLEGRO_BITMAP *image;      // NULL si le fichier est introuvable (un rectangle est alors dessiné)
    float piedsX, piedsY;       // centre de ses pieds, dans la carte agrandie
    float largeur, hauteur;     // taille affichée, dans la carte agrandie
} Pnj;


// piedsX / piedsY / hauteur sont donnés en pixels de l'image d'origine de la carte.
// La largeur s'en déduit : l'image du PNJ n'est jamais déformée.
void chargerPnj(Pnj *pnj, const char *nom, const char *fichier, float piedsX, float piedsY, float hauteur, float echelle);
void libererPnj(Pnj *pnj);

// Le point (x, y) de la carte agrandie (les pieds du joueur) est-il assez près pour parler au PNJ ?
bool pnjAssezProche(const Pnj *pnj, float x, float y);

// camX / camY : position de la caméra dans la carte
void afficherPnj(const Pnj *pnj, float camX, float camY);

#endif