#include "Variable.h"

// Les boutons du menu, dans l'ordre d'affichage
typedef enum
{
    BTN_NOUVELLE,
    BTN_CHARGER,
    BTN_REGLES,
    BTN_SCORES,
    BTN_QUITTER,
    NB_BOUTONS
} IdBouton;

static const char *NOMS[NB_BOUTONS] =
{
    "NOUVELLE PARTIE",
    "CHOISIR SA PARTIE",
    "REGLES",
    "MEILLEURS SCORES",
    "QUITTER"
};

// Tous les boutons du menu marchent
static bool boutonActif(int i)
{
    return i == BTN_NOUVELLE || i == BTN_CHARGER || i == BTN_REGLES || i == BTN_SCORES || i == BTN_QUITTER;
}

// Taille et position des boutons
#define BTN_LARGEUR 460
#define BTN_HAUTEUR 70
#define BTN_ECART   18
#define BTN_HAUT    290     // y du premier bouton

// Frames restantes pour le message "Bientot disponible"
static int delaiMessage = 0;

// Image de fond (chargee une seule fois, au premier affichage)
static ALLEGRO_BITMAP *fond = NULL;
static bool fondEssaye = false;

// ---------- Scores (fichier donnee.txt) ----------
#define NB_SCORES_MAX 10                // on garde seulement les 10 meilleurs
#define TAILLE_NOM    16                // 15 lettres max + le '\0'
#define FICHIER_SCORES "../donnee.txt"  // le jeu est lance depuis cmake-build-debug, donc "../"

typedef struct
{
    char nom[TAILLE_NOM];
    int  secondes;
} Score;

// Les 4 "pages" de l'ecran d'accueil
typedef enum
{
    SOUS_MENU,          // le menu normal
    SOUS_NOM,           // le joueur tape son nom
    SOUS_SCORES,        // la liste des 10 meilleurs scores
    SOUS_REGLES         // les regles et les touches du jeu
} SousEcran;

static SousEcran sousEcran = SOUS_MENU;
static char nomSaisi[TAILLE_NOM] = "";
static bool modeChargement = false;     // false = on tape le nom d'une NOUVELLE partie, true = le nom d'une partie a CHARGER
static int  delaiErreur = 0;            // frames restantes pour le message "aucune sauvegarde"


// Une sauvegarde = tout ce qu'il faut pour reprendre la partie la ou on l'a laissee
#define MAX_SAUVEGARDES 20

typedef struct
{
    char nom[TAILLE_NOM];   // nom de la partie (= nom du joueur)
    int  carte;             // numero de la carte ou se trouve le joueur
    int  x, y;              // sa position dans la carte
    int  quete;             // l'avancement de l'histoire
    int  ects;              // ses credits ECTS
    int  chrono;            // son chrono (en frames)
    int  chronoDemarre;     // 1 si le chrono a deja demarre
} Sauvegarde;


// Lit donnee.txt. Il contient 2 sortes de lignes :
//   SCORE nom secondes
//   SAVE nom carte x y quete ects chrono chronoDemarre
static void lireFichier(Score scores[], int *nbScores, Sauvegarde saves[], int *nbSaves)
{
    FILE *f = fopen(FICHIER_SCORES, "r");
    char ligne[200];

    *nbScores = 0;
    *nbSaves = 0;

    if (f == NULL)
        return;

    while (fgets(ligne, sizeof(ligne), f))
    {
        Score sc;
        Sauvegarde sv;

        if (*nbScores < NB_SCORES_MAX && sscanf(ligne, "SCORE %15s %d", sc.nom, &sc.secondes) == 2)
            scores[(*nbScores)++] = sc;
        else if (*nbSaves < MAX_SAUVEGARDES &&
                 sscanf(ligne, "SAVE %15s %d %d %d %d %d %d %d", sv.nom, &sv.carte, &sv.x, &sv.y,
                        &sv.quete, &sv.ects, &sv.chrono, &sv.chronoDemarre) == 8)
            saves[(*nbSaves)++] = sv;
        else if (*nbScores < NB_SCORES_MAX && sscanf(ligne, "%15s %d", sc.nom, &sc.secondes) == 2)
            scores[(*nbScores)++] = sc;     // ancien format : "nom secondes"
    }

    fclose(f);
}


