// The rings the boundary families are made of, and how a case is named and filed (boundary decisions 54 and 55).
import {assertUniqueIds} from './corpus.mjs';
import {around, aroundTwoBelow} from './double_bits.mjs';

/**
 * The bracket of a bisection for a threshold that lies about the perceptual floor. Each such row moves a vertex off a
 * line through the centre of its shape, so that normalisation leaves the moved coordinate all of its bits, and one ulp
 * of it moves what the threshold measures by one ulp of that.
 */
export const FLOOR_BRACKET = [1e-9, 1e-2];

export const ring = points => points.map(([x, y]) => ({x, y}));

/** The box between two corners, wound clockwise (negative signed area): the outline's winding. */
export const clockwiseBox = (x0, y0, x1, y1) => ring([[x0, y0], [x0, y1], [x1, y1], [x1, y0]]);

/** The box between two corners, wound widdershins: a hole's winding. */
export const widdershinsBox = (x0, y0, x1, y1) => ring([[x0, y0], [x1, y0], [x1, y1], [x0, y1]]);

/** The outline most families use: ten units square. */
export const OUTLINE = clockwiseBox(0, 0, 10, 10);

/** A ring of three vertices of almost no area, which is a degenerate hole. */
export const SLIVER = ring([[2, 2], [8, 2], [5, 2 + 1e-9]]);

export const reversedRing = vertices => vertices.toReversed();

/** A hole of `vertices`, with its `weights` where it has them. */
export const holeOf = (vertices, weights) => weights === undefined ? {vertices} : {vertices, weights};

/** Options of holes, each given as a ring or as a hole with weights. */
export const withHoles = (holes, extra = {}) =>
    ({holes: holes.map(hole => Array.isArray(hole) ? holeOf(hole) : hole), ...extra});

/** The weights of a ring reversed, edge `j` taking those of edge `(m - 2 - j) mod m` (boundary decision 32). */
export const reversedWeights = weights =>
    weights.map((_weight, j) => weights[(weights.length - 2 - j + weights.length) % weights.length]);

/** A ring with a vertex at the middle of each of its edges, which canonicalisation removes. */
export const withMidpoints = vertices => vertices.flatMap((vertex, i) => {
    const next = vertices[(i + 1) % vertices.length];
    return [vertex, {x: vertex.x * 0.5 + next.x * 0.5, y: vertex.y * 0.5 + next.y * 0.5}];
});

export const boundaryCase = (family, name, vertices, options = {}) => ({family, name, vertices, options});

/** Whether a case's options give it a hole. */
export const hasHoles = ({options}) => (options.holes ?? []).length > 0;

/** A family's constructor of cases, which binds the family once. */
export const caseOf = family => (name, vertices, options) => boundaryCase(family, name, vertices, options);

/** The cases of one family, from entries `[name, vertices, options]`. */
export const casesOf = (family, entries) =>
    entries.map(([name, vertices, options]) => boundaryCase(family, name, vertices, options));

/** An entry `[name, vertices, options]` of a name and a shape `[vertices, options]`. */
export const named = (name, [vertices, options]) => [name, vertices, options];

/** A case's id. */
export const boundaryId = ({family, name}) => `${family}/${name}`;

/** Where a case's file of one `extension` lies under a data directory. */
export const boundaryFile = (item, extension) => `${boundaryId(item)}.${extension}`;

/** Where a case's file lies under the boundary directory. */
export const boundaryPath = item => boundaryFile(item, 'boundary');

/** How the boundary data's cases are named in a failure and filed: one concept, held once. */
export const BOUNDARY_NAMING = {identify: boundaryId, pathOf: boundaryFile};

/** The case of `cases` that has the id `id`. */
export const caseNamed = (cases, id) => cases.find(item => boundaryId(item) === id);

const NAME = /^[a-z0-9_]+$/;

/** Fails where a case has a family or a name that is no lower-case words, or two cases have one id. */
export function assertNamedCases(cases) {
    for (const item of cases) {
        if (!NAME.test(item.family) || !NAME.test(item.name)) {
            throw new Error(`${boundaryId(item)} is no family and name`);
        }
    }
    assertUniqueIds(cases, boundaryId);
}

/** A double and its neighbours, each beside the word that names its place in a case's name. */
export const aroundNamed = value => {
    const doubles = around(value);
    return ['below', 'at', 'above'].map((place, i) => [place, doubles[i]]);
};

/** The words that name the places of {@link aroundTwoBelow}'s doubles, in its order. */
export const TWO_BELOW_PLACES = ['below_2', 'below_1', 'at', 'above_1'];

/** The two doubles below a threshold, it and the one above, each beside the word that names its place. */
export const aroundTwoBelowNamed = value => {
    const doubles = aroundTwoBelow(value);
    return TWO_BELOW_PLACES.map((place, i) => [place, doubles[i]]);
};
