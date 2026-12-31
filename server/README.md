# The server with bots

This is the official server of [Double Dash Deluxe](https://github.com/doubledashdeluxe/ddd) at the commit written in `rush-hour.py`, plus [bots.patch](bots.patch). The protocol is unchanged: players need nothing but DDD 1.0-beta.95.

`python3 rush-hour.py server` downloads the official code, applies the patch, builds it and runs it (UDP port 3549, or `--port`). Its files go to `server/run/`.

**Keep `server/run/run/private-key`.** It is created at the first start, and the public key that your players wrote down comes from it.

## The bots need recordings

A bot follows a lap that somebody really drove. When bots are in the room, the server only runs courses that it has a recording of. With no recording at all, the bots stay on the grid.

Two ways to teach them courses:

- Put replays of DDD (`.gkr`, 60 Hz, Versus) in `server/run/run/bots/`. They are picked up within seconds.
- Or drive: every race played on your server is recorded and teaches its course. Set `bots = 0` while you do it, so that every course can come up.

Recordings are not included here: they belong to the people who drove them.

## Settings

In `server/run/run/ddd-server.conf`, read at startup:

| Setting | Meaning |
|---|---|
| `bots = 6` | bots per worldwide room, 0 to 7. The room stops at 8 karts. |
| `bots_speed = 90` | their speed, in percent of the recordings |
| `bots_items = 1` | lets the bots throw items. Off by default, as it still needs work. |

## Known limits

- The bots still shake a little on the players' screens.
- They do not reliably stop when they get hit.
- Bots join worldwide rooms only, in Versus without teams.
