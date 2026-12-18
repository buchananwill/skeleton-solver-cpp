// The boundary cases, in their families' order (boundary decision 55): the nine families built from integers and
// upstream's own constants, then the roster's cases with every loop reversed. A case's file lies at
// `<family>/<name>.boundary` under the boundary directory.
import {gatherCases} from './corpus.mjs';
import {geometryFamilies} from './boundary_families_geometry.mjs';
import {inputFamilies} from './boundary_families_input.mjs';
import {boundaryCase, boundaryId, reversedRing, reversedWeights} from './boundary_shapes.mjs';

/** The suites whose 93 cases are reversed, and the one whose 21 are reversed again under `as_given`. */
const ROSTER_SUITES = ['single', 'weighted', 'holed'];
const HOLED_SUITE = 'holed';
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
    return [
        ...roster.map(item => reversedCase(item, true, '_normalise')),
        ...roster.filter(item => item.suite === HOLED_SUITE).map(item => reversedCase(item, false, '_as_given')),
    ];
}

export function gatherBoundaryCases(upstream) {
    const cases = [...inputFamilies(upstream), ...geometryFamilies(upstream), ...rosterReversed(upstream)];
    const ids = new Set();
    for (const item of cases) {
        const id = boundaryId(item);
        if (!NAME.test(item.family) || !NAME.test(item.name)) throw new Error(`${id} is no family and name`);
        if (ids.has(id)) throw new Error(`two boundary cases are named ${id}`);
        ids.add(id);
    }
    return cases;
}
