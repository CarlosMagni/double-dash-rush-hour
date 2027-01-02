# Double Dash Rush Hour

**100 karts dans la même course, dans un jeu GameCube de 2003 prévu pour 8.**

![100 karts sur la grille de Luigi Circuit](docs/images/grid-100-karts.jpg)

*Mario Kart: Double Dash!!* a ses 8 karts inscrits en dur à environ 1 700 endroits. Rush Hour n'en modifie aucun. Il fait tourner au jeu **jusqu'à 13 courses en même temps sur la même piste, et les soude en une seule**.

- **100 vrais karts.** Chacun a la physique et l'IA du jeu. Ils vous rentrent dedans, lancent des carapaces, et comptent dans votre position, sur la mini-carte et dans le classement.
- **Vous choisissez combien**, de 8 à 100, sur un écran qui a l'air de faire partie du jeu. En solo ou en écran partagé.
- **En ligne avec des amis.** Des bots remplissent la salle, sur un protocole réseau qui ignore tout des bots. Jusqu'à **24 karts dans la même course en ligne**, au même endroit sur tous les écrans.

```bash
python3 rush-hour.py solo "votre jeu.iso"     # votre disque européen, et Dolphin
```

![L'écran qui demande combien de karts vous voulez](docs/images/choose-karts.jpg)

*[English version](README.md) · [Comment ça marche](docs/how-it-works.md)*

## Un seul mod, deux façons de jouer

|  | Solo et écran partagé | En ligne |
|---|---|---|
| **Vous jouez à** | le jeu d'origine, dans Dolphin | [Double Dash Deluxe](https://mkdd.org/wiki/Double_Dash_Deluxe) (DDD), dans Dolphin |
| **Rush Hour ajoute** | jusqu'à 92 karts conduits par l'IA du jeu | un serveur qui remplit la salle avec des bots, et 16 karts de plus |
| **Combien de karts** | de 8 à 100 | de 8 à 24 |
| **Il faut** | votre disque européen | DDD 1.0-beta.95, un mod communautaire qui ajoute le jeu en ligne |
| **Commande** | `rush-hour.py solo` | `rush-hour.py server` pour l'hôte, `rush-hour.py online` pour chaque joueur |

Les amis qui ont seulement DDD peuvent venir aussi : tout le monde joue alors à 8 karts.

## Jouer en solo ou en écran partagé

Téléchargez ce dépôt et ouvrez un terminal dans son dossier. Il faut [Dolphin](https://dolphin-emu.org), Python 3.9 ou plus récent, [uv](https://docs.astral.sh/uv/) et **votre propre copie du jeu européen** (GM4P01), en `.iso` ou en dossier extrait par Dolphin.

```bash
python3 rush-hour.py solo "chemin/vers/votre jeu.iso"
```

La commande construit le mod, puis lance le jeu. Il faut environ 1,5 Go de place, surtout pour le compilateur et une copie du jeu. Votre disque est seulement lu, jamais modifié, et les fois suivantes vous pouvez omettre son chemin.

En Grand Prix, une fois vos personnages et votre kart choisis, le jeu demande **combien de karts** vous voulez. Poussez le stick à gauche ou à droite, et gardez-le poussé pour aller plus vite. Le départ est à 8, c'est-à-dire le jeu d'origine.

Les karts ajoutés prennent les personnages et les karts que personne n'a encore : 20 personnages différents sur les 10 premiers karts, et 21 karts différents dans une course à 21.

![Classement d'une course à 24 karts](docs/images/results-24-karts.jpg)

## Jouer en ligne avec des amis et des bots

**1. L'un de vous lance le serveur.** Il lui faut Python, [Rust](https://rustup.rs) à jour et git, et le port UDP 3549 ouvert aux autres.

```bash
python3 rush-hour.py server
```

Une ligne affiche sa clé publique (`Public key`). **Les bots ont besoin d'enregistrements des circuits**, qui ne sont pas fournis : [server/README.md](server/README.md) (en anglais) explique comment les obtenir, ainsi que les réglages.

**2. Chaque joueur ajoute ce serveur** sur la carte SD qu'utilise DDD (dans Dolphin, la carte SD émulée de la Wii), dans un fichier nommé `ddd/servers/rush-hour.ini` :

```ini
[Config]
servername = Rush Hour
address = adresse.du.serveur:3549
publickey = la clé publique affichée par le serveur
```

**3. Chaque joueur ajoute le mod** à DDD, pour dépasser 8 karts. Donnez le dossier qui contient son `boot.dol` :

```bash
python3 rush-hour.py online "chemin/vers/Double Dash Deluxe" "chemin/vers/votre jeu.iso"
python3 rush-hour.py online "chemin/vers/Double Dash Deluxe" --undo   # retour à l'original
```

**4. Jouez.** Choisissez le serveur, puis une salle mondiale (« worldwide »), en Versus sans équipes. Les bots complètent toujours la salle à 8 karts : sept si vous êtes seul, six si vous êtes deux. Celui qui arrive prend la place d'un bot.

### 24 karts en ligne

![24 karts dans une course en ligne, vus de la dernière place](docs/images/online-24-karts.jpg)

Le premier joueur de la salle choisit le nombre de karts, de 8 à 24, et le niveau des bots ; les autres passent directement au vote pour le circuit. Nous jouons comme ça sur deux MacBook en Wi-Fi.

**Tout le monde doit avoir la même version du mod.** Si un joueur a DDD sans le mod, la course se fait simplement à 8 karts. Si deux joueurs ont des versions différentes, les karts ajoutés ne seront pas au même endroit sur leurs écrans.

## Circuits de fans

DDD sait lire les [circuits faits par des fans](https://mkdd.org/wiki/List_of_Custom_Tracks), au format ZIP, dans `ddd/courses` sur sa carte SD. Avec le mod, **ils ont aussi leurs bots et leurs 24 karts** : le jeu calcule le trajet tout seul, d'après celui que suivrait sa propre IA. Hors ligne, appuyez sur Y sur l'écran du nombre de karts pour les ouvrir.

En ligne, tous les joueurs doivent avoir les mêmes circuits, et l'hôte donne leurs trajets au serveur, une fois :

```bash
uv run --with numpy python game/tools/fan_courses.py fans "dossier/des/zip" server/run/run/bots
```

La commande dit aussi quels circuits elle écarte, et pourquoi : 38 des 45 que nous avons essayés sont bons. Neuf ont été joués, les autres seulement contrôlés par l'outil.

## Plus de karts dans les courses hors ligne de DDD

Avec le même mod installé (étape 3 ci-dessus), le Grand Prix hors ligne de DDD accepte jusqu'à 80 karts.

## Bots et difficulté

Avec DDD, l'écran qui demande le nombre de karts règle aussi les bots, avec haut et bas :

![L'écran avec le nombre de karts et le niveau des bots](docs/images/choose-level.jpg)

| Niveau | Contre qui vous roulez |
|---|---|
| Original | l'IA du jeu, hors ligne seulement |
| Facile, Moyen, Difficile, Expert | des bots qui suivent le trajet de bons joueurs, à 80, 85, 88 ou 90 % de leur allure. Le meilleur est à ce niveau, les derniers loin derrière. Hors ligne, en 150 cm³ seulement |

Ce n'est pas linéaire : 85 est facile, 88 est une vraie bagarre, 90 est très dur.

Au-delà de 8 karts, tout tient compte de tout le monde : les objets dépendent de votre vraie place, la carapace bleue vise le vrai premier, et dans DDD la coupe donne les points de votre place parmi tous les karts.

## Vitesse

C'est la console émulée qui limite, pas votre ordinateur. Mesuré dans DDD sur un MacBook Air M4, en résolution x3 :

| Karts | Normal | Processeur émulé x2 | x3 |
|---|---|---|---|
| 24 | 60 images/s | | 60 images/s |
| 48 | 55 images/s | 60 images/s | |
| 80 | 33 images/s | 56 images/s | 60 images/s |

`rush-hour.py solo` s'en occupe tout seul. Pour DDD, faites-le dans Dolphin : Configuration, Avancé, forcer la vitesse du processeur émulé, 300 %. Cela ne coûte rien dans les petites courses : à 24 karts, l'ordinateur travaille autant avec que sans.

## Où ça en est

| | Solo, écran partagé | DDD hors ligne | DDD en ligne |
|---|---|---|---|
| Karts | de 8 à 100 | de 8 à 80 | de 8 à 24 |
| Karts en plus qui roulent, vous rentrent dedans et se font toucher | oui | oui | oui |
| Position au-delà de 8, têtes sur la mini-carte, classement avec tous les karts | oui | oui | oui |
| Bots qui complètent toujours la salle à 8 | | | oui |
| Bots qui s'arrêtent quand on les tape | | | oui, pour les joueurs qui ont le mod |

Limites connues :

- Version européenne seulement (GM4P01), et dans Dolphin seulement. Une vraie GameCube n'a ni la mémoire ni la vitesse.
- En ligne, les objets d'un joueur touchent les karts ajoutés sur son écran ; sur les autres, le kart touché continue, puis tout se recale.
- À 100 karts, en solo seulement, le jeu ralentit. À 3 ou 4 joueurs sur le même écran, il n'y a pas de karts en plus.
- Les karts en plus lancent carapaces et bananes tout seuls, sans ramasser de boîtes à objets. Une étoile ne les renverse pas.
- Développé et testé sur Mac. Linux devrait marcher, Windows n'est pas testé.

## Vérifier que tout marche

```bash
python3 rush-hour.py test "chemin/vers/votre jeu.iso"
```

La commande lance un Dolphin qui fait une course tout seul à 24 karts, et vérifie que les 16 karts ajoutés roulent, sans aucun accès mémoire invalide. Il faut moins d'une minute, sur macOS et Linux.

## Comment ça marche

[docs/how-it-works.md](docs/how-it-works.md) (en anglais) explique l'astuce : le jeu croit toujours qu'il n'y a que 8 karts.

## Crédits, licence et IA

- [Double Dash Deluxe](https://github.com/doubledashdeluxe/ddd), de Pablo Stebler et de ses contributeurs, rend le jeu en ligne possible. Rush Hour est un projet séparé : merci de ne pas leur signaler ses bugs.
- La [décompilation du jeu](https://github.com/doldecomp/mkdd) a donné les noms et la logique des fonctions d'origine.
- L'essentiel de ce code a été écrit avec une IA (Claude), puis testé dans le jeu.
- Licence : [AGPL-3.0 ou ultérieure](NOTICE.md), comme Double Dash Deluxe.
- Ce dépôt ne contient aucun fichier du jeu. Ce qu'il fabrique sur votre ordinateur, si : **partagez ce dépôt, pas les fichiers fabriqués**. *Mario Kart* appartient à Nintendo, qui n'a aucun lien avec ce projet.
