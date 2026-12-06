#include "Variable.h"


void chargerPnj(Pnj *pnj, const char *nom, const char *fichier, float piedsX, float piedsY, float hauteur, float echelle)
{
    *pnj = (Pnj){ .nom = nom };

    pnj->piedsX  = piedsX * echelle;
    pnj->piedsY  = piedsY * echelle;
    pnj->hauteur = hauteur * echelle;

    pnj->image = al_load_bitmap(fichier);

    if (pnj->image)
    {
        // On garde les proportions de l'image
        pnj->largeur = pnj->hauteur * al_get_bitmap_width(pnj->image) / al_get_bitmap_height(pnj->image);
    }
    else
    {
        fprintf(stderr, "Attention : image du PNJ introuvable (%s)\n", fichier);
        pnj->largeur = pnj->hauteur * 0.6f;
    }
}


bool pnjAssezProche(const Pnj *pnj, float x, float y)
{
    float dx = x - pnj->piedsX;
    float dy = y - pnj->piedsY;

    // On compare les distances au carré : pas besoin de racine carrée
    return dx * dx + dy * dy <= DISTANCE_PARLER * DISTANCE_PARLER;
}


void afficherPnj(const Pnj *pnj, float camX, float camY)
{
    // Position à l'écran du coin haut-gauche : les pieds sont en bas au milieu de l'image
    float x = pnj->piedsX - pnj->largeur / 2 - camX;
    float y = pnj->piedsY - pnj->hauteur - camY;

    if (pnj->image)
    {
        al_draw_scaled_bitmap(
            pnj->image,
            0, 0, al_get_bitmap_width(pnj->image), al_get_bitmap_height(pnj->image),
            x, y, pnj->largeur, pnj->hauteur,
            0
        );
    }
    else
    {
        // Image introuvable : un rectangle violet permet quand même de tester
        al_draw_filled_rectangle(x, y, x + pnj->largeur, y + pnj->hauteur, al_map_rgb(200, 60, 200));
    }
}


void libererPnj(Pnj *pnj)
{
    if (pnj->image)
        al_destroy_bitmap(pnj->image);

    *pnj = (Pnj){ 0 };
}