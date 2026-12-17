#include "Match.h"

#include <algorithm>
#include <utility>

#include "DateHeure.h"
#include "Stockage.h"
#include "Utilisateur.h"

using namespace std;

string competitionVersTexte(TypeCompetition type)
{
    return type == TypeCompetition::ACAD ? "ACAD" : "CFE";
}

TypeCompetition competitionDepuisTexte(const string& texte)
{
    return texte == "ACAD" ? TypeCompetition::ACAD : TypeCompetition::CFE;
}

// ---------------------------------------------------------------------- Match

Match::Match(int id, string dateHeure, string lieu, int equipeId, string adversaire,
             TypeCompetition competition, string description, vector<ScoreSet> sets)
    : m_id(id),
      m_dateHeure(std::move(dateHeure)),
      m_lieu(std::move(lieu)),
      m_equipeId(equipeId),
      m_adversaire(std::move(adversaire)),
      m_competition(competition),
      m_description(std::move(description)),
      m_sets(std::move(sets))
{
}

int Match::setsGagnes() const
{
    int total = 0;
    for (const ScoreSet& set : m_sets) {
        if (set.pointsEquipe > set.pointsAdversaire) {
            ++total;
        }
    }
    return total;
}

int Match::setsPerdus() const
{
    int total = 0;
    for (const ScoreSet& set : m_sets) {
        if (set.pointsAdversaire > set.pointsEquipe) {
            ++total;
        }
    }
    return total;
}

string Match::scoreTexte() const
{
    if (!estJoue()) {
        return "a jouer";
    }
    string texte = to_string(setsGagnes()) + "-" + to_string(setsPerdus()) + " (";
    for (size_t i = 0; i < m_sets.size(); ++i) {
        if (i > 0) {
            texte += ", ";
        }
        texte += to_string(m_sets[i].pointsEquipe) + "-" + to_string(m_sets[i].pointsAdversaire);
    }
    return texte + ")";
}

// --------------------------------------------------------------- MatchManager

namespace {

Match depuisFiche(const FicheMatch& f)
{
    return Match(f.id, f.dateHeure, f.lieu, f.equipeId, f.adversaire, f.competition, f.description, f.sets);
}

void verifierChamps(const string& dateHeure, const string& lieu, const string& adversaire)
{
    if (dateHeure.empty() || lieu.empty() || adversaire.empty()) {
        throw DonneeInvalide("La date, le lieu et l'adversaire sont obligatoires.");
    }
}

void verifierSets(const vector<ScoreSet>& sets)
{
    if (sets.size() > 5) {
        throw DonneeInvalide("Un match de volley se joue en 5 sets maximum.");
    }
    for (const ScoreSet& set : sets) {
        if (set.pointsEquipe < 0 || set.pointsAdversaire < 0) {
            throw DonneeInvalide("Un score ne peut pas etre negatif.");
        }
        if (set.pointsEquipe == set.pointsAdversaire) {
            throw DonneeInvalide("Un set ne peut pas finir sur une egalite.");
        }
    }
}

}

MatchManager::MatchManager(Stockage& stockage) : Manager(stockage) {}

Match MatchManager::creer(const Utilisateur& auteur, const string& dateHeure, const string& lieu, int equipeId,
                          const string& adversaire, TypeCompetition competition, const string& description)
{
    exigerAdmin(auteur, "creer un match");
    verifierChamps(dateHeure, lieu, adversaire);

    FicheMatch fiche;
    fiche.dateHeure = DateHeure::normaliserOuErreur(dateHeure);
    if (!m_stockage.equipe(equipeId)) {
        throw DonneeInvalide("Cette equipe n'existe pas.");
    }
    fiche.id = Stockage::nouvelId(m_stockage.matchs());
    fiche.lieu = lieu;
    fiche.equipeId = equipeId;
    fiche.adversaire = adversaire;
    fiche.competition = competition;
    fiche.description = description;
    m_stockage.matchs().push_back(fiche);
    m_stockage.sauvegarder();
    return depuisFiche(fiche);
}

void MatchManager::modifier(const Utilisateur& auteur, int matchId, const string& dateHeure, const string& lieu,
                            int equipeId, const string& adversaire, TypeCompetition competition,
                            const string& description)
{
    exigerAdmin(auteur, "modifier un match");
    verifierChamps(dateHeure, lieu, adversaire);

    FicheMatch* fiche = m_stockage.match(matchId);
    if (!fiche) {
        throw DonneeInvalide("Ce match n'existe pas.");
    }
    const string date = DateHeure::normaliserOuErreur(dateHeure);
    if (!m_stockage.equipe(equipeId)) {
        throw DonneeInvalide("Cette equipe n'existe pas.");
    }
    fiche->dateHeure = date;
    fiche->lieu = lieu;
    fiche->equipeId = equipeId;
    fiche->adversaire = adversaire;
    fiche->competition = competition;
    fiche->description = description;
    m_stockage.sauvegarder();
}

void MatchManager::enregistrerScore(const Utilisateur& auteur, int matchId, const vector<ScoreSet>& sets)
{
    exigerAdmin(auteur, "saisir un score");
    verifierSets(sets);

    FicheMatch* fiche = m_stockage.match(matchId);
    if (!fiche) {
        throw DonneeInvalide("Ce match n'existe pas.");
    }
    fiche->sets = sets;
    m_stockage.sauvegarder();
}

void MatchManager::supprimer(const Utilisateur& auteur, int matchId)
{
    exigerAdmin(auteur, "supprimer un match");

    auto& matchs = m_stockage.matchs();
    matchs.erase(remove_if(matchs.begin(), matchs.end(), [matchId](const FicheMatch& m) { return m.id == matchId; }),
                 matchs.end());
    m_stockage.sauvegarder();
}

vector<Match> MatchManager::tous()
{
    vector<FicheMatch> fiches = m_stockage.matchs();
    stable_sort(fiches.begin(), fiches.end(),
                [](const FicheMatch& a, const FicheMatch& b) { return a.dateHeure < b.dateHeure; });

    vector<Match> matchs;
    for (const FicheMatch& fiche : fiches) {
        matchs.push_back(depuisFiche(fiche));
    }
    return matchs;
}

optional<Match> MatchManager::parId(int matchId)
{
    const FicheMatch* fiche = m_stockage.match(matchId);
    if (!fiche) {
        return nullopt;
    }
    return depuisFiche(*fiche);
}
