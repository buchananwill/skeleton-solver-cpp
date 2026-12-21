// The bit patterns of doubles, and the neighbours that they give: the one place that reads or builds a double's bits.

/** The bits of a double's stored fraction. */
export const FRACTION_BITS = 52n;

/** The IEEE 754 bit pattern of a double, as a `BigInt`. */
export function doubleBits(value) {
    const view = new DataView(new ArrayBuffer(8));
    view.setFloat64(0, value);
    return view.getBigUint64(0);
}

/** The double whose IEEE 754 bit pattern is `bits`. */
export function doubleFromBits(bits) {
    const view = new DataView(new ArrayBuffer(8));
    view.setBigUint64(0, bits);
    return view.getFloat64(0);
}

const HEX_VIEW = new DataView(new ArrayBuffer(8));
const NAN_BITS = '7ff8000000000000';

/** A 32-bit half as its 8 lower-case hexadecimal digits. */
export const hex32 = half => half.toString(16).padStart(8, '0');

/** A double's 16 lower-case hexadecimal bits, any NaN as the canonical one (geometry proof decision 4). */
export function doubleHex(value) {
    if (Number.isNaN(value)) return NAN_BITS;
    HEX_VIEW.setFloat64(0, value);
    return [0, 4].map(at => hex32(HEX_VIEW.getUint32(at))).join('');
}

/** The next double above a positive finite one, and the next below. */
export const nextUp = value => doubleFromBits(doubleBits(value) + 1n);
export const nextDown = value => doubleFromBits(doubleBits(value) - 1n);

/** A positive finite double and its two neighbours, lowest first. */
export const around = value => [nextDown(value), value, nextUp(value)];

/** Two doubles that are the same bits, any NaN being the same as any other. */
export const sameDouble = (first, second) =>
    Number.isNaN(first) ? Number.isNaN(second) : doubleBits(first) === doubleBits(second);

/** The two doubles below a positive one, the one itself and the one above it. */
export const aroundTwoBelow = value => {
    const bits = doubleBits(value);
    return [-2n, -1n, 0n, 1n].map(step => doubleFromBits(bits + step));
};

/**
 * The least positive double in [`low`, `high`] at which `holds` is true, where it is false at `low` and true at `high`:
 * found on the bit patterns, which order the positive doubles. Fails where the two ends do not switch. The bisection
 * assumes `holds` switches once; the boundary coverage check compares the rows either side of each switch it finds.
 */
export function leastHolding(low, high, holds) {
    if (holds(low) || !holds(high)) throw new Error(`no switch between ${low} and ${high}`);
    let [below, above] = [doubleBits(low), doubleBits(high)];
    while (above - below > 1n) {
        const middle = (below + above) / 2n;
        if (holds(doubleFromBits(middle))) above = middle;
        else below = middle;
    }
    return doubleFromBits(above);
}
