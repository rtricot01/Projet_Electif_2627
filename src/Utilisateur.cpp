#include "Utilisateur.h"

#include <algorithm>
#include <cctype>
#include <utility>

#include "Securite.h"
#include "Stockage.h"

using namespace std;

const string Utilisateur::PREFIXE_QR = "ASVOLLEY:";

string statutVersTexte(Statut statut)
{
    return statut == Statut::Admin ? "admin" : "client";
}

Statut statutDepuisTexte(const string& texte)
{
    return texte == "admin" ? Statut::Admin : Statut::Client;
}

string typeJoueurVersTexte(TypeJoueur type)
{
    return type == TypeJoueur::Competition ? "competition" : "loisir";
}

TypeJoueur typeJoueurDepuisTexte(const string& texte)
{
    return texte == "competition" ? TypeJoueur::Competition : TypeJoueur::Loisir;
}

// ---------------------------------------------------------------- Utilisateur

Utilisateur::Utilisateur(int id, string numeroLicence, string nom, string prenom,
                         string filiere, Statut statut, string qrToken, bool compteActive,
                         TypeJoueur typeDeclare, bool dansUneEquipe)
    : m_id(id),
      m_numeroLicence(std::move(numeroLicence)),
      m_nom(std::move(nom)),
      m_prenom(std::move(prenom)),
      m_filiere(std::move(filiere)),
      m_statut(statut),
      m_qrToken(std::move(qrToken)),
      m_compteActive(compteActive),
      m_typeDeclare(typeDeclare),
      m_dansUneEquipe(dansUneEquipe)
{
}

TypeJoueur Utilisateur::typeJoueur() const
{
    return (m_typeDeclare == TypeJoueur::Competition || m_dansUneEquipe) ? TypeJoueur::Competition
                                                                         : TypeJoueur::Loisir;
}

string Utilisateur::nomComplet() const
{
    if (m_prenom.empty() && m_nom.empty()) {
        return "licence " + m_numeroLicence;
    }
    return m_prenom + " " + m_nom;
}

string Utilisateur::contenuQrCode() const
{
    return PREFIXE_QR + m_qrToken;
}

// --------------------------------------------------------- UtilisateurManager

namespace {

void verifierMotDePasse(const string& motDePasse)
{
    if (motDePasse.size() < UtilisateurManager::LONGUEUR_MIN_MOT_DE_PASSE) {
        throw DonneeInvalide("Le mot de passe doit faire au moins "
                             + to_string(UtilisateurManager::LONGUEUR_MIN_MOT_DE_PASSE) + " caracteres.");
    }
}

string enMinuscules(string texte)
{
    transform(texte.begin(), texte.end(), texte.begin(),
              [](unsigned char c) { return static_cast<char>(tolower(c)); });
    return texte;
}

}

UtilisateurManager::UtilisateurManager(Stockage& stockage) : Manager(stockage) {}

Utilisateur UtilisateurManager::depuisFiche(const FicheUtilisateur& fiche) const
{
    return Utilisateur(fiche.id, fiche.numeroLicence, fiche.nom, fiche.prenom, fiche.filiere, fiche.statut,
                       fiche.qrToken, !fiche.motDePasse.empty(), fiche.typeJoueur,
                       m_stockage.estDansUneEquipe(fiche.id));
}

bool UtilisateurManager::existeUnAdmin()
{
    const auto& utilisateurs = m_stockage.utilisateurs();
    return any_of(utilisateurs.begin(), utilisateurs.end(),
                  [](const FicheUtilisateur& u) { return u.statut == Statut::Admin; });
}

