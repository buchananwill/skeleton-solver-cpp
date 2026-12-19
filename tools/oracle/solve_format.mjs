// The solve data's files (single-loop proof decision 1, oracle decisions 23 to 25, 30 to 32): the cases and traces in
// oracle 1's grammar unchanged, and `skeleton_solve_index 1` under a first line of its own. The index's parser shares
// no code with its writer: it reads through the case reader's records.
import {recordsOf, readProvenance} from './format_reader.mjs';
import {formatCase, formatTrace, fileText, provenanceLines} from './format_writer.mjs';
import {writeDataSet} from './data_sets.mjs';
import {solveCaseId} from './solve_families.mjs';

/** `diff_` and two digits: the register row that marks a case, as the index spells it. */
const DEVIATION = /^diff_[0-9]{2}$/;

/** Where a case's file lies under the solve directory, by `extension`: `case` or `trace`. */
export const solvePath = ({family, name}, extension) => `${family}/${name}.${extension}`;

export function formatSolveIndex(cases) {
    return fileText([
        'skeleton_solve_index 1',
        ...provenanceLines(),
        `cases ${cases.length}`,
        ...cases.map(({family, name, deviation}) => `case ${family} ${name} ${deviation ?? '-'}`),
        'end',
    ]);
}

/** The index's cases, as `{family, name, deviation}`, in its order. */
export function parseSolveIndex(text) {
    const records = recordsOf(text);
    records.take('skeleton_solve_index', [1], () => {});
    readProvenance(records);
    const count = records.take('cases', [], fields => fields.whole());
    const cases = Array.from({length: count}, () => records.take('case', [], fields => ({
        family: fields.caseWord(),
        name: fields.caseWord(),
        deviation: fields.optional(() => {
            const word = fields.word();
            return DEVIATION.test(word) ? word : fields.fail(`no deviation '${word}'`);
        }) ?? null,
    })));
    records.finish();
    return cases;
}

/** The files of a record: its case, and its trace unless it was refused. */
export function solveFiles(record) {
    const trace = formatTrace(record);
    return [
        {path: solvePath(record.item, 'case'), text: formatCase(record, solveCaseId)},
        ...trace === null ? [] : [{path: solvePath(record.item, 'trace'), text: trace}],
    ];
}

/** Writes every record's files and the index under `directory`. */
export function writeSolve({records, cases}, directory) {
    writeDataSet({files: records.flatMap(solveFiles), index: formatSolveIndex(cases)}, directory);
}
