#include "Variable.h"

// Une rangée de portillons, en pixels de l'image d'origine de la carte
// (largeurPortillon = 0 : cette carte n'a pas de portillons)
typedef struct
{
    float xGauche;
    float xDroite;
    float yBase;                // y du bas de l'image des portillons
    float largeurPortillon;     // largeur souhaitée d'un portillon (le nombre de portillons s'en déduit)
} RangeePortillons;

// Les barrières verticales posées de chaque côté de la rangée de portillons, en pixels de l'image d'origine.
// Elles sont collées aux portillons des extrémités : seuls yHaut et yBas sont à donner.
// (yBas = 0 : cette carte n'a pas de barrières)
typedef struct
{
    float yHaut;                // y du haut des barrières (vers les portillons)
    float yBas;                 // y du bas des barrières (vers le mur du bas, avec la porte)
} RangeeBarrieres;


typedef struct
{
    const char *nom;
    const char *fichierImage;
    float piedsX;               // centre de ses pieds
    float piedsY;
    float hauteur;              // hauteur du personnage (la largeur s'en déduit)
} DefinitionPnj;

// Description de chaque carte du jeu
typedef struct
{
    const char *fichierFond;
    const char *fichierCollision;
    float echelle;
    Passage bleu;
    Passage jaune;
    RangeePortillons portillons;
    RangeeBarrieres barrieres;
    Etage etages[MAX_ETAGES];
    DefinitionPnj pnjs[MAX_PNJ];
    DefinitionPnj decors[MAX_PNJ];
    DefinitionPnj kit;
} DefinitionCarte;


