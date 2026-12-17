#include "Entrainement.h"

#include <algorithm>
#include <ctime>
#include <utility>

#include "DateHeure.h"
#include "Stockage.h"
#include "Utilisateur.h"

using namespace std;

string typeSeanceVersTexte(TypeSeance type)
{
    switch (type) {
    case TypeSeance::A: return "A";
    case TypeSeance::B: return "B";
    case TypeSeance::Ouverte: break;
    }
    return "ouverte";
}

TypeSeance typeSeanceDepuisTexte(const string& texte)
{
    if (texte == "A") {
        return TypeSeance::A;
    }
    if (texte == "B") {
        return TypeSeance::B;
    }
    return TypeSeance::Ouverte;
}

// --------------------------------------------------------------- Entrainement

Entrainement::Entrainement(int id, ParametresSeance parametres, string ouvertureCompetition,
                           bool competitionOuverte, bool commencee)
    : m_id(id),
      m_parametres(std::move(parametres)),
      m_ouvertureCompetition(std::move(ouvertureCompetition)),
      m_competitionOuverte(competitionOuverte),
      m_commencee(commencee)
{
}

optional<string> Entrainement::raisonRefusInscription(const Utilisateur& joueur, int nbInscrits) const
{
    const bool competition = joueur.typeJoueur() == TypeJoueur::Competition;

    if (m_commencee) {
        return string("La seance a deja commence.");
    }
    if (m_parametres.type == TypeSeance::B && !competition) {
        return string("Semaine B : seance reservee aux joueurs competition.");
    }
    if (m_parametres.type == TypeSeance::A && competition && !m_competitionOuverte) {
        return "Semaine A : les joueurs loisirs sont prioritaires. Inscriptions ouvertes pour vous a partir du "
               + m_ouvertureCompetition + ".";
    }
    if (nbInscrits >= m_parametres.places) {
        return "Seance complete (" + to_string(m_parametres.places) + " places).";
    }
    return nullopt;
}

// -------------------------------------------------------- EntrainementManager

namespace {

Entrainement depuisFiche(const FicheEntrainement& fiche)
{
    const time_t debut = DateHeure::versTemps(fiche.parametres.dateHeure);
    const time_t ouverture = debut - static_cast<time_t>(Entrainement::HEURES_PRIORITE_LOISIRS) * 3600;
    const time_t maintenant = time(nullptr);
    return Entrainement(fiche.id, fiche.parametres, DateHeure::formater(ouverture, "%d/%m/%Y a %H:%M"),
                        maintenant >= ouverture, maintenant >= debut);
}

ParametresSeance verifierChamps(const ParametresSeance& parametres)
{
    if (parametres.dateHeure.empty() || parametres.lieu.empty()) {
        throw DonneeInvalide("La date et le lieu sont obligatoires.");
    }
    if (parametres.places < 1) {
        throw DonneeInvalide("Il faut au moins une place.");
    }
    ParametresSeance resultat = parametres;
    resultat.dateHeure = DateHeure::normaliserOuErreur(parametres.dateHeure);
    return resultat;
}

bool contient(const vector<int>& ids, int id)
{
    return find(ids.begin(), ids.end(), id) != ids.end();
}

}

EntrainementManager::EntrainementManager(Stockage& stockage) : Manager(stockage) {}

FicheEntrainement& EntrainementManager::seance(int entrainementId)
{
    FicheEntrainement* fiche = m_stockage.entrainement(entrainementId);
    if (!fiche) {
        throw DonneeInvalide("Cet entrainement n'existe pas.");
    }
    return *fiche;
}

Entrainement EntrainementManager::creer(const Utilisateur& auteur, const ParametresSeance& parametres)
{
    exigerAdmin(auteur, "creer un entrainement");

    FicheEntrainement fiche;
    fiche.parametres = verifierChamps(parametres);
    if (parametres.equipeId) {
        const FicheEquipe* equipe = m_stockage.equipe(*parametres.equipeId);
        if (!equipe) {
            throw DonneeInvalide("Cette equipe n'existe pas.");
        }
        fiche.inscrits = equipe->membres;
    }
    fiche.id = Stockage::nouvelId(m_stockage.entrainements());
    m_stockage.entrainements().push_back(fiche);
    m_stockage.sauvegarder();
    return depuisFiche(fiche);
}

