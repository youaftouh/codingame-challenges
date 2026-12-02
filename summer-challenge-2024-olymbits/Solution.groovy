import groovy.transform.CompileStatic

@CompileStatic
class Answer {
    static final String[] ACTIONS = ['UP', 'LEFT', 'DOWN', 'RIGHT'] as String[]
    static final String DIRECTIONS = 'ULDR'
    static final int[] SPEED = [1, 2, 2, 3] as int[]
    static final int[] RISK = [-1, 0, 1, 2] as int[]

    static void main(String[] args) {
        BufferedReader input = new BufferedReader(new InputStreamReader(System.in))
        int me = Integer.parseInt(input.readLine().trim())
        int games = Integer.parseInt(input.readLine().trim())
        int[] medals = new int[games]
        int[] registers = new int[7]
        int[] raceCost = new int[30]
        double[] votes = new double[4]
        Rollouts rollouts = new Rollouts()
        int remaining = 100
        String firstScore
        while ((firstScore = input.readLine()) != null) {
            Arrays.fill(votes, 0d)
            rollouts.reset()
            for (int p = 0; p < 3; p++) {
                String line = p == 0 ? firstScore : input.readLine()
                StringTokenizer tokens = new StringTokenizer(line)
                tokens.nextToken()
                for (int g = 0; g < games; g++) {
                    int medal = 3 * Integer.parseInt(tokens.nextToken()) + Integer.parseInt(tokens.nextToken())
                    rollouts.medals[p * 4 + g] = medal
                    if (p == me) medals[g] = medal
                    tokens.nextToken()
                }
            }
            for (int g = 0; g < games; g++) {
                StringTokenizer tokens = new StringTokenizer(input.readLine())
                String gpu = tokens.nextToken()
                if (gpu == 'GAME_OVER') continue
                for (int i = 0; i < 7; i++) registers[i] = Integer.parseInt(tokens.nextToken())
                rollouts.load(g, gpu, registers, remaining)
                // A medal has greater marginal value in a low-scoring event.
                double weight = 4d / (4 + medals[g])
                switch (g) {
                    case 0:
                        hurdles(gpu, registers, me, raceCost, votes, weight, remaining)
                        break
                    case 1:
                        if (gpu.length() <= remaining) archery(gpu, registers, me, votes, weight)
                        break
                    case 2:
                        if (registers[6] <= remaining) skating(gpu, registers, me, votes, weight)
                        break
                    case 3:
                        if (gpu.length() <= remaining) diving(gpu, registers, me, votes, weight)
                        break
                }
            }
            int best = 0
            for (int a = 1; a < 4; a++) {
                if (votes[a] > votes[best]) best = a
            }
            best = rollouts.choose(votes, me, best, remaining)
            System.out.println(ACTIONS[best])
            System.out.flush()
            remaining--
        }
    }

    // Encode the landing position and whether a hurdle stopped the move.
    static int raceMove(String track, int p, int action) {
        int distance = action == 0 ? 2 : action
        int end = Math.min(track.length() - 1, p + distance)
        for (int i = p + (action == 0 ? 2 : 1); i <= end; i++) {
            if (track.charAt(i) == (char) 35) return -i
        }
        return end
    }

    static int finishCost(int move, int[] cost) {
        int p = Math.abs(move)
        return 1 + cost[p] + (move < 0 && p < cost.length - 1 ? 3 : 0)
    }

