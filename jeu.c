#include "Variable.h"

// Combien de temps (en frames) le message "zone pas encore disponible" reste affiché
#define DUREE_MESSAGE 120

// ---------- Crédits ECTS ----------
#define ECTS_PAR_QUETE   20     // points gagnés à chaque quête réussie
#define ECTS_POUR_GAGNER 60     // 3 quêtes x 20 (mets 20 si tu veux gagner avec 20)


// Garde une valeur entre min et max
static float limiter(float valeur, float min, float max)
{
    if (valeur < min) return min;
    if (valeur > max) return max;
    return valeur;
}


// Centre la caméra sur le joueur sans jamais sortir de la carte.
// Quand la caméra touche un bord, elle s'arrête : c'est alors le joueur qui se déplace à l'écran.
static void mettreAJourCamera(Jeu *jeu)
{
    jeu->camX = limiter(jeu->joueur.x + TAILLE_JOUEUR / 2 - LARGEUR / 2, 0, jeu->carte->largeurMap - LARGEUR);
    jeu->camY = limiter(jeu->joueur.y + TAILLE_JOUEUR / 2 - HAUTEUR / 2, 0, jeu->carte->hauteurMap - HAUTEUR);
}


// Va dans la carte "id" et place le joueur au point (departX, departY),
// exprimé en pixels de l'image d'origine de cette carte (c'est le centre de ses pieds qui est placé là)
static void changerCarte(Jeu *jeu, int id, float departX, float departY)
{
    jeu->carte = &jeu->cartes[id];

    if (id == CARTE_ENTREE)
        jeu->chronoDemarre = true;      // le joueur est entré dans le bâtiment : le chrono part

    jeu->joueur.x = departX * jeu->carte->echelle - HITBOX_DECALAGE_X - HITBOX_LARGEUR / 2;
    jeu->joueur.y = departY * jeu->carte->echelle - HITBOX_DECALAGE_Y - HITBOX_HAUTEUR / 2;

    jeu->delaiMessage = 0;

    // Les portillons sont refermés à chaque arrivée dans la carte
    fermerPortillons(&jeu->carte->portillons);

    mettreAJourCamera(jeu);
}


// La zone de couleur sur laquelle se trouvent les pieds du joueur (ZONE_LIBRE si aucune)
static ZoneCollision zoneDuJoueur(const Jeu *jeu)
{
    float x = jeu->joueur.x + HITBOX_DECALAGE_X + HITBOX_LARGEUR / 2;
    float y = jeu->joueur.y + HITBOX_DECALAGE_Y + HITBOX_HAUTEUR / 2;

    return typeZone(&jeu->carte->collision, x, y);
}

// Le portillon fermé devant lequel se trouvent les pieds du joueur, ou NULL s'il n'y en a pas
static Portillon *portillonDuJoueur(Jeu *jeu)
{
    return portillonProche(&jeu->carte->portillons,
                           jeu->joueur.x + HITBOX_DECALAGE_X, jeu->joueur.y + HITBOX_DECALAGE_Y,
                           HITBOX_LARGEUR, HITBOX_HAUTEUR);
}


// Le passage (porte...) que le joueur peut utiliser là où il se trouve, ou NULL s'il n'y en a pas
static const Passage *passageDuJoueur(const Jeu *jeu)
{
    ZoneCollision zone = zoneDuJoueur(jeu);
    const Passage *passage = NULL;

    if (zone == ZONE_BLEUE) passage = &jeu->carte->bleu;
    if (zone == ZONE_JAUNE) passage = &jeu->carte->jaune;

    // Une zone sans message n'a aucun effet
    if (passage && !passage->message)
        return NULL;

    return passage;
}


// ---------- Dialogues des PNJ ----------
// Pas d'accents (la police du jeu n'en a pas) et pas plus d'environ 50 caractères par phrase.

// Nombre de phrases d'un tableau
#define NB_LIGNES(tableau) ((int)(sizeof(tableau) / sizeof((tableau)[0])))

static const char *DIALOGUE_BASTIEN_DEBUT[] =
{
    "Salut ! Moi c'est Bastien, je tiens l'accueil.",
    "J'ai un souci : j'ai perdu mon kit d'electronique...",
    "Je pense l'avoir laisse en salle informatique.",
    "C'est au premier etage : prends l'ascenseur !",
    "Rapporte-moi mon kit et je t'aiderai pour la suite."
};

static const char *DIALOGUE_BASTIEN_RAPPEL[] =
{
    "Alors, tu as retrouve mon kit d'electronique ?",
    "Il est en salle informatique, au premier etage."
};

// Le joueur rapporte le kit a Bastien
static const char *DIALOGUE_BASTIEN_MERCI[] =
{
    "Genial, tu as retrouve mon kit ! Merci beaucoup !",
    "Maintenant, Monsieur Fonton a besoin d'aide.",
    "Il est au deuxieme etage, en salle 201.",
    "Prends l'ascenseur et va voir ce qu'il lui faut !"
};

// Bastien quand le joueur doit aller aider Monsieur Fonton
static const char *DIALOGUE_BASTIEN_FONTON[] =
{
    "Monsieur Fonton t'attend au deuxieme etage.",
    "C'est la salle 201 : prends l'ascenseur !"
};

// Bastien quand le joueur est parti voir Monsieur Fonton
static const char *DIALOGUE_BASTIEN_COURAGE[] =
{
    "Alors, ca avance avec Monsieur Fonton ?",
    "Bon courage pour le DrawBot !"
};

// Monsieur Fonton : le joueur lui parle trop tot (avant que Bastien l'envoie)
static const char *DIALOGUE_FONTON_AVANT[] =
{
    "Bonjour ! Je suis Monsieur Fonton.",
    "Je suis occupe pour le moment, reviens plus tard."
};

// Monsieur Fonton explique la mission
static const char *DIALOGUE_FONTON_MISSION[] =
{
    "Ah, te voila ! Bastien t'a envoye, parfait.",
    "Il faut terminer le projet du DrawBot.",
    "La date limite arrive bientot !",
    "Sinon on aura des points de retard...",
    "Va en salle 201, le DrawBot t'y attend."
};

