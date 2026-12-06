#include "Variable.h"

// Même ordre que l'enum Direction
static const char *NOMS_DIRECTIONS[NB_DIRECTIONS] = {"face", "droite", "gauche", "derriere"};


void initialiserJoueur(Joueur *joueur)
{
    // Tout le reste (direction, frame, compteur...) est mis à 0
    *joueur = (Joueur){ .x = 600, .y = 400, .vitesse = 5 };
}


void chargerImagesJoueur(Joueur *joueur)
{
    char chemin[100];

    for (int d = 0; d < NB_DIRECTIONS; d++)
    {
        for (int f = 0; f < NB_FRAMES; f++)
        {
            // Ex : ../imageJeu/perso_face_1.png
            snprintf(chemin, sizeof(chemin), "../imageJeu/perso_%s_%d.png", NOMS_DIRECTIONS[d], f + 1);

            joueur->images[d][f] = al_load_bitmap(chemin);
            assert(joueur->images[d][f]);
        }
    }
}


// Le rectangle des pieds du joueur est-il sur une zone libre s'il est à la position (x, y) ?
static bool piedsLibres(const Carte *carte, float x, float y)
{
    return carteZoneLibre(carte, x + HITBOX_DECALAGE_X, y + HITBOX_DECALAGE_Y, HITBOX_LARGEUR, HITBOX_HAUTEUR);
}


// Avance d'un pixel à la fois dans la direction (dirX, dirY), et s'arrête dès qu'un mur bloque.
// On arrive ainsi pile contre le mur, sans s'arrêter quelques pixels avant.
static void avancer(Joueur *joueur, const Carte *carte , int dirX, int dirY)
{
    int pixels = (int)(joueur->vitesse + 0.5f);

    for (int i = 0; i < pixels; i++)
    {
        if (!piedsLibres(carte, joueur->x + dirX, joueur->y + dirY))
            return;

        joueur->x += dirX;
        joueur->y += dirY;
    }
}


void deplacerJoueur(Joueur *joueur, const bool *touches, const Carte *carte)
{
    int dirX = touches[DIR_DROITE] - touches[DIR_GAUCHE];
    int dirY = touches[DIR_BAS]    - touches[DIR_HAUT];

    // Un axe après l'autre : si on est bloqué en X, on peut quand même glisser en Y le long du mur
    avancer(joueur, carte, dirX, 0);
    avancer(joueur, carte, 0, dirY);
}

void mettreAJourAnimation(Joueur *joueur, const bool *touches)
{
    // Si plusieurs touches sont enfoncées, on prend la première dans cet ordre
    const Direction priorite[NB_DIRECTIONS] = {DIR_HAUT, DIR_BAS, DIR_GAUCHE, DIR_DROITE};
    bool bouge = false;

    for (int i = 0; i < NB_DIRECTIONS && !bouge; i++)
    {
        if (touches[priorite[i]])
        {
            joueur->direction = priorite[i];
            bouge = true;
        }
    }

    // Le joueur ne bouge pas : on revient à la première image
    if (!bouge)
    {
        joueur->frame_actuelle = 0;
        joueur->compteur_animation = 0;
        return;
    }

    // Toutes les DELAI_ANIMATION frames, on change d'image
    joueur->compteur_animation++;

    if (joueur->compteur_animation >= DELAI_ANIMATION)
    {
        joueur->compteur_animation = 0;
        joueur->frame_actuelle = (joueur->frame_actuelle + 1) % NB_FRAMES;
    }
}


void afficherJoueur(const Joueur *joueur, float camX, float camY)
{
    ALLEGRO_BITMAP *image = joueur->images[joueur->direction][joueur->frame_actuelle];

    al_draw_scaled_bitmap(
        image,
        0, 0, al_get_bitmap_width(image), al_get_bitmap_height(image),   // partie de l'image à prendre
        joueur->x - camX, joueur->y - camY, TAILLE_JOUEUR, TAILLE_JOUEUR, // position (à l'écran) et taille
        0
    );
}


void libererJoueur(Joueur *joueur)
{
    for (int d = 0; d < NB_DIRECTIONS; d++)
        for (int f = 0; f < NB_FRAMES; f++)
            al_destroy_bitmap(joueur->images[d][f]);
}