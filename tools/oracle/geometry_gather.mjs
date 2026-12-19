// The geometry data gathered (geometry proof decisions 1, 3 and 6): every case recorded by upstream's core and again by
// a copy of it compiled anew, which must answer alike, and the branches of the library's layer that the queries reached
// counted. The gather fails where a branch that decision 6 requires has no query; the counts it leaves are reported.
import {caseId} from './corpus.mjs';
import {gatherGeometryCases} from './geometry_corpus.mjs';
import {INDEX_FRACTIONS} from './geometry_plan.mjs';
import {observeFallbackWalks} from './geometry_observation.mjs';
import {recordGeometryCase} from './geometry_record.mjs';
import {assertSame, recordCase} from './solve_record.mjs';

/** What decision 6 requires of the queries, by the count of `branches` that must not be zero. */
export const REQUIRED_BRANCHES = {
    degenerateCycles: 'degenerate cycles',
    noSuccessorChains: 'no_successor chains',
    mergedRuns: 'merged runs',
    stripsWithHoles: 'strips with holes',
    transfersToPrevious: 'transfers to the previous strip',
    transfersToNext: 'transfers to the next strip',
};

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

/** The records of `cases` from upstream's core, held to those of a copy compiled anew, and the fallback walks seen. */
export function recordGeometryCases(upstream, cases) {
    const records = cases.map(geometryCase => recordGeometryCase(upstream.core, geometryCase));
    const {answer: again, fallbackWalks} = observeFallbackWalks(upstream,
        core => cases.map(geometryCase => recordGeometryCase(core, geometryCase)));
    again.forEach((record, i) => assertSame(record, records[i],
        `${caseId(cases[i].item)}: a copy of core compiled anew answered otherwise`));
    return {records, fallbackWalks};
}

const indexOf = records => ({
    fractions: INDEX_FRACTIONS,
    cases: records.map(({item, form}) => ({suite: item.suite, name: item.name, form})),
});

/** The roster cases that a count of `branches` reaches, apart from the sums. */
function summary(records, fallbackWalks) {
    const totals = branchTotals(records);
    const roster = records.filter(({kind}) => kind === 'roster');
    const reaching = name => roster.filter(({branches}) => branches[name] > 0).length;
    return `geometry: ${records.length} cases; ${JSON.stringify({...totals, fallbackWalks})}; `
        + `${roster.length} roster cases, ${reaching('chainsInValues')} with an unclosed chain in a value query and `
        + `${reaching('chainsInDigests')} in a digest query`;
}

/** Every case's record, the exhibits' graphs and the index, over `cases`. */
export function gatherGeometryOf(upstream, cases) {
    const {records, fallbackWalks} = recordGeometryCases(upstream, cases);
    const exhibitRecords = cases.filter(({kind}) => kind === 'exhibit').map(({item}) => recordCase(upstream, item));
    return {records, exhibitRecords, index: indexOf(records), fallbackWalks};
}

/** The whole geometry data, which fails unless its queries reach what decision 6 requires. */
export function gatherGeometry(upstream) {
    const gathered = gatherGeometryOf(upstream, gatherGeometryCases(upstream));
    const gaps = findBranchGaps(gathered.records);
    if (gaps.length > 0) throw new Error(`the geometry data fails decision 6: ${gaps.join('; ')}`);
    console.log(summary(gathered.records, gathered.fallbackWalks));
    return gathered;
}