// Reecrit donnee.txt avec les scores ET les sauvegardes
static void ecrireFichier(const Score scores[], int nbScores, const Sauvegarde saves[], int nbSaves)
{
    FILE *f = fopen(FICHIER_SCORES, "w");

    if (f == NULL)
        return;

    for (int i = 0; i < nbScores; i++)
        fprintf(f, "SCORE %s %d\n", scores[i].nom, scores[i].secondes);

    for (int i = 0; i < nbSaves; i++)
        fprintf(f, "SAVE %s %d %d %d %d %d %d %d\n", saves[i].nom, saves[i].carte, saves[i].x, saves[i].y,
                saves[i].quete, saves[i].ects, saves[i].chrono, saves[i].chronoDemarre);

    fclose(f);
}


// Lit seulement les scores (utilise pour afficher la liste)
static int lireScores(Score tab[], int max)
{
    Score scores[NB_SCORES_MAX];
    Sauvegarde saves[MAX_SAUVEGARDES];
    int nbScores, nbSaves;

    lireFichier(scores, &nbScores, saves, &nbSaves);

    int n = 0;
    while (n < nbScores && n < max)
    {
        tab[n] = scores[n];
        n++;
    }

    return n;
}


// Appelee a la fin de la partie : ajoute le temps, garde le meilleur temps par joueur et les 10 meilleurs au total
void enregistrerScore(const char *nom, int secondes)
{
    Score tab[NB_SCORES_MAX + 1];
    Sauvegarde saves[MAX_SAUVEGARDES];
    int n, nbSaves;
    int trouve = -1;

    lireFichier(tab, &n, saves, &nbSaves);

    // Ce nom existe deja ?
    for (int i = 0; i < n; i++)
        if (strcmp(tab[i].nom, nom) == 0)
            trouve = i;

    if (trouve != -1)
    {
        // Meme joueur : on garde seulement le meilleur des deux temps
        if (secondes < tab[trouve].secondes)
            tab[trouve].secondes = secondes;
    }
    else
    {
        // Nouveau joueur : on l'ajoute a la fin
        strncpy(tab[n].nom, nom, TAILLE_NOM - 1);
        tab[n].nom[TAILLE_NOM - 1] = '\0';
        tab[n].secondes = secondes;
        n++;
    }

    // Tri du plus petit temps au plus grand (le meilleur en premier)
    for (int i = 0; i < n - 1; i++)
        for (int j = 0; j < n - 1 - i; j++)
            if (tab[j].secondes > tab[j + 1].secondes)
            {
                Score temp = tab[j];
                tab[j] = tab[j + 1];
                tab[j + 1] = temp;
            }

    // Seulement les 10 meilleurs
    if (n > NB_SCORES_MAX)
        n = NB_SCORES_MAX;

    ecrireFichier(tab, n, saves, nbSaves);
}


// Menu pause > SAUVEGARDER : ecrit l'etat de la partie dans donnee.txt (une seule sauvegarde par nom)
void sauvegarderPartie(const Jeu *jeu)
{
    Score scores[NB_SCORES_MAX];
    Sauvegarde saves[MAX_SAUVEGARDES];
    int nbScores, nbSaves;
    int trouve = -1;

    lireFichier(scores, &nbScores, saves, &nbSaves);

    // Une sauvegarde porte deja ce nom ? On la remplace
    for (int i = 0; i < nbSaves; i++)
        if (strcmp(saves[i].nom, jeu->nomJoueur) == 0)
            trouve = i;

    // Sinon on ajoute une nouvelle ligne (si c'est plein, on remplace la plus ancienne)
    if (trouve == -1)
    {
        if (nbSaves < MAX_SAUVEGARDES)
            trouve = nbSaves++;
        else
            trouve = 0;
    }

    Sauvegarde *s = &saves[trouve];

    strncpy(s->nom, jeu->nomJoueur, TAILLE_NOM - 1);
    s->nom[TAILLE_NOM - 1] = '\0';
    s->carte         = (int)(jeu->carte - jeu->cartes);     // numero de la carte actuelle
    s->x             = (int)jeu->joueur.x;
    s->y             = (int)jeu->joueur.y;
    s->quete         = (int)jeu->quete;
    s->ects          = jeu->ects;
    s->chrono        = jeu->chronoFrames;
    s->chronoDemarre = jeu->chronoDemarre ? 1 : 0;

    ecrireFichier(scores, nbScores, saves, nbSaves);
}


