// The families that supply what the corpus lacks of single-loop input (single-loop proof decision 2) and of holed input
// (holed proof decision 2), but `branches` and `holed_branches`. A case is a boundary case; one that carries a
// `deviation` is marked by that register row.
import {gatherCases} from './corpus.mjs';
import {reversedLoop} from './boundary_corpus.mjs';
import {boundaryId, caseOf, casesOf, reversedRing, ring} from './boundary_shapes.mjs';
import {EXHIBITS} from './solve_exhibits.mjs';
import {HOLED_EXHIBITS, HOLED_SPECIMENS} from './solve_holed_families.mjs';

/** The roster's single and weighted cases that are reversed, and the clean single fixtures that are weighted. */
const REVERSED_COUNT = 72;
const WEIGHTED_COUNT = 53;
/** The weights of `weighted_rosters`, cycling from edge 0. */
const WEIGHT_CYCLE = [1, 1.5, 2, 1.25];
const SORT_DEVIATION = 'diff_67';
/** Upstream's reflex L wound clockwise: the bare shape of the collinear samples. */
const REFLEX_L = ring([[100, 100], [100, 400], [250, 400], [250, 250], [400, 250], [400, 100]]);

const rosterOf = (upstream, accepts) => gatherCases(upstream).filter(accepts);

/** The roster's single and weighted cases wound the other way, their weights following their edges. */
function rosterReversed(upstream) {
    const roster = rosterOf(upstream, ({suite}) => suite === 'single' || suite === 'weighted');
    if (roster.length !== REVERSED_COUNT) {
        throw new Error(`the roster holds ${roster.length} cases, not ${REVERSED_COUNT}`);
    }
    const make = caseOf('roster_reversed');
    return roster.map(({suite, name, vertices, options}) => {
        const outline = reversedLoop({vertices, weights: options.weights});
        return make(`${suite}_${name}`, outline.vertices, {weights: outline.weights});
    });
}

/** The clean single fixtures under weights that cycle from edge 0. */
function weightedRosters(upstream) {
    const clean = rosterOf(upstream, ({suite, roster}) => suite === 'single' && roster === 'clean');
    if (clean.length !== WEIGHTED_COUNT) {
        throw new Error(`the clean fixtures number ${clean.length}, not ${WEIGHTED_COUNT}`);
    }
    const make = caseOf('weighted_rosters');
    return clean.map(({name, vertices}) =>
        make(name, vertices, {weights: vertices.map((_vertex, i) => WEIGHT_CYCLE[i % WEIGHT_CYCLE.length])}));
}

/** The triangle, the square and upstream's reflex L, wound widdershins and left as given. */
function unwound(upstream) {
    const named = name => rosterOf(upstream, item => item.suite === 'single' && item.name === name)[0].vertices;
    const make = caseOf('unwound');
    return [['triangle', named('triangle')], ['square', named('square')], ['l', REFLEX_L]]
        .map(([name, vertices]) => make(name, reversedRing(vertices), {normaliseWinding: false}));
}

const regularPolygon = count => ring(Array.from({length: count}, (_unused, i) => {
    const angle = (-2 * Math.PI * i) / count;
    return [Math.cos(angle), Math.sin(angle)];
}));

const WEIGHTS_23 = [3, 1, 3, 1, 3, 3, 3, 1, 1, 1, 1, 1, 1, 1, 1, 3, 3, 1, 3, 1, 1, 3, 1];
const WEIGHTS_27 = [1, 1, 1, 1, 3, 1, 3, 1, 3, 3, 3, 1, 1, 3, 3, 3, 1, 1, 1, 3, 3, 1, 3, 1, 1, 1, 1];

/** Node 5 section 5's two weighted witnesses of DIFF-67: the 23-gon must equal upstream, the 27-gon not. */
const witnessOf = caseOf('sort');
const WITNESS_23 = witnessOf('regular_23', regularPolygon(23), {weights: WEIGHTS_23});
const WITNESS_27 = {...witnessOf('regular_27', regularPolygon(27), {weights: WEIGHTS_27}), deviation: SORT_DEVIATION};
export const WITNESS_23_ID = boundaryId(WITNESS_23);
export const WITNESS_27_ID = boundaryId(WITNESS_27);

export const gatherNamedFamilies = upstream => [
    ...casesOf('exhibits', EXHIBITS), ...rosterReversed(upstream), ...weightedRosters(upstream), ...unwound(upstream),
    WITNESS_23, WITNESS_27,
];

/** The holed exhibits and specimens as cases of their two families (holed proof decision 2). */
export const gatherHoledFamilies = () => [
    ...casesOf('holed_exhibits', HOLED_EXHIBITS), ...casesOf('holed_specimens', HOLED_SPECIMENS),
];
