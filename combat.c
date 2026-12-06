#include "Variable.h"
#include <math.h>

// =====================================================================
//  TEXTES DU COMBAT  (a modifier : pas d'accents, la police du jeu n'en a pas)
// =====================================================================

static const char *NOM_HAMZEH = "Hamzeh";
static const char *NOM_JOUEUR = "Toi";

static const char *TEXTE_INTRO       = "Hamzeh veut te combattre !";
static const char *TEXTE_BONNE       = "Bonne reponse !";
static const char *TEXTE_VICTOIRE    = "Bravo, tu as repondu juste a toutes mes questions !";
static const char *TEXTE_OBSERVATION = "OBSERVATION !";
static const char *TEXTE_FUIR        = "Je m'enfuis !";

// Les questions. Pour en ajouter / enlever : ajouter / enlever une ligne, le reste s'adapte tout seul.
// bonneReponse : 1 si c'est la reponse 1 la bonne, 2 si c'est la reponse 2.
// (une question : environ 150 caracteres maximum, une reponse : environ 55 caracteres maximum)
typedef struct
{
    const char *question;
    const char *reponse1;
    const char *reponse2;
    int bonneReponse;
} QuestionCombat;

static const QuestionCombat QUESTIONS[] =
{
    { "Question 1 : ecris ici la question de Hamzeh.", "Reponse 1 (a remplir)", "Reponse 2 (a remplir)", 1 },
    { "Question 2 : ecris ici la question de Hamzeh.", "Reponse 1 (a remplir)", "Reponse 2 (a remplir)", 2 },
    { "Question 3 : ecris ici la question de Hamzeh.", "Reponse 1 (a remplir)", "Reponse 2 (a remplir)", 1 },
    { "Question 4 : ecris ici la question de Hamzeh.", "Reponse 1 (a remplir)", "Reponse 2 (a remplir)", 2 },
    { "Question 5 : ecris ici la question de Hamzeh.", "Reponse 1 (a remplir)", "Reponse 2 (a remplir)", 1 }
};

#define NB_QUESTIONS ((int)(sizeof(QUESTIONS) / sizeof(QUESTIONS[0])))


// =====================================================================
//  POSITIONS DES PERSONNAGES (a l'ecran)
// =====================================================================

// Hamzeh : debout sur la plateforme en haut a droite
#define HAMZEH_PIEDS_X       (LARGEUR * 0.78f)    // centre de ses pieds
#define HAMZEH_PIEDS_Y       (HAUTEUR * 0.54f)
#define HAMZEH_HAUTEUR       400

// Le joueur : de dos, en bas a gauche, coupe par le bas de l'ecran
#define JOUEUR_CENTRE_X      (LARGEUR * 0.30f)
#define JOUEUR_HAUT_Y        80                   // haut de l'image (le haut des cheveux est un peu plus bas)
#define JOUEUR_HAUTEUR       1350

// De combien un personnage sort de l'ecran quand l'autre parle (en pixels)
#define DECAL_SORTIE_JOUEUR  (-950)
#define DECAL_SORTIE_HAMZEH  700

// Vitesse d'entree / sortie des personnages : 0.1 = lent, 0.4 = rapide
#define VITESSE_DECALAGE     0.18f


// =====================================================================
//  OUTILS D'AFFICHAGE
// =====================================================================

#define DUREE_TREMBLEMENT    45
#define DUREE_FLASH          15
#define DELAI_OBSERVATION    40     // frames pendant lesquelles on ne peut pas passer le cri de Hamzeh


// Ecrit un texte agrandi, aligne a gauche a partir du point (x, y)
static void texteGauche(ALLEGRO_FONT *font, const char *texte, float x, float y, float echelle, ALLEGRO_COLOR couleur)
{
    ALLEGRO_TRANSFORM agrandir;
    al_identity_transform(&agrandir);
    al_scale_transform(&agrandir, echelle, echelle);
    al_use_transform(&agrandir);

    al_draw_text(font, couleur, x / echelle, y / echelle, ALLEGRO_ALIGN_LEFT, texte);

    al_identity_transform(&agrandir);
    al_use_transform(&agrandir);
}


