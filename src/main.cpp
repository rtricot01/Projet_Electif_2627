#include <filesystem>
#include <iostream>
#include <string>

#include "Application.h"
#include "Stockage.h"

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

int main(int argc, char* argv[])
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    const filesystem::path dossier = argc > 1 ? filesystem::path(argv[1]) : filesystem::path("donnees");

    try {
        Stockage stockage(filesystem::absolute(dossier));
        stockage.charger();
        cout << "Donnees du club : " << stockage.dossier().string() << '\n';

        Application application(stockage);
        application.lancer();
    } catch (const exception& e) {
        cerr << "Erreur critique : " << e.what() << '\n';
        return 1;
    }

    return 0;
}