// Monsieur Fonton quand le joueur revient lui parler
static const char *DIALOGUE_FONTON_RAPPEL[] =
{
    "Alors, ce DrawBot ? La date limite approche !",
    "Il est en salle 201, juste a cote d'ici."
};

// Quand le joueur ramasse le kit
static const char *DIALOGUE_KIT_RAMASSE[] =
{
    "Tu as recupere le kit d'electronique de Bastien !",
    "Rapporte-le lui a l'accueil, au rez-de-chaussee."
};

// Le joueur vient de terminer le mini-jeu du DrawBot
static const char *DIALOGUE_DRAWBOT_FINI[] =
{
    "Le DrawBot a esquive tous les kits : projet termine !",
    "Retourne voir Bastien a l'accueil, au rez-de-chaussee."
};

// Bastien : le joueur revient apres le DrawBot, il donne la derniere quete
static const char *DIALOGUE_BASTIEN_DERNIERE[] =
{
    "Alors, le DrawBot ? Tu as tout termine ?",
    "Bravo, je savais que tu y arriverais !",
    "Il me reste une toute derniere quete pour toi...",
    "Hamzeh t'attend au troisieme etage, en salle 301.",
 "Prends l'ascenseur et montre-lui ce que tu sais !"
};

// Bastien quand le joueur est sur la derniere quete
static const char *DIALOGUE_BASTIEN_FINALE[] =
{
    "Alors, cette derniere quete, ca avance ?",
    "Hamzeh t'attend en salle 301, au troisieme etage.",
   "Prends l'ascenseur, et bonne chance !"
};

// Monsieur Fonton quand le DrawBot est termine
static const char *DIALOGUE_FONTON_MERCI[] =
{
    "Le DrawBot est termine ? Merci beaucoup !",
    "On va eviter les points de retard grace a toi."
};

// Bastien : le joueur a battu Hamzeh et revient avec tous ses ECTS
static const char *DIALOGUE_BASTIEN_VICTOIRE[] =
{
    "Tu as battu Hamzeh ! Incroyable !",
    "Kit rapporte, DrawBot termine, Hamzeh battu...",
    "Tu as tous tes ECTS : tu valides ton annee !",
    "Felicitations, tu as survecu a l'INGE 1 de ECE !"
};

// Ouvre un dialogue : le joueur s'arrête et la première phrase s'affiche
// (nom = celui qui parle, affiché en jaune au-dessus de la phrase)
static void commencerDialogue(Jeu *jeu, const char *nom, const char **lignes, int nbLignes)
{
    jeu->dialogueOuvert = true;
    jeu->dialogueNom    = nom;
    jeu->dialogue       = lignes;
    jeu->nbLignes       = nbLignes;
    jeu->ligneActuelle  = 0;

    jeu->joueur.frame_actuelle = 0;         // le joueur s'arrête (image immobile)
    jeu->joueur.compteur_animation = 0;
}


void avancerDialogue(Jeu *jeu)
{
    jeu->ligneActuelle++;

    if (jeu->ligneActuelle >= jeu->nbLignes)
        jeu->dialogueOuvert = false;
}

// ---------- Mini-jeu du DrawBot ----------

// Le joueur peut-il lancer le mini-jeu ? (salle 201, quete du DrawBot en cours, assez pres du DrawBot)
static bool drawbotAPortee(const Jeu *jeu)
{
    float x = jeu->joueur.x + HITBOX_DECALAGE_X + HITBOX_LARGEUR / 2;
    float y = jeu->joueur.y + HITBOX_DECALAGE_Y + HITBOX_HAUTEUR / 2;

    return jeu->carte == &jeu->cartes[CARTE_SALLE201] &&
           jeu->quete == QUETE_DRAWBOT &&
           jeu->carte->nbDecors > 0 &&
           pnjAssezProche(&jeu->carte->decors[0], x, y);      // decors[0] = le DrawBot
}


// Lance le mini-jeu : on ne controle plus le joueur mais le DrawBot
static void lancerDrawbot(Jeu *jeu)
{
    jeu->etat = ECRAN_DRAWBOT;
    lancerDrawbotJeu(&jeu->drawbot);

    jeu->joueur.frame_actuelle = 0;         // le joueur s'arrete (image immobile)
    jeu->joueur.compteur_animation = 0;
}


// Fin du mini-jeu : retour au jeu normal, et le joueur doit aller voir Bastien
static void terminerDrawbot(Jeu *jeu)
{
    jeu->etat  = ECRAN_JEU;
    jeu->quete = QUETE_DRAWBOT_FINI;
    jeu->ects += ECTS_PAR_QUETE;            // +20 ECTS : DrawBot réussi

    commencerDialogue(jeu, "DrawBot", DIALOGUE_DRAWBOT_FINI, NB_LIGNES(DIALOGUE_DRAWBOT_FINI));
}

// ---------- Combat final (Hamzeh, salle 301) ----------

// A partir de quelle etape de l'histoire peut-on entrer dans la salle 301 ?
// (pour tester le combat tout de suite : remplace QUETE_DERNIERE par QUETE_DEBUT)
#define QUETE_POUR_COMBAT QUETE_DERNIERE

// Ou le joueur apparait dans le couloir 3 apres le combat : devant la porte 301
// (en pixels de l'image d'origine du couloir 3, centre des pieds : c'est la zone jaune)
#define DEPART_PORTE_301_X 1212
#define DEPART_PORTE_301_Y 528

// Hamzeh apres sa defaite (a modifier)
static const char *DIALOGUE_HAMZEH_APRES[] =
{
    "Bien joue, tu m'as battu !",
    "TODO : ecris ici la fin du jeu."
};


