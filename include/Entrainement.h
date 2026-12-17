#ifndef ENTRAINEMENT_H_INCLUDED
#define ENTRAINEMENT_H_INCLUDED

#include <map>
#include <optional>
#include <string>
#include <vector>

#include "Manager.h"

class Utilisateur;
struct FicheEntrainement;

enum class TypeSeance {
    Ouverte,
    A,
    B
};

std::string typeSeanceVersTexte(TypeSeance type);
TypeSeance typeSeanceDepuisTexte(const std::string& texte);

struct ParametresSeance {
    std::string dateHeure;
    std::string lieu;
    std::optional<int> equipeId;
    std::string description;
    TypeSeance type = TypeSeance::Ouverte;
    int places = 50;
};

class Entrainement {
private:
    int m_id = 0;
    ParametresSeance m_parametres;
    std::string m_ouvertureCompetition;
    bool m_competitionOuverte = true;
    bool m_commencee = false;

public:
    static constexpr int HEURES_PRIORITE_LOISIRS = 48;

    Entrainement() = default;
    Entrainement(int id, ParametresSeance parametres, std::string ouvertureCompetition,
                 bool competitionOuverte, bool commencee);

    int getId() const { return m_id; }
    const ParametresSeance& getParametres() const { return m_parametres; }
    const std::string& getDateHeure() const { return m_parametres.dateHeure; }
    const std::string& getLieu() const { return m_parametres.lieu; }
    const std::optional<int>& getEquipeId() const { return m_parametres.equipeId; }
    const std::string& getDescription() const { return m_parametres.description; }
    TypeSeance getType() const { return m_parametres.type; }
    int getPlaces() const { return m_parametres.places; }
    const std::string& getOuvertureCompetition() const { return m_ouvertureCompetition; }
    bool estCommencee() const { return m_commencee; }

    std::optional<std::string> raisonRefusInscription(const Utilisateur& joueur, int nbInscrits) const;
};

struct StatistiquesPresence {
    int presents = 0;
    int inscrits = 0;

    double taux() const { return inscrits == 0 ? 0.0 : 100.0 * presents / inscrits; }
};

struct LignePresence {
    int utilisateurId = 0;
    std::string nomComplet;
    bool competition = false;
    std::string heureScan;

    bool estPresent() const { return !heureScan.empty(); }
};

enum class ResultatScan {
    PresenceValidee,
    AjouteEtValide,
    DejaPresent,
    QrCodeInconnu
};

class EntrainementManager : public Manager {
private:
    FicheEntrainement& seance(int entrainementId);

public:
    explicit EntrainementManager(Stockage& stockage);

    // --- Gestion des seances (admin uniquement) ---
    Entrainement creer(const Utilisateur& auteur, const ParametresSeance& parametres);
    void modifier(const Utilisateur& auteur, int entrainementId, const ParametresSeance& parametres);
    void supprimer(const Utilisateur& auteur, int entrainementId);

    std::vector<Entrainement> tous();
    std::optional<Entrainement> parId(int entrainementId);

    // --- Inscriptions par le joueur lui-meme ---
    void inscrire(int entrainementId, const Utilisateur& joueur);
    void desinscrire(int entrainementId, int utilisateurId);

    // --- Gestion de la liste des inscrits (admin uniquement) ---
    void ajouterInscrit(const Utilisateur& auteur, int entrainementId, int utilisateurId);
    void retirerInscrit(const Utilisateur& auteur, int entrainementId, int utilisateurId);
    bool estInscrit(int entrainementId, int utilisateurId);
    std::vector<int> inscrits(int entrainementId);
    std::vector<int> inscriptionsDe(int utilisateurId);

    // --- Presences (admin uniquement) ---
    ResultatScan validerPresence(const Utilisateur& responsable, int entrainementId,
                                 const std::string& contenuQr, std::optional<Utilisateur>& joueurScanne);
    std::vector<int> presents(int entrainementId);
    StatistiquesPresence statistiques(int entrainementId);
    std::map<int, StatistiquesPresence> statistiquesParEntrainement();

    std::vector<LignePresence> feuilleDePresence(int entrainementId);
};

#endif
