#include "Variable.h"

#define FICHIER_FERME  "../imageJeu/portillonferme.png"
#define FICHIER_OUVERT "../imageJeu/portillonouvert.png"

// Combien de temps un portillon reste ouvert (en frames)
#define DUREE_OUVERTURE (4 * FPS)

// Seul le bas du portillon (son "socle") bloque le joueur, pour pouvoir passer derrière le haut de l'image.
// Fraction de la hauteur de l'image qui bloque, en partant du bas :
#define HAUTEUR_SOCLE 0.55f

// Fraction de la largeur occupée par chaque pilier. Les piliers bloquent toujours,
// seule la vitre du milieu s'ouvre pour laisser un couloir.
#define LARGEUR_PILIER 0.22f

// Distance (en pixels de la carte agrandie) à partir de laquelle on est "devant" le portillon pour appuyer sur E
#define DISTANCE_INTERACTION 60


// Les deux rectangles se chevauchent-ils ? (se toucher sans se chevaucher ne compte pas)
static bool chevauche(float ax, float ay, float aw, float ah, float bx, float by, float bw, float bh)
{
    return ax < bx + bw && ax + aw > bx &&
           ay < by + bh && ay + ah > by;
}


// Haut et hauteur du socle (la partie qui bloque) d'un portillon
static float socleY(const Portillon *p) { return p->y + p->hauteur * (1 - HAUTEUR_SOCLE); }
static float socleH(const Portillon *p) { return p->hauteur * HAUTEUR_SOCLE; }


// Le rectangle touche-t-il la partie du portillon qui bloque ?
// Fermé : tout le socle bloque. Ouvert : seuls les deux piliers bloquent.
static bool bloque(const Portillon *p, float x, float y, float largeur, float hauteur)
{
    if (!p->ouvert)
        return chevauche(x, y, largeur, hauteur, p->x, socleY(p), p->largeur, socleH(p));

    float pilier = p->largeur * LARGEUR_PILIER;

    return chevauche(x, y, largeur, hauteur, p->x, socleY(p), pilier, socleH(p)) ||
           chevauche(x, y, largeur, hauteur, p->x + p->largeur - pilier, socleY(p), pilier, socleH(p));
}


#define DECALAGE_X 20

void chargerPortillons(Portillons *portillons, float xGauche, float xDroite, float yBase, float largeurSouhaitee, float echelle)
{
    *portillons = (Portillons){ 0 };

    portillons->imageFerme  = al_load_bitmap(FICHIER_FERME);
    portillons->imageOuvert = al_load_bitmap(FICHIER_OUVERT);
    assert(portillons->imageFerme && portillons->imageOuvert);

    // Combien de portillons pour remplir la largeur ? On arrondit, puis on les élargit un peu
    // (ou on les rétrécit) pour que la rangée tombe pile entre les deux murs
    float largeurTotale = (xDroite - xGauche) * echelle;
    int nb = (int)(largeurTotale / (largeurSouhaitee * echelle) + 0.5f);
    if (nb < 1) nb = 1;
    assert(nb <= MAX_PORTILLONS);

    float largeur = largeurTotale / nb;
    float hauteur = largeur * al_get_bitmap_height(portillons->imageFerme) / al_get_bitmap_width(portillons->imageFerme);

    // On ne garde que 5 portillons collés, au centre de la rangée
    const int NB_GARDES = 5;
    int debut = (nb - NB_GARDES) / 2;
    if (debut < 0) debut = 0;

    int n = 0;   // nombre de portillons réellement posés

    for (int i = debut; i < nb && n < NB_GARDES; i++)
    {
        portillons->liste[n++] = (Portillon){
            .x = (xGauche + DECALAGE_X) * echelle + i * largeur,
            .y = yBase * echelle - hauteur,
            .largeur = largeur,
            .hauteur = hauteur
        };
    }

    portillons->nb = n;


}


