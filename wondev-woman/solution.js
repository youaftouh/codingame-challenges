const names = ['N', 'NE', 'E', 'SE', 'S', 'SW', 'W', 'NW'];
const dx = [0, 1, 1, 1, 0, -1, -1, -1];
const dy = [-1, -1, 0, 1, 1, 1, 0, -1];
const size = Number(readline());
const count = Number(readline());
const cells = size * size;
const near = Array.from({ length: cells }, (_, cell) =>
    dx.map((x, d) => {
        const nx = cell % size + x;
        const ny = Math.floor(cell / size) + dy[d];
        return nx >= 0 && nx < size && ny >= 0 && ny < size ? ny * size + nx : -1;
    }));
const adjacent = near.map(row => row.filter(cell => cell >= 0));
const extraSupport = adjacent.map((row, cell) => {
    const support = [];
    for (const to of row) {
        support[to] = adjacent[to].filter(build => build !== cell && !row.includes(build));
    }
    return support;
});
const clock = typeof performance === 'undefined' ? Date.now : () => performance.now();
let deadline, expired, previous;

function legalHeight(board, from, to) {
    return to >= 0 && board[to] >= 0 && board[to] < 4 && board[to] <= board[from] + 1;
}

function generate(board, units, side) {
    const actions = [];
    const end = side + count;
    for (let i = side; i < end; i++) {
        const from = units[i];
        if (from < 0) continue;
        for (let d = 0; d < 8; d++) {
            const target = near[from][d];
            if (target < 0) continue;
            const occupied = units.indexOf(target);
            if (occupied >= 0) {
                if (occupied >= side && occupied < end) continue;
                for (let offset = -1; offset <= 1; offset++) {
                    const to = near[target][(d + offset + 8) % 8];
                    if (legalHeight(board, target, to) && !units.includes(to)) {
                        actions.push({ unit: occupied, to, build: target, point: 0 });
                    }
                }
            } else if (legalHeight(board, from, target)) {
                for (const build of adjacent[target]) {
                    if (board[build] >= 0 && board[build] < 4 &&
                        (build === from || !units.includes(build))) {
                        actions.push({ unit: i, to: target, build, point: Number(board[target] === 3) });
                    }
                }
            }
        }
    }
    return actions;
}

function value(board, units, side) {
    let best = 0, total = 0;
    for (let i = side; i < side + count; i++) {
        const cell = units[i];
        if (cell < 0) continue;
        const height = board[cell];
        let mobility = 0, points = 0, runway = 0, escapes = 0, stock = 0;
        for (const build of adjacent[cell]) {
            if (board[build] >= 0 && !units.includes(build)) stock += 4 - board[build];
        }
        for (const to of adjacent[cell]) {
            if (units.includes(to) || board[to] < 0 || board[to] >= 4) continue;
            if (!legalHeight(board, cell, to)) continue;
            mobility++;
            const level = board[to];
            points += Number(level === 3);
            if (level >= height) escapes++;
            if (level >= height && level > 0) {
                let resources = stock - (4 - level);
                for (const build of extraSupport[cell][to]) {
                    if (board[build] >= 0 && !units.includes(build)) resources += 4 - board[build];
                }
                const setup = 6 - height - level;
                runway = Math.max(runway, 7 * (level - height) +
                    (Math.min(resources, 16) * 5 + 15) / (1 + setup * 0.6));
            }
        }
        const score = mobility === 0 ? -22 : 15 * height + 8 * Math.min(mobility, 4) +
            5 * Math.min(escapes, 3) + runway + 9 * Math.min(points, 3);
        best = Math.max(best, score);
        total += score;
    }
    return best + (total - best) * 0.65;
}

function evaluate(board, units, side) {
    return value(board, units, side) - value(board, units, count - side);
}

function play(board, units, action) {
    const from = units[action.unit];
    if (action.push && units.includes(action.to)) return from;
    units[action.unit] = action.to;
    if (!units.includes(action.build)) board[action.build]++;
    return from;
}

function undo(board, units, action, from) {
    if (units[action.unit] === from) return;
    if (!units.includes(action.build)) board[action.build]--;
    units[action.unit] = from;
}

const pointValue = 52;
function order(board, units, side, actions, alone = false) {
    for (const action of actions) {
        const from = play(board, units, action);
        const position = alone ? value(board, units, side) : evaluate(board, units, side);
        action.priority = pointValue * action.point + position;
        undo(board, units, action, from);
    }
    actions.sort((a, b) => b.priority - a.priority);
}

