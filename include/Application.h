#ifndef APPLICATION_H_INCLUDED
#define APPLICATION_H_INCLUDED

#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "Entrainement.h"
#include "Equipe.h"
#include "Match.h"
#include "Utilisateur.h"

class Stockage;

class Application {
private:
    UtilisateurManager m_utilisateurs;
    EquipeManager m_equipes;
    EntrainementManager m_entrainements;
    MatchManager m_matchs;
    std::optional<Utilisateur> m_connecte;

    struct Option {
        std::string libelle;
        std::function<void()> action;
        bool adminSeulement = false;
        std::function<bool()> condition = nullptr;
    };

    void afficherMenu(const std::string& titre, const std::vector<Option>& options);
    bool estAdmin() const { return m_connecte && m_connecte->estAdmin(); }
    void rechargerUtilisateurConnecte();

    void connexion();
    void premiereConnexion(const std::string& licence);
    void creerCompteAdmin();
    std::string choisirMotDePasse();
    void menuPrincipal();

    void monProfil();
    void monQrCode();

    void afficherMembres();
    void importerJoueurs();
    void reinitialiserMotDePasse();
    void changerStatutMembre();
    void supprimerMembre();

    void afficherEquipes();
    void creerEquipe();
    void modifierEquipe();
    void supprimerEquipe();
    void changerPhotoEquipe();
    void exporterPhotoEquipe();

    void afficherEntrainements();
    void creerEntrainement();
    void modifierEntrainement();
    void supprimerEntrainement();
    void sInscrireEntrainement();
    void seDesinscrireEntrainement();
    void scannerPresences();
    void voirPresences();
    void ajouterInscrit();
    void retirerInscrit();
    TypeSeance choisirTypeSeance(TypeSeance actuel);
    void afficherFeuilleDePresence(int entrainementId);

    void afficherMatchs();
    void creerMatch();
    void modifierMatch();
    void saisirScore();
    void supprimerMatch();

    static std::string lireTexte(const std::string& question);
    static std::string lireTexte(const std::string& question, const std::string& valeurActuelle);
    static std::optional<int> lireEntier(const std::string& question);
    static bool confirmer(const std::string& question);
    std::vector<int> choisirJoueurs(const std::vector<int>& actuels);
    std::optional<int> choisirEquipe(bool facultatif, std::optional<int> actuelle = std::nullopt);
    static TypeCompetition choisirCompetition(std::optional<TypeCompetition> actuelle = std::nullopt);
    std::string nomJoueur(int utilisateurId);
    std::string nomEquipe(std::optional<int> equipeId);

public:
    explicit Application(Stockage& stockage);

    void lancer();
};

#endif
