// The rings the boundary families are made of, and the search that places an input at a threshold upstream itself
// shows (boundary decisions 54 and 55). Every number here is an integer, a named double or one found by asking
// upstream; no condition of upstream's is restated.
import {doubleBits, doubleFromBits} from './double_bits.mjs';

export const ring = points => points.map(([x, y]) => ({x, y}));

/** A square wound clockwise (negative signed area), the outline's winding. */
export const clockwiseSquare = (side, x = 0, y = 0) =>
    ring([[x, y], [x, y + side], [x + side, y + side], [x + side, y]]);

/** A square wound widdershins, a hole's winding. */
export const widdershinsSquare = (low, high) => ring([[low, low], [high, low], [high, high], [low, high]]);

export const reversedRing = vertices => vertices.toReversed();

/** The weights of a ring reversed, edge `j` taking those of edge `(m - 2 - j) mod m` (boundary decision 32). */
export const reversedWeights = weights =>
    weights.map((_weight, j) => weights[(weights.length - 2 - j + weights.length) % weights.length]);

/** A ring with a vertex at the middle of each of its edges, which canonicalisation removes. */
export const withMidpoints = vertices => vertices.flatMap((vertex, i) => {
    const next = vertices[(i + 1) % vertices.length];
    return [vertex, {x: vertex.x * 0.5 + next.x * 0.5, y: vertex.y * 0.5 + next.y * 0.5}];
});

export const boundaryCase = (family, name, vertices, options = {}) => ({family, name, vertices, options});

/** A case's id, which is also where its file lies under the boundary directory, less the extension. */
export const boundaryId = ({family, name}) => `${family}/${name}`;

/**
 * The least positive double in [`low`, `high`] at which `holds` is true, where it is false at `low` and true at `high`:
 * found on the bit patterns, which order the positive doubles. Fails where the two ends do not switch.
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

/** The two doubles below a positive one, the one itself and the one above it. */
export const aroundTwoBelow = value => {
    const bits = doubleBits(value);
    return [-2n, -1n, 0n, 1n].map(step => doubleFromBits(bits + step));
};
