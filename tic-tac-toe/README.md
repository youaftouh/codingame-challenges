# Ultimate Tic-Tac-Toe

**Legend achieved on 13 November 2026**, with submission **41702840**.

- Game: https://www.codingame.com/multiplayer/bot-programming/tic-tac-toe
- Public ID: `tic-tac-toe`
- Language: C++17 (`C++` in the API)

## Bot

`solution.cpp` implements Monte Carlo tree search with UCT selection, compact
bitboards, precomputed winning patterns, tactical wins and blocks in rollouts,
tree reuse after both players move, and propagation of proved wins, draws, and losses. Each node records utility for the player
who selected its move. Terminal draws count as half a win. When the main board
has no winning line, the number of won small boards decides the result.

The current search budgets are 850 ms on the first turn and 85 ms afterwards, against
CodinGame's 1000/100 ms limits. Input legal moves provide a final output check.
This version targets Bronze and above, which use the full Ultimate rules.

## Build and check

```sh
c++ -std=c++17 -O3 tic-tac-toe/solution.cpp -o /tmp/uttt-bot
c++ -std=c++17 -O2 tic-tac-toe/tests/rules.cpp -o /tmp/uttt-rules
/tmp/uttt-rules
```

The checks cover coordinate conversion, forced boards, closed-board exclusion,
small-board wins, macro wins, final board-count scoring, and 1000 random complete
games. Live test logs and arena snapshots belong in `records/`.

## Starting point — 12 November 2026

The existing JavaScript entry was Bronze, rank 4552/10148, rating 24.36.
The Bronze boss rating was 28.68. See `records/baseline.json`.
The previous saved IDE code is preserved in `records/previous-ide-code.json`.

The first C++ test beat the Bronze boss 10–3 through a main-board winning line.
Test-game scores are separate from arena ratings. Promotion is established by
the progress endpoint, not by isolated test wins.

## First submission

Submission **41702137** won all four Bronze boss tests before submission:
10–3, 10–3, 10–2, 10–3. All ended in a main-board winning line with no
reported runtime error. Logs: `records/test-01.json` through `test-04.json`.
Arena progress is tracked separately; these tests do not establish promotion.

## Gold → Legend candidate

The original C++ bot reached Gold rank **23/1546**, rating **30.56**, versus
the Gold boss's **32.55**. Snapshot: `records/gold-progress.json`.
`experiments/gold-baseline.cpp` preserves that source.

Candidate submission **41702840** adds lookup tables for tactical rollout moves,
blocks immediate small-board threats, samples free-choice boards directly, and
propagates exact game results up the search tree. Proved branches no longer
consume repeated simulations. The time budgets remain 800/75 ms.

Validation before submission:

- 60 local games, alternating seats, with reduced 25/5 ms budgets: **47 wins,
  7 draws, 6 losses**, or **50.5/60** points. See `records/local-v2.json`.
- Six live Gold boss tests: **5 wins, 1 draw, 0 losses**, no reported errors.
  See `records/gold-v2-boss-*.json` and accompanying metadata/logs.
- Rules tests, 1000 random games, and comparison of solved endgames against
  exhaustive minimax passed with AddressSanitizer and UndefinedBehaviorSanitizer.

API helper (reads the token from `~/.config/codingame/token`):

```sh
python3 tic-tac-toe/tests/api.py get latest-progress
python3 tic-tac-toe/tests/api.py test boss-test --seed 11
```

Test games and submits change account state and consume CodinGame limits.
Use `submit` only for a validated improvement. The helper leaves IDE code alone.

Further validation of the submitted source: 20 full-budget local games scored
**15 wins, 4 draws, 1 loss** (17/20 points). Four replays of previous Gold losses
all won, including two in the second-player seat. These replay results are new
complete games against the same opponents/seats, not continuations of old games.
See `records/local-v2-full-budget.json` and `records/gold-v2-replay-*.json`.

## Completed Gold ranking

Submission **41702840** finished all ranking games at **Gold rank 1/1546**, rating
**35.66**, ahead of the boss at **32.67**. The API explicitly confirmed
`eligible_for_promotion: true`. Snapshot: `records/gold-v2-progress-19.json`.
CodinGame applies eligible promotions on its scheduled promotion runs.

## Legend achieved — 13 November 2026

CodinGame confirmed entry into **Legend** at **00:10:34 UTC**, using submission
**41702840**. The final pre-promotion Gold snapshot was **rank 1/1546**, rating
**35.57** against the boss's **32.67** (a **2.90-point margin**).

Official confirmation: `records/legend-confirmed.json`.
The new league starts a fresh ranking; its initial rank and rating are provisional.
The Legend statement is saved in `records/legend-rules.json`.

## Top 100 attempt — 13 November 2026

The first Legend bot finished at **rank 190/485**, rating **20.31**. At the
start of this attempt, rank 100 was rated **21.95**. Those are snapshots of a
moving leaderboard, not a fixed promotion threshold.

