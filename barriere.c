#include "Variable.h"

#define FICHIER_BARRIERE "../imageJeu/barriere.png"


// Les deux rectangles se chevauchent-ils ? (se toucher sans se chevaucher ne compte pas)
static bool chevauche(float ax, float ay, float aw, float ah, float bx, float by, float bw, float bh)
{
    return ax < bx + bw && ax + aw > bx &&
           ay < by + bh && ay + ah > by;
}


void chargerBarrieres(Barrieres *barrieres, const Portillons *portillons, float yHaut, float yBas, float echelle)
{
    *barrieres = (Barrieres){ 0 };

    // Pas de portillons sur cette carte : il n'y a rien à protéger
    if (portillons->nb == 0)
        return;

    // Image redimensionnée en douceur (sinon une grande image réduite devient crénelée)
    int flags = al_get_new_bitmap_flags();
    al_set_new_bitmap_flags(flags | ALLEGRO_MIN_LINEAR | ALLEGRO_MAG_LINEAR);
    barrieres->image = al_load_bitmap(FICHIER_BARRIERE);
    al_set_new_bitmap_flags(flags);
    assert(barrieres->image);

    float hauteur = (yBas - yHaut) * echelle;
    float largeur = hauteur * al_get_bitmap_width(barrieres->image) / al_get_bitmap_height(barrieres->image);
    float y = yHaut * echelle;

    const Portillon *premier = &portillons->liste[0];
    const Portillon *dernier = &portillons->liste[portillons->nb - 1];

    // Gauche : collée au bord gauche du premier portillon. Droite : collée au bord droit du dernier.
    barrieres->liste[0] = (Barriere){ .x = premier->x - largeur,          .y = y, .largeur = largeur, .hauteur = hauteur };
    barrieres->liste[1] = (Barriere){ .x = dernier->x + dernier->largeur, .y = y, .largeur = largeur, .hauteur = hauteur };
    barrieres->nb = 2;
}


void libererBarrieres(Barrieres *barrieres)
{
    if (barrieres->image)
        al_destroy_bitmap(barrieres->image);

    *barrieres = (Barrieres){ 0 };
}


bool barrieresLibres(const Barrieres *barrieres, float x, float y, float largeur, float hauteur)
{
    for (int i = 0; i < barrieres->nb; i++)
    {
        const Barriere *b = &barrieres->liste[i];

        if (chevauche(x, y, largeur, hauteur, b->x, b->y, b->largeur, b->hauteur))
            return false;
    }

    return true;
}


void afficherBarrieres(const Barrieres *barrieres, float camX, float camY)
{
    for (int i = 0; i < barrieres->nb; i++)
    {
        const Barriere *b = &barrieres->liste[i];

        al_draw_scaled_bitmap(
            barrieres->image,
            0, 0, al_get_bitmap_width(barrieres->image), al_get_bitmap_height(barrieres->image),
            b->x - camX, b->y - camY, b->largeur, b->hauteur,
            0
        );
    }
}


void afficherBarrieresDebug(const Barrieres *barrieres, float camX, float camY)
{
    ALLEGRO_COLOR couleur = al_map_rgb(255, 0, 255);

    for (int i = 0; i < barrieres->nb; i++)
    {
        const Barriere *b = &barrieres->liste[i];
        float x = b->x - camX;
        float y = b->y - camY;

        al_draw_rectangle(x, y, x + b->largeur, y + b->hauteur, couleur, 2);
    }
}