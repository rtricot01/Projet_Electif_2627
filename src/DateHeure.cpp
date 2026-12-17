#include "DateHeure.h"

#include <cstdio>
#include <sstream>

#include "Manager.h"

using namespace std;

const string DateHeure::MESSAGE_FORMAT = "Date invalide. Format attendu : AAAA-MM-JJ HH:MM (ex : 2026-12-03 18:30).";

namespace {

tm heureLocale(time_t temps)
{
    tm resultat{};
#ifdef _WIN32
    localtime_s(&resultat, &temps);
#else
    localtime_r(&temps, &resultat);
#endif
    return resultat;
}

struct Champs {
    int annee = 0, mois = 0, jour = 0, heure = 0, minute = 0;
};

optional<Champs> decouper(const string& texte)
{
    istringstream flux(texte);
    Champs c;
    char tiret1 = 0, tiret2 = 0, deuxPoints = 0;
    if (!(flux >> c.annee >> tiret1 >> c.mois >> tiret2 >> c.jour >> c.heure >> deuxPoints >> c.minute)
        || tiret1 != '-' || tiret2 != '-' || deuxPoints != ':') {
        return nullopt;
    }
    flux >> ws;
    if (!flux.eof()) {
        return nullopt;
    }
    return c;
}

bool anneeBissextile(int annee)
{
    return (annee % 4 == 0 && annee % 100 != 0) || annee % 400 == 0;
}

int joursDansLeMois(int annee, int mois)
{
    static const int jours[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return (mois == 2 && anneeBissextile(annee)) ? 29 : jours[mois - 1];
}

}

optional<string> DateHeure::normaliser(const string& saisie)
{
    const optional<Champs> champs = decouper(saisie);
    if (!champs) {
        return nullopt;
    }
    const auto [annee, mois, jour, heure, minute] = *champs;
    if (annee < 1900 || annee > 9999 || mois < 1 || mois > 12 || jour < 1 || jour > joursDansLeMois(annee, mois)
        || heure < 0 || heure > 23 || minute < 0 || minute > 59) {
        return nullopt;
    }
    char texte[32];
    snprintf(texte, sizeof texte, "%04d-%02d-%02d %02d:%02d", annee, mois, jour, heure, minute);
    return string(texte);
}

string DateHeure::normaliserOuErreur(const string& saisie)
{
    const optional<string> date = normaliser(saisie);
    if (!date) {
        throw DonneeInvalide(MESSAGE_FORMAT);
    }
    return *date;
}

time_t DateHeure::versTemps(const string& dateHeure)
{
    const Champs c = decouper(dateHeure).value_or(Champs{});
    tm champs{};
    champs.tm_year = c.annee - 1900;
    champs.tm_mon = c.mois - 1;
    champs.tm_mday = c.jour;
    champs.tm_hour = c.heure;
    champs.tm_min = c.minute;
    champs.tm_isdst = -1;
    return mktime(&champs);
}

string DateHeure::formater(time_t temps, const char* format)
{
    const tm champs = heureLocale(temps);
    char texte[64];
    strftime(texte, sizeof texte, format, &champs);
    return texte;
}

string DateHeure::maintenant()
{
    return formater(time(nullptr), "%Y-%m-%d %H:%M:%S");
}
