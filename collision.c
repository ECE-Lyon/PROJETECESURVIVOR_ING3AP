#include "Variable.h"

// Écart (en pixels de la carte agrandie) entre deux points testés dans la hitbox.
// Plus petit = plus précis, mais un peu plus de calcul.
#define PAS_TEST 6


// Écart toléré (sur chaque canal R, G, B) entre la couleur d'un pixel et la couleur attendue.
// Ça permet de ne pas être bloqué si l'image a été très légèrement abîmée à l'enregistrement.
#define TOLERANCE_COULEUR 30


static bool couleurProche(unsigned char r, unsigned char g, unsigned char b, int rCible, int gCible, int bCible)
{
    return abs(r - rCible) <= TOLERANCE_COULEUR &&
           abs(g - gCible) <= TOLERANCE_COULEUR &&
           abs(b - bCible) <= TOLERANCE_COULEUR;
}


// Type de zone d'un pixel de l'image de collision
static ZoneCollision typePixel(const Collision *collision, int px, int py)
{
    // En dehors de l'image : bloqué, le joueur ne peut pas s'échapper de la carte
    if (px < 0 || py < 0 ||
        px >= al_get_bitmap_width(collision->image) ||
        py >= al_get_bitmap_height(collision->image))
        return ZONE_BLOQUE;

    unsigned char r, g, b;
    al_unmap_rgb(al_get_pixel(collision->image, px, py), &r, &g, &b);

    if (couleurProche(r, g, b, 255,   0,   0)) return ZONE_LIBRE;
    if (couleurProche(r, g, b,   0,  38, 255)) return ZONE_BLEUE;
    if (couleurProche(r, g, b, 255, 216,   0)) return ZONE_JAUNE;

    return ZONE_BLOQUE;
}


bool chargerCollision(Collision *collision, const char *chemin, float largeurMap, float hauteurMap)
{
    *collision = (Collision){ 0 };

    // Bitmap "mémoire" : lire un pixel est beaucoup plus rapide que sur une image de la carte graphique
    int flags = al_get_new_bitmap_flags();
    al_set_new_bitmap_flags(ALLEGRO_MEMORY_BITMAP);
    collision->image = al_load_bitmap(chemin);
    al_set_new_bitmap_flags(flags);

    if (!collision->image)
    {
        fprintf(stderr, "Attention : image de collision introuvable (%s), aucune collision sur cette carte\n", chemin);
        return false;
    }

    // L'image de collision peut avoir n'importe quelle taille : on calcule le rapport avec la carte
    collision->echelleX = largeurMap / al_get_bitmap_width(collision->image);
    collision->echelleY = hauteurMap / al_get_bitmap_height(collision->image);

    return true;
}


ZoneCollision typeZone(const Collision *collision, float x, float y)
{
    // Pas d'image de collision : tout est libre
    if (!collision->image)
        return ZONE_LIBRE;

    // Position dans la carte agrandie -> pixel dans l'image de collision
    return typePixel(collision, (int)(x / collision->echelleX), (int)(y / collision->echelleY));
}


bool zoneLibre(const Collision *collision, float x, float y, float largeur, float hauteur)
{
    // Pas d'image de collision : tout est libre
    if (!collision->image)
        return true;

    // On teste une grille de points dans le rectangle (les bords et l'intérieur),
    // pour ne pas rater un petit obstacle qui passerait entre deux coins
    int nbX = (int)(largeur / PAS_TEST) + 1;
    int nbY = (int)(hauteur / PAS_TEST) + 1;

    for (int i = 0; i <= nbX; i++)
    {
        for (int j = 0; j <= nbY; j++)
        {
            float carteX = x + (largeur - 1) * i / nbX;
            float carteY = y + (hauteur - 1) * j / nbY;

            if (typeZone(collision, carteX, carteY) == ZONE_BLOQUE)
                return false;
        }
    }

    return true;
}


void afficherCollision(Collision *collision, float camX, float camY, float largeurMap, float hauteurMap)
{
    if (!collision->image)
        return;

    // Copie sur la carte graphique, faite une seule fois (dessiner un bitmap mémoire serait très lent)
    if (!collision->debug)
    {
        int flags = al_get_new_bitmap_flags();
        al_set_new_bitmap_flags(flags & ~ALLEGRO_MEMORY_BITMAP);
        collision->debug = al_clone_bitmap(collision->image);
        al_set_new_bitmap_flags(flags);

        if (!collision->debug)
            return;
    }

    al_draw_tinted_scaled_bitmap(
        collision->debug,
        al_map_rgba(255, 255, 255, 110),
        0, 0, al_get_bitmap_width(collision->debug), al_get_bitmap_height(collision->debug),
        -camX, -camY, largeurMap, hauteurMap,
        0
    );
}


void libererCollision(Collision *collision)
{
    if (collision->image) al_destroy_bitmap(collision->image);
    if (collision->debug) al_destroy_bitmap(collision->debug);

    *collision = (Collision){ 0 };
}