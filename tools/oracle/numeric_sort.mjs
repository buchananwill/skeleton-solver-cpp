// The sort's two groups (numeric decisions 21, 23, 31 and 33): the runtime's `toSorted` gives each expectation.
import {formatNumber} from './format_writer.mjs';
import {makeGenerator, seedOf} from './numeric_inputs.mjs';

const EXHAUSTIVE_UP_TO = 4;
const SHORT_UP_TO = 63;
const PER_COUNT = 16;
const KEY_COUNTS = [...Array(65).keys(), 128, 1024, 4096];
const KEY_POOL = [-Infinity, -1, -0, 0, 1, Infinity, 0.5];
const NONE = '-';
/** The answers a comparator gives for precedes and for does not precede: each pair must give one permutation. */
const ENCODINGS = [
    [-1, 1], [-0.5, 0.5], [-Infinity, Infinity], [-Number.MIN_VALUE, 0], [-1, -0], [-1, NaN], [-Infinity, NaN],
];

const idsOf = ids => (ids.length === 0 ? [NONE] : ids.map(String));

/** The order `toSorted` gives the ids 0 to `count - 1` when `compare` is the comparator. */
const sortedIds = (count, compare) => [...Array(count).keys()].toSorted(compare);

/** The one permutation of an answer matrix, which every encoding of its answers must agree on. */
function permutationOf(count, answers) {
    const orders = ENCODINGS.map(([yes, no]) =>
        sortedIds(count, (a, b) => (answers[a * count + b] === 1 ? yes : no)).join(' '));
    if (new Set(orders).size !== 1) throw new Error(`sort_stably: an answer matrix of ${count} items has no one order`);
    return sortedIds(count, (a, b) => (answers[a * count + b] === 1 ? -1 : 1));
}

function answerVector(count, answers) {
    const matrix = answers.length === 0 ? NONE : answers.join('');
    return {args: null, inputs: [String(count), matrix], results: idsOf(permutationOf(count, answers))};
}

/** Every answer matrix of 0 to 4 items, and for 5 to 63 sixteen random or skewed ones. */
function shortAnswers() {
    const generator = makeGenerator(seedOf('sort_stably/short_answers'));
    const exhaustive = Array.from({length: EXHAUSTIVE_UP_TO + 1}, (_unused, count) => count).flatMap(count =>
        Array.from({length: 2 ** (count * count)}, (_unused, matrix) =>
            answerVector(count, Array.from({length: count * count}, (_cell, i) => (matrix >> i) & 1))));
    const probabilityOf = i => (i < 8 ? 0.5 : i < 12 ? 0.9 : 0.1);
    const drawn = Array.from({length: SHORT_UP_TO - EXHAUSTIVE_UP_TO}, (_unused, i) => EXHAUSTIVE_UP_TO + 1 + i)
        .flatMap(count => Array.from({length: PER_COUNT}, (_unused, i) =>
            answerVector(count, Array.from({length: count * count},
                () => (generator.chance(probabilityOf(i)) ? 1 : 0)))));
    return [...exhaustive, ...drawn];
}

/** Tied keys with zeros and infinities, ordered by `key a - key b`, which is NaN between equal infinities. */
function keys() {
    const generator = makeGenerator(seedOf('sort_stably/keys'));
    return KEY_COUNTS.map(count => {
        const values = Array.from({length: count},
            () => (count >= 128 && generator.chance(0.25) ? generator.unit() : generator.pick(KEY_POOL)));
        const order = sortedIds(count, (a, b) => values[a] - values[b]);
        return {args: null, inputs: [String(count), ...values.map(formatNumber)], results: idsOf(order)};
    });
}

export function sortGroups() {
    return [
        {primitive: 'sort_stably', group: 'short_answers', entries: shortAnswers()},
        {primitive: 'sort_stably', group: 'keys', entries: keys()},
    ];
}
