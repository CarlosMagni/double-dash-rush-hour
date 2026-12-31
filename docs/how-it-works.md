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
| `douze.c`, `douze.h` | creates the packs, swaps the pointers, bumps between packs, ranks everybody (*douze* means twelve: the first goal was 12 karts) |
| `objets.c` | items that hit the added karts, and the shells and bananas they throw |
| `nombre.c` | starting grid that follows the track, memory, speed measurements |
| `chiffres.c` | positions beyond 8th: the shapes come from the digits of your disc, 9 is an upside-down 6 and 0 is drawn |
| `carte.c` | heads on the minimap |
| `choix.c` | number of karts on the cup screen |
| `classement.c` | results page with every kart |
| `enligne.c` | what changes inside Double Dash Deluxe |

The comments in the code are in French for now.

## Building without the original tools

`game/tools/build_solo.py` compiles the C code with Zig's C compiler for PowerPC, adds it to the program of the game, then redirects a few dozen instructions to it. Each redirection is written next to its function:

```c
//@bl 0x80188bdc avantUpdate      replaces the call at this address by a call to avantUpdate
```

The game normally gets 24 MB of memory. Each added kart takes about 320 KB, so the emulated console gets 64 MB, a setting that Dolphin offers.

## Inside Double Dash Deluxe

DDD checks that your disc is untouched, so nothing can be changed there. `game/tools/build_online.py` works on a copy of its `boot.dol` instead. Half of the added code, and all the data of the added karts, go to the second memory of the Wii, which has room to spare.

In an online room, the mod does not create any pack: the game runs exactly the way DDD wants.

## Bots online

In an online race, each player's game decides where its own kart is, and the server passes it on. A bot is a player that exists only on the server: it follows a race that somebody really drove, at its own speed and from its own place on the grid. The players' games cannot tell the difference.
