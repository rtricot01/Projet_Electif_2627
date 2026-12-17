# AS Volley – INSA Strasbourg

Projet électif C++ : application console de gestion de la section volley de l'INSA Strasbourg.

**Auteurs :** (à compléter)

## Présentation

Le programme permet de gérer le club depuis le terminal :

- **Membres** : import de la liste des joueurs depuis un fichier CSV exporté d'Excel, création du
  compte à la première connexion avec le numéro de licence, mots de passe hachés.
- **Équipes** : création, composition, photo de l'équipe.
- **Entraînements** : inscriptions avec un nombre de places limité, semaines A et B
  (priorité aux joueurs loisirs ou séances réservées aux joueurs compétition).
- **Présences par QR code** : chaque joueur possède un QR code personnel ; au début de la séance,
  le responsable le scanne et le programme affiche la liste des présents, nom par nom.
- **Matchs** : compétitions CFE et ACAD, adversaire, score détaillé set par set.

Deux niveaux de droits : les **administrateurs** (responsables du club) gèrent tout, les **joueurs**
consultent et s'inscrivent aux séances.

Aucune installation n'est nécessaire en dehors d'un compilateur : pas de base de données ni de
bibliothèque externe. Les données sont enregistrées dans des fichiers texte.

## Conception orientée objet

| Classe | Rôle |
|---|---|
| `Utilisateur` / `UtilisateurManager` | membre du club (licence, nom, filière, statut, type de joueur, QR code) et opérations sur les comptes |
| `Equipe` / `EquipeManager` | équipe, ses joueurs et sa photo |
| `Entrainement` / `EntrainementManager` | séance, règles d'inscription, inscriptions et présences |
| `Match` / `MatchManager` | match, type de compétition, score par set (`ScoreSet`) |
| `Manager` | classe mère des managers : accès aux données et vérification des droits administrateur |
| `Stockage` | données du club en mémoire, lecture et écriture des fichiers |
| `Securite` | SHA-256, hachage des mots de passe, jetons aléatoires des QR codes |
| `DateHeure` | vérification des dates saisies et calculs d'heures |
| `ListeJoueurs` | lecture du fichier CSV des joueurs (séparateur, encodage, colonnes) |
| `QrCode` | dessin des QR codes dans la console et export en image SVG |
| `Application` | interface console : menus et saisies |

- Les objets métier (`Utilisateur`, `Equipe`, `Entrainement`, `Match`) contiennent les données
  et les règles propres à chaque objet (par exemple `Entrainement::raisonRefusInscription`).
- Les classes `*Manager` héritent de `Manager`. Elles vérifient les droits (`exigerAdmin`) et les
  données, modifient le `Stockage` puis l'enregistrent. Les menus ne contiennent aucune règle.
- Les erreurs passent par des exceptions dédiées : `AccesRefuse`, `DonneeInvalide` et `ErreurStockage`.

## Fichiers

```
CMakeLists.txt          compilation
include/                déclarations des classes (.h)
src/                    implémentation (.cpp), main.cpp = point d'entrée
externe/qrcodegen/      bibliothèque de QR codes de Nayuki (licence MIT), compilée avec le projet
exemple/                liste de joueurs fictifs pour tester l'import
```

## Compilation et lancement

Il faut un compilateur C++17 et CMake 3.20 ou plus récent.

```
cmake -S . -B build
cmake --build build
```

Lancer ensuite `build/app` (sous Windows : `build\Debug\app.exe`), de préférence depuis le dossier
du projet.

### Sous Windows avec VS Code

1. Installer le compilateur : **Visual Studio 2022** (Community) ou les **Build Tools pour Visual Studio 2022**,
   avec la charge de travail **Développement Desktop en C++**.
2. Installer **CMake** depuis cmake.org (fichier `.msi`) en cochant
   **Add CMake to the system PATH**.
3. Fermer puis rouvrir VS Code, et vérifier dans un terminal que `cmake --version` répond.
4. Dans VS Code (extension **C/C++** de Microsoft installée), ouvrir le dossier du projet puis lancer
   la configuration **Lancer AS Volley** (F5) : CMake prépare le dossier `build`, compile, puis lance
   le programme. `Ctrl+Maj+B` compile seulement.

## Données

Au premier lancement, le programme crée un dossier `donnees/` dans le dossier courant
(son emplacement exact est affiché au démarrage). On peut choisir un autre dossier en le donnant
en argument : `app chemin/vers/dossier`.

| Fichier | Contenu |
|---|---|
| `utilisateurs.txt` | membres du club |
| `equipes.txt` | équipes et numéros de leurs joueurs |
| `entrainements.txt` | séances, inscrits et présences (avec l'heure du scan) |
| `matchs.txt` | matchs et scores des sets |
| `photos/` | photos des équipes |

Ce sont des fichiers texte (une ligne par élément, colonnes séparées par des tabulations) que l'on
peut ouvrir avec un éditeur. Chaque modification est enregistrée aussitôt ; les fichiers sont
d'abord écrits à côté puis renommés, pour ne pas les abîmer en cas de coupure.
Pour repartir de zéro, il suffit de supprimer le dossier `donnees/`.

Les mots de passe ne sont jamais enregistrés en clair : le fichier contient un sel aléatoire et
le résultat de 20 000 applications de SHA-256.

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
7. Quitter et relancer le programme : toutes les données sont conservées.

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
- On ne peut plus s'inscrire à une séance qui a commencé.

## Import de la liste des joueurs

Dans Excel : *Fichier > Enregistrer sous > CSV (séparateur : point-virgule)* ou *CSV UTF-8*.
La première ligne contient les titres des colonnes : au minimum `Licence` et `Nom`
(`Prenom`, `Filiere` et `Type` sont aussi reconnus, les autres colonnes sont ignorées).
Le fichier peut être réimporté à tout moment : les comptes existants sont conservés.
