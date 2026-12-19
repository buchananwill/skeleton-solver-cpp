// The solve data's cases, in their families' order (single-loop proof decision 2): the named families, then
// `branches`. A case's files lie at `<family>/<name>.case` and `.trace` under the solve directory.
import {assertUniqueIds} from './corpus.mjs';
import {outlineOf, prepareRaw} from './boundary_probe.mjs';
import {gatherNamedFamilies, solveCaseId} from './solve_families.mjs';
import {branchCases} from './solve_branches.mjs';

/** Fails where a case meets an outline predicate of DIFF-02, DIFF-03 or DIFF-66. */
export function assertNoOutlinePredicate(upstream, cases) {
    for (const item of cases) {
        const holding = outlineOf(upstream, prepareRaw(upstream, item)) ?? [];
        if (holding.length > 0) {
            throw new Error(`${solveCaseId(item)} meets the outline predicates ${holding.join(', ')}`);
        }
    }
}

export function gatherSolveCases(upstream) {
    const cases = [...gatherNamedFamilies(upstream), ...branchCases()];
    assertUniqueIds(cases, solveCaseId);
    assertNoOutlinePredicate(upstream, cases);
    return cases;
}
