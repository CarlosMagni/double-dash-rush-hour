# How it works

*Mario Kart: Double Dash!!* has 8 karts written everywhere: arrays of 8 pointers, loops up to 8, masks of 8 bits. The object that holds the karts is read in about 1,700 places. Changing them all would mean rewriting the game.

Rush Hour does not touch them. **The game keeps believing in 8 karts, and it is run several times.**

## Packs of 8

The 8 original karts are pack A, left alone. The added karts come in packs of 1 to 8, each with its own copy of what the game uses to run a race: race manager, kart physics, lap counters, drawing data.

At each frame, for each pack:

1. swap the global pointers of the game, so that they point to that pack;
2. call the game's own functions: physics, AI, laps, drawing;
3. put pack A back.

The game's code then drives, animates and draws karts 9 to 100 without knowing it.

```mermaid
flowchart LR
  A["Pack A<br/>karts 1 to 8<br/>original"] --> G["Code of the game<br/>physics, AI, drawing"]
  B["Pack 1<br/>karts 9 to 16"] -->|pointers swapped| G
  C["Pack 2<br/>karts 17 to 24"] -->|pointers swapped| G
  D["..."] -->|pointers swapped| G
```

## What had to be written

Whatever happens *between* packs does not exist in the game, as each pack is alone in its world.

| File in `game/src` | Role |
|---|---|
| `core.c`, `core.h` | creates the packs, swaps the pointers, bumps between packs, ranks everybody |
| `items.c` | items that hit the added karts, and the shells and bananas they throw |
| `grid.c` | starting grid that follows the track, memory, speed measurements |
| `digits.c` | positions beyond 8th: the shapes come from the digits of your disc, 9 is an upside-down 6 and 0 is drawn |
| `minimap.c` | heads on the minimap |
| `cast.c` | who drives what: characters and karts that nobody has yet come first |
| `screen.c`, `menu.c`, `draw.h` | the "how many karts" screen, drawn with the pictures of your disc, and where it opens |
| `standings.c` | results page with every kart |
| `ddd.c` | what changes inside Double Dash Deluxe |
| `vote.c` | online: the number of karts, carried by a spare part of the vote |
| `network.c` | online: keeps the added karts in the same place on every screen |
| `hits.c` | online: tells the server which bot you have just hit |
| `route.h` | a route for the courses made by fans, worked out when the course loads, from the game's AI route and the road |
| `pace.h` | how fast each bot drives, so that the field spreads out |

Each file starts with one line that says what it is for.

## Building without the original tools

`game/tools/build_solo.py` compiles the C code with Zig's C compiler for PowerPC, adds it to the program of the game, then redirects a few dozen instructions to it. Each redirection is written next to its function:

```c
//@bl 0x80188bdc avantUpdate      replaces the call at this address by a call to avantUpdate
```

The game normally gets 24 MB of memory. Each added kart takes about 320 KB, so the emulated console gets 64 MB, a setting that Dolphin offers.

## Inside Double Dash Deluxe

DDD checks that your disc is untouched, so nothing can be changed there. `game/tools/build_online.py` works on a copy of its `boot.dol` instead. Half of the added code, and all the data of the added karts, go to the second memory of the Wii, which has room to spare.

## More than 8 karts online

The protocol of DDD carries 8 karts, no more. So the added karts never travel on the network: each console computes them, and they must end up in the same place everywhere.

```mermaid
flowchart LR
  F["Frame counter of the race<br/>shared by everybody"] --> P["Place of kart 17<br/>on the route, right now"]
  R["Same route<br/>on every console"] --> P
  P --> A["Console A<br/>game physics, pulled to that place"]
  P --> B["Console B<br/>game physics, pulled to that place"]
```

All consoles in a race already share a frame counter. From it, from the course and from the number of a kart, every console finds the same place on the same route. The kart is driven by the game's physics, so it still slides, jumps and gets hit, and it is gently pulled back to its place. Between two games side by side, half of the measurements were within 1 unit and 99 % within 100; two neighbours on the grid are 333 units apart.

The number of karts and the level of the bots are chosen by the first player of the room and travel with the vote, in a byte that DDD already sends. If one player does not have the mod, everybody gets 8 karts.

The routes are in `game/tools/loops.bin`: one smooth lap per course, computed from races of Double Dash Deluxe players, plus the width that karts really use. Positions only, no names. Thanks to them.

## Bots online

In an online race, each player's game decides where its own kart is, and the server passes it on. A bot is a player that exists only on the server: it follows a race that somebody really drove, at its own speed and from its own place on the grid. The players' games cannot tell the difference.
