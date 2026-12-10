#include "Db.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <system_error>

namespace db {

namespace {

std::string sansEspaces(const std::string& texte)
{
    const auto debut = texte.find_first_not_of(" \t\r\n");
    if (debut == std::string::npos) {
        return "";
    }
    const auto fin = texte.find_last_not_of(" \t\r\n");
    return texte.substr(debut, fin - debut + 1);
}

// Cherche la ligne DATABASE_URL=... dans un fichier .env.
// Accepte : guillemets simples ou doubles, prefixe "export ", fins de ligne Windows,
// BOM UTF-8 en debut de fichier, lignes de commentaire commencant par #.
std::string lireDansFichierEnv(const std::filesystem::path& chemin)
{
    std::ifstream fichier(chemin);
    std::string ligne;
    bool premiereLigne = true;
    while (std::getline(fichier, ligne)) {
        if (premiereLigne && ligne.rfind("\xEF\xBB\xBF", 0) == 0) {
            ligne.erase(0, 3);
        }
        premiereLigne = false;

        ligne = sansEspaces(ligne);
        if (ligne.empty() || ligne[0] == '#') {
            continue;
        }
        if (ligne.rfind("export ", 0) == 0) {
            ligne = sansEspaces(ligne.substr(7));
        }
        const auto egal = ligne.find('=');
        if (egal == std::string::npos || sansEspaces(ligne.substr(0, egal)) != "DATABASE_URL") {
            continue;
        }
        std::string valeur = sansEspaces(ligne.substr(egal + 1));
        if (valeur.size() >= 2 && (valeur.front() == '"' || valeur.front() == '\'')
            && valeur.back() == valeur.front()) {
            valeur = valeur.substr(1, valeur.size() - 2);
        }
        return valeur;
    }
    return "";
}

// Cherche un fichier .env dans le dossier courant puis dans les dossiers parents
// (le programme est souvent lance depuis build/Debug, le .env est a la racine du projet).
std::string chercherFichierEnv()
{
    std::error_code erreur;
    std::filesystem::path dossier = std::filesystem::current_path(erreur);
    if (erreur) {
        return "";
    }
    for (int niveau = 0; niveau < 6; ++niveau) {
        const auto candidat = dossier / ".env";
        if (std::filesystem::is_regular_file(candidat, erreur)) {
            const std::string url = lireDansFichierEnv(candidat);
            if (!url.empty()) {
                return url;
            }
        }
        if (!dossier.has_parent_path() || dossier.parent_path() == dossier) {
            break;
        }
        dossier = dossier.parent_path();
    }
    return "";
}

} // namespace

std::string connectionStringFromEnv()
{
    const char* url = std::getenv("DATABASE_URL");
    if (url != nullptr && !std::string(url).empty()) {
        return url;
    }

    const std::string depuisFichier = chercherFichierEnv();
    if (!depuisFichier.empty()) {
        return depuisFichier;
    }

    throw std::runtime_error(
        "L'adresse de la base (DATABASE_URL) est introuvable.\n"
        "Solution 1 : creer un fichier .env a la racine du projet contenant la ligne\n"
        "             DATABASE_URL=postgresql://user:motdepasse@hote/base?sslmode=require\n"
        "Solution 2 (PowerShell) : $env:DATABASE_URL=\"postgresql://user:motdepasse@hote/base?sslmode=require\"\n"
        "Solution 2 (bash)       : export DATABASE_URL=\"postgresql://user:motdepasse@hote/base?sslmode=require\"");
}

} // namespace db
