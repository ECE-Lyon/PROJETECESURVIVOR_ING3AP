# ECE Survivor - ING3 APP

Jeu d'aventure en vue de dessus, écrit en C avec la bibliothèque Allegro 5.

Le joueur incarne un étudiant ingénieur qui doit valider son année en récupérant **60 crédits ECTS**. Pour cela, il accomplit trois quêtes dans le bâtiment de l'école. Le score est le **temps** mis pour finir le jeu : plus il est court, meilleur il est.

## Déroulement d'une partie

1. Le joueur commence devant la citadelle. Le chrono démarre dès qu'il entre dans le bâtiment.
2. **Bastien**, à l'accueil, lui demande de retrouver son kit d'électronique dans la salle informatique.
3. Bastien l'envoie ensuite aider **M. Fonton** au 2ᵉ étage, qui lui confie le projet du **DrawBot** (salle 201). Ce mini-jeu consiste à esquiver 10 kits qui tombent.
4. La dernière quête est un **combat de questions contre Hamzeh** (salle 301). Une mauvaise réponse, ou une fuite, fait perdre le combat.
5. Avec 60 ECTS, le joueur retourne voir Bastien : c'est la victoire, et son temps entre dans le classement des 10 meilleurs.

## Commandes

| Touche | Action |
|---|---|
| Z / Q / S / D | Se déplacer |
| E | Parler, ouvrir un portillon, ramasser, utiliser |
| E ou Espace | Phrase suivante d'un dialogue |
| 1 à 9 | Choisir un étage dans l'ascenseur |
| Échap | Menu pause (reprendre, sauvegarder, scores, règles, quitter) |
| C | Mode debug : afficher les collisions |

## Compilation

Le projet se compile avec CMake (`CMakeLists.txt`) et Allegro 5. Les images et les sons se trouvent dans `imageJeu/`. Les scores et les sauvegardes sont enregistrés dans `donnee.txt`.

## Répartition du travail

| Membre | Partie | Fichiers |
|---|---|---|
| **Camille** | Déplacement du joueur et cartes | `joueur`, `carte`, `collision`, `portillon`, `barriere`, `imageJeu/` |
| **Isa** | Mini-jeu du DrawBot, combat final et PNJ | `drawbot`, `combat`, `pnj` |
| **Kenza** | Écran d'accueil, sauvegarde, scores, entrées et structure du jeu | `ecranAcceuil`, `entrees`, `jeu.h`, `Variable.h`, `main.c`, `CMakeLists.txt`, `donnee.txt`, cahier des charges (`out/`) |
| **Florin** | Boucle de jeu, timer, chrono, menu pause et affichage | `jeu.c` |

### Camille : déplacement et cartes
- **`joueur.c/.h`** : position, déplacement en ZQSD et animation du personnage selon sa direction.
- **`carte.c/.h`** : chargement de toutes les cartes du jeu (citadelle, entrée, couloirs, salles), avec leurs passages entre cartes et leurs étages.
- **`collision.c/.h`** : les collisions sont lues dans une image de collision par carte. Seuls les pieds du joueur ont une hitbox, ce qui lui permet de passer derrière les objets.
- **`portillon.c/.h`** : portillons d'accès qui s'ouvrent avec E, puis se referment tout seuls au bout de quelques secondes.
- **`barriere.c/.h`** : barrières pleines qui bloquent le passage.
- **`imageJeu/`** : les images des cartes, du joueur, et la musique.

### Isa : DrawBot, combat final et PNJ
- **`drawbot.c/.h`** : mini-jeu du DrawBot. Le joueur déplace le robot avec Q et D pour esquiver des kits qui tombent à des intervalles aléatoires. Être touché fait recommencer ; esquiver 10 kits fait gagner.
- **`combat.c/.h`** : combat final par questions contre Hamzeh, organisé en phases (intro, question, choix, réponse, victoire ou défaite). Les personnages entrent et sortent de l'écran, et l'écran tremble et flashe en rouge quand Hamzeh crie « OBSERVATION ! ».
- **`pnj.c/.h`** : personnages non joueurs (Bastien, M. Fonton…). Chargement, affichage et test de distance pour savoir si le joueur peut leur parler.

### Kenza : menus, sauvegarde, scores et structure du jeu
- **`ecranAcceuil.c/.h`** : menu d'accueil (nouvelle partie, charger, meilleurs scores, règles), saisie du nom du joueur, pages des scores et des règles.
- **Sauvegarde et scores** : lecture et écriture de `donnee.txt`, une sauvegarde par nom de joueur, classement des 10 meilleurs temps trié du plus rapide au plus lent.
- **`entrees.c/.h`** : gestion du clavier et de la souris selon l'écran en cours (jeu, dialogue, ascenseur, pause, mini-jeux).
- **`jeu.h`, `Variable.h`, `main.c`** : la structure `Jeu` qui contient tout l'état de la partie, les constantes du jeu et la fonction `main`.
- **`CMakeLists.txt`**, ainsi que le **cahier des charges** et la présentation (`out/`).

### Florin : boucle de jeu, timer, pause et affichage (`jeu.c`)
- **Initialisation** : création de la fenêtre, de la file d'événements, du timer (60 images par seconde) et de la musique, puis chargement des cartes.
- **Mise à jour** : à chaque tic du timer, le jeu avance d'une image (joueur, caméra, portillons, mini-jeux).
- **Chrono** : il compte les images à partir de l'entrée dans le bâtiment et s'arrête à 60 ECTS. Il est affiché en MM:SS et sert de score.
- **Menu pause** (Échap) : il fige toute la logique du jeu et propose Reprendre, Sauvegarder, Meilleurs scores, Règles et Quitter.
- **Affichage** : caméra qui suit le joueur, dessin des couches dans le bon ordre (fond, PNJ, portillons devant ou derrière le joueur), messages d'aide, compteur d'ECTS, écran de victoire, puis double buffering avec `al_flip_display`.
- **Histoire** : dialogues des PNJ, quêtes et menu de l'ascenseur.
