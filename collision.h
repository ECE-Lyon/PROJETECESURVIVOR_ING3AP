#ifndef COLLISION_H
#define COLLISION_H

#include <stdbool.h>
#include <allegro5/allegro.h>

// Carte de collision : une image dessinée "sous" la carte, de la même forme qu'elle.
//   - ROUGE (255, 0, 0)    -> le joueur peut marcher
//   - BLEU  (0, 38, 255)   -> le joueur peut marcher, et c'est une zone spéciale (ex : porte)
//   - JAUNE (255, 216, 0)  -> le joueur peut marcher, et c'est une 2e zone spéciale
//   - tout autre pixel     -> bloqué (mur, meuble, vide...)
typedef enum
{
    ZONE_BLOQUE,
    ZONE_LIBRE,
    ZONE_BLEUE,
    ZONE_JAUNE
} ZoneCollision;


typedef struct
{
    ALLEGRO_BITMAP *image;   // image de collision (NULL si le fichier est introuvable : tout est libre)
    ALLEGRO_BITMAP *debug;   // copie affichable à l'écran, créée seulement si on active le mode debug
    float echelleX;          // combien de pixels de la carte agrandie pour 1 pixel de l'image de collision
    float echelleY;
} Collision;


// largeurMap / hauteurMap : taille de la carte une fois agrandie (la même que celle du joueur).
// Renvoie false (et affiche un avertissement) si l'image n'a pas pu être chargée.
bool chargerCollision(Collision *collision, const char *chemin, float largeurMap, float hauteurMap);

// Type de zone au point (x, y), exprimé dans la carte agrandie
ZoneCollision typeZone(const Collision *collision, float x, float y);

// Le rectangle (x, y, largeur, hauteur), exprimé dans la carte agrandie, est-il entièrement praticable
// (rouge, bleu ou jaune) ?
bool zoneLibre(const Collision *collision, float x, float y, float largeur, float hauteur);

// Mode debug : superpose l'image de collision (semi-transparente) sur la carte.
void afficherCollision(Collision *collision, float camX, float camY, float largeurMap, float hauteurMap);

void libererCollision(Collision *collision);

#endif