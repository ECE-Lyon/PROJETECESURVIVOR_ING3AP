#include "Variable.h"
#include <time.h>

#define DRAWBOT_HAUTEUR     110                 // taille du DrawBot a l'ecran
#define KIT_HAUTEUR         60                  // taille d'un kit a l'ecran
#define TABLE_Y             (HAUTEUR - 15)      // y de la table du bas, sur laquelle roule le DrawBot
#define DUREE_PAUSE_TOUCHE  90                  // duree (en frames) du message "Touche !"
#define DUREE_PAUSE_GAGNE   150                 // duree (en frames) du message de victoire


// Garde une valeur entre min et max
static float limiter(float valeur, float min, float max)
{
    if (valeur < min) return min;
    if (valeur > max) return max;
    return valeur;
}


// Largeur d'une image si on veut une certaine hauteur (l'image n'est jamais deformee)
static float largeurImage(ALLEGRO_BITMAP *image, float hauteur)
{
    return hauteur * al_get_bitmap_width(image) / al_get_bitmap_height(image);
}


// Deux rectangles se touchent-ils ?
static bool chevauche(float x1, float y1, float l1, float h1, float x2, float y2, float l2, float h2)
{
    return x1 < x2 + l2 && x1 + l1 > x2 && y1 < y2 + h2 && y1 + h1 > y2;
}


// Ecrit un texte agrandi, centre autour du point (cx, cy)
static void texteAgrandi(ALLEGRO_FONT *font, const char *texte, float cx, float cy, float echelle, ALLEGRO_COLOR couleur)
{
    float hauteurTexte = al_get_font_line_height(font) * echelle;

    ALLEGRO_TRANSFORM agrandir;
    al_identity_transform(&agrandir);
    al_scale_transform(&agrandir, echelle, echelle);
    al_use_transform(&agrandir);

    al_draw_text(font, couleur, cx / echelle, (cy - hauteurTexte / 2) / echelle, ALLEGRO_ALIGN_CENTER, texte);

    al_identity_transform(&agrandir);
    al_use_transform(&agrandir);
}


void initialiserDrawbotJeu(DrawbotJeu *dj)
{
    *dj = (DrawbotJeu){ 0 };

    dj->fond         = al_load_bitmap("../imageJeu/salledecours.png");
    dj->imageDrawbot = al_load_bitmap("../imageJeu/drawbot.png");
    dj->imageKit     = al_load_bitmap("../imageJeu/Kit.png");

    assert(dj->fond && dj->imageDrawbot && dj->imageKit);

    srand((unsigned)time(NULL));        // pour que les kits ne tombent pas toujours pareil
}


void lancerDrawbotJeu(DrawbotJeu *dj)
{
    // On remet tout a zero, sauf les images
    dj->x = (LARGEUR - largeurImage(dj->imageDrawbot, DRAWBOT_HAUTEUR)) / 2;

    for (int i = 0; i < MAX_KITS_ECRAN; i++)
        dj->kits[i].actif = false;

    dj->kitsLances     = 0;
    dj->kitsEsquives   = 0;
    dj->compteurLancer = DRAWBOT_DELAI_KIT;
    dj->pause          = 0;
    dj->touche         = false;
    dj->gagne          = false;
    dj->fini           = false;
}


// Lance un nouveau kit en haut de l'ecran. Renvoie false s'il n'y a plus de place.
static bool lancerKit(DrawbotJeu *dj)
{
    float largeurKit = largeurImage(dj->imageKit, KIT_HAUTEUR);

    for (int i = 0; i < MAX_KITS_ECRAN; i++)
    {
        if (!dj->kits[i].actif)
        {
            float x;

            // Une fois sur deux, le kit tombe pres du DrawBot, sinon n'importe ou
            if (rand() % 2 == 0)
                x = dj->x + rand() % 300 - 150;
            else
                x = rand() % (int)(LARGEUR - largeurKit);

            dj->kits[i].x       = limiter(x, 0, LARGEUR - largeurKit);
            dj->kits[i].y       = -KIT_HAUTEUR;
            dj->kits[i].vitesse = DRAWBOT_KIT_VITESSE + rand() % 3;
            dj->kits[i].actif   = true;

            dj->kitsLances++;
            return true;
        }
    }

    return false;
}