void libererPortillons(Portillons *portillons)
{
    if (portillons->imageFerme)  al_destroy_bitmap(portillons->imageFerme);
    if (portillons->imageOuvert) al_destroy_bitmap(portillons->imageOuvert);

    *portillons = (Portillons){ 0 };
}


bool portillonsLibres(const Portillons *portillons, float x, float y, float largeur, float hauteur)
{
    for (int i = 0; i < portillons->nb; i++)
    {
        if (bloque(&portillons->liste[i], x, y, largeur, hauteur))
            return false;
    }

    return true;
}


Portillon *portillonProche(Portillons *portillons, float x, float y, float largeur, float hauteur)
{
    float centreX = x + largeur / 2;

    for (int i = 0; i < portillons->nb; i++)
    {
        Portillon *p = &portillons->liste[i];

        if (p->ouvert)
            continue;

        // Le joueur doit être au niveau de ce portillon (le centre de ses pieds entre ses deux piliers),
        // et juste devant lui (ou contre lui)
        bool auNiveau = centreX >= p->x && centreX < p->x + p->largeur;
        bool devant = chevauche(x, y, largeur, hauteur,
                               p->x, socleY(p) - DISTANCE_INTERACTION,
                               p->largeur, socleH(p) + 2 * DISTANCE_INTERACTION);

        if (auNiveau && devant)
            return p;
    }

    return NULL;
}


void ouvrirPortillon(Portillon *portillon)
{
    portillon->ouvert = true;
    portillon->delai = DUREE_OUVERTURE;
}


void fermerPortillons(Portillons *portillons)
{
    for (int i = 0; i < portillons->nb; i++)
        portillons->liste[i].ouvert = false;
}


void mettreAJourPortillons(Portillons *portillons, float x, float y, float largeur, float hauteur)
{
    for (int i = 0; i < portillons->nb; i++)
    {
        Portillon *p = &portillons->liste[i];

        if (!p->ouvert)
            continue;

        if (p->delai > 0)
        {
            p->delai--;
            continue;
        }

        // Le temps est écoulé : il se referme, sauf si le joueur est dans le passage
        // (sinon il resterait coincé dans la vitre). Il se fermera dès qu'il sera sorti.
        if (!chevauche(x, y, largeur, hauteur, p->x, socleY(p), p->largeur, socleH(p)))
            p->ouvert = false;
    }
}


void afficherPortillons(const Portillons *portillons, float camX, float camY, float piedsY, bool avantJoueur)
{
    for (int i = 0; i < portillons->nb; i++)
    {
        const Portillon *p = &portillons->liste[i];

        // Un portillon est derrière le joueur si le bas de son image est plus haut que les pieds du joueur
        bool derriereJoueur = (p->y + p->hauteur) <= piedsY;

        if (derriereJoueur != avantJoueur)
            continue;

        ALLEGRO_BITMAP *image = p->ouvert ? portillons->imageOuvert : portillons->imageFerme;

        al_draw_scaled_bitmap(
            image,
            0, 0, al_get_bitmap_width(image), al_get_bitmap_height(image),
            p->x - camX, p->y - camY, p->largeur, p->hauteur,
            0
        );
    }
}


void afficherPortillonsDebug(const Portillons *portillons, float camX, float camY)
{
    ALLEGRO_COLOR couleur = al_map_rgb(255, 0, 255);

    for (int i = 0; i < portillons->nb; i++)
    {
        const Portillon *p = &portillons->liste[i];
        float x = p->x - camX;
        float y = socleY(p) - camY;

        if (!p->ouvert)
        {
            al_draw_rectangle(x, y, x + p->largeur, y + socleH(p), couleur, 2);
        }
        else
        {
            float pilier = p->largeur * LARGEUR_PILIER;
            al_draw_rectangle(x, y, x + pilier, y + socleH(p), couleur, 2);
            al_draw_rectangle(x + p->largeur - pilier, y, x + p->largeur, y + socleH(p), couleur, 2);
        }
    }
}