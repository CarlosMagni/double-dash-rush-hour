# Double Dash Rush Hour

**100 karts in the same race, in a 2003 GameCube game built for 8.**

![100 karts on the grid of Luigi Circuit](docs/images/grid-100-karts.jpg)

*Mario Kart: Double Dash!!* has its 8 karts hard-coded in about 1,700 places. Rush Hour changes none of them. It makes the game run **up to 13 races at once on the same track, and welds them into one**.

- **100 real karts.** Each one has the game's own physics and AI. They bump into you, throw shells, and count in your position, on the minimap and in the results.
- **You choose how many**, from 8 to 100, on a screen that feels like part of the game. Alone or on a split screen.
- **Online with friends.** Bots fill the room, on a network protocol that knows nothing about bots. Up to **24 karts in the same online race**, in the same place on every screen.

```bash
python3 rush-hour.py solo "your game.iso"     # your European disc, and Dolphin
```

![The screen that asks how many karts you want](docs/images/choose-karts.jpg)

*[Version française](README.fr.md) · [How it works](docs/how-it-works.md)*

## One mod, two ways to play

|  | Solo and split screen | Online |
|---|---|---|
| **You play** | the original game, in Dolphin | [Double Dash Deluxe](https://mkdd.org/wiki/Double_Dash_Deluxe) (DDD), in Dolphin |
| **Rush Hour adds** | up to 92 karts driven by the game's own AI | a server that fills the room with bots, and 16 more karts |
| **How many karts** | 8 to 100 | 8 to 24 |
| **You need** | your European disc | DDD 1.0-beta.95, a community mod that adds online play |
| **Command** | `rush-hour.py solo` | `rush-hour.py server` for the host, `rush-hour.py online` for each player |

Friends who only have DDD can join too: everybody then plays with 8 karts.

## Play solo or on a split screen

Download this repository and open a terminal in its folder. You need [Dolphin](https://dolphin-emu.org), Python 3.9 or later, [uv](https://docs.astral.sh/uv/) and **your own copy of the European game** (GM4P01), as an `.iso` or as a folder extracted by Dolphin.

```bash
python3 rush-hour.py solo "path/to/your game.iso"
```

This builds the mod, then starts the game. It takes about 1.5 GB of disk space, mostly for the compiler and a copy of the game. Your disc is only read, never changed, and the next times you can leave its path out.

In Grand Prix, once you have picked your characters and your kart, the game asks **how many karts** you want. Push the stick left or right, and hold it to go faster. It starts at 8, which is the original game.

The added karts take the characters and the karts that nobody has yet: 20 different characters on the first 10 karts, and 21 different karts in a race of 21.

![Results of a race with 24 karts](docs/images/results-24-karts.jpg)

## Play online with friends and bots

**1. One of you runs the server.** It needs Python, an up-to-date [Rust](https://rustup.rs) and git, and UDP port 3549 open to the others.

```bash
python3 rush-hour.py server
```

It prints a line with its `Public key`. **The bots need recordings of the courses**, which are not included: [server/README.md](server/README.md) explains how to get them, and the settings.

**2. Every player adds this server** to the SD card that DDD uses (in Dolphin, the emulated Wii SD card), in a file named `ddd/servers/rush-hour.ini`:

```ini
[Config]
servername = Rush Hour
address = the.address.of.the.server:3549
publickey = the public key printed by the server
```

**3. Every player adds the mod** to DDD, to go beyond 8 karts. Give the folder that holds its `boot.dol`:

```bash
python3 rush-hour.py online "path/to/Double Dash Deluxe" "path/to/your game.iso"
python3 rush-hour.py online "path/to/Double Dash Deluxe" --undo   # back to the original
```

**4. Play.** Choose the server, then a worldwide room, in Versus without teams. The bots always complete the room to 8 karts: seven if you are alone, six if you are two. Whoever arrives takes the place of a bot.

### 24 karts online

![24 karts in an online race, seen from the last place](docs/images/online-24-karts.jpg)

The first player of the room chooses the number of karts, from 8 to 24, and how good the bots are; the others go straight to the vote for the course. We play this way on two MacBooks over Wi-Fi.

**Everybody needs the same version of the mod.** If one player has DDD without it, the race simply has 8 karts. If two players have different versions, the added karts will not be in the same place on their screens.

## Courses made by fans

DDD plays [courses made by fans](https://mkdd.org/wiki/List_of_Custom_Tracks), in its ZIP format, from `ddd/courses` on its SD card. With the mod, **they get their bots and their 24 karts too**: the game works out the route by itself from the one its own AI would follow. Offline, press Y on the screen that asks for the number of karts to open them.

Online, every player needs the same courses, and the host gives their routes to the server once:

```bash
uv run --with numpy python game/tools/fan_courses.py fans "folder/of/zips" server/run/run/bots
```

It also says which courses it leaves out, and why: 38 of the 45 that we tried are fine. Nine of them were raced, the others only checked by the tool.

## More karts in the offline races of DDD

With the same mod installed (step 3 above), the offline Grand Prix of DDD takes up to 80 karts.

## Bots and difficulty

With DDD, the screen that asks for the number of karts also sets the bots, with up and down:

![The screen with the number of karts and the level of the bots](docs/images/choose-level.jpg)

| Level | What you race against |
|---|---|
| Original | the game's own AI, offline only |
| Easy, Medium, Hard, Expert | bots that follow the route of good players, at 80, 85, 88 or 90 % of their pace. The best one is at that level, the last ones far behind. Offline, in 150cc only |

It is not linear: 85 is easy, 88 is a real fight, 90 is very hard.

With more than 8 karts, everything counts all of them: items depend on your real position, the blue shell goes for the real leader, and in DDD the cup gives points for your place among everybody.

## Speed

The limit is the emulated console, not your computer. Measured in DDD on a MacBook Air M4, at 3x resolution:

| Karts | Normal | Emulated processor x2 | x3 |
|---|---|---|---|
| 24 | 60 fps | | 60 fps |
| 48 | 55 fps | 60 fps | |
| 80 | 33 fps | 56 fps | 60 fps |

`rush-hour.py solo` sets this by itself. For DDD, do it in Dolphin: Config, Advanced, *Enable Emulated CPU Clock Override*, 300 %. It costs nothing in small races: at 24 karts, the computer works just as much with it as without it.

## Status

| | Solo, split screen | DDD, offline | DDD, online |
|---|---|---|---|
| Karts | 8 to 100 | 8 to 80 | 8 to 24 |
| Extra karts that race, bump into you and get hit | yes | yes | yes |
| Your position beyond 8th, heads on the minimap, results with every kart | yes | yes | yes |
| Bots that always fill the room to 8 | | | yes |
| Bots that stop when you hit them | | | yes, for players who have the mod |

Known limits:

- Only the European version (GM4P01), and only in Dolphin. A real GameCube has neither the memory nor the speed.
- Online, the items of a player hit the added karts on that player's screen; on the others, the kart that was hit keeps going, then everything falls back into place.
- 100 karts, solo only, slow down. With 3 or 4 players on one screen, there are no extra karts.
- The extra karts throw shells and bananas on their own, without picking up item boxes. A star does not knock them over.
- Developed and tested on a Mac. Linux should work, Windows is untested.

## Check that it works

```bash
python3 rush-hour.py test "path/to/your game.iso"
```

This starts a Dolphin that races by itself with 24 karts, and checks that the 16 added ones drive without any invalid memory access. It takes less than a minute, on macOS and Linux.

## How it works

[docs/how-it-works.md](docs/how-it-works.md) explains the trick: the game keeps believing in 8 karts.

## Credits, licence and AI

- [Double Dash Deluxe](https://github.com/doubledashdeluxe/ddd), by Pablo Stebler and its contributors, makes online play possible. Rush Hour is a separate project: please do not report its bugs to them.
- The [decompilation of the game](https://github.com/doldecomp/mkdd) gave the names and the logic of the original functions.
- Most of this code was written with an AI (Claude), then tested in the game.
- Licence: [AGPL-3.0 or later](NOTICE.md), like Double Dash Deluxe.
- This repository contains no file from the game. What it builds on your computer does: **share this repository, not the built files**. *Mario Kart* belongs to Nintendo, which has nothing to do with this project.
