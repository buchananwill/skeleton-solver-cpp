// The sites of a primitive where a product is summed (numeric decision 31): each `[p, q, r, s]` is the sum `p·q + r·s`
// that a compiler may contract. A site is named from the arguments, with upstream's own functions giving the
// intermediate vectors; whether fusing changes it is `numeric_fusion.mjs`'s, by exact arithmetic.
/** Both coefficients of `weightedRateSum`'s sum are 2^-52. */
const COEFFICIENT_EXPONENT = -52;
const LEAST_NORMAL_EXPONENT = -1022;
/** The binades from the least normal that a low operand is drawn from. */
const LOW_BINADES = 40;
/** Two operands of this binade sum into the next, which the coefficient takes to the binade from 2^-1021. */
const HIGH_EXPONENT = LEAST_NORMAL_EXPONENT - COEFFICIENT_EXPONENT;

/**
 * The arguments of a `weightedRateSum` site: two pairs, each summed and scaled by its coefficient before the two are
 * added. One pair, either at random, has a product that lands in the subnormals and rounds. The other's is exact, in a
 * binade whose unit is twice the subnormals', where a fused sum of the two can round differently.
 */
export function underflowingPairs(generator) {
    const low = () => generator.fusion() * 2 ** (LEAST_NORMAL_EXPONENT + generator.below(LOW_BINADES));
    const high = () => generator.magnitude() * 2 ** HIGH_EXPONENT;
    const [first, second] = generator.word() % 2 === 0 ? [low, high] : [high, low];
    return [first(), first(), second(), second()];
}

const sizeSites = vector => [[vector.x, vector.x, vector.y, vector.y]];
const dotSites = (a, b) => [[a.x, b.x, a.y, b.y]];
const crossSites = (a, b) => [[a.x, b.y, -b.x, a.y]];

/** The sites of every primitive that has them, from upstream's vector functions. */
export function siteBuilders(up) {
    const segmentSites = (a1, a2, b1, b2) => {
        const [dA, dB, diff] = [up.subtractVectors(a2, a1), up.subtractVectors(b2, b1), up.subtractVectors(b1, a1)];
        return [...crossSites(dA, dB), ...crossSites(diff, dB), ...crossSites(diff, dA)];
    };
    const tripleSites = ([row0, row1, row2]) => {
        const [first, second, third] = [
            [row1[1], row2[2], row1[2], row2[1]], [row1[0], row2[2], row1[2], row2[0]],
            [row1[0], row2[1], row1[1], row2[0]],
        ].map(terms => terms.map(Math.abs));
        const [sumFirst, sumSecond, sumThird] = [first, second, third].map(([p, q, r, s]) => p * q + r * s);
        const [x, y, z] = row0.map(Math.abs);
        return [first, second, third, [x, sumFirst, y, sumSecond], [z, sumThird, 1, x * sumFirst + y * sumSecond]];
    };
    const wedge = ([ring]) => ring.flatMap((vertex, i) => {
        const [first, second] = [vertex, ring[(i + 1) % ring.length]].map(held => up.subtractVectors(held, ring[0]));
        return crossSites(first, second);
    });
    return {
        hypotenuse: ([a, b]) => [[a, a, b, b]],
        weightedRateSum: ([termA, termB, weightA, weightB]) => [
            [up.CROSS_PRODUCT_ROUNDING_UNITS * up.UNIT_ROUNDOFF, weightA + weightB, 2 * up.UNIT_ROUNDOFF,
                Math.abs(termA) + Math.abs(termB)],
        ],
        triples: tripleSites,
        cramer: ([numerator, denominator, quotient, determinant]) => {
            const [forNumerator, forDenominator] = [numerator, denominator].map(up.determinant3RoundingBound);
            const sum = forNumerator + Math.abs(quotient) * forDenominator;
            return [
                [Math.abs(quotient), forDenominator, 1, forNumerator],
                [up.UNIT_ROUNDOFF, Math.abs(quotient), 1, sum / Math.abs(determinant)],
            ];
        },
        size: ([vector]) => sizeSites(vector),
        dot: ([a, b]) => dotSites(a, b),
        cross: ([a, b]) => crossSites(a, b),
        basis: ([from, to]) => sizeSites(up.subtractVectors(to, from)),
        weightedBasis: ([i, j, weightCw, weightWs]) =>
            sizeSites(up.addVectors(up.scaleVector(i, weightWs), up.scaleVector(j, weightCw))),
        alongRay: ([ray, t]) => [
            [ray.basisVector.x, t, ray.sourceVector.x, 1], [ray.basisVector.y, t, ray.sourceVector.y, 1],
        ],
        sine: ([a, b]) => [...crossSites(a, b), ...sizeSites(a), ...sizeSites(b)],
        direction: ([a, b]) => [...dotSites(a, b), ...crossSites(a, b), ...sizeSites(a), ...sizeSites(b)],
        lateral: ([separation, basis]) => [...crossSites(separation, basis), ...sizeSites(basis)],
        symmetricLateral: ([separation, basis1, basis2]) => [
            ...crossSites(separation, basis1), ...sizeSites(basis1), ...crossSites(separation, basis2),
            ...sizeSites(basis2),
        ],
        rays: ([ray1, ray2]) => [
            ...crossSites(ray1.basisVector, ray2.basisVector), ...dotSites(ray1.basisVector, ray2.basisVector),
            ...sizeSites(up.subtractVectors(ray2.sourceVector, ray1.sourceVector)),
        ],
        segments: ([a1, a2, b1, b2]) => segmentSites(a1, a2, b1, b2),
        area: wedge,
        perimeter: ([ring]) => ring.flatMap((vertex, i) =>
            sizeSites(up.subtractVectors(ring[(i + 1) % ring.length], vertex))),
        supportingLine: ([point, a, b]) => {
            const chord = up.subtractVectors(b, a);
            return [...crossSites(up.subtractVectors(point, a), chord), ...sizeSites(chord)];
        },
        segment: ([point, a, b]) => {
            const chord = up.subtractVectors(b, a);
            return [...dotSites(up.subtractVectors(point, a), chord), ...sizeSites(chord)];
        },
        crossings: ([ring]) => ring.flatMap((first, i) => ring.slice(i + 2).flatMap((second, offset) => {
            const j = i + 2 + offset;
            return segmentSites(first, ring[(i + 1) % ring.length], second, ring[(j + 1) % ring.length]);
        })),
    };
}
