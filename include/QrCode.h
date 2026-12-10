#ifndef QRCODE_H_INCLUDED
#define QRCODE_H_INCLUDED

#include <ostream>
#include <string>

class QrCode {
public:
    static bool disponible();

    static void afficher(const std::string& texte, std::ostream& sortie);

    static std::string svg(const std::string& texte);

    static bool exporterSvg(const std::string& texte, const std::string& cheminFichier);
};

#endif
