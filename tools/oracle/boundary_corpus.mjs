// The boundary cases, in their families' order (boundary decision 55): the nine families built from integers and
// upstream's own constants, then the roster's cases with every loop reversed. A case's file lies at
// `<family>/<name>.boundary` under the boundary directory.
import {assertUniqueIds, gatherCases} from './corpus.mjs';
import {geometryFamilies} from './boundary_families_geometry.mjs';
import {inputFamilies} from './boundary_families_input.mjs';
import {boundaryCase, boundaryId, reversedRing, reversedWeights} from './boundary_shapes.mjs';

/** The suites whose cases are reversed, and the one whose cases are reversed again under `as_given`. */
const ROSTER_SUITES = ['single', 'weighted', 'holed'];
const HOLED_SUITE = 'holed';
/** Decision 55's counts: the roster's cases reversed under `normalise`, and the holed ones again under `as_given`. */
const REVERSED_COUNTS = {normalise: 93, as_given: 21};
const NAME = /^[a-z0-9_]+$/;

/** A loop wound the other way, its weights following the edges they belong to. */
const reversedLoop = ({vertices, weights}) =>
    ({vertices: reversedRing(vertices), weights: weights === undefined ? undefined : reversedWeights(weights)});

function reversedCase({suite, name, vertices, options}, normaliseWinding, tag) {
    const outline = reversedLoop({vertices, weights: options.weights});
    const reversed = {...options, weights: outline.weights, normaliseWinding};
    if (options.holes !== undefined) reversed.holes = options.holes.map(reversedLoop);
    return boundaryCase('roster_reversed', `${suite}_${name}${tag}`, outline.vertices, reversed);
}

function rosterReversed(upstream) {
    const roster = gatherCases(upstream).filter(item => ROSTER_SUITES.includes(item.suite));
    const holed = roster.filter(item => item.suite === HOLED_SUITE);
    if (roster.length !== REVERSED_COUNTS.normalise || holed.length !== REVERSED_COUNTS.as_given) {
        throw new Error(`the roster holds ${roster.length} cases and ${holed.length} holed, `
            + `not ${REVERSED_COUNTS.normalise} and ${REVERSED_COUNTS.as_given}`);
    }
    return [
        ...roster.map(item => reversedCase(item, true, '_normalise')),
        ...holed.map(item => reversedCase(item, false, '_as_given')),
    ];
}

export function gatherBoundaryCases(upstream) {
    const cases = [...inputFamilies(upstream), ...geometryFamilies(upstream), ...rosterReversed(upstream)];
    for (const item of cases) {
        if (!NAME.test(item.family) || !NAME.test(item.name)) {
            throw new Error(`${boundaryId(item)} is no family and name`);
        }
    }
    assertUniqueIds(cases, boundaryId);
    return cases;
}