// Charge la sauvegarde qui porte ce nom. Renvoie false si elle n'existe pas.
static bool chargerPartie(Jeu *jeu, const char *nom)
{
    Score scores[NB_SCORES_MAX];
    Sauvegarde saves[MAX_SAUVEGARDES];
    int nbScores, nbSaves;

    lireFichier(scores, &nbScores, saves, &nbSaves);

    for (int i = 0; i < nbSaves; i++)
    {
        if (strcmp(saves[i].nom, nom) == 0)
        {
            const Sauvegarde *s = &saves[i];

            if (s->carte < 0 || s->carte >= NB_CARTES)
                return false;                           // ligne abimee

            jeu->carte         = &jeu->cartes[s->carte];
            jeu->joueur.x      = (float)s->x;
            jeu->joueur.y      = (float)s->y;
            jeu->quete         = (EtapeQuete)s->quete;
            jeu->ects          = s->ects;
            jeu->chronoFrames  = s->chrono;
            jeu->chronoDemarre = (s->chronoDemarre == 1);

            strcpy(jeu->nomJoueur, nom);
            return true;
        }
    }

    return false;
}


// Demarre vraiment la partie (nouvelle ou chargee) : on passe au jeu et la musique commence
static void lancerPartie(Jeu *jeu)
{
    sousEcran = SOUS_MENU;
    jeu->etat = ECRAN_JEU;

    if (jeu->musique != NULL)
        al_set_audio_stream_playing(jeu->musique, true);
}


// Rectangle du bouton numero i
static void rectBouton(int i, float *x1, float *y1, float *x2, float *y2)
{
    *x1 = (LARGEUR - BTN_LARGEUR) / 2.0f;
    *x2 = *x1 + BTN_LARGEUR;
    *y1 = BTN_HAUT + i * (BTN_HAUTEUR + BTN_ECART);
    *y2 = *y1 + BTN_HAUTEUR;
}


// Numero du bouton sous la souris, ou -1
static int boutonSousSouris(int x, int y)
{
    for (int i = 0; i < NB_BOUTONS; i++)
    {
        float x1, y1, x2, y2;
        rectBouton(i, &x1, &y1, &x2, &y2);

        if (x >= x1 && x <= x2 && y >= y1 && y <= y2)
            return i;
    }

    return -1;
}


// Ecrit un texte agrandi, centre autour du point (cx, cy)
static void ecrire(ALLEGRO_FONT *font, const char *texte, float cx, float cy, float echelle, ALLEGRO_COLOR couleur)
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


// Panneau des 10 meilleurs scores (utilise par le menu d'accueil ET par le menu pause)
void afficherScores(const Jeu *jeu)
{
    Score tab[NB_SCORES_MAX];
    int n = lireScores(tab, NB_SCORES_MAX);

    al_draw_filled_rounded_rectangle(350, 250, 1050, 830, 14, 14, al_map_rgb(15, 20, 35));
    al_draw_rounded_rectangle(350, 250, 1050, 830, 14, 14, al_map_rgb(120, 150, 220), 3);
    ecrire(jeu->font, "MEILLEURS SCORES", LARGEUR / 2.0f, 295, 3.5f, al_map_rgb(255, 216, 0));

    if (n == 0)
        ecrire(jeu->font, "Aucun score pour l'instant", LARGEUR / 2.0f, 500, 2.5f, al_map_rgb(255, 255, 255));

    for (int i = 0; i < n; i++)
    {
        char ligne[64];
        snprintf(ligne, sizeof(ligne), "%2d.  %-15s  %02d:%02d", i + 1, tab[i].nom, tab[i].secondes / 60, tab[i].secondes % 60);
        ecrire(jeu->font, ligne, LARGEUR / 2.0f, 355 + i * 42, 2.5f, al_map_rgb(255, 255, 255));
    }

    ecrire(jeu->font, "Clic ou Echap : retour", LARGEUR / 2.0f, 800, 2.0f, al_map_rgb(180, 190, 210));
}


