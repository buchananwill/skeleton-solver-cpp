// The proof of the solve data of an export, from its text (single-loop proof decisions 1 and 5): the index, and every
// case and trace read back against a fresh solve from upstream, bit for bit, then the block coverage of the solves
// that nodes 7 and 8 port (holed proof decision 5). Answers with the failures; empty: proved.
import {SOLVE_DIRECTORY} from './data_sets.mjs';
import {BOUNDARY_NAMING} from './boundary_shapes.mjs';
import {expectedFiles, indexFailures, liveCheck, proveDataSet} from './proof.mjs';
import {findCoverageGaps} from './solve_coverage.mjs';
import {corpusHoledCases, corpusSingleLoopCases} from './solve_corpus.mjs';
import {formatSolveIndex, parseSolveIndex} from './solve_format.mjs';

/** The index and every file of `gathered` read back against it. */
export function proveSolveFiles({index, records}, directory) {
    const files = records.flatMap(record => expectedFiles(record, BOUNDARY_NAMING).map(liveCheck));
    return proveDataSet(directory, SOLVE_DIRECTORY, {
        index: indexFailures(formatSolveIndex, parseSolveIndex, index),
        files,
    });
}

/** The files of `gathered`, as an export holds them, and the coverage of its cases and the corpus's, holed or not. */
export function proveSolveData(upstream, gathered, directory) {
    const cases = gathered.records.map(({item}) => item);
    return [
        ...proveSolveFiles(gathered, directory),
        ...findCoverageGaps(upstream, [...corpusSingleLoopCases(upstream), ...corpusHoledCases(upstream), ...cases]),
    ];
}