// Ecrit un texte agrandi, centre autour du point (cx, cy)
static void texteCentre(ALLEGRO_FONT *font, const char *texte, float cx, float cy, float echelle, ALLEGRO_COLOR couleur)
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


// Ecrit un texte sur plusieurs lignes (retour a la ligne automatique, maxCar caracteres par ligne)
static void paragraphe(ALLEGRO_FONT *font, const char *texte, float x, float y, int maxCar, float echelle, ALLEGRO_COLOR couleur)
{
    char ligne[128];
    int debut = 0;
    int n = (int)strlen(texte);
    float interligne = al_get_font_line_height(font) * echelle * 1.5f;

    while (debut < n)
    {
        int fin = debut + maxCar;

        if (fin >= n)
        {
            fin = n;
        }
        else
        {
            // On coupe au dernier espace avant la fin de la ligne
            int e = fin;
            while (e > debut && texte[e] != ' ')
                e--;

            if (e > debut)
                fin = e;
        }

        int longueur = fin - debut;
        if (longueur > 127)
            longueur = 127;

        memcpy(ligne, texte + debut, longueur);
        ligne[longueur] = '\0';

        texteGauche(font, ligne, x, y, echelle, couleur);

        y += interligne;
        debut = fin;

        while (texte[debut] == ' ')
            debut++;
    }
}


// Cadre sombre a bordure bleue (le meme que les dialogues du jeu)
static void boite(float gauche, float haut, float droite, float bas)
{
    al_draw_filled_rounded_rectangle(gauche, haut, droite, bas, 18, 18, al_map_rgba(15, 20, 35, 235));
    al_draw_rounded_rectangle(gauche, haut, droite, bas, 18, 18, al_map_rgb(120, 150, 220), 3);
}


// Dessine une image en gardant ses proportions : (cx, haut) = milieu du haut de l'image, hauteur voulue
static void dessinerImage(ALLEGRO_BITMAP *image, float cx, float haut, float hauteur)
{
    float largeur = hauteur * al_get_bitmap_width(image) / al_get_bitmap_height(image);

    al_draw_scaled_bitmap(image,
                          0, 0, al_get_bitmap_width(image), al_get_bitmap_height(image),
                          cx - largeur / 2, haut, largeur, hauteur, 0);
}


// =====================================================================
//  LE COMBAT
// =====================================================================

typedef enum { PERSONNE, HAMZEH, JOUEUR } Locuteur;


// Qui parle dans cette etape ? (l'autre sort de l'ecran)
static Locuteur locuteur(PhaseCombat phase)
{
    switch (phase)
    {
        case PHASE_QUESTION:
        case PHASE_BONNE:
        case PHASE_VICTOIRE:
        case PHASE_OBSERVATION: return HAMZEH;

        case PHASE_CHOIX:
        case PHASE_REPONSE:     return JOUEUR;

        default:                return PERSONNE;
    }
}


static void changerPhase(Combat *combat, PhaseCombat phase)
{
    combat->phase = phase;
    combat->delai = 0;

    if (phase == PHASE_CHOIX)
        combat->curseur = 0;

    // Hamzeh crie : l'ecran tremble et flashe en rouge
    if (phase == PHASE_OBSERVATION)
    {
        combat->tremblement = DUREE_TREMBLEMENT;
        combat->flash       = DUREE_FLASH;
        combat->delai       = DELAI_OBSERVATION;
    }
}


void initialiserCombat(Combat *combat)
{
    *combat = (Combat){ 0 };

    combat->fond        = al_load_bitmap("../imageJeu/combat.png");
    combat->imageJoueur = al_load_bitmap("../imageJeu/joueurFinal.png");
    combat->imageHamzeh = al_load_bitmap("../imageJeu/hamzeh.png");

    assert(combat->fond && combat->imageJoueur && combat->imageHamzeh);
}