// Ecrit un texte agrandi, aligne a GAUCHE a partir du point (x, cy)
static void ecrireGauche(ALLEGRO_FONT *font, const char *texte, float x, float cy, float echelle, ALLEGRO_COLOR couleur)
{
    float hauteurTexte = al_get_font_line_height(font) * echelle;

    ALLEGRO_TRANSFORM agrandir;
    al_identity_transform(&agrandir);
    al_scale_transform(&agrandir, echelle, echelle);
    al_use_transform(&agrandir);

    al_draw_text(font, couleur, x / echelle, (cy - hauteurTexte / 2) / echelle, ALLEGRO_ALIGN_LEFT, texte);

    al_identity_transform(&agrandir);
    al_use_transform(&agrandir);
}


// Page "regles" (utilisee par le menu d'accueil ET par le menu pause) : le but du jeu, un petit resume de l'histoire (sans spoiler) et les touches
void afficherRegles(const Jeu *jeu)
{
    ALLEGRO_COLOR jaune = al_map_rgb(255, 216, 0);
    ALLEGRO_COLOR blanc = al_map_rgb(255, 255, 255);
    ALLEGRO_COLOR gris  = al_map_rgb(180, 190, 210);
    float gauche = 300;         // x du texte

    al_draw_filled_rounded_rectangle(250, 240, 1150, 870, 14, 14, al_map_rgb(15, 20, 35));
    al_draw_rounded_rectangle(250, 240, 1150, 870, 14, 14, al_map_rgb(120, 150, 220), 3);
    ecrire(jeu->font, "REGLES", LARGEUR / 2.0f, 280, 3.5f, jaune);

    // --- But du jeu ---
    ecrireGauche(jeu->font, "BUT DU JEU", gauche, 335, 2.5f, jaune);
    ecrireGauche(jeu->font, "Aide les gens de l'ecole en finissant leurs", gauche, 370, 2.0f, blanc);
    ecrireGauche(jeu->font, "quetes pour gagner 60 ECTS et valider ton an !", gauche, 400, 2.0f, blanc);
    ecrireGauche(jeu->font, "Sois rapide : le chrono fait ton score !", gauche, 430, 2.0f, blanc);

    // --- Histoire ---
    ecrireGauche(jeu->font, "HISTOIRE", gauche, 480, 2.5f, jaune);
    ecrireGauche(jeu->font, "C'est ta premiere annee d'ecole d'ingenieur.", gauche, 515, 2.0f, blanc);
    ecrireGauche(jeu->font, "Parle aux gens que tu croises : certains ont", gauche, 545, 2.0f, blanc);
    ecrireGauche(jeu->font, "besoin d'un coup de main : sois serviable !", gauche, 575, 2.0f, blanc);

    // --- Touches ---
    ecrireGauche(jeu->font, "TOUCHES", gauche, 625, 2.5f, jaune);

    const char *touches[]      = { "Z Q S D",    "E",                                   "E / Espace",       "1 2 3...",                        "Echap" };
    const char *explications[] = { "Se deplacer", "Parler, ouvrir, ramasser, utiliser", "Dialogue suivant", "Choisir un etage (ascenseur)", "Pause et sauvegarde" };

    for (int i = 0; i < 5; i++)
    {
        ecrireGauche(jeu->font, touches[i],      gauche,       660 + i * 30, 2.0f, jaune);
        ecrireGauche(jeu->font, explications[i], gauche + 220, 660 + i * 30, 2.0f, blanc);
    }

    ecrire(jeu->font, "Les mini-jeux expliquent leurs touches a l'ecran.", LARGEUR / 2.0f, 810, 1.8f, gris);
    ecrire(jeu->font, "Clic ou Echap : retour", LARGEUR / 2.0f, 845, 2.0f, gris);
}


