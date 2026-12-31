# Double Dash Rush Hour

**100 karts dans la même course, dans un jeu GameCube de 2003 prévu pour 8.**

![100 karts sur la grille de Luigi Circuit](docs/images/grid-100-karts.jpg)

*Mario Kart: Double Dash!!* a ses 8 karts inscrits en dur à environ 1 700 endroits. Rush Hour n'en modifie aucun. Il fait tourner au jeu **jusqu'à 13 courses en même temps sur la même piste, et les soude en une seule**.

- **100 vrais karts.** Chacun a la physique et l'IA du jeu. Ils vous rentrent dedans, lancent des carapaces, et comptent dans votre position, sur la mini-carte et dans le classement.
- **En solo ou en écran partagé.** Choisissez de 8 à 100 karts, dans le menu du jeu.
- **En ligne avec des amis.** Des bots remplissent la salle jusqu'à 8 karts, sur un protocole réseau qui ignore tout des bots. Davantage de karts, c'est [en cours](#où-ça-en-est).

```bash
python3 rush-hour.py solo "votre jeu.iso"     # votre disque européen, et Dolphin
```

![Classement d'une course à 24 karts](docs/images/results-24-karts.jpg)

*[English version](README.md) · [Comment ça marche](docs/how-it-works.md)*

## Un seul mod, deux façons de jouer

|  | Solo et écran partagé | En ligne |
|---|---|---|
| **Vous jouez à** | le jeu d'origine, dans Dolphin | [Double Dash Deluxe](https://mkdd.org/wiki/Double_Dash_Deluxe) (DDD), dans Dolphin |
| **Rush Hour ajoute** | jusqu'à 92 karts conduits par l'IA du jeu | un serveur qui remplit la salle avec des bots, jusqu'à 8 karts |
| **Combien de karts** | de 8 à 100, au choix sur l'écran des coupes | 8 pour l'instant, davantage [en cours](#où-ça-en-est) |
| **Il faut** | votre disque européen | DDD 1.0-beta.95, un mod communautaire qui ajoute le jeu en ligne |
| **Commande** | `rush-hour.py solo` | `rush-hour.py server`, pour l'hôte seulement |

En ligne, seul l'hôte a besoin de ce dépôt : vos amis utilisent simplement DDD. Les karts en plus peuvent aussi aller [dans DDD](#plus-de-karts-dans-ddd), pour ses courses hors ligne.

## Jouer en solo ou en écran partagé

Téléchargez ce dépôt et ouvrez un terminal dans son dossier. Il faut [Dolphin](https://dolphin-emu.org), Python 3.9 ou plus récent, [uv](https://docs.astral.sh/uv/) et **votre propre copie du jeu européen** (GM4P01), en `.iso` ou en dossier extrait par Dolphin.

```bash
python3 rush-hour.py solo "chemin/vers/votre jeu.iso"
```

La commande construit le mod, puis lance le jeu. Il faut environ 1,5 Go de place, surtout pour le compilateur et une copie du jeu. Votre disque est seulement lu, jamais modifié, et les fois suivantes vous pouvez omettre son chemin.

En Grand Prix, sur l'écran des coupes, poussez le **stick C ou la croix à gauche ou à droite** pour choisir le nombre de karts : 8, 12, 16, 20, 24, 32, 48, 64 ou 100. Le départ est à 12. À 8, vous retrouvez le jeu d'origine.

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

**3. Jouez.** Choisissez le serveur, puis une salle mondiale (« worldwide »), en Versus sans équipes. Il y a six bots par défaut : à deux, vous êtes donc 8.

## Plus de karts dans DDD

C'est facultatif, et sans rapport avec les bots. Cela ajoute les karts en plus, jusqu'à 80, au Grand Prix hors ligne de DDD. En ligne, le mod se met en veille. Donnez le dossier qui contient son `boot.dol` :

```bash
python3 rush-hour.py online "chemin/vers/Double Dash Deluxe" "chemin/vers/votre jeu.iso"
python3 rush-hour.py online "chemin/vers/Double Dash Deluxe" --undo   # retour à l'original
```

Au-delà d'environ 40 karts, augmentez vous-même la vitesse du processeur émulé dans Dolphin (Configuration, Avancé).

## Où ça en est

| | Solo, écran partagé | DDD hors ligne | DDD en ligne |
|---|---|---|---|
| Karts en plus qui roulent et vous rentrent dedans | oui, 100 | oui, testé jusqu'à 48 | en cours |
| Karts en plus touchés par les objets, qui lancent carapaces et bananes | oui | oui | en cours |
| Position au-delà de 8, têtes sur la mini-carte | oui | oui | en cours |
| Classement avec tous les karts | oui | oui | en cours |
| Bots qui remplissent la salle jusqu'à 8 | | | oui |
| Bots qui s'arrêtent quand on les tape | | | pas encore fiable |

Limites connues :

- Version européenne seulement (GM4P01), et dans Dolphin seulement. Une vraie GameCube n'a ni la mémoire ni la vitesse.
- Vitesse : `solo` accélère tout seul le processeur émulé. Rendu graphique coupé, la pleine vitesse a été mesurée jusqu'à 64 karts. À 100, le jeu ralentit.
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
