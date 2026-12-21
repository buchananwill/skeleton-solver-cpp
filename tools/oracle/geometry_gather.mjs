// The geometry data gathered (geometry proof decisions 1, 3 and 6): every case recorded by upstream's core and again by
// a copy of it compiled anew, which must answer alike, and the branches of the library's layer that the queries reached
// counted. The gather fails where a branch that decision 6 requires has no query.
import {branchTotals, findBranchGaps} from './geometry_branches.mjs';
import {CASE_NAMING} from './corpus.mjs';
import {assertRecordsAgree} from './geometry_checks.mjs';
import {gatherGeometryCases} from './geometry_corpus.mjs';
import {observeFallbackWalks} from './geometry_observation.mjs';
import {INDEX_FRACTIONS} from './geometry_plan.mjs';
import {recordGeometryCase} from './geometry_record.mjs';
import {recordCase} from './solve_record.mjs';

/** The records of `cases` from upstream's core, held to those of a copy compiled anew, and the fallback walks seen. */
export function recordGeometryCases(upstream, cases) {
    const records = cases.map(geometryCase => recordGeometryCase(upstream.core, geometryCase));
    const {answer: again, fallbackWalks} = observeFallbackWalks(upstream,
        core => cases.map(geometryCase => recordGeometryCase(core, geometryCase)));
    assertRecordsAgree(cases, again, records);
    return {records, fallbackWalks};
}

const indexOf = records => ({
    fractions: INDEX_FRACTIONS,
    cases: records.map(({item, form}) => ({suite: item.suite, name: item.name, form})),
});

/** Every case's record, the exhibits' graphs and the index, over `cases`. */
export function gatherGeometryOf(upstream, cases) {
    const {records, fallbackWalks} = recordGeometryCases(upstream, cases);
    const exhibitRecords = cases.filter(({kind}) => kind === 'exhibit')
        .map(({item}) => recordCase(upstream, item, CASE_NAMING));
    return {records, exhibitRecords, index: indexOf(records), fallbackWalks};
}

/** What a gather reached, as one line. */
export const geometrySummary = ({records, fallbackWalks}) =>
    `geometry: ${records.length} cases; ${JSON.stringify({...branchTotals(records), fallbackWalks})}`;

/** The whole geometry data, which fails unless its queries reach what decision 6 requires. */
export function gatherGeometry(upstream) {
    const gathered = gatherGeometryOf(upstream, gatherGeometryCases(upstream));
    const gaps = findBranchGaps(gathered.records);
    if (gaps.length > 0) throw new Error(`the geometry data fails decision 6: ${gaps.join('; ')}`);
    return gathered;
}
