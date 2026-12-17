#ifndef STOCKAGE_H_INCLUDED
#define STOCKAGE_H_INCLUDED

#include <algorithm>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "Entrainement.h"
#include "Match.h"
#include "Utilisateur.h"

class ErreurStockage : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

struct FicheUtilisateur {
    int id = 0;
    std::string numeroLicence;
    std::string nom;
    std::string prenom;
    std::string filiere;
    Statut statut = Statut::Client;
    std::string qrToken;
    std::string motDePasse;
    TypeJoueur typeJoueur = TypeJoueur::Loisir;
};

struct FicheEquipe {
    int id = 0;
    std::string nom;
    std::vector<int> membres;
};

struct FichePresence {
    int utilisateurId = 0;
    std::string scanneLe;
};

struct FicheEntrainement {
    int id = 0;
    ParametresSeance parametres;
    std::vector<int> inscrits;
    std::vector<FichePresence> presences;
};

struct FicheMatch {
    int id = 0;
    std::string dateHeure;
    std::string lieu;
    int equipeId = 0;
    std::string adversaire;
    TypeCompetition competition = TypeCompetition::CFE;
    std::string description;
    std::vector<ScoreSet> sets;
};

class Stockage {
private:
    std::filesystem::path m_dossier;
    std::vector<FicheUtilisateur> m_utilisateurs;
    std::vector<FicheEquipe> m_equipes;
    std::vector<FicheEntrainement> m_entrainements;
    std::vector<FicheMatch> m_matchs;

    std::filesystem::path chemin(const std::string& nomFichier) const;
    void ecrireFichier(const std::filesystem::path& fichier, const std::string& contenu) const;

    void chargerUtilisateurs();
    void chargerEquipes();
    void chargerEntrainements();
    void chargerMatchs();

public:
    explicit Stockage(std::filesystem::path dossier);

    const std::filesystem::path& dossier() const { return m_dossier; }

    void charger();
    void sauvegarder() const;

    std::vector<FicheUtilisateur>& utilisateurs() { return m_utilisateurs; }
    std::vector<FicheEquipe>& equipes() { return m_equipes; }
    std::vector<FicheEntrainement>& entrainements() { return m_entrainements; }
    std::vector<FicheMatch>& matchs() { return m_matchs; }

    FicheUtilisateur* utilisateur(int id);
    FicheUtilisateur* utilisateurParLicence(const std::string& numeroLicence);
    FicheEquipe* equipe(int id);
    FicheEntrainement* entrainement(int id);
    FicheMatch* match(int id);

    bool estDansUneEquipe(int utilisateurId) const;

    template <typename Fiche>
    static int nouvelId(const std::vector<Fiche>& fiches)
    {
        int maximum = 0;
        for (const Fiche& fiche : fiches) {
            maximum = std::max(maximum, fiche.id);
        }
        return maximum + 1;
    }

    std::filesystem::path cheminPhoto(int equipeId) const;
    void enregistrerPhoto(int equipeId, const std::string& contenu) const;
    std::optional<std::string> lirePhoto(int equipeId) const;
    void supprimerPhoto(int equipeId) const;
};

#endif
