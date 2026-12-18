// The thresholds of `nearest_exponent` (numeric decisions 16 to 18): derived afresh from the runtime for every binade,
// and held to the table that the spec writes into its source.
import {doubleBits, doubleFromBits, nextDown} from './double_bits.mjs';
import {range} from './numeric_inputs.mjs';

/** Doubles on each side of √2·2^k that are evaluated, in units in the last place (decision 17). */
export const THRESHOLD_WINDOW = 65536;
/**
 * The ulps each side of a threshold that a `--jitless` child evaluates, and that the boundary data's thresholds use: the
 * width measured under that mode (numeric decision 33), the thresholds being the same as the full window's.
 */
export const JITLESS_WINDOW = 1024;
const LEAST_BINADE = -1022;
const GREATEST_BINADE = 1023;
const FRACTION_BITS = 52n;
const WORD = 0x100000000;
/** Decision 16's table: the lowest and highest `k` of each of its 19 runs, and the three digits after `6a09e667f3`. */
const THRESHOLD_RUNS = [
    [-1022, -513, 'ad2'], [512, 1023, 'ad2'], [-512, -257, 'b50'], [256, 511, 'b50'], [-256, -129, 'b8e'],
    [128, 255, 'b8e'], [-128, -65, 'bae'], [64, 127, 'bae'], [-64, -33, 'bbd'], [32, 63, 'bbd'], [-32, -17, 'bc5'],
    [16, 31, 'bc5'], [-16, -9, 'bc9'], [8, 15, 'bc9'], [-8, -5, 'bcb'], [4, 7, 'bcb'], [-4, -3, 'bcc'], [2, 3, 'bcc'],
    [-2, 1, 'bcd'],
];

function tableFraction(k) {
    const [, , digits] = THRESHOLD_RUNS.find(([lowest, highest]) => k >= lowest && k <= highest);
    return BigInt(`0x6a09e667f3${digits}`);
}

/**
 * The first double that `Math.round(Math.log2(x))` takes up to `k + 1`, found by evaluating every double within
 * `window` ulps of √2·2^k: the answer must be `k` below it and `k + 1` from it, with one change. The search steps the
 * bit pattern's two 32-bit words, as `nextUp` of each of 268 million doubles would build a `BigInt` for every one.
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

/** Each binade's least and greatest double and the first that rounds up to the next exponent, from `k` ascending. */
export function thresholdBinades(window) {
    return range(LEAST_BINADE, GREATEST_BINADE).map(k => {
        const [low, high] = [2 ** k, binadeHigh(k)];
        if (Math.round(Math.log2(low)) !== k || Math.round(Math.log2(high)) !== k + 1) {
            throw new Error(`binade ${k}: its ends do not give ${k} and ${k + 1}`);
        }
        return {k, low, high, threshold: roundingThreshold(k, window)};
    });
}

/** Decision 18's four doubles of each binade, as the argument lists of `thresholds` and `binade_ends`. */
export function thresholdGroups(window) {
    const binades = thresholdBinades(window);
    const asArguments = values => values.map(value => [value]);
    return [
        ['thresholds', asArguments(binades.flatMap(({threshold}) => [nextDown(threshold), threshold]))],
        ['binade_ends', asArguments(binades.flatMap(({low, high}) => [low, high]))],
    ];
}
