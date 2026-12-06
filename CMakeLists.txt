cmake_minimum_required(VERSION 3.10)

project(PROJETECESURVIVOR_ING3APP C)

set(CMAKE_C_STANDARD 99)

# --- Allegro (installé dans C:\allegro) ---
set(ALLEGRO_DIR C:/allegro)
include_directories(${ALLEGRO_DIR}/include)
link_directories(${ALLEGRO_DIR}/lib)

# --- Fichiers du jeu (seulement les .c) ---
add_executable(PROJETECESURVIVOR_ING3APP
        main.c
        jeu.c
        joueur.c
        entrees.c
        ecranAcceuil.c
        collision.c
        carte.c
        portillon.c
        barriere.c
        pnj.c
        drawbot.c
        combat.c
)

# --- Liaison avec Allegro ---
if(WIN32)
    target_link_libraries(PROJETECESURVIVOR_ING3APP
            -lmingw32
            -lallegro-5.0.10-monolith-md-debug
    )
endif()

# --- Copie des images et des données à côté de l'exécutable ---
file(COPY ${CMAKE_SOURCE_DIR}/imageJeu DESTINATION ${CMAKE_BINARY_DIR})
file(COPY ${CMAKE_SOURCE_DIR}/donnee.txt DESTINATION ${CMAKE_BINARY_DIR})

# --- Copie de la DLL Allegro (si elle existe) ---
if(EXISTS ${ALLEGRO_DIR}/bin/allegro-5.0.10-monolith-md-debug.dll)
    file(COPY ${ALLEGRO_DIR}/bin/allegro-5.0.10-monolith-md-debug.dll
            DESTINATION ${CMAKE_BINARY_DIR})
endif()