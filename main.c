#include "Variable.h"


int main(void)
{
    Jeu jeu;
    ALLEGRO_EVENT event;

    initialiserJeu(&jeu);

    while (jeu.etat != ECRAN_QUITTER)
    {
        al_wait_for_event(jeu.queue, &event);

        // Événements : fermeture, souris (accueil) ou clavier (jeu)
        if (event.type == ALLEGRO_EVENT_DISPLAY_CLOSE)
            jeu.etat = ECRAN_QUITTER;

        else if (jeu.etat == ECRAN_ACCUEIL)
            gererEcranAccueil(&jeu, &event);

        else if (jeu.etat == ECRAN_JEU || jeu.etat == ECRAN_DRAWBOT || jeu.etat == ECRAN_COMBAT)
            gererClavier(&jeu, &event);

        // Mise à jour + affichage à chaque tick du timer
        if (event.type == ALLEGRO_EVENT_TIMER)
        {
            if (jeu.etat == ECRAN_JEU || jeu.etat == ECRAN_DRAWBOT || jeu.etat == ECRAN_COMBAT)
                mettreAJourJeu(&jeu);

            afficherJeu(&jeu);
        }
    }

    libererJeu(&jeu);

    return 0;
}