void lancerCombat(Combat *combat)
{
    // On remet tout a zero, sauf les images
    combat->phase          = PHASE_INTRO;
    combat->question       = 0;
    combat->bonnesReponses = 0;
    combat->curseur        = 0;
    combat->choix          = 0;
    combat->bonneReponse   = false;
    combat->decalJoueur    = 0;
    combat->decalHamzeh    = 0;
    combat->tremblement    = 0;
    combat->flash          = 0;
    combat->delai          = 0;
    combat->termine        = false;
    combat->gagne          = false;
}


// Le joueur a choisi la ligne numero "choix" du menu (0 = reponse 1, 1 = reponse 2, 2 = fuir)
static void choisir(Combat *combat, int choix)
{
    const QuestionCombat *q = &QUESTIONS[combat->question];

    combat->choix = choix;

    // Fuir compte comme une mauvaise reponse
    combat->bonneReponse = (choix != 2 && choix + 1 == q->bonneReponse);

    changerPhase(combat, PHASE_REPONSE);
}


void gererToucheCombat(Combat *combat, int touche)
{
    if (combat->termine || combat->delai > 0)
        return;

    bool valider = (touche == ALLEGRO_KEY_E || touche == ALLEGRO_KEY_SPACE || touche == ALLEGRO_KEY_ENTER);

    switch (combat->phase)
    {
        case PHASE_INTRO:
            if (valider)
                changerPhase(combat, PHASE_QUESTION);
            break;

        case PHASE_QUESTION:
            if (valider)
                changerPhase(combat, PHASE_CHOIX);
            break;

        case PHASE_CHOIX:
            // Z / S (ou les fleches) deplacent le curseur, E valide, 1 / 2 / 3 choisissent directement
            if (touche == ALLEGRO_KEY_Z || touche == ALLEGRO_KEY_UP)
                combat->curseur = (combat->curseur + 2) % 3;
            else if (touche == ALLEGRO_KEY_S || touche == ALLEGRO_KEY_DOWN)
                combat->curseur = (combat->curseur + 1) % 3;
            else if (valider)
                choisir(combat, combat->curseur);
            else if (touche == ALLEGRO_KEY_1 || touche == ALLEGRO_KEY_PAD_1)
                choisir(combat, 0);
            else if (touche == ALLEGRO_KEY_2 || touche == ALLEGRO_KEY_PAD_2)
                choisir(combat, 1);
            else if (touche == ALLEGRO_KEY_3 || touche == ALLEGRO_KEY_PAD_3)
                choisir(combat, 2);
            break;

        case PHASE_REPONSE:
            if (valider)
            {
                if (!combat->bonneReponse)
                {
                    changerPhase(combat, PHASE_OBSERVATION);        // mauvaise reponse (ou fuite)
                }
                else
                {
                    combat->bonnesReponses++;

                    if (combat->bonnesReponses >= NB_QUESTIONS)
                        changerPhase(combat, PHASE_VICTOIRE);       // les 5 questions sont reussies
                    else
                        changerPhase(combat, PHASE_BONNE);
                }
            }
            break;

        case PHASE_BONNE:
            if (valider)
            {
                combat->question++;                                 // question suivante
                changerPhase(combat, PHASE_QUESTION);
            }
            break;

        case PHASE_VICTOIRE:
            if (valider)
            {
                combat->gagne   = true;
                combat->termine = true;
            }
            break;

        case PHASE_OBSERVATION:
            if (valider)
            {
                combat->gagne   = false;
                combat->termine = true;
            }
            break;
    }
}


// Rapproche doucement "valeur" de "cible"
static float glisser(float valeur, float cible)
{
    float ecart = cible - valeur;

    if (fabsf(ecart) < 1.0f)
        return cible;

    return valeur + ecart * VITESSE_DECALAGE;
}


