#ifndef JOUEUR_H
#define JOUEUR_H

#include <stdbool.h>
#include <allegro5/allegro.h>
#include "carte.h"

#define NB_DIRECTIONS 4
#define NB_FRAMES     4

// Même ordre que les images : face, droite, gauche, derrière
typedef enum
{
    DIR_BAS,
    DIR_DROITE,
    DIR_GAUCHE,
    DIR_HAUT
} Direction;


typedef struct
{
    float x;
    float y;
    float vitesse;

    Direction direction;
    int frame_actuelle;
    int compteur_animation;

    // images[direction][frame]
    ALLEGRO_BITMAP *images[NB_DIRECTIONS][NB_FRAMES];

} Joueur;


void initialiserJoueur(Joueur *joueur);
void chargerImagesJoueur(Joueur *joueur);

// touches[DIR_HAUT], touches[DIR_BAS], touches[DIR_GAUCHE], touches[DIR_DROITE]
void deplacerJoueur(Joueur *joueur, const bool *touches, const Carte *carte);
void mettreAJourAnimation(Joueur *joueur, const bool *touches);

// camX / camY : position de la caméra dans la carte (le joueur est dessiné à sa position - caméra)
void afficherJoueur(const Joueur *joueur, float camX, float camY);
void libererJoueur(Joueur *joueur);

#endif