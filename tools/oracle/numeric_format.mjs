// The numeric vectors' files (numeric decision 29, oracle decisions 23 to 25, 30, 31 and 32). `parseVectors` shares no
// code with the two writers: it reads through the case reader's records, which know nothing of what is written.
import {parseNumber, recordsOf} from './format_reader.mjs';
import {fileText, provenanceLines} from './format_writer.mjs';

/** Where the numeric vectors lie under an export's directory, and under `tests/oracle`. */
export const NUMERIC_DIRECTORY = 'numeric';

/** A group's file under that directory. */
export const numericPath = ({primitive, group}) => `${primitive}/${group}.vectors`;

export function formatVectors({primitive, group, vectors}) {
    return fileText([
        'skeleton_numeric 1',
        `primitive ${primitive}`,
        `group ${group}`,
        `vectors ${vectors.length}`,
        ...vectors.map(({inputs, results}, i) => ['vector', i, ...inputs, '=', ...results].join(' ')),
        'end',
    ]);
}

export function formatNumericIndex(groups) {
    return fileText([
        'skeleton_numeric_index 1',
        ...provenanceLines(),
        `files ${groups.length}`,
        ...groups.map(({primitive, group, vectors}) => `file ${primitive} ${group} ${vectors.length}`),
        'end',
    ]);
}

const WORD = /^[a-z][a-z0-9_]*$/;
const DIGITS = /^[0-9]+$/;

/** A value is a number, a count or an answer matrix of digits, an enumerator's spelling, or `-` for none. */
function isValue(token) {
    if (token === '-' || DIGITS.test(token) || WORD.test(token)) return true;
    try {
        parseNumber(token);
        return true;
    } catch {
        return false;
    }
}

function readVector(fields) {
    const tokens = fields.rest().split(' ');
    const at = tokens.indexOf('=');
    if (at < 0 || tokens.indexOf('=', at + 1) >= 0) fields.fail("not one '=' between inputs and results");
    const [inputs, results] = [tokens.slice(0, at), tokens.slice(at + 1)];
    if (results.length === 0) fields.fail('a missing value');
    for (const token of tokens.filter(held => held !== '=')) {
        if (!isValue(token)) fields.fail(`not a value: '${token}'`);
    }
    return {inputs, results};
}

export function parseVectors(text) {
    const records = recordsOf(text);
    records.take('skeleton_numeric', [1], () => {});
    const primitive = records.take('primitive', [], fields => fields.caseWord());
    const group = records.take('group', [], fields => fields.caseWord());
    const count = records.take('vectors', [], fields => fields.whole());
    const vectors = Array.from({length: count}, (_unused, i) => records.take('vector', [i], readVector));
    records.finish();
    return {primitive, group, vectors};
}
