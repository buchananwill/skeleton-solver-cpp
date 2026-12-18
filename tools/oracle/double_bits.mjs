// The bit patterns of doubles, and the neighbours that they give: the one place that reads or builds a double's bits.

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

/** The next double above a positive finite one, and the next below. */
export const nextUp = value => doubleFromBits(doubleBits(value) + 1n);
export const nextDown = value => doubleFromBits(doubleBits(value) - 1n);

/** A positive finite double and its two neighbours, lowest first. */
export const around = value => [nextDown(value), value, nextUp(value)];

/** Two doubles that are the same bits, any NaN being the same as any other. */
export const sameDouble = (first, second) =>
    Number.isNaN(first) ? Number.isNaN(second) : doubleBits(first) === doubleBits(second);
