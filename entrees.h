#ifndef ENTREES_H
#define ENTREES_H

#include <allegro5/allegro.h>
#include "jeu.h"

// Met à jour jeu->touches selon les touches enfoncées / relâchées (Z Q S D)
void gererClavier(Jeu *jeu, ALLEGRO_EVENT *event);

#endif