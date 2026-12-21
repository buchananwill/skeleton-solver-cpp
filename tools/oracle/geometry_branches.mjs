// The branches of the library's layer that the queries reach (geometry proof decision 6): counted from each case's
// answers in full, summed over the records, and the ones the decision requires held to be above zero.
import {isDeepStrictEqual} from 'node:util';

/** What decision 6 requires of the queries, by the count of `branches` that must not be zero. */
export const REQUIRED_BRANCHES = {
    degenerateCycles: 'degenerate cycles',
    noSuccessorChains: 'no_successor chains',
    mergedRuns: 'merged runs',
    stripsWithHoles: 'strips with holes',
    transfersToPrevious: 'transfers to the previous strip',
    transfersToNext: 'transfers to the next strip',
};

const countOf = (items, count) => items.reduce((total, item) => total + count(item), 0);
const valueOf = ({answer}) => 'value' in answer ? answer.value : undefined;

/** How many of what `select` takes from a projection's value the projections hold. */
const projected = (projections, select) =>
    countOf(projections, query => valueOf(query) === undefined ? 0 : select(valueOf(query)).length);

/** How many strips of the queries `holds` is true of. */
const stripsThat = (queries, holds) => countOf(queries, query => (valueOf(query) ?? []).filter(holds).length);

/** The strips of `policy` that differ from the strips of `corner_none` at their depth: each moved a corner. */
function transfersBy(strips, policy) {
    const none = new Map(strips.filter(({options}) => options.policy === 'corner_none')
        .map(({depth, answer}) => [String(depth), answer]));
    return strips.filter(({options, depth, answer}) => options.policy === policy && 'value' in answer
        && !isDeepStrictEqual(answer, none.get(String(depth)))).length;
}

/**
 * What a case's queries reached: the counts that decision 6 requires of the corpus, and `rejoined_mid_chain` chains,
 * which it counts and lets be zero.
 */
export function branchesOf(projections, strips) {
    const chains = reason => projected(projections, value => value.chains.filter(chain => chain.reason === reason));
    return {
        degenerateCycles: projected(projections, value => value.cycles),
        noSuccessorChains: chains('no_successor'),
        rejoinedChains: chains('rejoined_mid_chain'),
        mergedRuns: stripsThat(strips, ({walls}) => walls.length > 1),
        stripsWithHoles: stripsThat(strips, ({holes}) => holes.length > 0),
        transfersToPrevious: transfersBy(strips, 'corner_previous'),
        transfersToNext: transfersBy(strips, 'corner_next'),
    };
}

/** The sum of each count of `branches` over the records. */
export function branchTotals(records) {
    const totals = {};
    for (const {branches} of records) {
        for (const [name, count] of Object.entries(branches)) totals[name] = (totals[name] ?? 0) + count;
    }
    return totals;
}

/** What decision 6 requires and the records do not reach, each as a reason; none: every branch has a query. */
export function findBranchGaps(records) {
    const totals = branchTotals(records);
    return Object.entries(REQUIRED_BRANCHES).filter(([name]) => !(totals[name] > 0))
        .map(([, label]) => `no query reaches ${label}`);
}
