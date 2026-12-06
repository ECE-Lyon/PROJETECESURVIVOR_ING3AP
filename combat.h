#ifndef COMBAT_H
#define COMBAT_H

#include <stdbool.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>


// Les etapes du combat (comme dans Pokemon : on avance de l'une a l'autre avec la touche E)
typedef enum
{
    PHASE_INTRO,        // "Hamzeh veut te combattre !" (les deux personnages sont a l'ecran)
    PHASE_QUESTION,     // Hamzeh pose sa question (le joueur sort de l'ecran)
    PHASE_CHOIX,        // menu : Reponse 1 / Reponse 2 / Fuir (Hamzeh sort de l'ecran)
    PHASE_REPONSE,      // le joueur dit ce qu'il a choisi (Hamzeh est toujours sorti)
    PHASE_BONNE,        // Hamzeh : bonne reponse
    PHASE_VICTOIRE,     // Hamzeh : toutes les questions sont reussies, il est battu
    PHASE_OBSERVATION   // Hamzeh crie "OBSERVATION !" : mauvaise reponse (ou fuite), on a perdu
} PhaseCombat;


// Tout ce qu'il faut pour le combat final
typedef struct
{
    ALLEGRO_BITMAP *fond;           // combat.png
    ALLEGRO_BITMAP *imageJoueur;    // joueurFinal.png (de dos)
    ALLEGRO_BITMAP *imageHamzeh;    // hamzeh.png

    PhaseCombat phase;
    int question;                   // numero de la question en cours (0 = la premiere)
    int bonnesReponses;             // bonnes reponses deja donnees
    int curseur;                    // ligne selectionnee dans le menu (0, 1 = reponses, 2 = fuir)
    int choix;                      // ce que le joueur a choisi (0, 1 ou 2)
    bool bonneReponse;              // le dernier choix etait-il la bonne reponse ?

    float decalJoueur;              // decalage horizontal des personnages (0 = a leur place, sinon ils sortent de l'ecran)
    float decalHamzeh;

    int tremblement;                // frames restantes de tremblement de l'ecran (cri de Hamzeh)
    int flash;                      // frames restantes de flash rouge
    int delai;                      // frames pendant lesquelles les touches sont ignorees

    bool termine;                   // le combat est fini : on revient au jeu normal
    bool gagne;                     // true = victoire, false = defaite
} Combat;


// Charge les images (une seule fois, au debut du jeu)
void initialiserCombat(Combat *combat);

// (Re)demarre le combat depuis le debut
void lancerCombat(Combat *combat);

// Une touche du clavier a ete enfoncee pendant le combat (ALLEGRO_KEY_E, ALLEGRO_KEY_Z...)
void gererToucheCombat(Combat *combat, int touche);

void mettreAJourCombat(Combat *combat);
void afficherCombat(const Combat *combat, ALLEGRO_FONT *font);

bool combatTermine(const Combat *combat);
bool combatGagne(const Combat *combat);

void libererCombat(Combat *combat);

#endif