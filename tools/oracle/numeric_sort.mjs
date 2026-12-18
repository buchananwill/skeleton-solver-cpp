// The sort's two groups (numeric decisions 21, 23, 31 and 33): the runtime's `toSorted` gives each expectation.
import {makeGenerator, range, seedOf} from './numeric_inputs.mjs';

const EXHAUSTIVE_UP_TO = 4;
const SHORT_UP_TO = 63;
const PER_COUNT = 16;
const KEY_COUNTS = [...range(0, 64), 128, 1024, 4096];
const KEY_POOL = [-Infinity, -1, -0, 0, 1, Infinity, 0.5];
const NONE = '-';
/** The answers a comparator gives for precedes and for does not precede: each pair must give one permutation. */
const ENCODINGS = [
    [-1, 1], [-0.5, 0.5], [-Infinity, Infinity], [-Number.MIN_VALUE, 0], [-1, -0], [-1, NaN], [-Infinity, NaN],
];

const idsOf = ids => (ids.length === 0 ? [NONE] : ids.map(String));

/** The order `toSorted` gives the ids 0 to `count - 1` when `compare` is the comparator. */
const sortedIds = (count, compare) => range(0, count - 1).toSorted(compare);

/** The one permutation of an answer matrix, which every encoding of its answers must agree on. */
function permutationOf(count, answers) {
    const orders = ENCODINGS.map(([yes, no]) => sortedIds(count, (a, b) => (answers[a * count + b] === 1 ? yes : no)));
    if (new Set(orders.map(order => order.join(' '))).size !== 1) {
        throw new Error(`sort_stably: an answer matrix of ${count} items has no one order`);
    }
    return orders[0];
}

function answerVector(count, answers) {
    const matrix = answers.length === 0 ? NONE : answers.join('');
    return {inputs: [String(count), matrix], results: idsOf(permutationOf(count, answers))};
}

/** Every answer matrix of `count` items, from the bits of the numbers below 2^(count²). */
const everyMatrix = count => range(0, 2 ** (count * count) - 1).map(matrix =>
    answerVector(count, range(0, count * count - 1).map(i => (matrix >> i) & 1)));

/** Sixteen answer matrices of `count` items that are random or skewed towards precedes or towards its opposite. */
function drawnMatrices(count, generator) {
    const probabilityOf = i => (i < 8 ? 0.5 : i < 12 ? 0.9 : 0.1);
    const matrix = i => range(0, count * count - 1).map(() => (generator.chance(probabilityOf(i)) ? 1 : 0));
    return range(0, PER_COUNT - 1).map(i => answerVector(count, matrix(i)));
}

/** Every answer matrix of 0 to 4 items, and for 5 to 63 sixteen random or skewed ones. */
function shortAnswers() {
    const generator = makeGenerator(seedOf('sort_stably/short_answers'));
    return [
        ...range(0, EXHAUSTIVE_UP_TO).flatMap(everyMatrix),
        ...range(EXHAUSTIVE_UP_TO + 1, SHORT_UP_TO).flatMap(count => drawnMatrices(count, generator)),
    ];
}

/** Tied keys with zeros and infinities, ordered by `key a - key b`, which is NaN between equal infinities. */
function keys() {
    const generator = makeGenerator(seedOf('sort_stably/keys'));
    return KEY_COUNTS.map(count => {
        const values = range(1, count).map(
            () => (count >= 128 && generator.chance(0.25) ? generator.unit() : generator.pick(KEY_POOL)));
        const order = sortedIds(count, (a, b) => values[a] - values[b]);
        return {inputs: [String(count), ...values], results: idsOf(order)};
    });
}

export function sortGroups() {
    return [
        {primitive: 'sort_stably', group: 'short_answers', entries: shortAnswers()},
        {primitive: 'sort_stably', group: 'keys', entries: keys()},
    ];
}
