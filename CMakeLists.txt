cmake_minimum_required(VERSION 3.20)
project(AS_Volley_Project CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------- QR codes (Nayuki, licence MIT)

add_library(qrcodegen STATIC externe/qrcodegen/qrcodegen.cpp)
target_include_directories(qrcodegen PUBLIC externe/qrcodegen)

# ---------------------------------------------------------------- coeur commun

add_library(asvolley_core STATIC
    src/Stockage.cpp
    src/Securite.cpp
    src/DateHeure.cpp
    src/Manager.cpp
    src/Utilisateur.cpp
    src/ListeJoueurs.cpp
    src/Equipe.cpp
    src/Entrainement.cpp
    src/Match.cpp
    src/QrCode.cpp
)
target_include_directories(asvolley_core PUBLIC include)
target_link_libraries(asvolley_core PUBLIC qrcodegen)

if(MSVC)
    target_compile_options(asvolley_core PUBLIC /utf-8)
endif()

# ---------------------------------------------------------------- programme console

add_executable(app src/main.cpp src/Application.cpp)
target_link_libraries(app PRIVATE asvolley_core)
