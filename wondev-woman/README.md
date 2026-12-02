# Wondev Woman

- [CodinGame game page](https://www.codingame.com/multiplayer/bot-programming/wondev-woman)
- Public ID `wondev-woman`
- JavaScript bot in `solution.js`

## Gold

The current bot searches both units' moves and pushes. It tracks possible
locations for hidden enemy units from visibility and board changes, then
uses the most likely pair in its tactical search. When every tracked
enemy position is separated from our units by impassable cells, a
single-player beam search plans longer scoring sequences.

The first Gold version, arena submission `41874062`, split four
fresh-seed tests against WonderBoss.

| Test game | Seed | Score |
| --- | --- | --- |
| `932505073` | `156922` | 9–10 |
| `932505106` | `389172` | 6–0 |
| `932505586` | `517310` | 9–10 |
| `932505666` | `884113` | 10–0 |

The second Gold version values build capacity around pairs of elevated
cells, gives the remaining player consecutive search turns when the
other runs out of moves, and limits regular-turn search to 25 ms.
Arena submission `41874609` won four of six replays of ranked losses
with the original opponents, maps, and seats.

| Ranked loss | Replay | Our replay score |
| --- | --- | --- |
| `932581927` | `932583658` | 30–12 |
| `932580802` | `932583728` | 27–28 |
| `932579423` | `932583949` | 38–37 |
| `932578585` | `932583989` | 15–16 |
| `932573507` | `932584171` | 14–10 |
| `932573506` | `932584189` | 29–24 |

### Gold player benchmark

At 90% ranking progress, submission `41874609` had won 115 of 198
completed battles. It went 1–9 against Munakoiso, 0–4 against Zorg1,
and 2–6 against BeberLeNewbie. Losses occurred in both seats.

An experimental evaluation penalized positions where a push could drop
a unit to lower ground or leave it with few exits. It won 7 of 12
replays in the main panel against six Gold players, up from 4 of 12.
On three additional games, it matched the original at 2 of 3.
Across both panels it recovered seven losses and gave up four wins.
Submission `41874609` remains the arena version.

Submission `41874609` finished at #33 in Gold (#141 overall), with a
rating of 24.22. Further experiments did not improve the balanced
player panels:

| Candidate | Candidate wins | Arena version wins | Notes |
| --- | --- | --- | --- |
| Penalize pushes only when the opponent can act next | 4/10 | 4/10 | Partial panel before quota reset |
| Strong push penalty with faster leaf search | 4/8 | 4/8 | One win came from an opponent timeout |
| Reachable territory estimate with faster leaf search | 4/8 | 4/8 | One opponent timeout win and one bot timeout loss |

The last two candidates used the same eight games against seven Gold
opponents, with four prior wins and four prior losses.

## Wood 2

Each player controls one unit. A turn consists of moving to an adjacent
square and building one level on a square adjacent to the destination.
Every move onto level 3 scores a point, including revisits. Play can
continue with one player after the other runs out of moves.

The bot searches up to five turns with alpha-beta pruning and a 30 ms
search budget. It tracks points earned during the search and evaluates
remaining scoring opportunities, height, and mobility.

Arena submission `41865624` followed wins against MaruBoss in tests
`931908375` (1–0) and `931908507` (6–1).

## Wood 3

The original bot targeted the first climb to level 3, which ends a
Wood 3 game. It beat TreBoss 1–0 in test `931887397` before arena
submission `41865338`.

## Run

Run `node --check wondev-woman/solution.js` from the repository root to
check syntax. In the CodinGame IDE, select JavaScript and run the bot.