    static void hurdles(String track, int[] r, int me, int[] cost, double[] votes, double weight, int remaining) {
        int pos = r[me]
        if (r[3 + me] > 0) return
        int finish = track.length() - 1
        cost[finish] = 0
        int start = Math.min(pos, Math.min(r[0], Math.min(r[1], r[2])))
        for (int p = finish - 1; p >= start; p--) {
            int best = 100
            for (int a = 0; a < 4; a++) best = Math.min(best, finishCost(raceMove(track, p, a), cost))
            cost[p] = best
        }
        int lead = 0
        int fastestOpponent = 100
        for (int p = 0; p < 3; p++) {
            if (p == me) continue
            lead = Math.max(lead, r[p])
            fastestOpponent = Math.min(fastestOpponent, cost[r[p]] + r[3 + p])
        }
        if (Math.min(cost[pos], fastestOpponent) > remaining) return
        for (int a = 0; a < 4; a++) {
            int move = raceMove(track, pos, a)
            int delay = finishCost(move, cost) - cost[pos]
            double value = 0.25d * (Math.abs(move) - pos) - 0.85d * delay - (move < 0 ? 0.65d : 0d)
            if (Math.abs(move) == finish) {
                value += 3d
            } else if (fastestOpponent == 1) {
                // If this is the last turn, position matters and a new stun does not.
                value = 0.32d * (Math.abs(move) - pos)
                if (Math.abs(move) >= lead) value += 0.5d
            } else if (cost[pos] + delay < fastestOpponent) {
                value *= 0.55d
            }
            votes[a] += weight * value
        }
    }

    static int clamp(int value) {
        return Math.max(-20, Math.min(20, value))
    }

    static int aimX(int x, int wind, int a) {
        return a == 1 ? clamp(x - wind) : (a == 3 ? clamp(x + wind) : x)
    }

    static int aimY(int y, int wind, int a) {
        return a == 0 ? clamp(y - wind) : (a == 2 ? clamp(y + wind) : y)
    }

    static double distance(int x, int y) {
        return Math.sqrt(x * x + y * y)
    }

    static int bestAim(String wind, int index, int end, int x, int y) {
        if (index == end) return x * x + y * y
        int strength = (int) wind.charAt(index) - 48
        int best = 801
        for (int a = 0; a < 4; a++) {
            best = Math.min(best, bestAim(wind, index + 1, end, aimX(x, strength, a), aimY(y, strength, a)))
        }
        return best
    }

    static void archery(String wind, int[] r, int me, double[] votes, double weight) {
        int x = r[2 * me]
        int y = r[2 * me + 1]
        int strength = (int) wind.charAt(0) - 48
        int turns = wind.length()
        int depth = turns <= 4 ? turns : 2
        for (int a = 0; a < 4; a++) {
            int nx = aimX(x, strength, a)
            int ny = aimY(y, strength, a)
            int best = bestAim(wind, 1, depth, nx, ny)
            double urgency = turns <= 4 ? 0.29d : 0.10d
            votes[a] -= weight * (0.045d * distance(nx, ny) + urgency * Math.sqrt(best))
            if (turns == 1) {
                double[] beat = new double[2]
                int opponent = 0
                for (int p = 0; p < 3; p++) {
                    if (p == me) continue
                    beat[opponent++] = aimBeat(r, p, strength, best)
                }
                votes[a] += weight * (beat[0] + beat[1] + beat[0] * beat[1]) * 2.2d
            }
        }
    }

    static double aimBeat(int[] r, int p, int wind, int distanceSquared) {
        int[] distances = new int[4]
        int nearest = 801
        for (int a = 0; a < 4; a++) {
            int x = aimX(r[2 * p], wind, a)
            int y = aimY(r[2 * p + 1], wind, a)
            distances[a] = x * x + y * y
            nearest = Math.min(nearest, distances[a])
        }
        double chance = distanceSquared <= nearest ? 0.6d : 0d
        for (int a = 0; a < 4; a++) {
            if (distanceSquared <= distances[a]) chance += 0.1d
        }
        return chance
    }