The candidate in `solution.cpp` adds tactical progressive bias and immediate
terminal checks at expansion, avoids redundant proof propagation, caches
reciprocals used by UCT, and increases tree capacity from 580,000 to 1,500,000
nodes. Its search budgets are now **850 ms initially and 85 ms thereafter**.
`experiments/legend-rank190.cpp` preserves the original Legend bot.

Validation:

- Reduced 40/8 ms local budgets, alternating seats: **51.5/80** points.
- Full-budget local comparison, alternating seats: **16.5/24** points.
- Live games against the rank-100 agent 5324908: **3 wins, 1 loss**, no reported
  runtime errors. These test games all placed our candidate in the first seat.
- Rules, random games, exhaustive endgame comparisons, and sanitizer checks passed.

The other variants are experiments, including regressions; they are not all
improvements. Results are recorded in `records/top100-experiment-summary.json`.
The current source is the combined candidate. Arena ranking is evaluated
separately from these tests.

### Stronger validation target and second candidate

We target top-50 strength as a buffer for the top-100 ranking goal. The first
combined submission is **41703121**; its last saved in-progress snapshot was
rank 171 at 53% complete. It was superseded before completing ranking after
another candidate demonstrated improvement.

`solution.cpp` now matches `experiments/legend-fast2.cpp`. This version keeps
running means in tree nodes, caches the small-visit exploration term, uses the
forced board directly in move generation, and avoids copying successor states
when no terminal result is possible. The 850/85 ms budgets are unchanged.
It scored **53.5/100** points at 40/8 ms and **17/24** at full budgets against
`legend-combined.cpp`. Rules, exhaustive endgames, and sanitizer checks passed.
Four paired-seat replays against rank-30 and rank-58 players had no reported
runtime errors, but scored only one win and three losses. This demonstrates
that top-50 strength has not been established by these tests.

### Arena evaluation policy

Allow each future arena candidate to reach **100% ranking completion** before
replacing it. Partial rank changes are provisional; local match improvement
alone does not establish a better final arena rank.

The second candidate was submitted as **41703159**. Source matches
`experiments/legend-fast2.cpp`; its metadata includes the submitted hash.
Additional experiments remain separate from that active submission.

A further experiment fixes final move selection when a draw has been proved:
`experiments/legend-draw.cpp`. It also restricts proof recomputation to newly
expanded nodes. Against `legend-fast2.cpp`, it scored **58.5/100** points at
reduced budgets and **15/24** at full budgets. Four paired-seat tests against
rank-30 and rank-58 opponents scored **1 win and 3 losses**, no reported errors.
The stronger panel has not established top-50 strength.

The value-network experiment trained on 74,193 self-play positions with 24,676
held-out positions. Neither tested prior weight beat the baseline over 100
local games, so it was not submitted. Model training and export scripts are in
`training/`; generated data and NumPy environment remain in `/tmp`.

### Completed second attempt

Submission **41703159** completed at **rank 175/485**, rating **20.59**
(`records/top100-fast2-final.json`). The original Legend bot was rank 190,
rating 20.31. The improvement was modest and did not meet the top-100 goal.

A later compiler-tuned experiment doubled live simulation throughput but timed
out on the second turn in two of four tests. **It was not submitted.** The cause
was copying the surviving tree after printing an action, which charged that
work to the following turn. `experiments/legend-persistent.cpp` instead advances
a root index in constant time and compacts only when needed, inside the next
search budget. Four strong-opponent replays and four tests against fixed arena
agent **6877900** reported no runtime errors; the latter were all first-player
wins. The native local untuned comparison scored 11/24, so the evidence is mixed;
compiler throughput gains were measured on CodinGame, not inferred from macOS.

An exploratory primary-source write-up consulted during this work:
[Tom Alard: Fighting for #1 in the Ultimate Tic-Tac-Toe Arena](https://tomalard.github.io/posts/fighting-for-1-in-the-ultimate-tic-tac-toe-arena/).

### Third arena attempt

Submission **41703237** uses the standalone source in `solution.cpp`, matching
`experiments/legend-persistent.cpp`. It combines corrected draw selection,
proof checks only at expansion, GCC runtime tuning, and root-index tree reuse.
Cleanup is included in the 850/85 ms search budget. On non-GCC/non-x86 hosts the
GCC tuning directives are disabled by preprocessor guards.

The source passed rules, exhaustive endgame comparisons, sanitizer checks, and
root-index/compaction checks. Four strong-opponent replays and four live games
against the fixed rank-175 bot had no reported runtime errors. Native local
full-budget comparisons scored 11/24 without fast-math and 12/24 with it; they
do not reproduce the measured GCC throughput advantage on CodinGame. The
reduced-budget local comparison scored 56/100. The simpler draw-only variant
scored 15/24 at full budgets. These are tests, not a final ranking claim.

This submission will be allowed to reach 100% before another arena replacement.
