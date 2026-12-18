// The numeric vectors' files (numeric decision 29, oracle decisions 23 to 25, 30, 31 and 32). `parseVectors` shares no
// code with the two writers: it reads through the case reader's records, which know nothing of what is written.
import {writeUnder} from './corpus.mjs';
import {parseNumber, recordsOf} from './format_reader.mjs';
import {fileText, formatNumber, provenanceLines} from './format_writer.mjs';

/** Where the numeric vectors lie under an export's directory, and under `tests/oracle`. */
export const NUMERIC_DIRECTORY = 'numeric';

/** A group's file under that directory. */
export const numericPath = ({primitive, group}) => `${primitive}/${group}.vectors`;

/** A token of a vector: a double is spelled, and a count, an answer matrix or an enumerator is already text. */
const spelled = token => (typeof token === 'number' ? formatNumber(token) : token);

export function formatVectors({primitive, group, vectors}) {
    return fileText([
        'skeleton_numeric 1',
        `primitive ${primitive}`,
        `group ${group}`,
        `vectors ${vectors.length}`,
        ...vectors.map(({inputs, results}, i) =>
            ['vector', i, ...inputs.map(spelled), '=', ...results.map(spelled)].join(' ')),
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

/** Writes the numeric vectors and their index under `directory`. */
export function writeNumeric(groups, directory) {
    for (const group of groups) writeUnder(directory, numericPath(group), formatVectors(group));
    writeUnder(directory, 'index.txt', formatNumericIndex(groups));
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
    const refused = tokens.find(held => held !== '=' && !isValue(held));
    if (refused !== undefined) fields.fail(`not a value: '${refused}'`);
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
