#include "Equipe.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <utility>

#include "Stockage.h"
#include "Utilisateur.h"

using namespace std;
namespace fs = std::filesystem;

// -------------------------------------------------------------------- Equipe

Equipe::Equipe(int id, string nom, vector<int> membres, bool aUnePhoto)
    : m_id(id), m_nom(std::move(nom)), m_membres(std::move(membres)), m_aUnePhoto(aUnePhoto)
{
}

bool Equipe::contient(int utilisateurId) const
{
    return find(m_membres.begin(), m_membres.end(), utilisateurId) != m_membres.end();
}

// -------------------------------------------------------------- EquipeManager

namespace {

void verifierNom(const string& nom)
{
    if (nom.empty()) {
        throw DonneeInvalide("Le nom de l'equipe ne peut pas etre vide.");
    }
}

Equipe depuisFiche(const Stockage& stockage, const FicheEquipe& fiche)
{
    return Equipe(fiche.id, fiche.nom, fiche.membres, fs::exists(stockage.cheminPhoto(fiche.id)));
}

}

EquipeManager::EquipeManager(Stockage& stockage) : Manager(stockage) {}

vector<int> EquipeManager::membresValides(const vector<int>& membres)
{
    vector<int> resultat;
    for (int utilisateurId : membres) {
        if (!m_stockage.utilisateur(utilisateurId)) {
            throw DonneeInvalide("Un des joueurs choisis n'existe pas.");
        }
        resultat.push_back(utilisateurId);
    }
    sort(resultat.begin(), resultat.end());
    resultat.erase(unique(resultat.begin(), resultat.end()), resultat.end());
    return resultat;
}

void EquipeManager::verifierNomLibre(const string& nom, int equipeId)
{
    for (const FicheEquipe& equipe : m_stockage.equipes()) {
        if (equipe.nom == nom && equipe.id != equipeId) {
            throw DonneeInvalide("Une equipe s'appelle deja \"" + nom + "\".");
        }
    }
}

string EquipeManager::typeImage(const string& contenu)
{
    if (contenu.rfind("\xFF\xD8\xFF", 0) == 0) {
        return "image/jpeg";
    }
    if (contenu.rfind("\x89PNG\r\n\x1A\n", 0) == 0) {
        return "image/png";
    }
    if (contenu.size() >= 12 && contenu.compare(0, 4, "RIFF") == 0 && contenu.compare(8, 4, "WEBP") == 0) {
        return "image/webp";
    }
    return "";
}

Equipe EquipeManager::creer(const Utilisateur& auteur, const string& nom, const vector<int>& membres)
{
    exigerAdmin(auteur, "creer une equipe");
    verifierNom(nom);
    verifierNomLibre(nom, 0);

    FicheEquipe fiche;
    fiche.id = Stockage::nouvelId(m_stockage.equipes());
    fiche.nom = nom;
    fiche.membres = membresValides(membres);
    m_stockage.supprimerPhoto(fiche.id);
    m_stockage.equipes().push_back(fiche);
    m_stockage.sauvegarder();
    return depuisFiche(m_stockage, fiche);
}

void EquipeManager::modifier(const Utilisateur& auteur, int equipeId, const string& nom, const vector<int>& membres)
{
    exigerAdmin(auteur, "modifier une equipe");
    verifierNom(nom);

    FicheEquipe* fiche = m_stockage.equipe(equipeId);
    if (!fiche) {
        throw DonneeInvalide("Cette equipe n'existe pas.");
    }
    verifierNomLibre(nom, equipeId);
    fiche->membres = membresValides(membres);
    fiche->nom = nom;
    m_stockage.sauvegarder();
}

void EquipeManager::supprimer(const Utilisateur& auteur, int equipeId)
{
    exigerAdmin(auteur, "supprimer une equipe");

    auto& equipes = m_stockage.equipes();
    equipes.erase(remove_if(equipes.begin(), equipes.end(),
                            [equipeId](const FicheEquipe& e) { return e.id == equipeId; }),
                  equipes.end());

    for (FicheEntrainement& seance : m_stockage.entrainements()) {
        if (seance.parametres.equipeId == equipeId) {
            seance.parametres.equipeId.reset();
        }
    }
    auto& matchs = m_stockage.matchs();
    matchs.erase(remove_if(matchs.begin(), matchs.end(),
                           [equipeId](const FicheMatch& m) { return m.equipeId == equipeId; }),
                 matchs.end());

    m_stockage.sauvegarder();
    m_stockage.supprimerPhoto(equipeId);
}

vector<Equipe> EquipeManager::toutes()
{
    vector<FicheEquipe> fiches = m_stockage.equipes();
    sort(fiches.begin(), fiches.end(), [](const FicheEquipe& a, const FicheEquipe& b) { return a.nom < b.nom; });

    vector<Equipe> equipes;
    for (const FicheEquipe& fiche : fiches) {
        equipes.push_back(depuisFiche(m_stockage, fiche));
    }
    return equipes;
}

optional<Equipe> EquipeManager::parId(int equipeId)
{
    const FicheEquipe* fiche = m_stockage.equipe(equipeId);
    if (!fiche) {
        return nullopt;
    }
    return depuisFiche(m_stockage, *fiche);
}

void EquipeManager::definirPhoto(const Utilisateur& auteur, int equipeId, const string& cheminFichier)
{
    exigerAdmin(auteur, "changer la photo d'une equipe");

    ifstream fichier(cheminFichier, ios::binary);
    if (!fichier) {
        throw DonneeInvalide("Impossible d'ouvrir le fichier \"" + cheminFichier + "\".");
    }
    definirPhotoDepuisOctets(auteur, equipeId,
                             string((istreambuf_iterator<char>(fichier)), istreambuf_iterator<char>()));
}

void EquipeManager::definirPhotoDepuisOctets(const Utilisateur& auteur, int equipeId, const string& contenu)
{
    exigerAdmin(auteur, "changer la photo d'une equipe");
    if (contenu.empty()) {
        throw DonneeInvalide("Le fichier est vide.");
    }
    if (contenu.size() > TAILLE_MAX_PHOTO) {
        throw DonneeInvalide("La photo est trop lourde (5 Mo maximum).");
    }
    if (typeImage(contenu).empty()) {
        throw DonneeInvalide("Le fichier doit etre une image JPEG, PNG ou WebP.");
    }
    if (!m_stockage.equipe(equipeId)) {
        throw DonneeInvalide("Cette equipe n'existe pas.");
    }
    m_stockage.enregistrerPhoto(equipeId, contenu);
}

optional<string> EquipeManager::photo(int equipeId)
{
    if (!m_stockage.equipe(equipeId)) {
        return nullopt;
    }
    return m_stockage.lirePhoto(equipeId);
}

bool EquipeManager::exporterPhoto(int equipeId, const string& cheminFichier)
{
    const optional<string> contenu = photo(equipeId);
    if (!contenu) {
        return false;
    }
    ofstream fichier(cheminFichier, ios::binary);
    if (!fichier) {
        throw DonneeInvalide("Impossible d'ecrire le fichier \"" + cheminFichier + "\".");
    }
    fichier.write(contenu->data(), static_cast<streamsize>(contenu->size()));
    return true;
}
