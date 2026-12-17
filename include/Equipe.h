#ifndef EQUIPE_H_INCLUDED
#define EQUIPE_H_INCLUDED

#include <optional>
#include <string>
#include <vector>

#include "Manager.h"

class Utilisateur;

class Equipe {
private:
    int m_id = 0;
    std::string m_nom;
    std::vector<int> m_membres;
    bool m_aUnePhoto = false;

public:
    Equipe() = default;
    Equipe(int id, std::string nom, std::vector<int> membres, bool aUnePhoto);

    int getId() const { return m_id; }
    const std::string& getNom() const { return m_nom; }
    const std::vector<int>& getMembres() const { return m_membres; }
    bool aUnePhoto() const { return m_aUnePhoto; }
    bool contient(int utilisateurId) const;
};

class EquipeManager : public Manager {
private:
    std::vector<int> membresValides(const std::vector<int>& membres);
    void verifierNomLibre(const std::string& nom, int equipeId);

public:
    static constexpr std::size_t TAILLE_MAX_PHOTO = 5 * 1024 * 1024;

    explicit EquipeManager(Stockage& stockage);

    static std::string typeImage(const std::string& contenu);

    Equipe creer(const Utilisateur& auteur, const std::string& nom, const std::vector<int>& membres);
    void modifier(const Utilisateur& auteur, int equipeId, const std::string& nom, const std::vector<int>& membres);
    void supprimer(const Utilisateur& auteur, int equipeId);

    std::vector<Equipe> toutes();
    std::optional<Equipe> parId(int equipeId);

    void definirPhoto(const Utilisateur& auteur, int equipeId, const std::string& cheminFichier);
    void definirPhotoDepuisOctets(const Utilisateur& auteur, int equipeId, const std::string& contenu);
    std::optional<std::string> photo(int equipeId);
    bool exporterPhoto(int equipeId, const std::string& cheminFichier);
};

#endif