    static void skating(String order, int[] r, int me, double[] votes, double weight) {
        int risk = r[3 + me]
        if (risk < 0) return
        for (int i = 0; i < 4; i++) {
            int pos = r[me] + SPEED[i]
            int after = Math.max(0, risk + RISK[i])
            double value = 0.85d * SPEED[i]
            if (r[6] > 1) {
                double collisions = 0d
                for (int p = 0; p < 3; p++) {
                    if (p == me) continue
                    int advance = (pos - r[p] % 10 + 10) % 10
                    if (r[3 + p] < 0) {
                        if (advance == 0) collisions += 1d
                    } else if (advance >= 1 && advance <= 3) {
                        collisions += advance == 2 ? 0.5d : 0.25d
                    }
                }
                value -= 0.42d * (after - risk) + 0.65d * collisions
                if (after >= 5) value -= r[6] == 2 ? 1.6d : 3.3d
                else if (after >= 3) value -= collisions * 2.2d
            } else {
                double[] beat = new double[2]
                int opponent = 0
                for (int p = 0; p < 3; p++) {
                    if (p == me) continue
                    if (r[3 + p] < 0) {
                        beat[opponent++] = pos >= r[p] ? 1d : 0d
                    } else {
                        double chance = 0d
                        for (int b = 0; b < 4; b++) {
                            if (pos >= r[p] + SPEED[b]) chance += 0.25d
                        }
                        beat[opponent++] = chance
                    }
                }
                value = 0.12d * SPEED[i] + 2.7d * (beat[0] + beat[1] + beat[0] * beat[1])
            }
            votes[DIRECTIONS.indexOf((int) order.charAt(i))] += value * weight
        }
    }

    static void diving(String goal, int[] r, int me, double[] votes, double weight) {
        int remaining = goal.length()
        int combo = r[3 + me]
        int maximum = r[me] + remaining * combo + (remaining * (remaining + 1)).intdiv(2)
        int ahead = 0
        int secure = 0
        for (int p = 0; p < 3; p++) {
            if (p == me) continue
            if (r[p] > maximum) ahead++
            int opponentMax = r[p] + remaining * r[3 + p] + (remaining * (remaining + 1)).intdiv(2)
            if (r[me] > opponentMax) secure++
        }
        if (ahead == 2 || secure == 2) return
        double value = 1.2d + 0.13d * Math.min(combo, 10)
        if (remaining <= 2) value += 0.35d * combo
        votes[DIRECTIONS.indexOf((int) goal.charAt(0))] += value * weight
    }
}

@CompileStatic
class Rollouts {
    static final int HURDLES = 0
    static final int ARCHERY = 1
    static final int SKATING = 2
    static final int DIVING = 3
    static final int[] SPEED = Answer.SPEED
    static final int[] RISK = Answer.RISK
    static final String DIRECTIONS = Answer.DIRECTIONS
    final int[] medals = new int[12]
    final String[] gpu = new String[4]
    final int[] start = new int[24]
    final int[] state = new int[24]
    final int[] actions = new int[3]
    final int[] skateOrder = new int[4]
    final int[] risks = new int[3]
    final int[] race = new int[30]
    final int[] raceMoves = new int[120]
    final boolean[] active = new boolean[4]
    final double[] weights = new double[12]
    final double[] values = new double[4]
    int skateTurns
    int seed

    void reset() {
        Arrays.fill(gpu, (String) null)
    }

    void load(int game, String gpuValue, int[] r, int remaining) {
        if (game == SKATING && r[6] > remaining) return
        if ((game == ARCHERY || game == DIVING) && gpuValue.length() > remaining) return
        gpu[game] = gpuValue
        if (game == SKATING) skateTurns = r[6]
        for (int p = 0; p < 3; p++) {
            int index = p * 8 + game * 2
            start[index] = game == ARCHERY ? r[2 * p] : r[p]
            start[index + 1] = game == ARCHERY ? r[2 * p + 1] : r[3 + p]
        }
    }

    int choose(double[] votes, int me, int fallback, int remaining) {
        long deadline = System.nanoTime() + 10_000_000L
        if (gpu[HURDLES] != null) {
            String track = gpu[HURDLES]
            int finish = track.length() - 1
            race[finish] = 0
            for (int p = finish - 1; p >= 0; p--) {
                int cost = 100
                for (int a = 0; a < 4; a++) {
                    int step = Answer.raceMove(track, p, a)
                    raceMoves[4 * p + a] = step
                    cost = Math.min(cost, 1 + race[Math.abs(step)] + (step < 0 ? 2 : 0))
                }
                race[p] = cost
            }
        }
        for (int i = 0; i < 12; i++) weights[i] = 5d / (5 + medals[i])
        Arrays.fill(values, 0d)
        int samples = 0
        int depth = Math.min(7, remaining)
        while (samples < 22 && System.nanoTime() < deadline) {
            int randomState = (samples + 7) * 723423 + remaining * 1923629
            for (int a = 0; a < 4; a++) {
                seed = randomState
                values[a] += simulate(me, a, depth, remaining)
            }
            samples++
        }
        if (samples < 4) return fallback
        int best = fallback
        for (int a = 0; a < 4; a++) {
            values[a] = values[a] / samples + 0.095d * votes[a]
        }
        for (int a = 0; a < 4; a++) {
            if (values[a] > values[best]) best = a
        }
        return best
    }

