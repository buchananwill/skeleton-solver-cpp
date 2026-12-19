// The solve data's files (single-loop proof decision 1, oracle decisions 23 to 25, 30 to 32): the cases and traces in
// oracle 1's grammar unchanged, and `skeleton_solve_index 1` under a first line of its own. The index's parser shares
// no code with its writer: it reads through the case reader's records.
import {recordsOf, readProvenance} from './format_reader.mjs';
import {boundaryId} from './boundary_shapes.mjs';
import {recordFiles, fileText, provenanceLines} from './format_writer.mjs';
import {writeDataSet} from './data_sets.mjs';

/** `diff_` and two digits: the register row that marks a case, as the index spells it. */
const DEVIATION = /^diff_[0-9]{2}$/;

/** Where a case's file lies under the solve directory, by `extension`: `case` or `trace`. */
export const solvePath = (item, extension) => `${boundaryId(item)}.${extension}`;

export function formatSolveIndex(index) {
    return fileText([
        'skeleton_solve_index 1',
        ...provenanceLines(),
        `cases ${index.length}`,
        ...index.map(({family, name, deviation}) => `case ${family} ${name} ${deviation ?? '-'}`),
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

/** Writes every record's files and the index under `directory`. */
export function writeSolve({records, index}, directory) {
    const files = records.flatMap(record => recordFiles(record, solvePath, boundaryId));
    writeDataSet({files, index: formatSolveIndex(index)}, directory);
}