void mettreAJourDrawbotJeu(DrawbotJeu *dj, const bool *touches)
{
    if (dj->fini)
        return;

    // Message affiche ("Touche !" ou "Bravo !") : le jeu est en pause
    if (dj->pause > 0)
    {
        dj->pause--;

        if (dj->pause == 0)
        {
            if (dj->gagne)
                dj->fini = true;            // fin du mini-jeu
            else
                lancerDrawbotJeu(dj);       // touche : on recommence
        }

        return;
    }

    // Deplacement du DrawBot (touches Q et D), sans sortir de l'ecran
    float largeurDrawbot = largeurImage(dj->imageDrawbot, DRAWBOT_HAUTEUR);

    dj->x += (touches[DIR_DROITE] - touches[DIR_GAUCHE]) * DRAWBOT_VITESSE;
    dj->x = limiter(dj->x, 0, LARGEUR - largeurDrawbot);

    // Un nouveau kit de temps en temps, tant qu'on n'a pas lance tous ceux du niveau
    if (dj->kitsLances < DRAWBOT_KITS_A_ESQUIVER)
    {
        dj->compteurLancer--;

        if (dj->compteurLancer <= 0 && lancerKit(dj))
            dj->compteurLancer = DRAWBOT_DELAI_KIT + rand() % DRAWBOT_DELAI_KIT;
    }

    // Hitbox du DrawBot : un peu plus petite que l'image
    float dX = dj->x + largeurDrawbot * 0.1f;
    float dY = TABLE_Y - DRAWBOT_HAUTEUR * 0.8f;
    float dL = largeurDrawbot * 0.8f;
    float dH = DRAWBOT_HAUTEUR * 0.8f;

    float largeurKit = largeurImage(dj->imageKit, KIT_HAUTEUR);

    for (int i = 0; i < MAX_KITS_ECRAN; i++)
    {
        KitTombant *kit = &dj->kits[i];

        if (!kit->actif)
            continue;

        kit->y += kit->vitesse;

        // Le kit touche le DrawBot : on recommence
        if (chevauche(kit->x + largeurKit * 0.1f, kit->y + KIT_HAUTEUR * 0.1f, largeurKit * 0.8f, KIT_HAUTEUR * 0.8f,
                      dX, dY, dL, dH))
        {
            dj->touche = true;
            dj->pause  = DUREE_PAUSE_TOUCHE;
            return;
        }

        // Le kit arrive sur la table sans avoir touche le DrawBot : esquive !
        if (kit->y + KIT_HAUTEUR >= TABLE_Y)
        {
            kit->actif = false;
            dj->kitsEsquives++;
        }
    }

    // Tous les kits sont esquives : victoire
    if (dj->kitsEsquives >= DRAWBOT_KITS_A_ESQUIVER)
    {
        dj->gagne = true;
        dj->pause = DUREE_PAUSE_GAGNE;
    }
}


void afficherDrawbotJeu(const DrawbotJeu *dj, ALLEGRO_FONT *font)
{
    // Fond : la salle de cours, sur tout l'ecran
    al_draw_scaled_bitmap(dj->fond,
                          0, 0, al_get_bitmap_width(dj->fond), al_get_bitmap_height(dj->fond),
                          0, 0, LARGEUR, HAUTEUR, 0);

    // Les kits qui tombent
    float largeurKit = largeurImage(dj->imageKit, KIT_HAUTEUR);

    for (int i = 0; i < MAX_KITS_ECRAN; i++)
    {
        if (dj->kits[i].actif)
        {
            al_draw_scaled_bitmap(dj->imageKit,
                                  0, 0, al_get_bitmap_width(dj->imageKit), al_get_bitmap_height(dj->imageKit),
                                  dj->kits[i].x, dj->kits[i].y, largeurKit, KIT_HAUTEUR, 0);
        }
    }

    // Le DrawBot, pose sur la table du bas
    float largeurDrawbot = largeurImage(dj->imageDrawbot, DRAWBOT_HAUTEUR);

    al_draw_scaled_bitmap(dj->imageDrawbot,
                          0, 0, al_get_bitmap_width(dj->imageDrawbot), al_get_bitmap_height(dj->imageDrawbot),
                          dj->x, TABLE_Y - DRAWBOT_HAUTEUR, largeurDrawbot, DRAWBOT_HAUTEUR, 0);

    // Compteur en haut a gauche
    char texte[64];
    snprintf(texte, sizeof(texte), "Kits esquives : %d / %d", dj->kitsEsquives, DRAWBOT_KITS_A_ESQUIVER);

    al_draw_filled_rounded_rectangle(20, 20, 440, 80, 12, 12, al_map_rgba(15, 20, 35, 220));
    texteAgrandi(font, texte, 230, 50, 2.2f, al_map_rgb(255, 255, 255));

    // Rappel des touches en haut a droite
    al_draw_filled_rounded_rectangle(LARGEUR - 380, 20, LARGEUR - 20, 80, 12, 12, al_map_rgba(15, 20, 35, 220));
    texteAgrandi(font, "Q / D : deplacer le DrawBot", LARGEUR - 200, 50, 1.8f, al_map_rgb(180, 190, 210));

    // Message pendant la pause
    if (dj->pause > 0)
    {
        al_draw_filled_rectangle(0, 0, LARGEUR, HAUTEUR, al_map_rgba(0, 0, 0, 120));
        al_draw_filled_rounded_rectangle(300, HAUTEUR / 2 - 80, LARGEUR - 300, HAUTEUR / 2 + 80, 18, 18, al_map_rgba(15, 20, 35, 235));

        if (dj->gagne)
        {
            texteAgrandi(font, "Bravo !", LARGEUR / 2, HAUTEUR / 2 - 25, 4.0f, al_map_rgb(255, 216, 0));
            texteAgrandi(font, "Le DrawBot a tout esquive !", LARGEUR / 2, HAUTEUR / 2 + 35, 2.5f, al_map_rgb(255, 255, 255));
        }
        else
        {
            texteAgrandi(font, "Touche !", LARGEUR / 2, HAUTEUR / 2 - 25, 4.0f, al_map_rgb(255, 100, 100));
            texteAgrandi(font, "On recommence...", LARGEUR / 2, HAUTEUR / 2 + 35, 2.5f, al_map_rgb(255, 255, 255));
        }
    }
}


bool drawbotJeuTermine(const DrawbotJeu *dj)
{
    return dj->fini;
}


void libererDrawbotJeu(DrawbotJeu *dj)
{
    al_destroy_bitmap(dj->fond);
    al_destroy_bitmap(dj->imageDrawbot);
    al_destroy_bitmap(dj->imageKit);
}