    int random(int bound) {
        seed ^= seed << 13
        seed ^= seed >>> 17
        seed ^= seed << 5
        return (seed & Integer.MAX_VALUE) % bound
    }

    double simulate(int me, int first, int depth, int remaining) {
        System.arraycopy(start, 0, state, 0, state.length)
        for (int g = 0; g < 4; g++) active[g] = gpu[g] != null
        double result = 0d
        for (int t = 0; t < depth; t++) {
            int wind = active[ARCHERY] ? (int) gpu[ARCHERY].charAt(t) - 48 : 0
            int goal = active[DIVING] ? DIRECTIONS.indexOf((int) gpu[DIVING].charAt(t)) : -1
            if (active[SKATING]) skatingOrder(t)
            for (int p = 0; p < 3; p++) {
                int chosen = policy(p, t, wind, goal)
                actions[p] = (t == 0 && p == me) ? first : chosen
            }
            if (active[HURDLES] && raceStep()) {
                result += placement(me, HURDLES, 0)
                active[HURDLES] = false
            }
            if (active[ARCHERY]) {
                for (int p = 0; p < 3; p++) {
                    int i = p * 8 + 2
                    state[i] = Answer.aimX(state[i], wind, actions[p])
                    state[i + 1] = Answer.aimY(state[i + 1], wind, actions[p])
                }
                if (t + 1 == gpu[ARCHERY].length()) {
                    result += placement(me, ARCHERY, 0)
                    active[ARCHERY] = false
                }
            }
            if (active[SKATING]) {
                skateStep()
                if (t + 1 == skateTurns) {
                    result += placement(me, SKATING, 0)
                    active[SKATING] = false
                }
            }
            if (active[DIVING]) {
                for (int p = 0; p < 3; p++) {
                    int i = p * 8 + 6
                    state[i + 1] = actions[p] == goal ? state[i + 1] + 1 : 0
                    state[i] += state[i + 1]
                }
                if (t + 1 == gpu[DIVING].length()) {
                    result += placement(me, DIVING, 0)
                    active[DIVING] = false
                }
            }
        }
        if (depth < remaining) {
            for (int g = 0; g < 4; g++) {
                if (!active[g]) continue
                int turns = g == HURDLES ? 5 : (g == SKATING ? skateTurns : gpu[g].length()) - depth
                result += 0.83d * placement(me, g, turns)
            }
        }
        return result
    }

    int policy(int p, int turn, int wind, int goal) {
        int base = p * 8
        int medal = p * 4
        double best = -100d
        int chosen = 0
        for (int a = 0; a < 4; a++) {
            double value = 0.045d * random(100)
            if (active[HURDLES] && state[base + 1] == 0) {
                int move = raceMoves[4 * state[base] + a]
                int next = Math.abs(move)
                value += weights[medal] * (0.28d * (next - state[base]) - (move < 0 ? 3d : 0d)
                    + 0.65d * (race[state[base]] - race[next]) + (next == 29 ? 2d : 0d))
            }
            if (active[ARCHERY]) {
                int x = state[base + 2]
                int y = state[base + 3]
                int nx = Answer.aimX(x, wind, a)
                int ny = Answer.aimY(y, wind, a)
                double urgency = gpu[ARCHERY].length() - turn <= 3 ? 0.58d : 0.23d
                value += weights[medal + 1] * urgency * (Math.abs(x) + Math.abs(y) - Math.abs(nx) - Math.abs(ny))
            }
            if (active[SKATING] && state[base + 5] >= 0) {
                int i = skateOrder[a]
                int risk = Math.max(0, state[base + 5] + RISK[i])
                double pace = 0.75d * SPEED[i]
                if (skateTurns - turn > 1) pace -= 0.26d * risk + (risk >= 5 ? 2.4d : 0d)
                value += weights[medal + 2] * pace
            }
            if (active[DIVING] && a == goal) {
                value += weights[medal + 3] * (1.3d + 0.27d * state[base + 7])
            }
            if (value > best) {
                best = value
                chosen = a
            }
        }
        return chosen
    }

