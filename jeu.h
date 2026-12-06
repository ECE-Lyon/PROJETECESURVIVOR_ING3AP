#ifndef JEU_H
#define JEU_H

#include <stdbool.h>
#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>

#include "carte.h"
#include "joueur.h"
#include "drawbot.h"
#include "combat.h"

#include <allegro5/allegro_audio.h>
#include <allegro5/allegro_acodec.h>

// Permet de savoir sur quel écran on se trouve
typedef enum
{
    ECRAN_ACCUEIL,
    ECRAN_JEU,
    ECRAN_DRAWBOT,
    ECRAN_COMBAT,
    ECRAN_QUITTER
} EtatJeu;

// Avancée de l'histoire (on ajoutera les étapes suivantes ici)
typedef enum
{
    QUETE_DEBUT,            // le joueur n'a pas encore parlé à Bastien
    QUETE_KIT_DEMANDE,      // Bastien a demandé de récupérer son kit d'électronique (salle informatique)
    QUETE_KIT_RAMASSE,      // le joueur a ramassé le kit : il doit le rapporter à Bastien
    QUETE_AIDER_FONTON,     // Bastien a son kit et envoie le joueur aider M. Fonton (2e étage)
    QUETE_DRAWBOT,          // Fonton a demandé de terminer le projet du DrawBot (salle 201) : mini-jeu du DrawBot
    QUETE_DRAWBOT_FINI,     // mini-jeu réussi : le joueur doit retourner voir Bastien à l'accueil
    QUETE_DERNIERE,         // Bastien a donné la dernière quête
    QUETE_TERMINE
} EtapeQuete;


typedef struct Jeu
{

    // Allegro
    ALLEGRO_DISPLAY *fenetre;
    ALLEGRO_EVENT_QUEUE *queue;
    ALLEGRO_TIMER *timer;
    ALLEGRO_FONT *font;
    ALLEGRO_AUDIO_STREAM *musique;      // la musique du jeu

    // Toutes les cartes du jeu, et celle dans laquelle le joueur se trouve
    Carte cartes[NB_CARTES];
    Carte *carte;

    // Caméra : coin haut-gauche de la partie visible, dans la carte
    float camX;
    float camY;

    // Joueur (sa position x / y est dans la carte, pas à l'écran)
    Joueur joueur;

    // Touches enfoncées : touches[DIR_HAUT], touches[DIR_BAS]...
    bool touches[NB_DIRECTIONS];

    // Mode debug (touche C) : affiche la carte de collision
    bool debugCollision;

    bool menuEtages;

    // Histoire + dialogue avec un PNJ
    EtapeQuete quete;
    bool dialogueOuvert;
    const char *dialogueNom;        // qui parle
    const char **dialogue;          // les phrases du dialogue
    int nbLignes;                   // nombre de phrases
    int ligneActuelle;              // phrase affichée en ce moment

    // Nombre de frames pendant lesquelles on affiche encore le message "zone pas disponible"
    int delaiMessage;

    // Mini-jeu du DrawBot
    DrawbotJeu drawbot;

    // Combat final contre Hamzeh
    Combat combat;

    // Crédits ECTS + fin de partie
    int  ects;          // points gagnés (0 au début)
    bool victoire;      // true = la partie est gagnée

    // Chronomètre
    bool chronoDemarre;     // true dès que le joueur est entré dans le bâtiment
    int  chronoFrames;      // temps écoulé, en frames (FPS frames = 1 seconde)

    bool pause;             // true = le menu pause est ouvert

    bool voirScores;        // true = la liste des scores est affichee dans le menu pause
    bool voirRegles;        // true = la page des regles est affichee dans le menu pause

    char nomJoueur[16];     // nom tape au debut de la partie (sert pour les scores)

    // Écran actuellement affiché
    EtatJeu etat;

} Jeu;


void initialiserJeu(Jeu *jeu);
void mettreAJourJeu(Jeu *jeu);
void afficherJeu(Jeu *jeu);
void libererJeu(Jeu *jeu);

// Menu de l'ascenseur : va à l'étage numéro "index" de la carte actuelle (0 = le premier de la liste)
void choisirEtage(Jeu *jeu, int index);

// Menu de l'ascenseur : numéro du bouton situé sous la souris (position écran x, y), ou -1
int etageSousSouris(const Jeu *jeu, float x, float y);

// Touche E : utilise la zone bleue / jaune sur laquelle se trouve le joueur (changer de carte...)
void interagir(Jeu *jeu);

// Dialogue : passe à la phrase suivante (et ferme le dialogue après la dernière)
void avancerDialogue(Jeu *jeu);

// Menu pause (Echap)
void ouvrirPause(Jeu *jeu);
void afficherMenuPause(const Jeu *jeu);
void cliquerMenuPause(Jeu *jeu, float x, float y);

#endif