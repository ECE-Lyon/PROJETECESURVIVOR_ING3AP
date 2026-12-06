#ifndef DRAWBOTJEU_H
#define DRAWBOTJEU_H

#include <stdbool.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>

// Nombre maximum de kits en meme temps a l'ecran
#define MAX_KITS_ECRAN 10


// Un kit d'electronique qui tombe
typedef struct
{
    float x, y;         // coin haut-gauche, a l'ecran
    float vitesse;      // pixels par frame
    bool actif;         // false = case libre dans le tableau
} KitTombant;


// Tout ce qu'il faut pour le mini-jeu du DrawBot
typedef struct
{
    ALLEGRO_BITMAP *fond;           // salledecours.png
    ALLEGRO_BITMAP *imageDrawbot;   // drawbot.png
    ALLEGRO_BITMAP *imageKit;       // Kit.png

    float x;                        // position du DrawBot (coin gauche, a l'ecran)

    KitTombant kits[MAX_KITS_ECRAN];
    int kitsLances;                 // kits deja lances
    int kitsEsquives;               // kits esquives
    int compteurLancer;             // frames avant le prochain kit

    int pause;                      // > 0 : un message est affiche et le jeu est en pause
    bool touche;                    // le message affiche est "Touche !"
    bool gagne;                     // tous les kits sont esquives
    bool fini;                      // le mini-jeu est termine : on revient au jeu normal
} DrawbotJeu;


// Charge les images (une seule fois, au debut du jeu)
void initialiserDrawbotJeu(DrawbotJeu *dj);

// (Re)demarre une partie du mini-jeu
void lancerDrawbotJeu(DrawbotJeu *dj);

// touches[DIR_GAUCHE] / touches[DIR_DROITE] : deplacent le DrawBot
void mettreAJourDrawbotJeu(DrawbotJeu *dj, const bool *touches);

void afficherDrawbotJeu(const DrawbotJeu *dj, ALLEGRO_FONT *font);

// Le joueur a esquive tous les kits et le message de victoire est passe ?
bool drawbotJeuTermine(const DrawbotJeu *dj);

void libererDrawbotJeu(DrawbotJeu *dj);

#endif