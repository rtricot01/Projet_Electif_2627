#ifndef SECURITE_H_INCLUDED
#define SECURITE_H_INCLUDED

#include <cstddef>
#include <string>

class Securite {
public:
    static constexpr int ITERATIONS = 20000;

    static std::string sha256(const std::string& donnees);
    static std::string enHexadecimal(const std::string& octets);
    static std::string octetsAleatoires(std::size_t nombre);
    static std::string jetonAleatoire(std::size_t nombreOctets);

    static std::string hacherMotDePasse(const std::string& motDePasse);
    static bool verifierMotDePasse(const std::string& motDePasse, const std::string& empreinte);

private:
    static std::string deriver(const std::string& motDePasse, const std::string& sel, int iterations);
    static bool egauxEnTempsConstant(const std::string& a, const std::string& b);
};

#endif
