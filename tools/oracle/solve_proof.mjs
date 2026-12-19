// The proof of the solve data of an export, from its text (single-loop proof decisions 1 and 5): the index, and every
// case and trace read back against a fresh solve from upstream, bit for bit, then the block coverage of the solves
// that node 7 ports. Answers with the failures; empty: proved.
import {isDeepStrictEqual} from 'node:util';
import {gatherCases} from './corpus.mjs';
import {SOLVE_DIRECTORY} from './data_sets.mjs';
import {parseCase, parseTrace} from './format_reader.mjs';
import {matchesLive, proveDataSet, asParsed} from './proof.mjs';
import {findCoverageGaps} from './solve_coverage.mjs';
import {gatherSolve} from './solve_data.mjs';
import {formatSolveIndex, parseSolveIndex, solvePath} from './solve_format.mjs';

function indexFailures(cases) {
    return text => [
        ...text === formatSolveIndex(cases) ? [] : ['differs from the live gather'],
        ...isDeepStrictEqual(parseSolveIndex(text), cases.map(({family, name, deviation}) =>
            ({family, name, deviation}))) ? [] : ['reads back as another index'],
    ];
}

/** The checks of a record's files: its case, and its trace unless upstream refused it. */
function fileChecks(record) {
    const caseCheck = {path: solvePath(record.item, 'case'), check: matchesLive(parseCase, asParsed(record))};
    if ('refusal' in record.outcome) return [caseCheck];
    const traceCheck = matchesLive(parseTrace, record.outcome.boundaries);
    return [caseCheck, {path: solvePath(record.item, 'trace'), check: traceCheck}];
}

/** The index and every file of `gathered` read back against it. */
export function proveSolveFiles({cases, records}, directory) {
    return proveDataSet(directory, SOLVE_DIRECTORY, {index: indexFailures(cases), files: records.flatMap(fileChecks)});
}

export function proveSolveData(upstream, directory) {
    const gathered = gatherSolve(upstream);
    // The corpus's single-loop cases, each named by its suite as a family.
    const corpus = gatherCases(upstream).filter(({options}) => options.holes === undefined)
        .map(item => ({...item, family: item.suite}));
    return [
        ...proveSolveFiles(gathered, directory),
        ...findCoverageGaps(upstream, [...corpus, ...gathered.cases]),
    ];
}
