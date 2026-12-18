// The numeric vectors' groups: every primitive of numeric decision 1, its inputs from the tool's generator and its
// expectations from upstream (decisions 30 to 33). A branch that no vector reaches fails the gather (decision 32).
import {doubleBits, formatNumber} from './format_writer.mjs';
import {doubleFromBits} from './format_reader.mjs';
import {
    boundaryArguments, fusionArguments, hostileArguments, nextDown, randomArguments,
} from './numeric_inputs.mjs';
import {numericConstants, numericPrimitives} from './numeric_primitives.mjs';
import {sortGroups} from './numeric_sort.mjs';

/** Doubles on each side of √2·2^k that are evaluated, in units in the last place (decision 17). */
export const THRESHOLD_WINDOW = 65536;
const LEAST_BINADE = -1022;
const GREATEST_BINADE = 1023;
const GREATEST_POWER = 1022;
const FRACTION_BITS = 52n;
const WORD = 0x100000000;
/** Decision 16's table: the lowest and highest `k` of each of its 19 runs, and the three digits after `6a09e667f3`. */
const THRESHOLD_RUNS = [
    [-1022, -513, 'ad2'], [512, 1023, 'ad2'], [-512, -257, 'b50'], [256, 511, 'b50'], [-256, -129, 'b8e'],
    [128, 255, 'b8e'], [-128, -65, 'bae'], [64, 127, 'bae'], [-64, -33, 'bbd'], [32, 63, 'bbd'], [-32, -17, 'bc5'],
    [16, 31, 'bc5'], [-16, -9, 'bc9'], [8, 15, 'bc9'], [-8, -5, 'bcb'], [4, 7, 'bcb'], [-4, -3, 'bcc'], [2, 3, 'bcc'],
    [-2, 1, 'bcd'],
];

const range = (first, last) => Array.from({length: last - first + 1}, (_unused, i) => first + i);

function tableFraction(k) {
    const [, , digits] = THRESHOLD_RUNS.find(([lowest, highest]) => k >= lowest && k <= highest);
    return BigInt(`0x6a09e667f3${digits}`);
}

/**
 * The first double that `Math.round(Math.log2(x))` takes up to `k + 1`, found by evaluating every double within
 * `window` ulps of √2·2^k: the answer must be `k` below it and `k + 1` from it, with one change.
 */
function roundingThreshold(k, window) {
    const view = new DataView(new ArrayBuffer(8));
    const first = doubleBits(Math.SQRT2 * 2 ** k) - BigInt(window);
    let high = Number(first / BigInt(WORD));
    let low = Number(first % BigInt(WORD));
    let threshold = null;
    for (let i = 0; i <= 2 * window; i++) {
        view.setUint32(0, high);
        view.setUint32(4, low);
        const answer = Math.round(Math.log2(view.getFloat64(0)));
        if (answer !== k && answer !== k + 1) throw new Error(`binade ${k}: an answer of ${answer}`);
        if (answer === k + 1 && threshold === null) threshold = (BigInt(high) << 32n) | BigInt(low);
        if (answer === k && threshold !== null) throw new Error(`binade ${k}: the answer falls back to ${k}`);
        low = (low + 1) % WORD;
        if (low === 0) high += 1;
    }
    if (threshold === null) throw new Error(`binade ${k}: no double rounds up`);
    if (threshold === first) throw new Error(`binade ${k}: the window starts at a double that rounds up`);
    if ((threshold & ((1n << FRACTION_BITS) - 1n)) !== tableFraction(k)) {
        throw new Error(`binade ${k}: the threshold is not decision 16's table`);
    }
    return doubleFromBits(threshold);
}

/** The binade's greatest double: its least with a full fraction. */
const binadeHigh = k => doubleFromBits(doubleBits(2 ** k) + (1n << FRACTION_BITS) - 1n);

function entriesOf(primitive, argumentLists) {
    return argumentLists.map(args => ({
        args,
        inputs: primitive.params.flatMap((kind, i) => kind.write(args[i])),
        results: primitive.answer.write(primitive.call(...args)),
    }));
}

/** The groups a primitive draws from the generator (decision 31), in the order of its table. */
function genericGroups(primitive) {
    return [
        ['hostile', hostileArguments(primitive)],
        ['boundary', boundaryArguments(primitive)],
        ...(primitive.fused ? [['fusion', fusionArguments(primitive)]] : []),
        ['random', randomArguments(primitive)],
    ].map(([group, lists]) => ({group, entries: entriesOf(primitive, lists)}));
}

/** Decision 18's four doubles of each binade: both sides of its threshold and both its ends. */
function exponentGroups(primitive, window) {
    const binades = range(LEAST_BINADE, GREATEST_BINADE).map(k => {
        const [low, high] = [2 ** k, binadeHigh(k)];
        if (Math.round(Math.log2(low)) !== k || Math.round(Math.log2(high)) !== k + 1) {
            throw new Error(`binade ${k}: its ends do not give ${k} and ${k + 1}`);
        }
        return {low, high, threshold: roundingThreshold(k, window)};
    });
    const group = (name, values) => ({group: name, entries: entriesOf(primitive, values.map(value => [value]))});
    return [
        group('thresholds', binades.flatMap(({threshold}) => [nextDown(threshold), threshold])),
        group('binade_ends', binades.flatMap(({low, high}) => [low, high])),
    ];
}

function powerGroups(primitive) {
    const entries = range(-GREATEST_POWER, GREATEST_POWER).map(exponent => ({
        args: [exponent],
        inputs: [String(exponent)],
        results: primitive.answer.write(primitive.call(exponent)),
    }));
    return [{group: 'powers', entries}];
}

/** Fails where the answer's outcomes or a primitive's named branches have no vector (decision 32). */
function assertCovered(primitive, groups) {
    const entries = groups.flatMap(({entries: held}) => held);
    const {labels = [], label} = primitive.answer;
    const seen = new Set(labels.length === 0 ? [] : entries.map(entry => label(entry.results)));
    const missing = [
        ...labels.filter(outcome => !seen.has(outcome)).map(outcome => `the answer ${outcome}`),
        ...Object.entries(primitive.branches ?? {})
            .filter(([, reached]) => !entries.some(entry => reached(entry.args, entry.results)))
            .map(([name]) => name),
    ];
    if (missing.length > 0) throw new Error(`${primitive.name}: no vector for ${missing.join(', ')}`);
}

function groupsOfPrimitive(primitive, window) {
    if (primitive.name === 'power_of_two') return powerGroups(primitive);
    const generic = genericGroups(primitive);
    return primitive.name === 'nearest_exponent' ? [...generic, ...exponentGroups(primitive, window)] : generic;
}

function constantGroups(upstream) {
    return numericConstants(upstream).map(([name, value]) => ({
        primitive: 'constants',
        group: name,
        entries: [{args: [], inputs: [], results: [formatNumber(value)]}],
    }));
}

/**
 * Every group of the numeric vectors, as `{primitive, group, vectors}` in a fixed order. `window` is how many ulps each
 * side of a threshold are evaluated; the vectors do not depend on it.
 */
export function gatherNumericGroups(upstream, window = THRESHOLD_WINDOW) {
    const covered = numericPrimitives(upstream).flatMap(primitive => {
        const groups = groupsOfPrimitive(primitive, window);
        assertCovered(primitive, groups);
        return groups.map(group => ({primitive: primitive.name, ...group}));
    });
    return [...covered, ...sortGroups(), ...constantGroups(upstream)].map(({primitive, group, entries}) => ({
        primitive,
        group,
        vectors: entries.map(({inputs, results}) => ({inputs, results})),
    }));
}