// Lance le combat : on quitte la carte, c'est maintenant un combat au tour par tour
static void demarrerCombat(Jeu *jeu)
{
    jeu->etat = ECRAN_COMBAT;
    lancerCombat(&jeu->combat);

    if (jeu->musique != NULL)
        al_set_audio_stream_playing(jeu->musique, false);   // la musique s'arrête au combat final

    jeu->joueur.frame_actuelle = 0;         // le joueur s'arrete (image immobile)
    jeu->joueur.compteur_animation = 0;
}


// Fin du combat : dans tous les cas on revient dans le couloir 3, devant la porte 301
static void finirCombat(Jeu *jeu)
{
    bool gagne = combatGagne(&jeu->combat);

    jeu->etat = ECRAN_JEU;
    changerCarte(jeu, CARTE_COULOIR3, DEPART_PORTE_301_X, DEPART_PORTE_301_Y);

    if (gagne)
    {
        jeu->quete = QUETE_TERMINE;
        jeu->ects += ECTS_PAR_QUETE;        // +20 ECTS : Hamzeh battu
        commencerDialogue(jeu, "Hamzeh", DIALOGUE_HAMZEH_APRES, NB_LIGNES(DIALOGUE_HAMZEH_APRES));
    }
    // Perdu : on a juste a re-appuyer sur E devant la porte pour recommencer
}

// Le PNJ assez proche des pieds du joueur pour lui parler, ou NULL s'il n'y en a pas
static Pnj *pnjDuJoueur(Jeu *jeu)
{
    float x = jeu->joueur.x + HITBOX_DECALAGE_X + HITBOX_LARGEUR / 2;
    float y = jeu->joueur.y + HITBOX_DECALAGE_Y + HITBOX_HAUTEUR / 2;

    for (int i = 0; i < jeu->carte->nbPnj; i++)
    {
        if (pnjAssezProche(&jeu->carte->pnjs[i], x, y))
            return &jeu->carte->pnjs[i];
    }

    return NULL;
}


// Le joueur peut-il ramasser le kit ? (il est sur la carte, pas encore ramassé, et le joueur est assez près)
static bool kitAPortee(const Jeu *jeu)
{
    float x = jeu->joueur.x + HITBOX_DECALAGE_X + HITBOX_LARGEUR / 2;
    float y = jeu->joueur.y + HITBOX_DECALAGE_Y + HITBOX_HAUTEUR / 2;

    return jeu->carte->aUnKit &&
           jeu->quete == QUETE_KIT_DEMANDE &&
           pnjAssezProche(&jeu->carte->kit, x, y);
}


// Le joueur ramasse le kit : le kit disparaît de la carte et il doit le rapporter à Bastien
static void ramasserKit(Jeu *jeu)
{
    jeu->quete = QUETE_KIT_RAMASSE;
    commencerDialogue(jeu, "Kit d'electronique", DIALOGUE_KIT_RAMASSE, NB_LIGNES(DIALOGUE_KIT_RAMASSE));
}


// Bastien : ce qu'il dit dépend de l'avancée de l'histoire
static void parlerABastien(Jeu *jeu, const Pnj *pnj)
{
    if (jeu->quete == QUETE_DEBUT)
    {
        commencerDialogue(jeu, pnj->nom, DIALOGUE_BASTIEN_DEBUT, NB_LIGNES(DIALOGUE_BASTIEN_DEBUT));
        jeu->quete = QUETE_KIT_DEMANDE;
    }
    else if (jeu->quete == QUETE_KIT_DEMANDE)
    {
        commencerDialogue(jeu, pnj->nom, DIALOGUE_BASTIEN_RAPPEL, NB_LIGNES(DIALOGUE_BASTIEN_RAPPEL));
    }
    else if (jeu->quete == QUETE_KIT_RAMASSE)
    {
        commencerDialogue(jeu, pnj->nom, DIALOGUE_BASTIEN_MERCI, NB_LIGNES(DIALOGUE_BASTIEN_MERCI));
        jeu->quete = QUETE_AIDER_FONTON;    // quête suivante : aider Monsieur Fonton
        jeu->ects += ECTS_PAR_QUETE;        // +20 ECTS : kit rapporté
    }
    else if (jeu->quete == QUETE_AIDER_FONTON)
    {
        commencerDialogue(jeu, pnj->nom, DIALOGUE_BASTIEN_FONTON, NB_LIGNES(DIALOGUE_BASTIEN_FONTON));
    }

    else if (jeu->quete == QUETE_DRAWBOT_FINI)
    {
        commencerDialogue(jeu, pnj->nom, DIALOGUE_BASTIEN_DERNIERE, NB_LIGNES(DIALOGUE_BASTIEN_DERNIERE));
        jeu->quete = QUETE_DERNIERE;        // derniere quete donnee
    }
    else if (jeu->quete == QUETE_DERNIERE)
    {
        commencerDialogue(jeu, pnj->nom, DIALOGUE_BASTIEN_FINALE, NB_LIGNES(DIALOGUE_BASTIEN_FINALE));
    }

    else if (jeu->quete == QUETE_TERMINE && jeu->ects >= ECTS_POUR_GAGNER)
    {
        commencerDialogue(jeu, pnj->nom, DIALOGUE_BASTIEN_VICTOIRE, NB_LIGNES(DIALOGUE_BASTIEN_VICTOIRE));
        jeu->victoire = true;               // la partie est gagnée !
        enregistrerScore(jeu->nomJoueur, jeu->chronoFrames / FPS);   // on sauvegarde le temps dans donnee.txt
    }
    else
    {
        commencerDialogue(jeu, pnj->nom, DIALOGUE_BASTIEN_COURAGE, NB_LIGNES(DIALOGUE_BASTIEN_COURAGE));
    }
}


