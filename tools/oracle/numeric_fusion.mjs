// Whether a fused evaluation of `p·q + r·s` differs from the unfused one, by exact arithmetic (numeric decision 31):
// the sum is held exactly as an integer times a power of two and rounded once. No upstream is consulted here.
import {doubleBits} from './double_bits.mjs';

const FRACTION_BITS = 52n;
const EXPONENT_BIAS_AND_FRACTION = 1075;

/** A finite double as an integer mantissa times 2^exponent. */
function partsOf(value) {
    const bits = doubleBits(value);
    const field = Number((bits >> FRACTION_BITS) & 0x7ffn);
    const fraction = bits & ((1n << FRACTION_BITS) - 1n);
    const mantissa = field === 0 ? fraction : fraction | (1n << FRACTION_BITS);
    const exponent = Math.max(field, 1) - EXPONENT_BIAS_AND_FRACTION;
    return {mantissa: bits >> 63n === 1n ? -mantissa : mantissa, exponent};
}

/** `p·q + r·s` rounded once, from its exact value. */
export function fusedSum([p, q, r, s]) {
    const [first, second] = [partsOf(p), partsOf(q)];
    const [third, fourth] = [partsOf(r), partsOf(s)];
    const [firstExponent, secondExponent] = [first.exponent + second.exponent, third.exponent + fourth.exponent];
    const exponent = Math.min(firstExponent, secondExponent);
    const exact = first.mantissa * second.mantissa * (1n << BigInt(firstExponent - exponent))
        + third.mantissa * fourth.mantissa * (1n << BigInt(secondExponent - exponent));
    // `Number` rounds a `BigInt` to nearest, ties to even, and the scaling by a power of two is exact for these operands.
    return Number(exact) * 2 ** exponent;
}

/** A site is `[p, q, r, s]`, the sum `p·q + r·s`: it differs where fusing the first product changes the double. */
export const fusionDiffers = site => fusedSum(site) !== site[0] * site[1] + site[2] * site[3];
