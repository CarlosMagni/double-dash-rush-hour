# The server with bots

This is a **modified version** of the server of [Double Dash Deluxe](https://github.com/doubledashdeluxe/ddd), changed by CarlosMagni in December 2026: the official code at the commit written in `rush-hour.py`, plus [bots.patch](bots.patch). The protocol is unchanged, so players need nothing but DDD 1.0-beta.95.

Its licence, the AGPL, asks you to offer the source to the people who connect. The welcome message in `ddd-server.conf` does it: keep the link.

`python3 rush-hour.py server` downloads the official code, applies the patch, builds it and runs it (UDP port 3549, or `--port`). It builds in `server/build/` and keeps its files in `server/run/`.

**Keep `server/run/run/private-key`.** It is created at the first start, and the public key that your players wrote down comes from it.

## The bots need recordings

A bot follows a race that somebody really drove. When nobody votes for a course that it knows, the server picks a known one. If an unknown course wins the vote, or if there is no recording at all, the bots stay on the grid.

Two ways to teach them courses:

- Put replays of DDD (`.gkr`, 60 Hz, Versus) in `server/run/run/bots/`. They are picked up within seconds.
- Or drive: with `bots = 0`, at least two players race in Versus at 60 Hz and finish. Then set `bots = 6` again and restart the server, which learns from those races.

Recordings are not included here: they belong to the people who drove them.

## Settings

In `server/run/run/ddd-server.conf`, read at startup:

| Setting | Meaning |
|---|---|
| `bots = 6` | bots per worldwide room, 0 to 7. The room stops at 8 karts. |
| `bots_speed = 90` | their speed, from 50 to 110 percent of the recordings |
| `bots_items = 1` | lets the bots throw items. Off by default, as it still needs work. |

## Known limits

- The bots still shake a little on the players' screens.
- They do not reliably stop when they get hit.
- Bots join worldwide rooms only, in Versus without teams.
