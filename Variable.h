#ifndef VARIABLE_H
#define VARIABLE_H

// ---------- Bibliothèques standard ----------
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <assert.h>
#include <string.h>

// ---------- Allegro ----------
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>
#include <allegro5/allegro_audio.h>
#include <allegro5/allegro_acodec.h>

// ---------- Constantes du jeu ----------
#define LARGEUR          1400
#define HAUTEUR          900
#define FPS              60

#define TAILLE_JOUEUR    75     // taille du joueur à l'écran (en pixels)
#define DELAI_ANIMATION  10     // nombre de frames entre deux images d'animation
#define ECHELLE_MAP      1.8      // agrandissement de l'image de fond (doit rendre la carte plus grande que l'écran)
#define ECHELLE_INFORMATIQUE 3.5   // la salle d'informatique est un grand labyrinthe : on l'agrandit plus pour que le joueur passe facilement
#define ECHELLE_SALLE201     2.2   // la salle 201 est une image large et peu haute : on l'agrandit pour qu'elle remplisse l'écran


// Hitbox du joueur pour les collisions : seulement ses pieds, pour pouvoir passer "derrière" les objets.
// Les valeurs sont relatives au coin haut-gauche du joueur (TAILLE_JOUEUR x TAILLE_JOUEUR).
#define HITBOX_DECALAGE_X 15
#define HITBOX_DECALAGE_Y 50
#define HITBOX_LARGEUR    45
#define HITBOX_HAUTEUR    25


// ---------- Mini-jeu du DrawBot ----------
#define DRAWBOT_KITS_A_ESQUIVER 10   // nombre de kits a esquiver pour gagner (modifie ce chiffre pour changer la difficulte)
#define DRAWBOT_VITESSE         9    // vitesse du DrawBot (pixels par frame)
#define DRAWBOT_KIT_VITESSE     6    // vitesse de chute des kits (pixels par frame)
#define DRAWBOT_DELAI_KIT       45   // frames entre deux kits (60 frames = 1 seconde, un peu de hasard est ajoute)




// ---------- Fichiers du projet ----------
#include "joueur.h"
#include "jeu.h"
#include "entrees.h"
#include "ecranAcceuil.h"
#include "collision.h"
#include "pnj.h"
#include "carte.h"
#include "joueur.h"
#include "jeu.h"
#include "entrees.h"
#include "ecranAcceuil.h"
#include "drawbot.h"
#include "combat.h"

#endif