// Monsieur Fonton : il donne la mission du DrawBot une fois que Bastien a envoyé le joueur
static void parlerAFonton(Jeu *jeu, const Pnj *pnj)
{
    if (jeu->quete < QUETE_AIDER_FONTON)
    {
        commencerDialogue(jeu, pnj->nom, DIALOGUE_FONTON_AVANT, NB_LIGNES(DIALOGUE_FONTON_AVANT));
    }
    else if (jeu->quete == QUETE_AIDER_FONTON)
    {
        commencerDialogue(jeu, pnj->nom, DIALOGUE_FONTON_MISSION, NB_LIGNES(DIALOGUE_FONTON_MISSION));
        jeu->quete = QUETE_DRAWBOT;         // quête suivante : le DrawBot (salle 201)
    }

    else if (jeu->quete >= QUETE_DRAWBOT_FINI)
    {
        commencerDialogue(jeu, pnj->nom, DIALOGUE_FONTON_MERCI, NB_LIGNES(DIALOGUE_FONTON_MERCI));
    }
    else
    {
        commencerDialogue(jeu, pnj->nom, DIALOGUE_FONTON_RAPPEL, NB_LIGNES(DIALOGUE_FONTON_RAPPEL));
    }
}


// Le joueur parle à un PNJ : on choisit le bon personnage d'après son nom
static void parlerAuPnj(Jeu *jeu, const Pnj *pnj)
{
    if (strcmp(pnj->nom, "Bastien") == 0)
        parlerABastien(jeu, pnj);
    else if (strcmp(pnj->nom, "Fonton") == 0)
        parlerAFonton(jeu, pnj);
}
void interagir(Jeu *jeu)
{
    // Devant un portillon fermé : on l'ouvre pendant quelques secondes
    Portillon *portillon = portillonDuJoueur(jeu);

    if (portillon)
    {
        ouvrirPortillon(portillon);
        return;
    }
    // Près d'un PNJ : on lui parle
    Pnj *pnj = pnjDuJoueur(jeu);

    if (pnj)
    {
        parlerAuPnj(jeu, pnj);
        return;
    }

    // Près du kit : on le ramasse
    if (kitAPortee(jeu))
    {
        ramasserKit(jeu);
        return;
    }
    // Près du DrawBot : on lance le mini-jeu
    if (drawbotAPortee(jeu))
    {
        lancerDrawbot(jeu);
        return;
    }


    // Porte de la salle 301 (couloir 3) : on lance le combat final
    if (jeu->carte == &jeu->cartes[CARTE_COULOIR3] && zoneDuJoueur(jeu) == ZONE_JAUNE)
    {
        if (jeu->quete >= QUETE_POUR_COMBAT && jeu->quete < QUETE_TERMINE)
            demarrerCombat(jeu);
        else
            jeu->delaiMessage = DUREE_MESSAGE;      // pas encore le moment
        return;
    }
    // Sinon : sur une zone bleue / jaune, on utilise la porte

    const Passage *passage = passageDuJoueur(jeu);

    if (!passage)
        return;

    // Ascenseur : on ouvre le choix de l'étage
    if (passage->ascenseur)
    {
        if (jeu->carte->nbEtages > 0)
        {
            jeu->menuEtages = true;
            jeu->joueur.frame_actuelle = 0;         // le joueur s'arrête (image immobile)
            jeu->joueur.compteur_animation = 0;
        }

        return;
    }

    if (passage->destination == PAS_DE_CARTE)
        jeu->delaiMessage = DUREE_MESSAGE;      // la carte n'existe pas encore
    else
        changerCarte(jeu, passage->destination, passage->departX, passage->departY);
}


// Affiche un message dans un cadre sombre, en bas de l'écran
static void afficherMessage(const Jeu *jeu, const char *texte)
{
    const float echelle = 2.5f;     // la police de base est toute petite : on l'agrandit
    const float marge = 20;

    float largeurTexte = al_get_text_width(jeu->font, texte) * echelle;
    float hauteurTexte = al_get_font_line_height(jeu->font) * echelle;
    float x = LARGEUR / 2.0f;
    float y = HAUTEUR - 130;

    al_draw_filled_rounded_rectangle(x - largeurTexte / 2 - marge, y - marge,
                                     x + largeurTexte / 2 + marge, y + hauteurTexte + marge,
                                     15, 15, al_map_rgba(0, 0, 0, 200));

    // On agrandit le dessin du texte avec une transformation, puis on la retire
    ALLEGRO_TRANSFORM agrandir;
    al_identity_transform(&agrandir);
    al_scale_transform(&agrandir, echelle, echelle);
    al_use_transform(&agrandir);

    al_draw_text(jeu->font, al_map_rgb(255, 255, 255), x / echelle, y / echelle, ALLEGRO_ALIGN_CENTER, texte);

    al_identity_transform(&agrandir);
    al_use_transform(&agrandir);
}

// ---------- Menu de l'ascenseur (choix de l'étage) ----------

#define MENU_LARGEUR  560     // largeur du panneau
#define MENU_TITRE_H  80      // hauteur réservée au titre
#define MENU_BOUTON_H 70      // hauteur d'un bouton d'étage
#define MENU_ECART    20      // espace autour des boutons
#define MENU_PIED_H   60      // hauteur réservée à la ligne "Echap : annuler"


// Haut du panneau (il est centré à l'écran, sa hauteur dépend du nombre d'étages)
static float menuHaut(const Jeu *jeu)
{
    float hauteur = MENU_TITRE_H + jeu->carte->nbEtages * (MENU_BOUTON_H + MENU_ECART) + MENU_PIED_H;

    return (HAUTEUR - hauteur) / 2;
}


// Rectangle (à l'écran) du bouton de l'étage numéro i
static void rectBouton(const Jeu *jeu, int i, float *x1, float *y1, float *x2, float *y2)
{
    *x1 = (LARGEUR - MENU_LARGEUR) / 2.0f + MENU_ECART;
    *x2 = (LARGEUR + MENU_LARGEUR) / 2.0f - MENU_ECART;
    *y1 = menuHaut(jeu) + MENU_TITRE_H + i * (MENU_BOUTON_H + MENU_ECART);
    *y2 = *y1 + MENU_BOUTON_H;
}


int etageSousSouris(const Jeu *jeu, float x, float y)
{
    for (int i = 0; i < jeu->carte->nbEtages; i++)
    {
        float x1, y1, x2, y2;
        rectBouton(jeu, i, &x1, &y1, &x2, &y2);

        if (x >= x1 && x <= x2 && y >= y1 && y <= y2)
            return i;
    }

    return -1;
}


