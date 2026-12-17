#include "Stockage.h"

#include <fstream>
#include <iterator>
#include <sstream>
#include <system_error>
#include <utility>

using namespace std;
namespace fs = std::filesystem;

namespace {

const char* FICHIER_UTILISATEURS = "utilisateurs.txt";
const char* FICHIER_EQUIPES = "equipes.txt";
const char* FICHIER_ENTRAINEMENTS = "entrainements.txt";
const char* FICHIER_MATCHS = "matchs.txt";

// ------------------------------------------------------------ format des fichiers

string echapper(const string& texte)
{
    string resultat;
    for (char c : texte) {
        switch (c) {
        case '\\': resultat += "\\\\"; break;
        case '\t': resultat += "\\t"; break;
        case '\n': resultat += "\\n"; break;
        case '\r': resultat += "\\r"; break;
        default: resultat += c;
        }
    }
    return resultat;
}

string desechapper(const string& texte)
{
    string resultat;
    for (size_t i = 0; i < texte.size(); ++i) {
        if (texte[i] != '\\' || i + 1 == texte.size()) {
            resultat += texte[i];
            continue;
        }
        switch (texte[++i]) {
        case 't': resultat += '\t'; break;
        case 'n': resultat += '\n'; break;
        case 'r': resultat += '\r'; break;
        default: resultat += texte[i];
        }
    }
    return resultat;
}

vector<string> decouper(const string& texte, char separateur)
{
    vector<string> morceaux;
    string morceau;
    istringstream flux(texte);
    while (getline(flux, morceau, separateur)) {
        morceaux.push_back(morceau);
    }
    if (!texte.empty() && texte.back() == separateur) {
        morceaux.emplace_back();
    }
    return morceaux;
}

string joindre(const vector<string>& morceaux, char separateur)
{
    string texte;
    for (size_t i = 0; i < morceaux.size(); ++i) {
        if (i > 0) {
            texte += separateur;
        }
        texte += morceaux[i];
    }
    return texte;
}

string ligne(const vector<string>& champs)
{
    vector<string> echappes;
    for (const string& champ : champs) {
        echappes.push_back(echapper(champ));
    }
    return joindre(echappes, '\t') + '\n';
}

string listeIds(const vector<int>& ids)
{
    vector<string> textes;
    for (int id : ids) {
        textes.push_back(to_string(id));
    }
    return joindre(textes, ',');
}

class LecteurFichier {
private:
    fs::path m_chemin;
    ifstream m_flux;
    int m_numeroLigne = 0;
    size_t m_nombreChamps;

public:
    LecteurFichier(const fs::path& chemin, size_t nombreChamps)
        : m_chemin(chemin), m_flux(chemin, ios::binary), m_nombreChamps(nombreChamps)
    {
        string entete;
        if (m_flux && getline(m_flux, entete)) {
            ++m_numeroLigne;
        }
    }

    bool existe() const { return static_cast<bool>(m_flux); }

    bool suivante(vector<string>& champs)
    {
        string texte;
        while (getline(m_flux, texte)) {
            ++m_numeroLigne;
            if (!texte.empty() && texte.back() == '\r') {
                texte.pop_back();
            }
            if (texte.empty()) {
                continue;
            }
            champs.clear();
            for (const string& brut : decouper(texte, '\t')) {
                champs.push_back(desechapper(brut));
            }
            if (champs.size() != m_nombreChamps) {
                erreur("nombre de colonnes incorrect");
            }
            return true;
        }
        return false;
    }

    [[noreturn]] void erreur(const string& detail) const
    {
        throw ErreurStockage("Fichier " + m_chemin.string() + ", ligne " + to_string(m_numeroLigne)
                             + " illisible : " + detail + ".");
    }

    int entier(const string& texte) const
    {
        try {
            size_t lus = 0;
            const int valeur = stoi(texte, &lus);
            if (lus != texte.size()) {
                erreur("nombre attendu au lieu de \"" + texte + "\"");
            }
            return valeur;
        } catch (const logic_error&) {
            erreur("nombre attendu au lieu de \"" + texte + "\"");
        }
    }

    vector<int> ids(const string& texte) const
    {
        vector<int> resultat;
        for (const string& morceau : decouper(texte, ',')) {
            resultat.push_back(entier(morceau));
        }
        return resultat;
    }
};

}

// ---------------------------------------------------------------- Stockage

Stockage::Stockage(fs::path dossier) : m_dossier(std::move(dossier)) {}