optional<Utilisateur> UtilisateurManager::creerPremierAdmin(const string& numeroLicence, const string& motDePasse,
                                                            const string& nom, const string& prenom,
                                                            const string& filiere)
{
    verifierMotDePasse(motDePasse);
    if (existeUnAdmin()) {
        throw DonneeInvalide("Un compte admin existe deja : demandez-lui de vous donner les droits.");
    }
    if (m_stockage.utilisateurParLicence(numeroLicence)) {
        return nullopt;
    }

    FicheUtilisateur fiche;
    fiche.id = Stockage::nouvelId(m_stockage.utilisateurs());
    fiche.numeroLicence = numeroLicence;
    fiche.nom = nom;
    fiche.prenom = prenom;
    fiche.filiere = filiere;
    fiche.statut = Statut::Admin;
    fiche.qrToken = Securite::jetonAleatoire(16);
    fiche.motDePasse = Securite::hacherMotDePasse(motDePasse);
    m_stockage.utilisateurs().push_back(fiche);
    m_stockage.sauvegarder();
    return depuisFiche(fiche);
}

ResultatImport UtilisateurManager::importerJoueurs(const Utilisateur& auteur, const vector<JoueurImporte>& joueurs)
{
    exigerAdmin(auteur, "importer la liste des joueurs");

    ResultatImport resultat;
    for (const JoueurImporte& joueur : joueurs) {
        FicheUtilisateur* existant = m_stockage.utilisateurParLicence(joueur.numeroLicence);
        if (existant) {
            existant->nom = joueur.nom;
            existant->prenom = joueur.prenom;
            if (!joueur.filiere.empty()) {
                existant->filiere = joueur.filiere;
            }
            if (!joueur.typeJoueur.empty()) {
                existant->typeJoueur = typeJoueurDepuisTexte(joueur.typeJoueur);
            }
            ++resultat.misAJour;
            continue;
        }

        FicheUtilisateur fiche;
        fiche.id = Stockage::nouvelId(m_stockage.utilisateurs());
        fiche.numeroLicence = joueur.numeroLicence;
        fiche.nom = joueur.nom;
        fiche.prenom = joueur.prenom;
        fiche.filiere = joueur.filiere;
        fiche.qrToken = Securite::jetonAleatoire(16);
        fiche.typeJoueur = typeJoueurDepuisTexte(joueur.typeJoueur);
        m_stockage.utilisateurs().push_back(fiche);
        ++resultat.ajoutes;
    }
    m_stockage.sauvegarder();
    return resultat;
}

EtatCompte UtilisateurManager::etatCompte(const string& numeroLicence)
{
    const FicheUtilisateur* fiche = m_stockage.utilisateurParLicence(numeroLicence);
    if (!fiche) {
        return EtatCompte::LicenceInconnue;
    }
    return fiche->motDePasse.empty() ? EtatCompte::AActiver : EtatCompte::DejaActive;
}

optional<Utilisateur> UtilisateurManager::activerCompte(const string& numeroLicence, const string& motDePasse)
{
    verifierMotDePasse(motDePasse);

    FicheUtilisateur* fiche = m_stockage.utilisateurParLicence(numeroLicence);
    if (!fiche || !fiche->motDePasse.empty()) {
        return nullopt;
    }
    fiche->motDePasse = Securite::hacherMotDePasse(motDePasse);
    m_stockage.sauvegarder();
    return depuisFiche(*fiche);
}

void UtilisateurManager::reinitialiserMotDePasse(const Utilisateur& auteur, int utilisateurId)
{
    exigerAdmin(auteur, "reinitialiser un mot de passe");

    FicheUtilisateur* fiche = m_stockage.utilisateur(utilisateurId);
    if (!fiche) {
        throw DonneeInvalide("Ce membre n'existe pas.");
    }
    fiche->motDePasse.clear();
    m_stockage.sauvegarder();
}

optional<Utilisateur> UtilisateurManager::connecter(const string& numeroLicence, const string& motDePasse)
{
    const FicheUtilisateur* fiche = m_stockage.utilisateurParLicence(numeroLicence);
    if (!fiche || fiche->motDePasse.empty() || !Securite::verifierMotDePasse(motDePasse, fiche->motDePasse)) {
        return nullopt;
    }
    return depuisFiche(*fiche);
}

