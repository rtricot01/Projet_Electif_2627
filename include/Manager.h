#ifndef MANAGER_H_INCLUDED
#define MANAGER_H_INCLUDED

#include <stdexcept>
#include <string>

class Stockage;
class Utilisateur;

class AccesRefuse : public std::runtime_error {
public:
    explicit AccesRefuse(const std::string& action);
};

class DonneeInvalide : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class Manager {
protected:
    Stockage& m_stockage;

    static void exigerAdmin(const Utilisateur& auteur, const std::string& action);

public:
    explicit Manager(Stockage& stockage);
    virtual ~Manager() = default;
};

#endif