function search(board, units, side, depth, alpha, beta, alone) {
    if (clock() >= deadline) {
        expired = true;
        return 0;
    }
    if (depth === 0) return alone ? value(board, units, side) : evaluate(board, units, side);
    const actions = generate(board, units, side);
    const other = count - side;
    if (actions.length === 0) {
        return alone ? 0 : -search(board, units, other, depth, -beta, -alpha, true);
    }
    order(board, units, side, actions, alone);
    if (depth === 1) return actions[0].priority;

    let best = -Infinity;
    for (const action of actions.slice(0, depth === 2 ? 10 : 7)) {
        const from = play(board, units, action);
        const points = pointValue * action.point;
        const score = alone
            ? points + search(board, units, side, depth - 1, alpha - points, beta - points, true)
            : points - search(board, units, other, depth - 1, points - beta, points - alpha, false);
        undo(board, units, action, from);
        if (expired) return 0;
        best = Math.max(best, score);
        alpha = Math.max(alpha, best);
        if (alpha >= beta) break;
    }
    return best;
}

function infer(board, observed, free, start) {
    const ours = observed.slice(0, count);
    const visible = observed.slice(count);
    const occupied = cell => ours.includes(cell);
    const allowed = visible.map(seen => board.map((height, cell) =>
        height >= 0 && height < 4 && !occupied(cell) && !free.has(cell) &&
        (seen >= 0 ? cell === seen : !ours.some(own => own >= 0 && adjacent[own].includes(cell)))));
    if (count < 2) return { units: observed.slice(), pairs: [] };

    const pairs = [];
    const seenPairs = new Set();
    function add(a, b) {
        const key = a * cells + b;
        if (a === b || !allowed[0][a] || !allowed[1][b] || seenPairs.has(key)) return;
        seenPairs.add(key);
        pairs.push([a, b]);
    }

    if (previous?.pairs.length) {
        const oldBoard = previous.board.slice();
        const ownBuild = previous.build;
        const buildFailed = board[ownBuild] >= 0 && board[ownBuild] < oldBoard[ownBuild];
        if (buildFailed) oldBoard[ownBuild]--;
        const build = board.findIndex((height, cell) =>
            height > oldBoard[cell] || (height === -1 && oldBoard[cell] === 3));
        const pushed = ours.findIndex((cell, i) => cell !== previous.ours[i]);
        for (const [a, b] of previous.pairs) {
            if (clock() > start + 5) break;
            if (buildFailed && !previous.push && a !== ownBuild && b !== ownBuild) continue;
            if (build < 0) {
                add(a, b);
                for (const unit of ours) {
                    for (const to of adjacent[unit]) {
                        if (adjacent[a].includes(to) && legalHeight(oldBoard, a, to)) add(to, b);
                        if (adjacent[b].includes(to) && legalHeight(oldBoard, b, to)) add(a, to);
                    }
                }
            } else if (pushed >= 0) {
                const from = previous.ours[pushed];
                const to = ours[pushed];
                const direction = near[from]?.indexOf(to) ?? -1;
                if (from !== build || direction < 0) continue;
                if ([a, b].some(cell => {
                    const d = near[cell].indexOf(from);
                    return d >= 0 && [0, 1, 7].includes((direction - d + 8) % 8);
                })) add(a, b);
            } else {
                if (occupied(build) || oldBoard[build] < 0 || oldBoard[build] >= 4) continue;
                for (const to of adjacent[build]) {
                    if (occupied(to)) continue;
                    if (to !== b && build !== b &&
                        adjacent[a].includes(to) && legalHeight(oldBoard, a, to)) add(to, b);
                    if (to !== a && build !== a &&
                        adjacent[b].includes(to) && legalHeight(oldBoard, b, to)) add(a, to);
                }
            }
        }
    }

    if (pairs.length === 0) {
        for (let a = 0; a < cells; a++) {
            if (!allowed[0][a]) continue;
            for (let b = 0; b < cells; b++) add(a, b);
        }
    }

    const weight = new Int16Array(cells);
    for (const pair of pairs) for (const cell of pair) weight[cell]++;
    const positional = board.map((height, cell) =>
        12 * height + 3 * adjacent[cell].filter(to => legalHeight(board, cell, to)).length);
    const quality = ([a, b]) => weight[a] + weight[b] + positional[a] + positional[b];
    pairs.sort((a, b) => quality(b) - quality(a));
    return { units: ours.concat(pairs[0] ?? visible), pairs };
}
function readUnit() {
    const [x, y] = readline().split(' ').map(Number);
    return x < 0 ? -1 : y * size + x;
}

