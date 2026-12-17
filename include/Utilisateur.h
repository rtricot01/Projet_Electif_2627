#ifndef UTILISATEUR_H_INCLUDED
#define UTILISATEUR_H_INCLUDED

#include <optional>
#include <string>
#include <vector>

#include "Manager.h"

struct FicheUtilisateur;

enum class Statut { Client, Admin };

std::string statutVersTexte(Statut statut);
Statut statutDepuisTexte(const std::string& texte);

enum class TypeJoueur { Loisir, Competition };

std::string typeJoueurVersTexte(TypeJoueur type);
TypeJoueur typeJoueurDepuisTexte(const std::string& texte);

class Utilisateur {
private:
    int m_id = 0;
    std::string m_numeroLicence;
    std::string m_nom;
    std::string m_prenom;
    std::string m_filiere;
    Statut m_statut = Statut::Client;
    std::string m_qrToken;
    bool m_compteActive = false;
    TypeJoueur m_typeDeclare = TypeJoueur::Loisir;
    bool m_dansUneEquipe = false;

public:
    static const std::string PREFIXE_QR;

    Utilisateur() = default;
    Utilisateur(int id, std::string numeroLicence, std::string nom, std::string prenom,
                std::string filiere, Statut statut, std::string qrToken, bool compteActive,
                TypeJoueur typeDeclare = TypeJoueur::Loisir, bool dansUneEquipe = false);

    int getId() const { return m_id; }
    const std::string& getNumeroLicence() const { return m_numeroLicence; }
    const std::string& getNom() const { return m_nom; }
    const std::string& getPrenom() const { return m_prenom; }
    const std::string& getFiliere() const { return m_filiere; }
    Statut getStatut() const { return m_statut; }
    const std::string& getQrToken() const { return m_qrToken; }

    bool estAdmin() const { return m_statut == Statut::Admin; }
    bool compteActive() const { return m_compteActive; }
    TypeJoueur getTypeDeclare() const { return m_typeDeclare; }
    bool estDansUneEquipe() const { return m_dansUneEquipe; }
    TypeJoueur typeJoueur() const;
    std::string nomComplet() const;

    std::string contenuQrCode() const;
};

struct JoueurImporte {
    std::string numeroLicence;
    std::string nom;
    std::string prenom;
    std::string filiere;
    std::string typeJoueur;
};

struct ResultatImport {
    int ajoutes = 0;
    int misAJour = 0;
};

enum class EtatCompte {
    LicenceInconnue,
    AActiver,
    DejaActive
};

class UtilisateurManager : public Manager {
public:
    static constexpr std::size_t LONGUEUR_MIN_MOT_DE_PASSE = 6;

    explicit UtilisateurManager(Stockage& stockage);

    Utilisateur depuisFiche(const FicheUtilisateur& fiche) const;

    bool existeUnAdmin();

    std::optional<Utilisateur> creerPremierAdmin(const std::string& numeroLicence, const std::string& motDePasse,
                                                 const std::string& nom, const std::string& prenom,
                                                 const std::string& filiere);

    ResultatImport importerJoueurs(const Utilisateur& auteur, const std::vector<JoueurImporte>& joueurs);

    EtatCompte etatCompte(const std::string& numeroLicence);

    std::optional<Utilisateur> activerCompte(const std::string& numeroLicence, const std::string& motDePasse);

    void reinitialiserMotDePasse(const Utilisateur& auteur, int utilisateurId);

    std::optional<Utilisateur> connecter(const std::string& numeroLicence, const std::string& motDePasse);

    std::vector<Utilisateur> tous();
    std::optional<Utilisateur> parId(int id);

    std::optional<Utilisateur> parContenuQrCode(const std::string& contenuQr);

    void changerStatut(const Utilisateur& auteur, int utilisateurId, Statut statut);

    void changerTypeJoueur(const Utilisateur& auteur, int utilisateurId, TypeJoueur type);

    void supprimer(const Utilisateur& auteur, int utilisateurId);
};

#endif
