// Whether a contracted evaluation of `p·q + r·s` differs from the unfused one (numeric decision 31). A compiler that
// contracts the sum fuses one of its products with the other product's double, so each fused multiply-add is held
// exactly, as an integer times a power of two, and rounded once. No upstream is consulted here.
import {FRACTION_BITS, doubleBits, sameDouble} from './double_bits.mjs';

const SIGNIFICAND_BITS = Number(FRACTION_BITS) + 1;
const EXPONENT_BIAS_AND_FRACTION = 1023 + Number(FRACTION_BITS);
/** The exponent of a subnormal's unit in the last place, below which no double has a bit. */
const LEAST_EXPONENT = 1 - EXPONENT_BIAS_AND_FRACTION;

/** A finite double as an integer mantissa times 2^exponent. */
function partsOf(value) {
    const bits = doubleBits(value);
    const field = Number((bits >> FRACTION_BITS) & 0x7ffn);
    const fraction = bits & ((1n << FRACTION_BITS) - 1n);
    const mantissa = field === 0 ? fraction : fraction | (1n << FRACTION_BITS);
    const exponent = Math.max(field, 1) - EXPONENT_BIAS_AND_FRACTION;
    return {mantissa: bits >> 63n === 1n ? -mantissa : mantissa, exponent};
}

/** `magnitude` without its lowest `count` bits, rounded to nearest, ties to even. */
function roundedShift(magnitude, count) {
    const kept = magnitude >> count;
    const dropped = magnitude & ((1n << count) - 1n);
    const half = 1n << (count - 1n);
    return dropped > half || (dropped === half && (kept & 1n) === 1n) ? kept + 1n : kept;
}

/** `integer · 2^exponent`, the integer not zero, rounded once to a double, subnormal or infinite as it falls. */
function roundedDouble(integer, exponent) {
    const magnitude = integer < 0n ? -integer : integer;
    const unit = Math.max(exponent + magnitude.toString(2).length - SIGNIFICAND_BITS, LEAST_EXPONENT);
    const shift = BigInt(unit - exponent);
    const kept = shift <= 0n ? magnitude << -shift : roundedShift(magnitude, shift);
    // At most 2^53, so the conversion is exact, and so is the scaling short of overflow.
    const value = Number(kept) * 2 ** unit;
    return integer < 0n ? -value : value;
}

/** `p·q + addend` rounded once, as a fused multiply-add gives it. */
export function fusedMultiplyAdd(p, q, addend) {
    if (!Number.isFinite(p) || !Number.isFinite(q)) return p * q + addend;
    // The exact product of finite factors is finite, even where `p * q` overflows.
    if (!Number.isFinite(addend)) return addend;
    const [left, right, summand] = [partsOf(p), partsOf(q), partsOf(addend)];
    const productExponent = left.exponent + right.exponent;
    const exponent = Math.min(productExponent, summand.exponent);
    const exact = left.mantissa * right.mantissa * (1n << BigInt(productExponent - exponent))
        + summand.mantissa * (1n << BigInt(summand.exponent - exponent));
    // An exact zero has the sign that the two rounded operations give it.
    return exact === 0n ? p * q + addend : roundedDouble(exact, exponent);
}

/** A site is `[p, q, r, s]`, the sum `p·q + r·s`: it differs where fusing either product changes the double. */
export function fusionDiffers([p, q, r, s]) {
    const [leftProduct, rightProduct] = [p * q, r * s];
    const unfused = leftProduct + rightProduct;
    return !sameDouble(fusedMultiplyAdd(p, q, rightProduct), unfused)
        || !sameDouble(fusedMultiplyAdd(r, s, leftProduct), unfused);
}