vector<Utilisateur> UtilisateurManager::tous()
{
    vector<FicheUtilisateur> fiches = m_stockage.utilisateurs();
    sort(fiches.begin(), fiches.end(), [](const FicheUtilisateur& a, const FicheUtilisateur& b) {
        const string nomA = enMinuscules(a.nom), nomB = enMinuscules(b.nom);
        return nomA != nomB ? nomA < nomB : enMinuscules(a.prenom) < enMinuscules(b.prenom);
    });

    vector<Utilisateur> utilisateurs;
    for (const FicheUtilisateur& fiche : fiches) {
        utilisateurs.push_back(depuisFiche(fiche));
    }
    return utilisateurs;
}

optional<Utilisateur> UtilisateurManager::parId(int id)
{
    const FicheUtilisateur* fiche = m_stockage.utilisateur(id);
    if (!fiche) {
        return nullopt;
    }
    return depuisFiche(*fiche);
}

optional<Utilisateur> UtilisateurManager::parContenuQrCode(const string& contenuQr)
{
    const string& prefixe = Utilisateur::PREFIXE_QR;
    if (contenuQr.rfind(prefixe, 0) != 0) {
        return nullopt;
    }
    const string token = contenuQr.substr(prefixe.size());

    for (const FicheUtilisateur& fiche : m_stockage.utilisateurs()) {
        if (!token.empty() && fiche.qrToken == token) {
            return depuisFiche(fiche);
        }
    }
    return nullopt;
}

void UtilisateurManager::changerStatut(const Utilisateur& auteur, int utilisateurId, Statut statut)
{
    exigerAdmin(auteur, "changer le statut d'un membre");
    if (utilisateurId == auteur.getId() && statut != Statut::Admin) {
        throw DonneeInvalide("Vous ne pouvez pas retirer vos propres droits admin.");
    }

    FicheUtilisateur* fiche = m_stockage.utilisateur(utilisateurId);
    if (!fiche) {
        throw DonneeInvalide("Ce membre n'existe pas.");
    }
    fiche->statut = statut;
    m_stockage.sauvegarder();
}

void UtilisateurManager::changerTypeJoueur(const Utilisateur& auteur, int utilisateurId, TypeJoueur type)
{
    exigerAdmin(auteur, "changer le type d'un joueur");

    FicheUtilisateur* fiche = m_stockage.utilisateur(utilisateurId);
    if (!fiche) {
        throw DonneeInvalide("Ce membre n'existe pas.");
    }
    fiche->typeJoueur = type;
    m_stockage.sauvegarder();
}

void UtilisateurManager::supprimer(const Utilisateur& auteur, int utilisateurId)
{
    exigerAdmin(auteur, "supprimer un compte");
    if (utilisateurId == auteur.getId()) {
        throw DonneeInvalide("Vous ne pouvez pas supprimer votre propre compte.");
    }

    auto& utilisateurs = m_stockage.utilisateurs();
    utilisateurs.erase(remove_if(utilisateurs.begin(), utilisateurs.end(),
                                 [utilisateurId](const FicheUtilisateur& u) { return u.id == utilisateurId; }),
                       utilisateurs.end());

    for (FicheEquipe& equipe : m_stockage.equipes()) {
        equipe.membres.erase(remove(equipe.membres.begin(), equipe.membres.end(), utilisateurId),
                             equipe.membres.end());
    }
    for (FicheEntrainement& seance : m_stockage.entrainements()) {
        seance.inscrits.erase(remove(seance.inscrits.begin(), seance.inscrits.end(), utilisateurId),
                              seance.inscrits.end());
        seance.presences.erase(remove_if(seance.presences.begin(), seance.presences.end(),
                                         [utilisateurId](const FichePresence& p) {
                                             return p.utilisateurId == utilisateurId;
                                         }),
                               seance.presences.end());
    }
    m_stockage.sauvegarder();
}