function separated(board, units, pairs) {
    const region = new Set(units.slice(0, count).filter(cell => cell >= 0));
    for (const cell of region) {
        for (const to of adjacent[cell]) {
            if (board[to] >= 0 && board[to] < 4) region.add(to);
        }
    }
    return pairs.length > 0 && pairs.every(pair => pair.every(cell => !region.has(cell)));
}

function soloSearch(board, units, actions) {
    const friendly = units.slice(0, count);
    let best = actions[0];
    let beam = [{ board, units: friendly, points: 0, root: null }];
    for (let depth = 0; depth < 22 && beam.length; depth++) {
        const next = [];
        const seen = new Set();
        for (const state of beam) {
            const moves = depth === 0 ? actions : generate(state.board, state.units, 0);
            if (moves.length === 0) next.push(state);
            for (const move of moves) {
                if (clock() >= deadline) return best;
                const nextBoard = state.board.slice();
                const nextUnits = state.units.slice();
                play(nextBoard, nextUnits, move);
                const points = state.points + move.point;
                const key = nextUnits.join(',') + ':' + nextBoard.join('') + ':' + points;
                if (seen.has(key)) continue;
                seen.add(key);
                const potential = value(nextBoard, nextUnits, 0);
                next.push({ board: nextBoard, units: nextUnits, points, root: state.root ?? move,
                    priority: points * 45 + potential });
            }
        }
        next.sort((a, b) => b.priority - a.priority);
        if (next.length) best = next[0].root;
        if (next.every(state => state === beam[0] || beam.includes(state))) break;
        beam = next.slice(0, 20);
    }
    return best;
}

while (true) {
    const row = readline();
    if (row == null) break;
    const start = clock();
    const board = [];
    for (let y = 0; y < size; y++) {
        for (const cell of (y === 0 ? row : readline())) board.push(cell === '.' ? -1 : Number(cell));
    }
    const observed = Array.from({ length: 2 * count }, readUnit);
    const actionCount = Number(readline());
    const free = new Set();
    const actions = [];
    for (let i = 0; i < actionCount; i++) {
        const text = readline();
        const [type, index, first, second] = text.split(' ');
        const unit = Number(index);
        const target = near[observed[unit]][names.indexOf(first)];
        const next = near[target][names.indexOf(second)];
        if (type === 'PUSH&BUILD') {
            const enemy = observed.indexOf(target, count);
            if (enemy >= 0) actions.push({ text, unit: enemy, to: next, build: target, point: 0, push: true });
        } else {
            actions.push({ text, unit, to: target, build: next, point: Number(board[target] === 3) });
            free.add(target);
        }
    }
    if (actions.length === 0) {
        console.log('ACCEPT-DEFEAT');
        continue;
    }

    const { units, pairs } = infer(board, observed, free, start);
    deadline = start + (previous ? 25 : 550);
    expired = false;
    order(board, units, 0, actions);
    let chosen = actions[0];
    const finalists = actions.slice(0, 14);
    const solo = separated(board, units, pairs);
    if (solo) chosen = soloSearch(board, units, actions);
    for (let depth = 2; !solo && depth <= 5 && finalists.length > 1; depth++) {
        let bestScore = -Infinity;
        let best = chosen;
        for (const action of finalists) {
            const from = play(board, units, action);
            const points = pointValue * action.point;
            const score = points - search(board, units, count, depth - 1,
                -Infinity, points - bestScore, false);
            undo(board, units, action, from);
            if (expired) break;
            if (score > bestScore) {
                best = action;
                bestScore = score;
            }
        }
        if (expired) break;
        chosen = best;
        finalists.splice(finalists.indexOf(best), 1);
        finalists.unshift(best);
    }
    const target = units[chosen.unit];
    const height = board[chosen.build];
    play(board, units, chosen);
    const nextPairs = chosen.unit < count
        ? pairs.filter(pair => !pair.includes(chosen.to))
        : pairs.map(pair => pair.includes(chosen.to) ? pair :
            pair.map(cell => cell === target ? chosen.to : cell));
    board[chosen.build] = height + 1;
    previous = { board, build: chosen.build, push: chosen.push, ours: units.slice(0, count), pairs: nextPairs };
    console.log(chosen.text);
}
