#ifndef LISTEJOUEURS_H_INCLUDED
#define LISTEJOUEURS_H_INCLUDED

#include <string>
#include <vector>

#include "Utilisateur.h"

class ListeJoueurs {
public:
    struct Lecture {
        std::vector<JoueurImporte> joueurs;
        std::vector<std::string> avertissements;
    };

    static Lecture lireFichierCsv(const std::string& cheminFichier);

    static Lecture lireTexteCsv(std::string contenu);
};

#endif