void choisirEtage(Jeu *jeu, int index)
{
    if (index < 0 || index >= jeu->carte->nbEtages)
        return;

    // changerCarte change jeu->carte : on copie l'étage avant
    Etage etage = jeu->carte->etages[index];

    jeu->menuEtages = false;
    changerCarte(jeu, etage.destination, etage.departX, etage.departY);
}


// Écrit un texte agrandi, centré autour du point (cx, cy)
static void texteCentre(const Jeu *jeu, const char *texte, float cx, float cy, float echelle, ALLEGRO_COLOR couleur)
{
    float hauteurTexte = al_get_font_line_height(jeu->font) * echelle;

    ALLEGRO_TRANSFORM agrandir;
    al_identity_transform(&agrandir);
    al_scale_transform(&agrandir, echelle, echelle);
    al_use_transform(&agrandir);

    al_draw_text(jeu->font, couleur, cx / echelle, (cy - hauteurTexte / 2) / echelle, ALLEGRO_ALIGN_CENTER, texte);

    al_identity_transform(&agrandir);
    al_use_transform(&agrandir);
}


static void afficherMenuEtages(const Jeu *jeu)
{
    float haut   = menuHaut(jeu);
    float bas    = haut + MENU_TITRE_H + jeu->carte->nbEtages * (MENU_BOUTON_H + MENU_ECART) + MENU_PIED_H;
    float gauche = (LARGEUR - MENU_LARGEUR) / 2.0f;
    float droite = (LARGEUR + MENU_LARGEUR) / 2.0f;

    // Écran assombri, puis le panneau
    al_draw_filled_rectangle(0, 0, LARGEUR, HAUTEUR, al_map_rgba(0, 0, 0, 120));
    al_draw_filled_rounded_rectangle(gauche, haut, droite, bas, 18, 18, al_map_rgba(15, 20, 35, 235));
    al_draw_rounded_rectangle(gauche, haut, droite, bas, 18, 18, al_map_rgb(120, 150, 220), 3);

    texteCentre(jeu, "Choisissez l'etage", LARGEUR / 2.0f, haut + MENU_TITRE_H / 2.0f, 3.0f, al_map_rgb(255, 255, 255));

    // Le bouton sous la souris est éclairci
    ALLEGRO_MOUSE_STATE souris;
    al_get_mouse_state(&souris);
    int survole = etageSousSouris(jeu, souris.x, souris.y);

    for (int i = 0; i < jeu->carte->nbEtages; i++)
    {
        float x1, y1, x2, y2;
        rectBouton(jeu, i, &x1, &y1, &x2, &y2);

        al_draw_filled_rounded_rectangle(x1, y1, x2, y2, 12, 12,
                                         i == survole ? al_map_rgb(70, 110, 200) : al_map_rgb(45, 65, 120));
        al_draw_rounded_rectangle(x1, y1, x2, y2, 12, 12, al_map_rgb(150, 180, 240), 2);

        // Ex : "1 - Premier etage"
        char texte[64];
        snprintf(texte, sizeof(texte), "%d - %s", i + 1, jeu->carte->etages[i].nom);

        texteCentre(jeu, texte, (x1 + x2) / 2, (y1 + y2) / 2, 2.5f, al_map_rgb(255, 255, 255));
    }

    texteCentre(jeu, "Echap : annuler", LARGEUR / 2.0f, bas - MENU_PIED_H / 2.0f, 1.8f, al_map_rgb(180, 190, 210));
}

// Boîte de dialogue en bas de l'écran : le nom de celui qui parle, puis la phrase actuelle
static void afficherDialogue(const Jeu *jeu)
{
    float gauche = 150;
    float droite = LARGEUR - 150;
    float haut   = HAUTEUR - 260;
    float bas    = HAUTEUR - 40;
    float milieu = (gauche + droite) / 2;

    al_draw_filled_rounded_rectangle(gauche, haut, droite, bas, 18, 18, al_map_rgba(15, 20, 35, 235));
    al_draw_rounded_rectangle(gauche, haut, droite, bas, 18, 18, al_map_rgb(120, 150, 220), 3);

    texteCentre(jeu, jeu->dialogueNom, milieu, haut + 40, 3.0f, al_map_rgb(255, 216, 0));
    texteCentre(jeu, jeu->dialogue[jeu->ligneActuelle], milieu, (haut + bas) / 2 + 10, 2.5f, al_map_rgb(255, 255, 255));

    // Dernière phrase : "Fermer", sinon "Suite"
    const char *aide = (jeu->ligneActuelle == jeu->nbLignes - 1) ? "E : fermer" : "E : suite";
    texteCentre(jeu, aide, milieu, bas - 30, 1.8f, al_map_rgb(180, 190, 210));
}


