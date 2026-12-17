#include "Manager.h"

#include "Utilisateur.h"

AccesRefuse::AccesRefuse(const std::string& action)
    : std::runtime_error("Acces refuse : seul un admin peut " + action + ".")
{
}

Manager::Manager(Stockage& stockage) : m_stockage(stockage) {}

void Manager::exigerAdmin(const Utilisateur& auteur, const std::string& action)
{
    if (!auteur.estAdmin()) {
        throw AccesRefuse(action);
    }
}