static const DefinitionCarte DEFINITIONS[NB_CARTES] =
{
    [CARTE_CITADELLE] =
    {
        .fichierFond      = "../imageJeu/citadelle.png",
        .fichierCollision = "../imageJeu/citadelleCollision.png",
        .echelle          = ECHELLE_MAP,

        // Bleu : la porte du batiment -> on arrive dans l'entree, juste devant la porte du bas
        .bleu  = { "Appuyez sur E pour entrer dans le batiment", CARTE_ENTREE, 533, 520 },
        .jaune = { NULL, PAS_DE_CARTE, 0, 0 }
    },

    [CARTE_ENTREE] =
    {
        .fichierFond      = "../imageJeu/entree.png",
        .fichierCollision = "../imageJeu/entreeCollision.png",
        .echelle          = ECHELLE_MAP,

        // Bleu : la porte du bas -> on ressort devant la porte de la citadelle
        .bleu  = { "Appuyez sur E pour sortir du batiment", CARTE_CITADELLE, 675, 1030 },

        // C'est l'ascenseur : E ouvre le choix de l'étage (voir .etages plus bas)
       .jaune = { "Voulez-vous monter ? Appuyez sur E", PAS_DE_CARTE, 0, 0, true },

// Portillons : une rangée sur toute la largeur du hall (de mur à mur), un peu après la porte du bas.
// Pour les agrandir / rétrécir : changer la largeur souhaitée. Pour les monter / descendre : changer yBase.
        .portillons = { .xGauche = 28, .xDroite = 1000, .yBase = 450, .largeurPortillon = 75 },

                // Barrières : une de chaque côté des portillons, du haut des portillons jusqu'au mur du bas.
                // Le joueur qui entre par la porte du bas est ainsi obligé de passer par les portillons.
                .barrieres = { .yHaut = 425, .yBas = 628 },
        .barrieres = { .yHaut = 425, .yBas = 628 },

// Étages de l'ascenseur : pour l'instant seulement le premier, on y arrive sur la zone bleue du couloir
        .etages = { { "Premier etage",  CARTE_COULOIR1, 120, 386 },
           { "Deuxieme etage", CARTE_COULOIR2, 373, 545 },
           { "Troisieme etage", CARTE_COULOIR3, 313, 530 } },

                // Bastien : derrière le comptoir, en haut à gauche de l'entrée
                .pnjs = { { "Bastien", "../imageJeu/bastien.png", 235, 154, 46 } }
    },

    [CARTE_COULOIR1] =
{
        .fichierFond      = "../imageJeu/couloir1.png",
        .fichierCollision = "../imageJeu/couloir1Collusion.png",
        .echelle          = ECHELLE_MAP,

        // Bleu : l'ascenseur -> E ouvre le choix de l'étage (voir .etages plus bas)
        .bleu  = { "Voulez-vous descendre ? Appuyez sur E", PAS_DE_CARTE, 0, 0, true },

        // Jaune : la salle 101 (salle d'informatique) -> on arrive sur la zone bleue, devant la porte d'entrée
        .jaune = { "Appuyez sur E pour entrer dans la salle 101", CARTE_INFORMATIQUE, 98, 78 },

        // Étages de l'ascenseur : on peut redescendre dans l'entree (on arrive sur sa zone jaune)
        .etages = { { "Rez-de-chaussee", CARTE_ENTREE,   535, 144 },
             { "Deuxieme etage",  CARTE_COULOIR2, 373, 545 },
             { "Troisieme etage", CARTE_COULOIR3, 313, 530 } }
},

[CARTE_INFORMATIQUE] =
{
        .fichierFond      = "../imageJeu/informatique.png",
        .fichierCollision = "../imageJeu/informatiqueCollision.png",
        .echelle          = ECHELLE_INFORMATIQUE,

        // Bleu : la porte d'entrée (en haut à gauche) -> on ressort dans le couloir, sur la zone jaune de la salle 101
        .bleu  = { "Appuyez sur E pour sortir de la salle", CARTE_COULOIR1, 2048, 379 },

        // Jaune : la porte du bas -> la prochaine salle à coder
        // Quand elle existera : remplacer PAS_DE_CARTE par son IdCarte et donner le point d'arrivee
        .jaune = { NULL, PAS_DE_CARTE, 0, 0 },
       .kit = { "Kit", "../imageJeu/Kit.png", 770, 948, 14 }
},

    [CARTE_COULOIR2] =
{
        .fichierFond      = "../imageJeu/couloir2.png",
        .fichierCollision = "../imageJeu/couloir2Collision.png",
        .echelle          = ECHELLE_MAP,

        // Bleu : l'ascenseur -> E ouvre le choix de l'étage (voir .etages plus bas)
        .bleu  = { "Voulez-vous descendre ? Appuyez sur E", PAS_DE_CARTE, 0, 0, true },

        // Jaune : la porte de la salle 201 -> on arrive sur la zone bleue de la salle, devant sa porte
        .jaune = { "Appuyez sur E pour entrer dans la salle 201", CARTE_SALLE201, 955, 244 },

        // Étages de l'ascenseur : le rez-de-chaussée et le premier étage (on arrive sur leurs zones d'ascenseur)
        .etages = { { "Rez-de-chaussee", CARTE_ENTREE,   535, 144 },
            { "Premier etage",   CARTE_COULOIR1, 120, 386 },
            { "Troisieme etage", CARTE_COULOIR3, 313, 530 } },
 // Monsieur Fonton : dans le couloir, avant la porte de la salle 201
 .pnjs = { { "Fonton", "../imageJeu/fonton.png", 1060, 500, 80 } }
},

    [CARTE_COULOIR3] =
{
        .fichierFond      = "../imageJeu/couloir3.png",
        .fichierCollision = "../imageJeu/couloir3collision.png",
        .echelle          = ECHELLE_MAP,

        // Bleu : l'ascenseur -> E ouvre le choix de l'étage (voir .etages plus bas)
        .bleu  = { "Voulez-vous descendre ? Appuyez sur E", PAS_DE_CARTE, 0, 0, true },

        // Jaune : la porte de la salle 301 -> le combat final se lance dans jeu.c (fonction interagir)
        .jaune = { "Appuyez sur E pour entrer dans la salle 301", PAS_DE_CARTE, 0, 0 },

        // Étages de l'ascenseur : tous les autres étages (on arrive sur leurs zones d'ascenseur)
        .etages = { { "Rez-de-chaussee", CARTE_ENTREE,   535, 144 },
                    { "Premier etage",   CARTE_COULOIR1, 120, 386 },
                    { "Deuxieme etage",  CARTE_COULOIR2, 373, 545 } }
},

[CARTE_SALLE201] =
{
        .fichierFond      = "../imageJeu/salle201.png",
        .fichierCollision = "../imageJeu/salle201Collision.png",
        .echelle          = ECHELLE_SALLE201,

        // Bleu : la porte (à droite) -> on ressort dans le couloir 2, sur la zone jaune devant la salle 201
        .bleu  = { "Appuyez sur E pour sortir de la salle", CARTE_COULOIR2, 1180, 540 },

        .jaune = { NULL, PAS_DE_CARTE, 0, 0 },

        // Le DrawBot : posé sur les tables, au milieu de la zone jaune
        .decors = { { "DrawBot", "../imageJeu/drawbot.png", 468, 288, 40 } }
}
};


