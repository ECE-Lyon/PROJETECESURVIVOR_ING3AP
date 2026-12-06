#ifndef CARTE_H
#define CARTE_H

#include <allegro5/allegro.h>

#include "collision.h"
#include "portillon.h"
#include "barriere.h"
#include "pnj.h"

// Toutes les cartes du jeu. Pour en ajouter une : l'ajouter ici (avant NB_CARTES)
// puis remplir sa ligne dans le tableau DEFINITIONS de carte.c
typedef enum
{
    CARTE_CITADELLE,
    CARTE_ENTREE,
    CARTE_COULOIR1,
    CARTE_INFORMATIQUE,
    CARTE_COULOIR2,
   CARTE_SALLE201,
    CARTE_COULOIR3,
    NB_CARTES
} IdCarte;

#define PAS_DE_CARTE (-1)

// Un étage proposé par un ascenseur : son nom (sans accents, la police du jeu n'en a pas),
// la carte où il mène, et le point d'arrivée (en pixels de l'image d'origine, centre des pieds)
#define MAX_ETAGES 4

typedef struct
{
    const char *nom;
    int destination;
    float departX;
    float departY;
} Etage;


// Ce qui se passe quand le joueur appuie sur E sur une zone de couleur (bleue ou jaune)
typedef struct
{
    const char *message;    // texte affiché au joueur (NULL = zone sans effet)
    int destination;        // carte d'arrivée (une valeur de IdCarte), ou PAS_DE_CARTE si elle n'existe pas encore
    float departX;          // où le joueur arrive dans la carte de destination,
    float departY;
    bool ascenseur;  // en pixels de l'image d'origine (centre de ses pieds)
} Passage;


typedef struct
{
    ALLEGRO_BITMAP *fond;
    Collision collision;
    Portillons portillons; // rangée de portillons (nb = 0 si la carte n'en a pas)
    Barrieres barrieres;    // barrières de chaque côté de la rangée de portillons (nb = 0 si aucune)

    float echelle;          // agrandissement de la carte
    float largeurMap;       // taille de la carte une fois agrandie
    float hauteurMap;

    Passage bleu;           // action de la zone bleue
    Passage jaune;          // action de la zone jaune

    Etage etages[MAX_ETAGES];   // étages proposés par l'ascenseur de cette carte
    int nbEtages;               // 0 = pas d'ascenseur

    Pnj pnjs[MAX_PNJ];          // personnages de la carte (Bastien...)
    int nbPnj;                  // 0 = pas de PNJ

    Pnj decors[MAX_PNJ];        // objets simplement affichés (ex : le DrawBot) : on réutilise la structure Pnj
    int nbDecors;               // 0 = pas de décor

    Pnj kit;                    // le kit d'électronique de Bastien (on réutilise la structure Pnj : image + position)
    bool aUnKit;                // true = cette carte contient le kit
} Carte;


void chargerCarte(Carte *carte, IdCarte id);

// Le rectangle (x, y, largeur, hauteur) de la carte agrandie est-il libre ?
// (ni mur / meuble dans la carte de collision, ni portillon fermé)
bool carteZoneLibre(const Carte *carte, float x, float y, float largeur, float hauteur);
void libererCarte(Carte *carte);

#endif