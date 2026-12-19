// The solve data gathered (single-loop proof decision 5): every case recorded, with the checks that a record makes of
// itself, and the cases beside their records. Upstream computes every expectation; the index names a deviation and
// judges nothing else.
import {gatherSolveCases} from './solve_corpus.mjs';
import {solveCaseId} from './solve_families.mjs';
import {recordCase} from './solve_record.mjs';

export function gatherSolve(upstream) {
    const cases = gatherSolveCases(upstream);
    return {cases, records: cases.map(item => recordCase(upstream, item, solveCaseId))};
}