void mettreAJourCombat(Combat *combat)
{
    Locuteur parle = locuteur(combat->phase);

    // Quand l'un parle, l'autre sort de l'ecran. Quand personne ne parle, ils sont tous les deux a l'ecran.
    combat->decalJoueur = glisser(combat->decalJoueur, parle == HAMZEH ? DECAL_SORTIE_JOUEUR : 0);
    combat->decalHamzeh = glisser(combat->decalHamzeh, parle == JOUEUR ? DECAL_SORTIE_HAMZEH : 0);

    if (combat->tremblement > 0) combat->tremblement--;
    if (combat->flash > 0)       combat->flash--;
    if (combat->delai > 0)       combat->delai--;
}


// Boite de texte en bas de l'ecran : nom de celui qui parle (NULL = personne) + texte + aide
static void afficherBoiteTexte(const Combat *combat, ALLEGRO_FONT *font, const char *nom, const char *texte)
{
    float gauche = 100, droite = LARGEUR - 100, haut = HAUTEUR - 280, bas = HAUTEUR - 30;

    boite(gauche, haut, droite, bas);

    float y = haut + 35;

    if (nom)
    {
        texteGauche(font, nom, gauche + 40, y, 3.0f, al_map_rgb(255, 216, 0));
        y += 55;
    }

    paragraphe(font, texte, gauche + 40, y, 52, 2.5f, al_map_rgb(255, 255, 255));

    (void)combat;
    texteGauche(font, "E : suite", droite - 190, bas - 38, 1.8f, al_map_rgb(180, 190, 210));
}


// Le menu du joueur : la question rappelee en haut, puis Reponse 1 / Reponse 2 / Fuir
static void afficherMenuChoix(const Combat *combat, ALLEGRO_FONT *font)
{
    const QuestionCombat *q = &QUESTIONS[combat->question];

    float gauche = 100, droite = LARGEUR - 100, haut = HAUTEUR - 340, bas = HAUTEUR - 30;

    boite(gauche, haut, droite, bas);

    // Rappel de la question
    paragraphe(font, q->question, gauche + 50, haut + 30, 66, 2.0f, al_map_rgb(180, 190, 210));
    al_draw_line(gauche + 40, haut + 130, droite - 40, haut + 130, al_map_rgb(120, 150, 220), 2);

    // Les trois choix
    char textes[3][128];
    snprintf(textes[0], sizeof(textes[0]), "1 - %s", q->reponse1);
    snprintf(textes[1], sizeof(textes[1]), "2 - %s", q->reponse2);
    snprintf(textes[2], sizeof(textes[2]), "3 - Fuir");

    for (int i = 0; i < 3; i++)
    {
        float y = haut + 160 + i * 52;
        bool selection = (i == combat->curseur);

        // Petit triangle devant le choix selectionne
        if (selection)
            al_draw_filled_triangle(gauche + 40, y, gauche + 40, y + 28, gauche + 64, y + 14, al_map_rgb(255, 216, 0));

        texteGauche(font, textes[i], gauche + 85, y + 2, 2.2f,
                    selection ? al_map_rgb(255, 216, 0) : al_map_rgb(255, 255, 255));
    }

    texteGauche(font, "Z / S : choisir   E : valider", droite - 470, bas - 38, 1.8f, al_map_rgb(180, 190, 210));
}