void EntrainementManager::modifier(const Utilisateur& auteur, int entrainementId, const ParametresSeance& parametres)
{
    exigerAdmin(auteur, "modifier un entrainement");

    FicheEntrainement& fiche = seance(entrainementId);
    const ParametresSeance nouveaux = verifierChamps(parametres);
    if (nouveaux.equipeId && !m_stockage.equipe(*nouveaux.equipeId)) {
        throw DonneeInvalide("Cette equipe n'existe pas.");
    }
    fiche.parametres = nouveaux;
    m_stockage.sauvegarder();
}

void EntrainementManager::supprimer(const Utilisateur& auteur, int entrainementId)
{
    exigerAdmin(auteur, "supprimer un entrainement");

    auto& seances = m_stockage.entrainements();
    seances.erase(remove_if(seances.begin(), seances.end(),
                            [entrainementId](const FicheEntrainement& e) { return e.id == entrainementId; }),
                  seances.end());
    m_stockage.sauvegarder();
}

vector<Entrainement> EntrainementManager::tous()
{
    vector<FicheEntrainement> fiches = m_stockage.entrainements();
    stable_sort(fiches.begin(), fiches.end(), [](const FicheEntrainement& a, const FicheEntrainement& b) {
        return a.parametres.dateHeure < b.parametres.dateHeure;
    });

    vector<Entrainement> entrainements;
    for (const FicheEntrainement& fiche : fiches) {
        entrainements.push_back(depuisFiche(fiche));
    }
    return entrainements;
}

optional<Entrainement> EntrainementManager::parId(int entrainementId)
{
    const FicheEntrainement* fiche = m_stockage.entrainement(entrainementId);
    if (!fiche) {
        return nullopt;
    }
    return depuisFiche(*fiche);
}

void EntrainementManager::inscrire(int entrainementId, const Utilisateur& joueur)
{
    FicheEntrainement& fiche = seance(entrainementId);
    if (contient(fiche.inscrits, joueur.getId())) {
        return;
    }

    const int nbInscrits = static_cast<int>(fiche.inscrits.size());
    if (const optional<string> raison = depuisFiche(fiche).raisonRefusInscription(joueur, nbInscrits)) {
        throw DonneeInvalide(*raison);
    }

    fiche.inscrits.push_back(joueur.getId());
    m_stockage.sauvegarder();
}

void EntrainementManager::ajouterInscrit(const Utilisateur& auteur, int entrainementId, int utilisateurId)
{
    exigerAdmin(auteur, "ajouter un joueur a une seance");

    FicheEntrainement* fiche = m_stockage.entrainement(entrainementId);
    if (!fiche || !m_stockage.utilisateur(utilisateurId)) {
        throw DonneeInvalide("Seance ou joueur introuvable.");
    }
    if (!contient(fiche->inscrits, utilisateurId)) {
        fiche->inscrits.push_back(utilisateurId);
        m_stockage.sauvegarder();
    }
}

void EntrainementManager::retirerInscrit(const Utilisateur& auteur, int entrainementId, int utilisateurId)
{
    exigerAdmin(auteur, "retirer un joueur d'une seance");
    desinscrire(entrainementId, utilisateurId);
}

void EntrainementManager::desinscrire(int entrainementId, int utilisateurId)
{
    FicheEntrainement* fiche = m_stockage.entrainement(entrainementId);
    if (!fiche) {
        return;
    }
    fiche->inscrits.erase(remove(fiche->inscrits.begin(), fiche->inscrits.end(), utilisateurId),
                          fiche->inscrits.end());
    fiche->presences.erase(remove_if(fiche->presences.begin(), fiche->presences.end(),
                                     [utilisateurId](const FichePresence& p) {
                                         return p.utilisateurId == utilisateurId;
                                     }),
                           fiche->presences.end());
    m_stockage.sauvegarder();
}

bool EntrainementManager::estInscrit(int entrainementId, int utilisateurId)
{
    const FicheEntrainement* fiche = m_stockage.entrainement(entrainementId);
    return fiche && contient(fiche->inscrits, utilisateurId);
}

