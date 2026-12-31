# Double Dash Rush Hour

**100 karts in the same race, in a 2003 GameCube game built for 8.**

![100 karts on the grid of Luigi Circuit](docs/images/grid-100-karts.jpg)

*Mario Kart: Double Dash!!* has its 8 karts hard-coded in about 1,700 places. Rush Hour changes none of them. It makes the game run **up to 13 races at once on the same track, and welds them into one**.

- **100 real karts.** Each one has the game's own physics and AI. They bump into you, throw shells, and count in your position, on the minimap and in the results.
- **Alone or on a split screen.** Choose from 8 to 100 karts in the game's own menu.
- **Online with friends.** Bots fill the room up to 8 karts, on a network protocol that knows nothing about bots. More karts are [in progress](#status).

```bash
python3 rush-hour.py solo "your game.iso"     # your European disc, and Dolphin
```

![Results of a race with 24 karts](docs/images/results-24-karts.jpg)

*[Version française](README.fr.md) · [How it works](docs/how-it-works.md)*

## One mod, two ways to play

|  | Solo and split screen | Online |
|---|---|---|
| **You play** | the original game, in Dolphin | [Double Dash Deluxe](https://mkdd.org/wiki/Double_Dash_Deluxe) (DDD), in Dolphin |
| **Rush Hour adds** | up to 92 karts driven by the game's own AI | a server that fills the room with bots, up to 8 karts |
| **How many karts** | 8 to 100, chosen on the cup screen | 8 for now, more [in progress](#status) |
| **You need** | your European disc | DDD 1.0-beta.95, a community mod that adds online play |
| **Command** | `rush-hour.py solo` | `rush-hour.py server`, for the host only |

Online, only the host needs this repository: your friends just use DDD. The extra karts can also go [inside DDD](#more-karts-inside-ddd), for its offline races.

## Play solo or on a split screen

Download this repository and open a terminal in its folder. You need [Dolphin](https://dolphin-emu.org), Python 3.9 or later, [uv](https://docs.astral.sh/uv/) and **your own copy of the European game** (GM4P01), as an `.iso` or as a folder extracted by Dolphin.

```bash
python3 rush-hour.py solo "path/to/your game.iso"
```

This builds the mod, then starts the game. It takes about 1.5 GB of disk space, mostly for the compiler and a copy of the game. Your disc is only read, never changed, and the next times you can leave its path out.

In Grand Prix, on the cup screen, push the **C stick or the D-pad left or right** to choose the number of karts: 8, 12, 16, 20, 24, 32, 48, 64 or 100. It starts at 12. With 8, you get the original game.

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

**3. Play.** Choose the server, then a worldwide room, in Versus without teams. There are six bots by default, so two players make 8 karts.

## More karts inside DDD

This is optional, and separate from the bots. It adds the extra karts, up to 80, to the offline Grand Prix of DDD. Online, it stays asleep. Give the folder that holds its `boot.dol`:

```bash
python3 rush-hour.py online "path/to/Double Dash Deluxe" "path/to/your game.iso"
python3 rush-hour.py online "path/to/Double Dash Deluxe" --undo   # back to the original
```

Beyond about 40 karts, raise the emulated processor speed in Dolphin yourself (Config, Advanced, Clock Override).

## Status

| | Solo, split screen | DDD, offline | DDD, online |
|---|---|---|---|
| Extra karts that race and bump into you | yes, 100 | yes, tested up to 48 | in progress |
| Extra karts hit by items, throwing shells and bananas | yes | yes | in progress |
| Your position beyond 8th, heads on the minimap | yes | yes | in progress |
| Results with every kart | yes | yes | in progress |
| Bots that fill the room up to 8 | | | yes |
| Bots that stop when you hit them | | | not reliable yet |

Known limits:

- Only the European version (GM4P01), and only in Dolphin. A real GameCube has neither the memory nor the speed.
- Speed: `solo` makes the emulated processor faster by itself. With graphics turned off, full speed was measured up to 64 karts. 100 karts slow down.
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