fs::path Stockage::chemin(const string& nomFichier) const
{
    return m_dossier / nomFichier;
}

void Stockage::charger()
{
    m_utilisateurs.clear();
    m_equipes.clear();
    m_entrainements.clear();
    m_matchs.clear();
    chargerUtilisateurs();
    chargerEquipes();
    chargerEntrainements();
    chargerMatchs();
}

void Stockage::chargerUtilisateurs()
{
    LecteurFichier lecteur(chemin(FICHIER_UTILISATEURS), 9);
    vector<string> c;
    while (lecteur.suivante(c)) {
        FicheUtilisateur fiche;
        fiche.id = lecteur.entier(c[0]);
        fiche.numeroLicence = c[1];
        fiche.nom = c[2];
        fiche.prenom = c[3];
        fiche.filiere = c[4];
        fiche.statut = statutDepuisTexte(c[5]);
        fiche.qrToken = c[6];
        fiche.motDePasse = c[7];
        fiche.typeJoueur = typeJoueurDepuisTexte(c[8]);
        m_utilisateurs.push_back(fiche);
    }
}

void Stockage::chargerEquipes()
{
    LecteurFichier lecteur(chemin(FICHIER_EQUIPES), 3);
    vector<string> c;
    while (lecteur.suivante(c)) {
        FicheEquipe fiche;
        fiche.id = lecteur.entier(c[0]);
        fiche.nom = c[1];
        fiche.membres = lecteur.ids(c[2]);
        m_equipes.push_back(fiche);
    }
}

void Stockage::chargerEntrainements()
{
    LecteurFichier lecteur(chemin(FICHIER_ENTRAINEMENTS), 9);
    vector<string> c;
    while (lecteur.suivante(c)) {
        FicheEntrainement fiche;
        fiche.id = lecteur.entier(c[0]);
        fiche.parametres.dateHeure = c[1];
        fiche.parametres.lieu = c[2];
        if (!c[3].empty()) {
            fiche.parametres.equipeId = lecteur.entier(c[3]);
        }
        fiche.parametres.description = c[4];
        fiche.parametres.type = typeSeanceDepuisTexte(c[5]);
        fiche.parametres.places = lecteur.entier(c[6]);
        fiche.inscrits = lecteur.ids(c[7]);
        for (const string& presence : decouper(c[8], ';')) {
            const size_t arobase = presence.find('@');
            if (arobase == string::npos) {
                lecteur.erreur("presence mal ecrite");
            }
            fiche.presences.push_back({lecteur.entier(presence.substr(0, arobase)), presence.substr(arobase + 1)});
        }
        m_entrainements.push_back(fiche);
    }
}

void Stockage::chargerMatchs()
{
    LecteurFichier lecteur(chemin(FICHIER_MATCHS), 8);
    vector<string> c;
    while (lecteur.suivante(c)) {
        FicheMatch fiche;
        fiche.id = lecteur.entier(c[0]);
        fiche.dateHeure = c[1];
        fiche.lieu = c[2];
        fiche.equipeId = lecteur.entier(c[3]);
        fiche.adversaire = c[4];
        fiche.competition = competitionDepuisTexte(c[5]);
        fiche.description = c[6];
        for (const string& set : decouper(c[7], ',')) {
            const size_t tiret = set.find('-');
            if (tiret == string::npos) {
                lecteur.erreur("score de set mal ecrit");
            }
            fiche.sets.push_back({lecteur.entier(set.substr(0, tiret)), lecteur.entier(set.substr(tiret + 1))});
        }
        m_matchs.push_back(fiche);
    }
}

