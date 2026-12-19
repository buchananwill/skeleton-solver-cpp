// The families that supply what the corpus lacks of single-loop input (single-loop proof decision 2), but `branches`. A
// case is `{family, name, deviation, vertices, options}`; the deviation is the register row that marks it, or null.
import {gatherCases} from './corpus.mjs';
import {reversedRing, reversedWeights, ring} from './boundary_shapes.mjs';
import {EXHIBITS, REFLEX_L} from './solve_exhibits.mjs';

/** The roster's single and weighted cases that are reversed, and the clean single fixtures that are weighted. */
const REVERSED_COUNT = 72;
const WEIGHTED_COUNT = 53;
/** The weights of `weighted_rosters`, cycling from edge 0. */
const WEIGHT_CYCLE = [1, 1.5, 2, 1.25];
const SORT_DEVIATION = 'diff_67';
const NAME = /^[a-z0-9_]+$/;

export const solveCaseId = ({family, name}) => `${family}_${name}`;

export const solveCase = (family, name, vertices, options = {}, deviation = null) =>
    ({family, name, deviation, vertices, options});

const rosterOf = (upstream, accepts) => gatherCases(upstream).filter(accepts);

function exhibits() {
    return EXHIBITS.map(([name, vertices, options]) => solveCase('exhibits', name, vertices, options));
}

/** The roster's single and weighted cases wound the other way, their weights following their edges. */
function rosterReversed(upstream) {
    const roster = rosterOf(upstream, ({suite}) => suite === 'single' || suite === 'weighted');
    if (roster.length !== REVERSED_COUNT) {
        throw new Error(`the roster holds ${roster.length} cases, not ${REVERSED_COUNT}`);
    }
    return roster.map(({suite, name, vertices, options}) => solveCase('roster_reversed', `${suite}_${name}`,
        reversedRing(vertices), options.weights === undefined ? {} : {weights: reversedWeights(options.weights)}));
}

/** The clean single fixtures under weights that cycle from edge 0. */
function weightedRosters(upstream) {
    const clean = rosterOf(upstream, ({suite, roster}) => suite === 'single' && roster === 'clean');
    if (clean.length !== WEIGHTED_COUNT) {
        throw new Error(`the clean fixtures number ${clean.length}, not ${WEIGHTED_COUNT}`);
    }
    return clean.map(({name, vertices}) => solveCase('weighted_rosters', name, vertices,
        {weights: vertices.map((_vertex, i) => WEIGHT_CYCLE[i % WEIGHT_CYCLE.length])}));
}

/** The triangle, the square and upstream's reflex L, wound widdershins and left as given. */
function unwound(upstream) {
    const named = name => rosterOf(upstream, item => item.suite === 'single' && item.name === name)[0].vertices;
    return [['triangle', named('triangle')], ['square', named('square')], ['l', REFLEX_L]]
        .map(([name, vertices]) => solveCase('unwound', name, reversedRing(vertices), {normaliseWinding: false}));
}

/** The regular polygon of `count` vertices, vertex `i` at `(cos(-2πi/count), sin(-2πi/count))`. */
const regularPolygon = count => ring(Array.from({length: count}, (_unused, i) => {
    const angle = (-2 * Math.PI * i) / count;
    return [Math.cos(angle), Math.sin(angle)];
}));

const WEIGHTS_23 = [3, 1, 3, 1, 3, 3, 3, 1, 1, 1, 1, 1, 1, 1, 1, 3, 3, 1, 3, 1, 1, 3, 1];
const WEIGHTS_27 = [1, 1, 1, 1, 3, 1, 3, 1, 3, 3, 3, 1, 1, 3, 3, 3, 1, 1, 1, 3, 3, 1, 3, 1, 1, 1, 1];

/** Node 5 section 5's two weighted witnesses of DIFF-67: the 23-gon must equal upstream, the 27-gon not. */
function sortWitnesses() {
    return [
        solveCase('sort', 'regular_23', regularPolygon(23), {weights: WEIGHTS_23}),
        solveCase('sort', 'regular_27', regularPolygon(27), {weights: WEIGHTS_27}, SORT_DEVIATION),
    ];
}

export function gatherNamedFamilies(upstream) {
    const cases = [
        ...exhibits(), ...rosterReversed(upstream), ...weightedRosters(upstream), ...unwound(upstream),
        ...sortWitnesses(),
    ];
    for (const item of cases) {
        if (!NAME.test(item.family) || !NAME.test(item.name)) {
            throw new Error(`${solveCaseId(item)} is no family and name`);
        }
    }
    return cases;
}
