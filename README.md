# AS Volley – INSA Strasbourg

Projet électif C++ : application console de gestion de la section volley de l'INSA Strasbourg.

**Auteurs :** (à compléter)

## Présentation

Le programme permet de gérer le club depuis le terminal :

- **Membres** : import de la liste des joueurs depuis un fichier CSV exporté d'Excel, création du
  compte à la première connexion avec le numéro de licence, mots de passe chiffrés (bcrypt).
- **Équipes** : création, composition, photo de l'équipe enregistrée dans la base de données.
- **Entraînements** : inscriptions avec un nombre de places limité, semaines A et B
  (priorité aux joueurs loisirs ou séances réservées aux joueurs compétition).
- **Présences par QR code** : chaque joueur possède un QR code personnel ; au début de la séance,
  le responsable le scanne et le programme affiche la liste des présents, nom par nom.
- **Matchs** : compétitions CFE et ACAD, adversaire, score détaillé set par set.

Deux niveaux de droits : les **administrateurs** (responsables du club) gèrent tout, les **joueurs**
consultent et s'inscrivent aux séances.

## Conception orientée objet

| Classe | Rôle |
|---|---|
| `Utilisateur` / `UtilisateurManager` | membre du club (licence, nom, filière, statut, type de joueur, QR code) et opérations sur les comptes |
| `Equipe` / `EquipeManager` | équipe, ses joueurs et sa photo |
| `Entrainement` / `EntrainementManager` | séance, règles d'inscription, inscriptions et présences |
| `Match` / `MatchManager` | match, type de compétition, score par set (`ScoreSet`) |
| `Manager` | classe mère des managers : accès à la base et vérification des droits administrateur |
| `ListeJoueurs` | lecture du fichier CSV des joueurs (séparateur, encodage, colonnes) |
| `QrCode` | dessin des QR codes dans la console et export en image SVG |
| `Application` | interface console : menus et saisies |
| `Init` | création des tables au démarrage |

- Les objets métier (`Utilisateur`, `Equipe`, `Entrainement`, `Match`) contiennent les données
  et les règles propres à chaque objet (par exemple `Entrainement::raisonRefusInscription`).
- Les classes `*Manager` héritent de `Manager` et regroupent les accès à la base de données.
  Les droits sont vérifiés à cet endroit (`exigerAdmin`) et non dans les menus.
- Les erreurs passent par des exceptions dédiées : `AccesRefuse` et `DonneeInvalide`.

## Fichiers

```
CMakeLists.txt          compilation
vcpkg.json              dépendances (Windows)
include/                déclarations des classes (.h)
src/                    implémentation (.cpp), main.cpp = point d'entrée
exemple/                liste de joueurs fictifs pour tester l'import
.env.exemple            modèle du fichier de configuration de la base
```

## Prérequis

- Un compilateur C++17 et CMake 3.20 ou plus récent.
- Les bibliothèques **libpqxx** (accès à PostgreSQL) et **qrcodegen** de Nayuki (QR codes) :
  - Windows : installées automatiquement par **vcpkg** grâce au fichier `vcpkg.json` ;
  - Ubuntu / Debian : `sudo apt install libpqxx-dev libqrcodegencpp-dev cmake g++`.
- Une base de données **PostgreSQL**, au choix :
  - gratuite en ligne sur neon.tech (créer un projet, puis copier l'adresse de connexion) ;
  - ou installée sur l'ordinateur (`sudo apt install postgresql`).

Le programme crée lui-même toutes les tables au premier lancement.

## Compilation et lancement

1. Copier `.env.exemple` en `.env` à la racine du projet, puis y mettre l'adresse de la base :
   ```
   DATABASE_URL=postgresql://utilisateur:motdepasse@hote/base?sslmode=require
   ```
   (pour une base locale : `postgresql://utilisateur:motdepasse@localhost/base`)
2. Compiler :
   ```
   cmake -S . -B build
   cmake --build build
   ```
   Sous Windows avec vcpkg, ajouter au premier appel :
   `-DCMAKE_TOOLCHAIN_FILE=<dossier de vcpkg>/scripts/buildsystems/vcpkg.cmake`.
3. Lancer `build/app` (sous Windows : `build\Debug\app.exe`).
   Avec VS Code, la configuration **Lancer AS Volley** compile puis lance le programme.

## Scénario de test

1. Au premier lancement, choisir **Créer le compte administrateur du club**, puis se connecter.
2. **Membres du club > Importer la liste des joueurs** : indiquer le chemin de
   `exemple/joueurs_exemple.csv` (8 joueurs fictifs).
3. **Entraînements > Créer un entraînement** (date au format `AAAA-MM-JJ HH:MM`).
4. Se déconnecter, puis se connecter avec la licence `1000001` : à la première connexion,
   le joueur choisit son mot de passe. S'inscrire à l'entraînement, puis afficher son QR code
   (**Mon profil et mon QR code**) et noter le code affiché sous l'image (`ASVOLLEY:...`).
5. Se reconnecter en administrateur : **Entraînements > Scanner les QR codes**, saisir ce code
   (ou scanner l'image avec une douchette ou une application de scan). La liste des présents s'affiche.
6. **Équipes > Créer une équipe** (choisir quelques joueurs), puis **Matchs > Créer un match**
   et **Saisir le score d'un match** (sets au format `25-20`).

## Règles d'inscription aux séances

- Chaque séance a un nombre de places (50 par défaut, modifiable). Une fois la séance complète,
  seuls les administrateurs peuvent encore ajouter des joueurs.
- Type de séance, choisi par l'administrateur :
  - **Ouverte à tous** ;
  - **Semaine A** : les joueurs loisirs s'inscrivent dès la création ; les joueurs compétition
    seulement 48 h avant la séance ;
  - **Semaine B** : réservée aux joueurs compétition.
- Un joueur est considéré « compétition » si la colonne `Type` du fichier l'indique
  ou s'il fait partie d'une équipe.
- Plusieurs administrateurs peuvent scanner en même temps, et des joueurs qui s'inscrivent
  au même moment ne peuvent pas dépasser le nombre de places : la base gère les accès simultanés.

## Import de la liste des joueurs

Dans Excel : *Fichier > Enregistrer sous > CSV (séparateur : point-virgule)* ou *CSV UTF-8*.
La première ligne contient les titres des colonnes : au minimum `Licence` et `Nom`
(`Prenom`, `Filiere` et `Type` sont aussi reconnus, les autres colonnes sont ignorées).
Le fichier peut être réimporté à tout moment : les comptes existants sont conservés.