void initialiserJeu(Jeu *jeu)
{
    // Tout à 0 / false, et on démarre sur l'écran d'accueil
    *jeu = (Jeu){ .etat = ECRAN_ACCUEIL };

    // Initialisation d'Allegro
    if (!al_init() || !al_install_keyboard() || !al_install_mouse() || !al_init_image_addon())
    {
        fprintf(stderr, "Erreur : impossible d'initialiser Allegro\n");
        exit(EXIT_FAILURE);
    }

    al_init_primitives_addon();
    al_init_font_addon();

    // Son : installation, puis chargement de la musique (elle ne démarre pas encore)
    al_install_audio();
    al_init_acodec_addon();
    al_reserve_samples(1);

    jeu->musique = al_load_audio_stream("../imageJeu/inge1survivor-themeprincipal.ogg", 4, 2048);

    if (jeu->musique == NULL)
        fprintf(stderr, "Attention : musique introuvable ou format non supporte\n");
    else
    {
        al_attach_audio_stream_to_mixer(jeu->musique, al_get_default_mixer());
        al_set_audio_stream_playmode(jeu->musique, ALLEGRO_PLAYMODE_LOOP);   // elle tourne en boucle
        al_set_audio_stream_gain(jeu->musique, 0.5f);                        // volume (0.0 à 1.0)
        al_set_audio_stream_playing(jeu->musique, false);                    // en pause jusqu'à la nouvelle partie
    }

    // Création des objets Allegro
    jeu->fenetre = al_create_display(LARGEUR, HAUTEUR);
    jeu->queue   = al_create_event_queue();
    jeu->timer   = al_create_timer(1.0 / FPS);
    jeu->font    = al_create_builtin_font();

    assert(jeu->fenetre && jeu->queue && jeu->timer && jeu->font);

    // Enregistrer les événements
    al_register_event_source(jeu->queue, al_get_display_event_source(jeu->fenetre));
    al_register_event_source(jeu->queue, al_get_keyboard_event_source());
    al_register_event_source(jeu->queue, al_get_mouse_event_source());
    al_register_event_source(jeu->queue, al_get_timer_event_source(jeu->timer));

    // Cartes : image de fond + carte de collision de chacune
    for (int id = 0; id < NB_CARTES; id++)
        chargerCarte(&jeu->cartes[id], id);

    // Joueur : il commence devant la porte de la citadelle
    initialiserJoueur(&jeu->joueur);
    chargerImagesJoueur(&jeu->joueur);

    changerCarte(jeu, CARTE_CITADELLE, 675, 1030);

    // Mini-jeu du DrawBot : images
    initialiserDrawbotJeu(&jeu->drawbot);

    // Combat final : images
    initialiserCombat(&jeu->combat);

    al_start_timer(jeu->timer);
}


void mettreAJourJeu(Jeu *jeu)
{
    // Menu pause ouvert : rien n'avance (ni le joueur, ni le chrono)
    if (jeu->pause)
        return;

    // Chrono : il avance tant que le joueur n'a pas ses 60 ECTS
    // (il continue pendant le DrawBot et le combat)
    if (jeu->chronoDemarre && jeu->ects < ECTS_POUR_GAGNER)
        jeu->chronoFrames++;

    // Mini-jeu du DrawBot : on ne met à jour que lui
    if (jeu->etat == ECRAN_DRAWBOT)
    {
        mettreAJourDrawbotJeu(&jeu->drawbot, jeu->touches);

        if (drawbotJeuTermine(&jeu->drawbot))
            terminerDrawbot(jeu);

        return;
    }

    // Combat final : on ne met à jour que lui
    if (jeu->etat == ECRAN_COMBAT)
    {
        mettreAJourCombat(&jeu->combat);

        if (combatTermine(&jeu->combat))
            finirCombat(jeu);

        return;
    }

    Joueur *joueur = &jeu->joueur;

    // Le joueur ne bouge pas tant que le menu de l'ascenseur ou un dialogue est ouvert
    if (!jeu->menuEtages && !jeu->dialogueOuvert)
    {
        deplacerJoueur(joueur, jeu->touches, jeu->carte);
        mettreAJourAnimation(joueur, jeu->touches);
    }

    // Le joueur ne sort pas de la carte
    joueur->x = limiter(joueur->x, 0, jeu->carte->largeurMap - TAILLE_JOUEUR);
    joueur->y = limiter(joueur->y, 0, jeu->carte->hauteurMap - TAILLE_JOUEUR);

    mettreAJourCamera(jeu);

    if (jeu->delaiMessage > 0)
        jeu->delaiMessage--;

    // Les portillons ouverts se referment au bout de quelques secondes
    mettreAJourPortillons(&jeu->carte->portillons,
                          joueur->x + HITBOX_DECALAGE_X, joueur->y + HITBOX_DECALAGE_Y,
                          HITBOX_LARGEUR, HITBOX_HAUTEUR);
}

// Chrono sous le compteur d'ECTS, format MM:SS
static void afficherChrono(const Jeu *jeu)
{
    int secondes = jeu->chronoFrames / FPS;
    char texte[32];
    snprintf(texte, sizeof(texte), "Temps : %02d:%02d", secondes / 60, secondes % 60);

    al_draw_filled_rounded_rectangle(15, 85, 285, 145, 12, 12, al_map_rgba(15, 20, 35, 220));
    al_draw_rounded_rectangle(15, 85, 285, 145, 12, 12, al_map_rgb(120, 150, 220), 3);
    texteCentre(jeu, texte, 150, 115, 2.5f, al_map_rgb(255, 255, 255));
}

// Compteur d'ECTS en haut à gauche de l'écran
static void afficherCompteurEcts(const Jeu *jeu)
{
    char texte[32];
    snprintf(texte, sizeof(texte), "ECTS : %d / %d", jeu->ects, ECTS_POUR_GAGNER);

    al_draw_filled_rounded_rectangle(15, 15, 285, 75, 12, 12, al_map_rgba(15, 20, 35, 220));
    al_draw_rounded_rectangle(15, 15, 285, 75, 12, 12, al_map_rgb(255, 216, 0), 3);
    texteCentre(jeu, texte, 150, 45, 2.5f, al_map_rgb(255, 216, 0));
}

// Écran de fin quand la partie est gagnée (une fois le dialogue fermé)
static void afficherVictoire(const Jeu *jeu)
{
    al_draw_filled_rectangle(0, 0, LARGEUR, HAUTEUR, al_map_rgba(0, 0, 0, 200));
    texteCentre(jeu, "VICTOIRE !", LARGEUR / 2.0f, HAUTEUR / 2.0f - 80, 6.0f, al_map_rgb(255, 216, 0));
    texteCentre(jeu, "Tu as valide ton annee d'ingenieur !", LARGEUR / 2.0f, HAUTEUR / 2.0f + 10, 3.0f, al_map_rgb(255, 255, 255));

    int secondes = jeu->chronoFrames / FPS;
    char temps[48];
    snprintf(temps, sizeof(temps), "Ton temps : %02d:%02d", secondes / 60, secondes % 60);
    texteCentre(jeu, temps, LARGEUR / 2.0f, HAUTEUR / 2.0f + 60, 3.0f, al_map_rgb(255, 216, 0));


    texteCentre(jeu, "Echap : quitter", LARGEUR / 2.0f, HAUTEUR / 2.0f + 90, 2.0f, al_map_rgb(180, 190, 210));
}

