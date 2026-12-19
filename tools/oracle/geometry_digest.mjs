// FNV-1a of 64 bits over a text of ASCII lines (geometry proof decision 4): the offset basis, then for each byte an
// exclusive or with it and a multiplication by the prime 0x100000001b3, modulo 2^64. The state is two 32-bit halves so
// that a digest over many millions of bytes costs no `BigInt`; its tests hold it to the published vectors.
const OFFSET_BASIS_HIGH = 0xcbf29ce4;
const OFFSET_BASIS_LOW = 0x84222325;
/** The prime is 2^40 + 0x1b3: its low part multiplies both halves and its power of two moves the low half up 8 bits. */
const PRIME_LOW_PART = 0x1b3;
const HALF = 2 ** 32;
const ASCII_LIMIT = 0x80;

const hexOf = half => half.toString(16).padStart(8, '0');

/** The 16 lower-case hexadecimal digits of the digest of `text`, which must be ASCII. */
export function fnv1a64(text) {
    let high = OFFSET_BASIS_HIGH;
    let low = OFFSET_BASIS_LOW;
    for (let i = 0; i < text.length; i++) {
        const code = text.charCodeAt(i);
        if (code >= ASCII_LIMIT) throw new Error('a digest is of ASCII text');
        const mixedLow = (low ^ code) >>> 0;
        const product = mixedLow * PRIME_LOW_PART;
        high = (Math.imul(high, PRIME_LOW_PART) + (mixedLow << 8) + Math.floor(product / HALF)) >>> 0;
        low = product % HALF;
    }
    return `${hexOf(high)}${hexOf(low)}`;
}

/** The digest of lines, each ended by a line feed. */
export const digestOfLines = lines => fnv1a64(lines.map(line => `${line}\n`).join(''));