void afficherEcranAccueil(Jeu *jeu)
{
    ALLEGRO_MOUSE_STATE souris;
    al_get_mouse_state(&souris);

    // Fond : la citadelle, assombrie
    if (!fondEssaye)
    {
        fond = al_load_bitmap("../imageJeu/citadelle.png");
        fondEssaye = true;
    }

    al_clear_to_color(al_map_rgb(15, 20, 35));

    if (fond)
        al_draw_scaled_bitmap(fond, 0, 0, al_get_bitmap_width(fond), al_get_bitmap_height(fond),
                              0, 0, LARGEUR, HAUTEUR, 0);

    al_draw_filled_rectangle(0, 0, LARGEUR, HAUTEUR, al_map_rgba(10, 15, 35, 190));

    // Titre (avec une ombre) et sous-titre
    ecrire(jeu->font, "INGE 1 SURVIVOR", LARGEUR / 2.0f + 5, 125 + 5, 7.0f, al_map_rgb(0, 0, 0));
    ecrire(jeu->font, "INGE 1 SURVIVOR", LARGEUR / 2.0f,     125,     7.0f, al_map_rgb(255, 216, 0));
    ecrire(jeu->font, "Survivras-tu a ta premiere annee d'ecole d'ingenieur ?",
           LARGEUR / 2.0f, 205, 2.2f, al_map_rgb(200, 210, 235));

    // Page "nom du joueur"
    if (sousEcran == SOUS_NOM)
    {
        al_draw_filled_rounded_rectangle(350, 330, 1050, 590, 14, 14, al_map_rgba(15, 20, 35, 235));
        al_draw_rounded_rectangle(350, 330, 1050, 590, 14, 14, al_map_rgb(120, 150, 220), 3);
        if (modeChargement)
            ecrire(jeu->font, "NOM DE LA PARTIE", LARGEUR / 2.0f, 380, 3.0f, al_map_rgb(255, 216, 0));
        else
            ecrire(jeu->font, "ENTRE TON NOM", LARGEUR / 2.0f, 380, 3.0f, al_map_rgb(255, 216, 0));

        al_draw_filled_rectangle(450, 430, 950, 500, al_map_rgb(45, 65, 120));
        al_draw_rectangle(450, 430, 950, 500, al_map_rgb(255, 216, 0), 3);

        // Le nom tape, avec un petit "_" qui clignote
        char affiche[TAILLE_NOM + 2];
        snprintf(affiche, sizeof(affiche), "%s%s", nomSaisi, ((int)(al_get_time() * 2) % 2) ? "_" : " ");
        ecrire(jeu->font, affiche, LARGEUR / 2.0f, 465, 3.5f, al_map_rgb(255, 255, 255));

        if (delaiErreur > 0)
        {
            ecrire(jeu->font, "Aucune sauvegarde avec ce nom !", LARGEUR / 2.0f, 545, 2.0f, al_map_rgb(255, 90, 90));
            delaiErreur--;
        }
        else
            ecrire(jeu->font, "Entree : valider    Echap : retour", LARGEUR / 2.0f, 545, 2.0f, al_map_rgb(180, 190, 210));
        return;
    }

    // Page "meilleurs scores"
    if (sousEcran == SOUS_SCORES)
    {
        afficherScores(jeu);
        return;
    }

    // Page "regles"
    if (sousEcran == SOUS_REGLES)
    {
        afficherRegles(jeu);
        return;
    }

    // Boutons
    int survole = boutonSousSouris(souris.x, souris.y);

    for (int i = 0; i < NB_BOUTONS; i++)
    {
        float x1, y1, x2, y2;
        rectBouton(i, &x1, &y1, &x2, &y2);

        ALLEGRO_COLOR fondBouton = al_map_rgba(15, 20, 35, 235);
        ALLEGRO_COLOR bordure    = al_map_rgb(120, 150, 220);
        ALLEGRO_COLOR texte      = al_map_rgb(255, 255, 255);

        if (!boutonActif(i))
        {
            // Bouton pas encore disponible : tout est grise
            bordure = al_map_rgb(70, 75, 95);
            texte   = al_map_rgb(110, 115, 135);
        }
        else if (i == survole)
        {
            // Bouton sous la souris : plus clair, bordure jaune
            fondBouton = al_map_rgb(45, 65, 120);
            bordure    = al_map_rgb(255, 216, 0);
        }

        al_draw_filled_rounded_rectangle(x1, y1, x2, y2, 14, 14, fondBouton);
        al_draw_rounded_rectangle(x1, y1, x2, y2, 14, 14, bordure, 3);
        ecrire(jeu->font, NOMS[i], (x1 + x2) / 2, (y1 + y2) / 2, 2.8f, texte);
    }

    // Message pour les boutons pas encore codes
    if (delaiMessage > 0)
    {
        ecrire(jeu->font, "Bientot disponible !", LARGEUR / 2.0f, HAUTEUR - 70, 2.5f, al_map_rgb(255, 216, 0));
        delaiMessage--;
    }
}