void chargerCarte(Carte *carte, IdCarte id)
{
    const DefinitionCarte *def = &DEFINITIONS[id];

    *carte = (Carte){ .echelle = def->echelle, .bleu = def->bleu, .jaune = def->jaune };

    carte->fond = al_load_bitmap(def->fichierFond);
    assert(carte->fond);

    carte->largeurMap = al_get_bitmap_width(carte->fond)  * carte->echelle;
    carte->hauteurMap = al_get_bitmap_height(carte->fond) * carte->echelle;

    // La carte doit etre plus grande que l'ecran, sinon il n'y a rien a faire defiler
    assert(carte->largeurMap >= LARGEUR && carte->hauteurMap >= HAUTEUR);

    chargerCollision(&carte->collision, def->fichierCollision, carte->largeurMap, carte->hauteurMap);

    if (def->portillons.largeurPortillon > 0)
    {
        chargerPortillons(&carte->portillons,
                          def->portillons.xGauche, def->portillons.xDroite,
                          def->portillons.yBase, def->portillons.largeurPortillon,
                          carte->echelle);
    }
    // Les barrières dépendent de la position des portillons : on les pose après eux
    if (def->barrieres.yBas > 0)
        chargerBarrieres(&carte->barrieres, &carte->portillons, def->barrieres.yHaut, def->barrieres.yBas, carte->echelle);

    // Étages proposés par l'ascenseur de cette carte (la liste de la définition s'arrête au premier sans nom)
    for (int i = 0; i < MAX_ETAGES && def->etages[i].nom; i++)
        carte->etages[carte->nbEtages++] = def->etages[i];
    for (int i = 0; i < MAX_PNJ && def->pnjs[i].nom; i++)
    {
        const DefinitionPnj *p = &def->pnjs[i];

        chargerPnj(&carte->pnjs[carte->nbPnj++], p->nom, p->fichierImage, p->piedsX, p->piedsY, p->hauteur, carte->echelle);
    }

    // Décors (le DrawBot...)
    for (int i = 0; i < MAX_PNJ && def->decors[i].nom; i++)
    {
        const DefinitionPnj *d = &def->decors[i];

        chargerPnj(&carte->decors[carte->nbDecors++], d->nom, d->fichierImage, d->piedsX, d->piedsY, d->hauteur, carte->echelle);
    }


    // Kit d'électronique
    if (def->kit.nom)
    {
        const DefinitionPnj *k = &def->kit;

        chargerPnj(&carte->kit, k->nom, k->fichierImage, k->piedsX, k->piedsY, k->hauteur, carte->echelle);
        carte->aUnKit = true;
    }
}


bool carteZoneLibre(const Carte *carte, float x, float y, float largeur, float hauteur)
{
    return zoneLibre(&carte->collision, x, y, largeur, hauteur) &&
           portillonsLibres(&carte->portillons, x, y, largeur, hauteur) &&
           barrieresLibres(&carte->barrieres, x, y, largeur, hauteur);
}



void libererCarte(Carte *carte)
{
    for (int i = 0; i < carte->nbPnj; i++)
        libererPnj(&carte->pnjs[i]);
    for (int i = 0; i < carte->nbDecors; i++)
        libererPnj(&carte->decors[i]);
    if (carte->aUnKit)
        libererPnj(&carte->kit);
    libererPortillons(&carte->portillons);
    libererCollision(&carte->collision);
    al_destroy_bitmap(carte->fond);
    libererBarrieres(&carte->barrieres);
    libererPortillons(&carte->portillons);
}