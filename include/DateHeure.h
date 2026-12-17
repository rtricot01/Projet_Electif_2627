#ifndef DATEHEURE_H_INCLUDED
#define DATEHEURE_H_INCLUDED

#include <ctime>
#include <optional>
#include <string>

class DateHeure {
public:
    static const std::string MESSAGE_FORMAT;

    static std::optional<std::string> normaliser(const std::string& saisie);
    static std::string normaliserOuErreur(const std::string& saisie);

    static std::time_t versTemps(const std::string& dateHeure);
    static std::string formater(std::time_t temps, const char* format);
    static std::string maintenant();
};

#endif
