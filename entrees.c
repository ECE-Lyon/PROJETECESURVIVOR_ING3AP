#include "Variable.h"


// Renvoie la direction associée à une touche, ou -1 si ce n'est pas une touche de déplacement
static int toucheVersDirection(int touche)
{
    switch (touche)
    {
        case ALLEGRO_KEY_Z: return DIR_HAUT;
        case ALLEGRO_KEY_S: return DIR_BAS;
        case ALLEGRO_KEY_Q: return DIR_GAUCHE;
        case ALLEGRO_KEY_D: return DIR_DROITE;
        default:            return -1;
    }
}


// Numéro d'étage (0 = le premier) associé à une touche 1..9 (clavier ou pavé numérique), ou -1
static int toucheVersEtage(int touche)
{
    if (touche >= ALLEGRO_KEY_1 && touche <= ALLEGRO_KEY_9)
        return touche - ALLEGRO_KEY_1;

    if (touche >= ALLEGRO_KEY_PAD_1 && touche <= ALLEGRO_KEY_PAD_9)
        return touche - ALLEGRO_KEY_PAD_1;

    return -1;
}


void gererClavier(Jeu *jeu, ALLEGRO_EVENT *event)
{
    // Clic de souris : ça ne sert que dans le menu de l'ascenseur
    if (event->type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN)
    {
        if (jeu->pause)
        {
            cliquerMenuPause(jeu, event->mouse.x, event->mouse.y);
            return;
        }

        if (jeu->menuEtages)
        {
            int etage = etageSousSouris(jeu, event->mouse.x, event->mouse.y);

            if (etage != -1)
                choisirEtage(jeu, etage);
        }

        return;
    }

    if (event->type != ALLEGRO_EVENT_KEY_DOWN && event->type != ALLEGRO_EVENT_KEY_UP)
        return;

    int direction = toucheVersDirection(event->keyboard.keycode);

    // Touche enfoncée -> true, touche relâchée -> false
    // (aussi quand le menu est ouvert : sinon une touche relâchée pendant le menu resterait "enfoncée")
    if (direction != -1)
        jeu->touches[direction] = (event->type == ALLEGRO_EVENT_KEY_DOWN);

    if (event->type != ALLEGRO_EVENT_KEY_DOWN)
        return;

    // Mini-jeu du DrawBot : seules les touches de déplacement (Q / D) servent, elles sont déjà prises en compte plus haut
    if (jeu->etat == ECRAN_DRAWBOT)
        return;

    // Combat final : les touches (E, Z, S, 1, 2, 3...) sont gérées par le combat
    if (jeu->etat == ECRAN_COMBAT)
    {
        gererToucheCombat(&jeu->combat, event->keyboard.keycode);
        return;
    }

    // Menu pause ouvert : Echap le ferme, les autres touches ne font rien
    if (jeu->pause)
    {
        if (event->keyboard.keycode == ALLEGRO_KEY_ESCAPE)
        {
            if (jeu->voirScores)
                jeu->voirScores = false;    // Echap ferme d'abord la liste des scores
            else if (jeu->voirRegles)
                jeu->voirRegles = false;    // ... ou la page des regles
            else
                jeu->pause = false;
        }

        return;
    }

    // Menu de l'ascenseur ouvert : 1, 2... choisit l'étage, Echap (ou E) ferme le menu
    if (jeu->menuEtages)
    {
        int touche = event->keyboard.keycode;

        if (touche == ALLEGRO_KEY_ESCAPE || touche == ALLEGRO_KEY_E)
            jeu->menuEtages = false;
        else if (toucheVersEtage(touche) != -1)
            choisirEtage(jeu, toucheVersEtage(touche));

        return;
    }

    // Dialogue ouvert : E (ou Espace) passe à la phrase suivante, Echap ferme le dialogue
    if (jeu->dialogueOuvert)
    {
        int touche = event->keyboard.keycode;

        if (touche == ALLEGRO_KEY_E || touche == ALLEGRO_KEY_SPACE)
            avancerDialogue(jeu);
        else if (touche == ALLEGRO_KEY_ESCAPE)
            jeu->dialogueOuvert = false;

        return;
    }

    // Partie gagnée : plus rien ne marche à part Echap (quitter)
    if (jeu->victoire)
    {
        if (event->keyboard.keycode == ALLEGRO_KEY_ESCAPE)
            jeu->etat = ECRAN_QUITTER;

        return;
    }

    // Echap : ouvre le menu pause
    if (event->keyboard.keycode == ALLEGRO_KEY_ESCAPE)
    {
        ouvrirPause(jeu);
        return;
    }

    if (event->keyboard.keycode == ALLEGRO_KEY_C)
        jeu->debugCollision = !jeu->debugCollision;


    // Touche E : utilise la porte (zone bleue / jaune) sur laquelle on se trouve
    if (event->keyboard.keycode == ALLEGRO_KEY_E)
        interagir(jeu);
}