// ---------- Menu pause ----------

typedef enum
{
    PAUSE_REPRENDRE,
    PAUSE_SAUVEGARDER,
    PAUSE_SCORES,
    PAUSE_REGLES,
    PAUSE_QUITTER,
    NB_BOUTONS_PAUSE
} BoutonPause;

static const char *NOMS_PAUSE[NB_BOUTONS_PAUSE] =
{
    "REPRENDRE",
    "SAUVEGARDER",
    "MEILLEURS SCORES",
    "REGLES",
    "QUITTER"
};

#define PAUSE_LARGEUR 560     // largeur du panneau
#define PAUSE_TITRE_H 100     // hauteur réservée au titre
#define PAUSE_PIED_H  70      // hauteur réservée à la ligne du bas
#define PAUSE_BTN_L   420     // taille d'un bouton
#define PAUSE_BTN_H   70
#define PAUSE_ECART   18

// Frames restantes pour le message "Bientot disponible"
static int delaiPause = 0;
static int delaiSauvegarde = 0;     // frames restantes pour le message "Partie sauvegardee"


// Tous les boutons du menu pause marchent
static bool boutonPauseActif(int i)
{
    return i == PAUSE_REPRENDRE || i == PAUSE_SAUVEGARDER || i == PAUSE_SCORES || i == PAUSE_REGLES || i == PAUSE_QUITTER;
}


// Haut du panneau (il est centré à l'écran)
static float pauseHaut(void)
{
    float hauteur = PAUSE_TITRE_H + NB_BOUTONS_PAUSE * (PAUSE_BTN_H + PAUSE_ECART) + PAUSE_PIED_H;
    return (HAUTEUR - hauteur) / 2;
}


// Rectangle du bouton numéro i
static void rectBoutonPause(int i, float *x1, float *y1, float *x2, float *y2)
{
    *x1 = (LARGEUR - PAUSE_BTN_L) / 2.0f;
    *x2 = *x1 + PAUSE_BTN_L;
    *y1 = pauseHaut() + PAUSE_TITRE_H + i * (PAUSE_BTN_H + PAUSE_ECART);
    *y2 = *y1 + PAUSE_BTN_H;
}


// Numéro du bouton sous la souris, ou -1
static int boutonPauseSousSouris(float x, float y)
{
    for (int i = 0; i < NB_BOUTONS_PAUSE; i++)
    {
        float x1, y1, x2, y2;
        rectBoutonPause(i, &x1, &y1, &x2, &y2);

        if (x >= x1 && x <= x2 && y >= y1 && y <= y2)
            return i;
    }

    return -1;
}


void ouvrirPause(Jeu *jeu)
{
    jeu->pause = true;
    jeu->voirScores = false;
    jeu->voirRegles = false;
    delaiPause = 0;

    jeu->joueur.frame_actuelle = 0;         // le joueur s'arrête (image immobile)
    jeu->joueur.compteur_animation = 0;
}


void cliquerMenuPause(Jeu *jeu, float x, float y)
{
    // La liste des scores ou les regles sont ouvertes : un clic les ferme
    if (jeu->voirScores)
    {
        jeu->voirScores = false;
        return;
    }

    if (jeu->voirRegles)
    {
        jeu->voirRegles = false;
        return;
    }

    int bouton = boutonPauseSousSouris(x, y);

    if (bouton == PAUSE_REPRENDRE)
        jeu->pause = false;
    else if (bouton == PAUSE_SAUVEGARDER)
    {
        sauvegarderPartie(jeu);
        delaiSauvegarde = 120;              // affiche "Partie sauvegardee" 2 secondes
    }
    else if (bouton == PAUSE_SCORES)
        jeu->voirScores = true;
    else if (bouton == PAUSE_REGLES)
        jeu->voirRegles = true;
    else if (bouton == PAUSE_QUITTER)
        jeu->etat = ECRAN_QUITTER;
    else if (bouton != -1)
        delaiPause = 120;                   // 2 secondes : bouton pas encore codé
}