vector<int> EntrainementManager::inscrits(int entrainementId)
{
    const FicheEntrainement* fiche = m_stockage.entrainement(entrainementId);
    if (!fiche) {
        return {};
    }
    vector<int> ids = fiche->inscrits;
    sort(ids.begin(), ids.end());
    return ids;
}

ResultatScan EntrainementManager::validerPresence(const Utilisateur& responsable, int entrainementId,
                                                  const string& contenuQr, optional<Utilisateur>& joueurScanne)
{
    exigerAdmin(responsable, "valider une presence");

    FicheEntrainement& fiche = seance(entrainementId);
    joueurScanne = UtilisateurManager(m_stockage).parContenuQrCode(contenuQr);
    if (!joueurScanne) {
        return ResultatScan::QrCodeInconnu;
    }
    const int joueurId = joueurScanne->getId();

    for (const FichePresence& presence : fiche.presences) {
        if (presence.utilisateurId == joueurId) {
            return ResultatScan::DejaPresent;
        }
    }

    const bool etaitInscrit = contient(fiche.inscrits, joueurId);
    if (!etaitInscrit) {
        fiche.inscrits.push_back(joueurId);
    }
    fiche.presences.push_back({joueurId, DateHeure::maintenant()});
    m_stockage.sauvegarder();
    return etaitInscrit ? ResultatScan::PresenceValidee : ResultatScan::AjouteEtValide;
}

vector<int> EntrainementManager::presents(int entrainementId)
{
    vector<int> ids;
    if (const FicheEntrainement* fiche = m_stockage.entrainement(entrainementId)) {
        for (const FichePresence& presence : fiche->presences) {
            ids.push_back(presence.utilisateurId);
        }
    }
    return ids;
}

StatistiquesPresence EntrainementManager::statistiques(int entrainementId)
{
    StatistiquesPresence stats;
    if (const FicheEntrainement* fiche = m_stockage.entrainement(entrainementId)) {
        stats.presents = static_cast<int>(fiche->presences.size());
        stats.inscrits = static_cast<int>(fiche->inscrits.size());
    }
    return stats;
}

vector<LignePresence> EntrainementManager::feuilleDePresence(int entrainementId)
{
    const FicheEntrainement* fiche = m_stockage.entrainement(entrainementId);
    if (!fiche) {
        return {};
    }

    UtilisateurManager utilisateurs(m_stockage);
    vector<LignePresence> feuille;
    vector<pair<string, LignePresence>> absents;
    for (const FichePresence& presence : fiche->presences) {
        if (const FicheUtilisateur* u = m_stockage.utilisateur(presence.utilisateurId)) {
            const Utilisateur joueur = utilisateurs.depuisFiche(*u);
            feuille.push_back({joueur.getId(), joueur.nomComplet(),
                                joueur.typeJoueur() == TypeJoueur::Competition, presence.scanneLe.size() >= 16 ? presence.scanneLe.substr(11, 5) : string("?")});
        }
    }
    for (int id : fiche->inscrits) {
        const FicheUtilisateur* u = m_stockage.utilisateur(id);
        const bool present = any_of(fiche->presences.begin(), fiche->presences.end(),
                                    [id](const FichePresence& p) { return p.utilisateurId == id; });
        if (!u || present) {
            continue;
        }
        const Utilisateur joueur = utilisateurs.depuisFiche(*u);
        absents.push_back({joueur.getNom() + '\t' + joueur.getPrenom(),
                           {joueur.getId(), joueur.nomComplet(), joueur.typeJoueur() == TypeJoueur::Competition, ""}});
    }
    sort(absents.begin(), absents.end(), [](const auto& a, const auto& b) { return a.first < b.first; });

    for (const auto& absent : absents) {
        feuille.push_back(absent.second);
    }
    return feuille;
}

vector<int> EntrainementManager::inscriptionsDe(int utilisateurId)
{
    vector<int> ids;
    for (const FicheEntrainement& fiche : m_stockage.entrainements()) {
        if (contient(fiche.inscrits, utilisateurId)) {
            ids.push_back(fiche.id);
        }
    }
    return ids;
}

map<int, StatistiquesPresence> EntrainementManager::statistiquesParEntrainement()
{
    map<int, StatistiquesPresence> resultat;
    for (const FicheEntrainement& fiche : m_stockage.entrainements()) {
        resultat[fiche.id] = statistiques(fiche.id);
    }
    return resultat;
}