void Stockage::sauvegarder() const
{
    string utilisateurs = ligne({"id", "licence", "nom", "prenom", "filiere", "statut", "qr_token",
                                 "mot_de_passe", "type_joueur"});
    for (const FicheUtilisateur& u : m_utilisateurs) {
        utilisateurs += ligne({to_string(u.id), u.numeroLicence, u.nom, u.prenom, u.filiere,
                               statutVersTexte(u.statut), u.qrToken, u.motDePasse, typeJoueurVersTexte(u.typeJoueur)});
    }

    string equipes = ligne({"id", "nom", "membres"});
    for (const FicheEquipe& e : m_equipes) {
        equipes += ligne({to_string(e.id), e.nom, listeIds(e.membres)});
    }

    string entrainements = ligne({"id", "date_heure", "lieu", "equipe_id", "description", "type", "places",
                                  "inscrits", "presences"});
    for (const FicheEntrainement& e : m_entrainements) {
        vector<string> presences;
        for (const FichePresence& p : e.presences) {
            presences.push_back(to_string(p.utilisateurId) + "@" + p.scanneLe);
        }
        const ParametresSeance& s = e.parametres;
        entrainements += ligne({to_string(e.id), s.dateHeure, s.lieu, s.equipeId ? to_string(*s.equipeId) : "",
                                s.description, typeSeanceVersTexte(s.type), to_string(s.places),
                                listeIds(e.inscrits), joindre(presences, ';')});
    }

    string matchs = ligne({"id", "date_heure", "lieu", "equipe_id", "adversaire", "competition",
                           "description", "sets"});
    for (const FicheMatch& m : m_matchs) {
        vector<string> sets;
        for (const ScoreSet& set : m.sets) {
            sets.push_back(to_string(set.pointsEquipe) + "-" + to_string(set.pointsAdversaire));
        }
        matchs += ligne({to_string(m.id), m.dateHeure, m.lieu, to_string(m.equipeId), m.adversaire,
                         competitionVersTexte(m.competition), m.description, joindre(sets, ',')});
    }

    ecrireFichier(chemin(FICHIER_UTILISATEURS), utilisateurs);
    ecrireFichier(chemin(FICHIER_EQUIPES), equipes);
    ecrireFichier(chemin(FICHIER_ENTRAINEMENTS), entrainements);
    ecrireFichier(chemin(FICHIER_MATCHS), matchs);
}

void Stockage::ecrireFichier(const fs::path& fichier, const string& contenu) const
{
    error_code erreur;
    fs::create_directories(fichier.parent_path(), erreur);

    fs::path temporaire = fichier;
    temporaire += ".tmp";
    {
        ofstream flux(temporaire, ios::binary | ios::trunc);
        flux.write(contenu.data(), static_cast<streamsize>(contenu.size()));
        if (!flux) {
            throw ErreurStockage("Impossible d'ecrire le fichier " + temporaire.string() + ".");
        }
    }
    fs::rename(temporaire, fichier, erreur);
    if (erreur) {
        throw ErreurStockage("Impossible d'enregistrer " + fichier.string() + " : " + erreur.message());
    }
}

// ---------------------------------------------------------------- recherches

FicheUtilisateur* Stockage::utilisateur(int id)
{
    for (FicheUtilisateur& fiche : m_utilisateurs) {
        if (fiche.id == id) {
            return &fiche;
        }
    }
    return nullptr;
}

FicheUtilisateur* Stockage::utilisateurParLicence(const string& numeroLicence)
{
    for (FicheUtilisateur& fiche : m_utilisateurs) {
        if (fiche.numeroLicence == numeroLicence) {
            return &fiche;
        }
    }
    return nullptr;
}

FicheEquipe* Stockage::equipe(int id)
{
    for (FicheEquipe& fiche : m_equipes) {
        if (fiche.id == id) {
            return &fiche;
        }
    }
    return nullptr;
}

FicheEntrainement* Stockage::entrainement(int id)
{
    for (FicheEntrainement& fiche : m_entrainements) {
        if (fiche.id == id) {
            return &fiche;
        }
    }
    return nullptr;
}

FicheMatch* Stockage::match(int id)
{
    for (FicheMatch& fiche : m_matchs) {
        if (fiche.id == id) {
            return &fiche;
        }
    }
    return nullptr;
}

bool Stockage::estDansUneEquipe(int utilisateurId) const
{
    for (const FicheEquipe& equipe : m_equipes) {
        if (find(equipe.membres.begin(), equipe.membres.end(), utilisateurId) != equipe.membres.end()) {
            return true;
        }
    }
    return false;
}

// ---------------------------------------------------------------- photos

fs::path Stockage::cheminPhoto(int equipeId) const
{
    return m_dossier / "photos" / ("equipe_" + to_string(equipeId) + ".photo");
}

void Stockage::enregistrerPhoto(int equipeId, const string& contenu) const
{
    ecrireFichier(cheminPhoto(equipeId), contenu);
}

optional<string> Stockage::lirePhoto(int equipeId) const
{
    ifstream fichier(cheminPhoto(equipeId), ios::binary);
    if (!fichier) {
        return nullopt;
    }
    return string((istreambuf_iterator<char>(fichier)), istreambuf_iterator<char>());
}

void Stockage::supprimerPhoto(int equipeId) const
{
    error_code erreur;
    fs::remove(cheminPhoto(equipeId), erreur);
}
