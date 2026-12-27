// The solve data's cases, in their families' order (single-loop proof decision 2, holed proof decision 2): the named
// families, `branches`, then the holed exhibits, specimens and `holed_branches`. A case's files lie at
// `<family>/<name>.case` and `.trace` under the solve directory. The gather records every case, with the checks that a
// record makes of itself and the sorts that the two witnesses must show; upstream computes every expectation, and the
// index names a deviation and judges nothing else.
import {gatherCases} from './corpus.mjs';
import {outlineOf, prepareRaw} from './boundary_probe.mjs';
import {BOUNDARY_NAMING, assertNamedCases, boundaryCase, boundaryId, hasHoles} from './boundary_shapes.mjs';
import {gatherNamedFamilies} from './solve_families.mjs';
import {branchCases, holedBranchCases} from './solve_branches.mjs';
import {gatherHoledFamilies} from './solve_holed_families.mjs';
import {recordCase} from './solve_record.mjs';
import {assertSortWitnesses} from './solve_sorts.mjs';

/** Fails where a case meets an outline predicate of DIFF-02, DIFF-03 or DIFF-66. */
export function assertNoOutlinePredicate(upstream, cases) {
    for (const item of cases) {
        const holding = outlineOf(upstream, prepareRaw(upstream, item)) ?? [];
        if (holding.length > 0) {
            throw new Error(`${boundaryId(item)} meets the outline predicates ${holding.join(', ')}`);
        }
    }
}

/** The corpus's cases that `accepts`, as the families' cases are shaped. */
const corpusCases = (upstream, accepts) => gatherCases(upstream).filter(accepts)
    .map(({suite, name, vertices, options}) => boundaryCase(suite, name, vertices, options));

/** The corpus's single-loop cases, as the families' cases are shaped. */
export const corpusSingleLoopCases = upstream => corpusCases(upstream, item => !hasHoles(item));

/** The corpus's holed cases, as the families' cases are shaped (holed proof decision 4). */
export const corpusHoledCases = upstream => corpusCases(upstream, hasHoles);

export function gatherSolveCases(upstream) {
    const cases = [
        ...gatherNamedFamilies(upstream), ...branchCases(), ...gatherHoledFamilies(), ...holedBranchCases(upstream),
    ].map(item => ({deviation: null, ...item}));
    assertNamedCases(cases);
    assertNoOutlinePredicate(upstream, cases);
    return cases;
}

/** The index's cases, as `{family, name, deviation}`. */
const indexOf = cases => cases.map(({family, name, deviation}) => ({family, name, deviation}));

/** The records of every case, whose items are the cases, and the index. */
export function gatherSolve(upstream) {
    const cases = gatherSolveCases(upstream);
    assertSortWitnesses(upstream, cases);
    return {records: cases.map(item => recordCase(upstream, item, BOUNDARY_NAMING)), index: indexOf(cases)};
}