void gererEcranAccueil(Jeu *jeu, ALLEGRO_EVENT *event)
{
    // Page "nom du joueur" : on tape au clavier
    if (sousEcran == SOUS_NOM)
    {
        if (event->type != ALLEGRO_EVENT_KEY_CHAR)
            return;

        int touche = event->keyboard.keycode;
        int lettre = event->keyboard.unichar;
        int longueur = (int)strlen(nomSaisi);

        if (touche == ALLEGRO_KEY_ESCAPE)
            sousEcran = SOUS_MENU;
        else if (touche == ALLEGRO_KEY_ENTER || touche == ALLEGRO_KEY_PAD_ENTER)
        {
            if (longueur > 0)                       // il faut au moins une lettre
            {
                if (modeChargement)
                {
                    if (chargerPartie(jeu, nomSaisi))
                        lancerPartie(jeu);          // sauvegarde trouvee : on reprend
                    else
                        delaiErreur = 120;          // pas de sauvegarde a ce nom
                }
                else
                {
                    strcpy(jeu->nomJoueur, nomSaisi);   // le jeu retient le nom
                    lancerPartie(jeu);                  // la partie commence
                }
            }
        }
        else if (touche == ALLEGRO_KEY_BACKSPACE)
        {
            if (longueur > 0)
                nomSaisi[longueur - 1] = '\0';
        }
        else if (lettre > 32 && lettre < 127 && longueur < TAILLE_NOM - 1)   // lettres, chiffres... (pas d'espace)
        {
            nomSaisi[longueur] = (char)lettre;
            nomSaisi[longueur + 1] = '\0';
        }

        return;
    }

    // Page "scores" ou "regles" : un clic ou Echap pour revenir
    if (sousEcran == SOUS_SCORES || sousEcran == SOUS_REGLES)
    {
        if (event->type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN ||
            (event->type == ALLEGRO_EVENT_KEY_DOWN && event->keyboard.keycode == ALLEGRO_KEY_ESCAPE))
            sousEcran = SOUS_MENU;

        return;
    }

    // Menu normal
    if (event->type != ALLEGRO_EVENT_MOUSE_BUTTON_DOWN)
        return;

    int bouton = boutonSousSouris(event->mouse.x, event->mouse.y);

    if (bouton == BTN_NOUVELLE || bouton == BTN_CHARGER)
    {
        nomSaisi[0] = '\0';                         // on repart d'un nom vide
        modeChargement = (bouton == BTN_CHARGER);   // CHOISIR SA PARTIE = on charge
        delaiErreur = 0;
        sousEcran = SOUS_NOM;
    }
    else if (bouton == BTN_REGLES)
        sousEcran = SOUS_REGLES;
    else if (bouton == BTN_SCORES)
        sousEcran = SOUS_SCORES;
    else if (bouton == BTN_QUITTER)
        jeu->etat = ECRAN_QUITTER;
    else if (bouton != -1)
        delaiMessage = 120;         // 2 secondes : bouton pas encore code
}