void afficherMenuPause(const Jeu *jeu)
{
    float haut   = pauseHaut();
    float bas    = haut + PAUSE_TITRE_H + NB_BOUTONS_PAUSE * (PAUSE_BTN_H + PAUSE_ECART) + PAUSE_PIED_H;
    float gauche = (LARGEUR - PAUSE_LARGEUR) / 2.0f;
    float droite = (LARGEUR + PAUSE_LARGEUR) / 2.0f;

    // Écran assombri, puis le panneau
    al_draw_filled_rectangle(0, 0, LARGEUR, HAUTEUR, al_map_rgba(0, 0, 0, 150));
    al_draw_filled_rounded_rectangle(gauche, haut, droite, bas, 18, 18, al_map_rgba(15, 20, 35, 240));
    al_draw_rounded_rectangle(gauche, haut, droite, bas, 18, 18, al_map_rgb(120, 150, 220), 3);

    texteCentre(jeu, "PAUSE", LARGEUR / 2.0f, haut + PAUSE_TITRE_H / 2.0f, 4.0f, al_map_rgb(255, 216, 0));

    // Boutons
    ALLEGRO_MOUSE_STATE souris;
    al_get_mouse_state(&souris);
    int survole = boutonPauseSousSouris(souris.x, souris.y);

    for (int i = 0; i < NB_BOUTONS_PAUSE; i++)
    {
        float x1, y1, x2, y2;
        rectBoutonPause(i, &x1, &y1, &x2, &y2);

        ALLEGRO_COLOR fondBouton = al_map_rgb(30, 40, 70);
        ALLEGRO_COLOR bordure    = al_map_rgb(120, 150, 220);
        ALLEGRO_COLOR texte      = al_map_rgb(255, 255, 255);

        if (!boutonPauseActif(i))
        {
            // Bouton pas encore disponible : tout est grisé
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
        texteCentre(jeu, NOMS_PAUSE[i], (x1 + x2) / 2, (y1 + y2) / 2, 2.5f, texte);
    }

    // Ligne du bas : message "sauvegarde", "bientôt disponible" ou rappel de la touche
    if (delaiSauvegarde > 0)
    {
        texteCentre(jeu, "Partie sauvegardee !", LARGEUR / 2.0f, bas - PAUSE_PIED_H / 2.0f, 2.2f, al_map_rgb(120, 255, 120));
        delaiSauvegarde--;
    }
    else if (delaiPause > 0)
    {
        texteCentre(jeu, "Bientot disponible", LARGEUR / 2.0f, bas - PAUSE_PIED_H / 2.0f, 2.2f, al_map_rgb(255, 216, 0));
        delaiPause--;
    }
    else
        texteCentre(jeu, "Echap : reprendre", LARGEUR / 2.0f, bas - PAUSE_PIED_H / 2.0f, 1.8f, al_map_rgb(180, 190, 210));
}

void afficherJeu(Jeu *jeu)
{
    if (jeu->etat == ECRAN_ACCUEIL)
    {
        afficherEcranAccueil(jeu);
    }
    else if (jeu->etat == ECRAN_DRAWBOT)
    {
        afficherDrawbotJeu(&jeu->drawbot, jeu->font);
    }
    else if (jeu->etat == ECRAN_COMBAT)
    {
        afficherCombat(&jeu->combat, jeu->font);
    }
    else
    {
        Carte *carte = jeu->carte;

        al_clear_to_color(al_map_rgb(0, 0, 0));

        // Fond : on le décale de -caméra pour n'afficher que la partie visible
        al_draw_scaled_bitmap(
            carte->fond,
            0, 0, al_get_bitmap_width(carte->fond), al_get_bitmap_height(carte->fond),
            -jeu->camX, -jeu->camY, carte->largeurMap, carte->hauteurMap,
            0
        );

        // Les portillons situés derrière le joueur sont dessinés avant lui, ceux devant lui après
        float piedsY = jeu->joueur.y + TAILLE_JOUEUR;

        // Les PNJ (Bastien est derrière son comptoir : le joueur ne passe jamais derrière lui)
        for (int i = 0; i < carte->nbPnj; i++)
            afficherPnj(&carte->pnjs[i], jeu->camX, jeu->camY);

        // Les décors (le DrawBot de la salle 201...)
        for (int i = 0; i < carte->nbDecors; i++)
            afficherPnj(&carte->decors[i], jeu->camX, jeu->camY);

        // Le kit est visible tant que le joueur ne l'a pas ramassé
        if (carte->aUnKit && jeu->quete == QUETE_KIT_DEMANDE)
            afficherPnj(&carte->kit, jeu->camX, jeu->camY);

        afficherBarrieres(&carte->barrieres, jeu->camX, jeu->camY);
        afficherPortillons(&carte->portillons, jeu->camX, jeu->camY, piedsY, true);
        afficherJoueur(&jeu->joueur, jeu->camX, jeu->camY);
        afficherPortillons(&carte->portillons, jeu->camX, jeu->camY, piedsY, false);

        // Mode debug (touche C) : on voit la carte de collision et la hitbox des pieds du joueur
        if (jeu->debugCollision)
        {
            afficherBarrieresDebug(&carte->barrieres, jeu->camX, jeu->camY);

            afficherCollision(&carte->collision, jeu->camX, jeu->camY, carte->largeurMap, carte->hauteurMap);

            afficherPortillonsDebug(&carte->portillons, jeu->camX, jeu->camY);

            float hx = jeu->joueur.x + HITBOX_DECALAGE_X - jeu->camX;
            float hy = jeu->joueur.y + HITBOX_DECALAGE_Y - jeu->camY;
            al_draw_rectangle(hx, hy, hx + HITBOX_LARGEUR, hy + HITBOX_HAUTEUR, al_map_rgb(0, 255, 0), 2);
        }

        const Passage *passage = passageDuJoueur(jeu);
        const Pnj *pnj = pnjDuJoueur(jeu);

        if (jeu->menuEtages)
            afficherMenuEtages(jeu);
        else if (jeu->dialogueOuvert)
            afficherDialogue(jeu);
        else if (jeu->delaiMessage > 0)
            afficherMessage(jeu, "Cette zone sera bientot disponible");
        else if (portillonDuJoueur(jeu))
            afficherMessage(jeu, "Appuyez sur E pour ouvrir le portillon");
        else if (kitAPortee(jeu))
            afficherMessage(jeu, "Appuyez sur E pour ramasser le kit");
        else if (drawbotAPortee(jeu))             // <- AJOUT
            afficherMessage(jeu, "Appuyez sur E pour utiliser le DrawBot");
        else if (pnj)
        {
            char texte[64];
            snprintf(texte, sizeof(texte), "Appuyez sur E pour parler a %s", pnj->nom);
            afficherMessage(jeu, texte);
        }

        else if (passage)
            afficherMessage(jeu, passage->message);

        afficherCompteurEcts(jeu);          // toujours visible
        afficherChrono(jeu);

        if (jeu->victoire && !jeu->dialogueOuvert)
            afficherVictoire(jeu);

        if (jeu->pause)
            afficherMenuPause(jeu);

        if (jeu->pause && jeu->voirScores)
            afficherScores(jeu);

        if (jeu->pause && jeu->voirRegles)
            afficherRegles(jeu);
    }

    al_flip_display();
}


void libererJeu(Jeu *jeu)
{
    libererJoueur(&jeu->joueur);
    libererDrawbotJeu(&jeu->drawbot);
    libererCombat(&jeu->combat);

    for (int id = 0; id < NB_CARTES; id++)
        libererCarte(&jeu->cartes[id]);

    al_destroy_font(jeu->font);
    if (jeu->musique != NULL)
        al_destroy_audio_stream(jeu->musique);
    al_destroy_timer(jeu->timer);
    al_destroy_event_queue(jeu->queue);
    al_destroy_display(jeu->fenetre);
}