void afficherCombat(const Combat *combat, ALLEGRO_FONT *font)
{
    // ----- Decor et personnages (l'ecran peut trembler) -----
    ALLEGRO_TRANSFORM secousse;
    al_identity_transform(&secousse);

    if (combat->tremblement > 0)
        al_translate_transform(&secousse, rand() % 17 - 8, rand() % 17 - 8);

    al_use_transform(&secousse);

    al_clear_to_color(al_map_rgb(0, 0, 0));

    al_draw_scaled_bitmap(combat->fond,
                          0, 0, al_get_bitmap_width(combat->fond), al_get_bitmap_height(combat->fond),
                          -10, -10, LARGEUR + 20, HAUTEUR + 20, 0);

    // Hamzeh (ses pieds sont en bas au milieu de l'image)
    dessinerImage(combat->imageHamzeh, HAMZEH_PIEDS_X + combat->decalHamzeh,
                  HAMZEH_PIEDS_Y - HAMZEH_HAUTEUR, HAMZEH_HAUTEUR);

    // Le joueur, de dos, devant
    dessinerImage(combat->imageJoueur, JOUEUR_CENTRE_X + combat->decalJoueur, JOUEUR_HAUT_Y, JOUEUR_HAUTEUR);

    // Le reste (textes, boites) ne tremble pas
    ALLEGRO_TRANSFORM normal;
    al_identity_transform(&normal);
    al_use_transform(&normal);

    if (combat->flash > 0)
        al_draw_filled_rectangle(0, 0, LARGEUR, HAUTEUR, al_map_rgba(255, 0, 0, 40 + combat->flash * 6));

    // ----- Avancement : bonnes reponses -----
    char progression[64];
    snprintf(progression, sizeof(progression), "Bonnes reponses : %d / %d", combat->bonnesReponses, NB_QUESTIONS);

    al_draw_filled_rounded_rectangle(20, 20, 470, 80, 12, 12, al_map_rgba(15, 20, 35, 220));
    texteCentre(font, progression, 245, 50, 2.2f, al_map_rgb(255, 255, 255));

    // ----- Texte de l'etape en cours -----
    const QuestionCombat *q = (combat->question < NB_QUESTIONS) ? &QUESTIONS[combat->question] : &QUESTIONS[NB_QUESTIONS - 1];

    switch (combat->phase)
    {
        case PHASE_INTRO:
            afficherBoiteTexte(combat, font, NULL, TEXTE_INTRO);
            break;

        case PHASE_QUESTION:
            afficherBoiteTexte(combat, font, NOM_HAMZEH, q->question);
            break;

        case PHASE_CHOIX:
            afficherMenuChoix(combat, font);
            break;

        case PHASE_REPONSE:
        {
            const char *reponse = TEXTE_FUIR;

            if (combat->choix == 0) reponse = q->reponse1;
            if (combat->choix == 1) reponse = q->reponse2;

            afficherBoiteTexte(combat, font, NOM_JOUEUR, reponse);
            break;
        }

        case PHASE_BONNE:
            afficherBoiteTexte(combat, font, NOM_HAMZEH, TEXTE_BONNE);
            break;

        case PHASE_VICTOIRE:
            afficherBoiteTexte(combat, font, NOM_HAMZEH, TEXTE_VICTOIRE);
            break;

        case PHASE_OBSERVATION:
            boite(100, HAUTEUR - 280, LARGEUR - 100, HAUTEUR - 30);
            texteGauche(font, NOM_HAMZEH, 140, HAUTEUR - 245, 3.0f, al_map_rgb(255, 216, 0));
            texteCentre(font, TEXTE_OBSERVATION, LARGEUR / 2, HAUTEUR - 130, 6.0f, al_map_rgb(255, 80, 80));

            if (combat->delai == 0)
                texteGauche(font, "E : suite", LARGEUR - 290, HAUTEUR - 68, 1.8f, al_map_rgb(180, 190, 210));
            break;
    }
}


bool combatTermine(const Combat *combat)
{
    return combat->termine;
}


bool combatGagne(const Combat *combat)
{
    return combat->gagne;
}


void libererCombat(Combat *combat)
{
    al_destroy_bitmap(combat->fond);
    al_destroy_bitmap(combat->imageJoueur);
    al_destroy_bitmap(combat->imageHamzeh);
}