    void skatingOrder(int turn) {
        if (turn == 0) {
            for (int i = 0; i < 4; i++) skateOrder[DIRECTIONS.indexOf((int) gpu[SKATING].charAt(i))] = i
        } else {
            for (int i = 0; i < 4; i++) skateOrder[i] = i
            for (int i = 3; i > 0; i--) {
                int selected = random(i + 1)
                skateOrder[i] = skateOrder[selected]
                skateOrder[selected] = i
            }
        }
    }

    boolean raceStep() {
        boolean finished = false
        for (int p = 0; p < 3; p++) {
            int i = p * 8
            if (state[i + 1] > 0) {
                state[i + 1]--
            } else {
                int move = raceMoves[4 * state[i] + actions[p]]
                state[i] = Math.abs(move)
                if (move < 0) state[i + 1] = 2
            }
            if (state[i] == 29) finished = true
        }
        return finished
    }

    void skateStep() {
        for (int p = 0; p < 3; p++) {
            int i = p * 8 + 4
            if (state[i + 1] < 0) {
                risks[p] = state[i + 1] + 1
            } else {
                int move = skateOrder[actions[p]]
                state[i] += SPEED[move]
                risks[p] = Math.max(0, state[i + 1] + RISK[move])
            }
        }
        for (int p = 0; p < 3; p++) {
            int i = p * 8 + 4
            int risk = risks[p]
            if (risk >= 0) {
                for (int q = 0; q < 3; q++) {
                    if (q != p && (state[i] - state[q * 8 + 4]) % 10 == 0) {
                        risk += 2
                        break
                    }
                }
            }
            state[i + 1] = risk >= 5 ? -2 : risk
        }
    }

    double eventPosition(int p, int game, int turns) {
        int i = p * 8 + game * 2
        if (game == ARCHERY) return -Answer.distance(state[i], state[i + 1])
        if (turns == 0) return state[i]
        if (game == HURDLES) return -race[state[i]] - state[i + 1] + state[i] * 0.08d
        if (game == SKATING) return state[i] + (state[i + 1] < 0 ? 1.65d : -0.36d) * state[i + 1]
        return state[i] + state[i + 1] * Math.min(turns, 2)
    }

    double placement(int me, int game, int turns) {
        int first = me == 0 ? 1 : 0
        int second = 3 - me - first
        double ours = eventPosition(me, game, turns)
        double one = eventPosition(first, game, turns)
        double two = eventPosition(second, game, turns)
        double noise = game == DIVING ? 2d + turns : 1.2d + 0.5d * turns
        double ownGain = medal(ours, one, two, turns, noise)
        double firstGain = medal(one, ours, two, turns, noise)
        double secondGain = medal(two, ours, one, turns, noise)
        return weights[me * 4 + game] * ownGain - 0.34d *
            (weights[first * 4 + game] * firstGain + weights[second * 4 + game] * secondGain)
    }

    static double medal(double ours, double one, double two, int turns, double noise) {
        if (turns == 0) return ours >= one && ours >= two ? 3d : (ours >= one || ours >= two ? 1d : 0d)
        double first = chance(ours - one, noise)
        double second = chance(ours - two, noise)
        return first + second + first * second
    }

    static double chance(double difference, double noise) {
        return 0.5d + 0.5d * difference / (noise + Math.abs(difference))
    }
}
