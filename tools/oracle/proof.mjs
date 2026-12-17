// The proofs of an export (oracle decisions 40, 41 and 47). Each answers with its failures; empty: proved.
import {createHash} from 'node:crypto';
import {existsSync, readFileSync, readdirSync} from 'node:fs';
import {join, relative} from 'node:path';
import {isDeepStrictEqual} from 'node:util';
import {caseId, casePath, gatherCases} from './corpus.mjs';
import {parseCase, parseNumber, parseTrace} from './format_reader.mjs';
import {recordCase} from './solve_record.mjs';

const DIGEST_TEST = 'packages/core/tests/straight-skeleton/full-graph-digest.test.ts';
/** Upstream's two tables of pins, and how many each holds at the pinned commit. */
const PIN_TABLES = [['PINNED_DIGESTS', 60], ['HOLED_PINNED_DIGESTS', 21]];
const PINNED_SUITES = new Set(['single', 'holed']);
const NUMBER_COUNT = 39;
const INDEX_CASE = /^case ([a-z0-9_]+) ([a-z0-9_]+) (\S+) (\S+) (.+)$/;

const readText = (directory, path) => readFileSync(join(directory, path), 'utf8');

function linesOf(text) {
    const lines = text.split(/\r?\n/);
    if (lines.at(-1) === '') lines.pop();
    return lines;
}

function readIndex(directory) {
    const [format, upstream, runtime, compiler, count, ...rows] = linesOf(readText(directory, 'index.txt'));
    const end = rows.pop();
    const matches = rows.map(line => INDEX_CASE.exec(line));
    const sound = format === 'skeleton_index 1' && upstream?.startsWith('upstream ')
        && runtime?.startsWith('runtime ') && compiler?.startsWith('compiler ')
        && count === `cases ${rows.length}` && end === 'end' && matches.every(match => match !== null);
    if (!sound) throw new Error(`${directory}: index.txt is not a skeleton index`);
    const cases = matches.map(([, suite, name, authority, roster, title]) => ({suite, name, authority, roster, title}));
    if (new Set(cases.map(caseId)).size !== cases.length) throw new Error(`${directory}: index.txt names a case twice`);
    return cases;
}

/** Every file under `directory`, as `/`-separated relative paths; none where it does not exist. */
function filesUnder(directory) {
    if (!existsSync(directory)) return [];
    return readdirSync(directory, {recursive: true, withFileTypes: true})
        .filter(entry => entry.isFile())
        .map(entry => relative(directory, join(entry.parentPath, entry.name)).replaceAll('\\', '/'));
}

/** A corpus's golden cases: each one's case file, with the authority that reviewed it (decision 45). */
export function readGoldens(directory) {
    if (!existsSync(join(directory, 'index.txt'))) return new Map();
    return new Map(readIndex(directory)
        .filter(row => row.authority !== 'upstream')
        .map(row => [casePath(row, 'case'), row.authority]));
}

/** A fresh index, with each golden's authority as the other corpus states it. */
function withAuthorities(indexText, goldens) {
    return indexText.split('\n').map(line => {
        const [kind, suite, name, , ...rest] = line.split(' ');
        const authority = kind === 'case' ? goldens.get(casePath({suite, name}, 'case')) : undefined;
        return authority === undefined ? line : [kind, suite, name, authority, ...rest].join(' ');
    }).join('\n');
}

function expectedBytes(directory, path, goldens) {
    return path === 'index.txt'
        ? Buffer.from(withAuthorities(readText(directory, path), goldens))
        : readFileSync(join(directory, path));
}

/**
 * Compares `otherDirectory` with a fresh export, byte for byte and file for file. A golden's differing case file is
 * reported and fails nothing (decision 47); a fresh export holds no golden.
 */
export function compareTrees(freshDirectory, otherDirectory) {
    const goldens = readGoldens(otherDirectory);
    const fresh = new Set(filesUnder(freshDirectory));
    const other = new Set(filesUnder(otherDirectory));
    const failures = [];
    const reports = [];
    for (const path of [...new Set([...fresh, ...other])].sort()) {
        if (!other.has(path)) failures.push(`missing: ${path}`);
        else if (!fresh.has(path)) failures.push(`surplus: ${path}`);
        else if (!expectedBytes(freshDirectory, path, goldens).equals(readFileSync(join(otherDirectory, path)))) {
            (goldens.has(path) ? reports : failures).push(`differs: ${path}`);
        }
    }
    return {failures, reports};
}

/** The pins of upstream's digest test, by fixture name, read from its pinned blob. */
export function readPinnedDigests(sources) {
    const source = sources.get(DIGEST_TEST);
    if (source === undefined) throw new Error(`the pinned blobs hold no ${DIGEST_TEST}`);
    const pins = new Map(PIN_TABLES.flatMap(([table, count]) => {
        const body = new RegExp(`^const ${table}: Record<string, string> = \\{\\r?\\n([\\s\\S]*?)^\\};`, 'm')
            .exec(source)?.[1] ?? '';
        const rows = [...body.matchAll(/^\s+'((?:[^'\\]|\\.)*)': '([0-9a-f]{64})',\r?$/gm)];
        if (rows.length !== count) throw new Error(`${table} holds ${rows.length} pins, not ${count}`);
        return rows.map(([, name, digest]) => [name.replace(/\\(.)/g, '$1'), digest]);
    }));
    const total = PIN_TABLES.reduce((sum, [, count]) => sum + count, 0);
    if (pins.size !== total) throw new Error('two pins share a name');
    return pins;
}

/** The digest of a solved case in upstream's byte layout, rebuilt from the two texts alone. */
export function digestFromText(caseText, traceText) {
    const {outcome} = parseCase(caseText);
    if (!('stepped' in outcome)) throw new Error('a refused case has no digest');
    const {graph, complete} = outcome.stepped.result;
    const {accepted} = parseTrace(traceText).at(-1);

    const chunks = [];
    const put = (size, write, value) => {
        const chunk = Buffer.alloc(size);
        chunk[write](value);
        chunks.push(chunk);
    };
    const uint8 = value => put(1, 'writeUInt8', value);
    const int32 = value => put(4, 'writeInt32BE', value);
    const uint32 = value => put(4, 'writeUInt32BE', value);
    const float64 = value => put(8, 'writeDoubleBE', value);
    const edgeBytes = ({id, source, target, basisVector}) => {
        int32(id);
        int32(source);
        int32(target ?? -1);
        float64(basisVector.x);
        float64(basisVector.y);
    };

    uint8(complete ? 1 : 0);
    uint32(graph.nodes.length);
    for (const {id, position} of graph.nodes) {
        int32(id);
        float64(position.x);
        float64(position.y);
    }
    uint32(graph.numExteriorNodes);
    graph.edges.slice(0, graph.numExteriorNodes).forEach(edgeBytes);
    uint32(graph.interiorEdges.length);
    for (const interior of graph.interiorEdges) {
        edgeBytes(graph.edges[interior.id]);
        int32(interior.clockwiseExteriorEdgeIndex);
        int32(interior.widdershinsExteriorEdgeIndex);
        uint8(interior.maxOffset === undefined ? 0 : 1);
        if (interior.maxOffset !== undefined) float64(interior.maxOffset);
        uint8(interior.culled ? 1 : 0);
        float64(interior.length);
    }
    uint8(1);
    uint32(accepted.length);
    for (const flag of accepted) uint8(flag ? 1 : 0);
    return createHash('sha256').update(Buffer.concat(chunks)).digest('hex');
}

/** Every pin matches the digest of the one case that bears its name. */
export function provePins(sources, directory) {
    const rows = readIndex(directory).filter(row => PINNED_SUITES.has(row.suite));
    return [...readPinnedDigests(sources)].flatMap(([title, pin]) => {
        const matches = rows.filter(row => row.title === title);
        if (matches.length !== 1) return [`pin ${title}: ${matches.length} cases bear the name`];
        const [row] = matches;
        const digest = digestFromText(
            readText(directory, casePath(row, 'case')), readText(directory, casePath(row, 'trace')));
        return digest === pin ? [] : [`pin ${title}: the digest from ${casePath(row, 'case')} differs`];
    });
}

/** Whether a `numbers.txt` line's spelling reads back as its bit pattern, any NaN as NaN. */
function givesItsBits(line) {
    const match = /^number (\S+) ([0-9a-f]{16})$/.exec(line);
    if (match === null) return false;
    const view = new DataView(new ArrayBuffer(8));
    view.setBigUint64(0, BigInt(`0x${match[2]}`));
    return Object.is(parseNumber(match[1]), view.getFloat64(0));
}

function proveNumbers(directory) {
    const [format, ...lines] = linesOf(readText(directory, 'numbers.txt'));
    const end = lines.pop();
    if (format !== 'skeleton_numbers 1' || end !== 'end' || lines.length !== NUMBER_COUNT) {
        return [`numbers.txt: not ${NUMBER_COUNT} numbers between its first line and 'end'`];
    }
    return lines.filter(line => !givesItsBits(line)).map(line => `numbers.txt: ${line}`);
}

/** A live record in the shape the reader answers with: no `detail`, no `context`, an option only where it says one. */
function asParsed({item, outcome}) {
    const {normaliseWinding, holes, ...options} = item.options;
    const input = {
        vertices: item.vertices,
        options: {
            ...options,
            holes: holes?.length > 0 ? holes : undefined,
            normaliseWinding: normaliseWinding === false ? false : undefined,
        },
    };
    if ('refusal' in outcome) return {...input, outcome: {refusal: outcome.refusal}};
    const {snapshots, result, firstFailedSnapshot} = outcome.stepped;
    const {graph, complete, normalisation, weights, loopMaps} = result;
    const diagnostics = result.diagnostics.map(({detail: _detail, ...kept}) => kept);
    const read = {graph, complete, diagnostics, normalisation, weights, loopMaps};
    return {...input, outcome: {stepped: {snapshots, result: read, firstFailedSnapshot}}};
}

/** Without the keys that say nothing: an undefined value, and `culled: false`. */
function canonical(value) {
    if (Array.isArray(value)) return value.map(canonical);
    if (value === null || typeof value !== 'object') return value;
    return Object.fromEntries(Object.entries(value)
        .filter(([key, held]) => held !== undefined && !(key === 'culled' && held === false))
        .map(([key, held]) => [key, canonical(held)]));
}

/** The file at `path`, read back, against what the live solve gave: bit for bit, by `Object.is`. */
function difference(directory, path, parse, expected) {
    let read;
    try {
        read = parse(readText(directory, path));
    } catch (error) {
        return [`${path}: ${error instanceof Error ? error.message : String(error)}`];
    }
    return isDeepStrictEqual(canonical(read), canonical(expected)) ? [] : [`${path}: differs from the live solve`];
}

/** One indexed case against a fresh solve of it: the files it names, and what differs. */
function proveCase(upstream, item, row, directory) {
    const record = recordCase(upstream, item);
    const failures = row.title === item.title && row.roster === item.roster
        ? []
        : [`index.txt: the line of ${caseId(item)} is not upstream's`];
    const caseFile = casePath(row, 'case');
    failures.push(...difference(directory, caseFile, parseCase, asParsed(record)));
    if ('refusal' in record.outcome) return {files: [caseFile], failures};
    const traceFile = casePath(row, 'trace');
    failures.push(...difference(directory, traceFile, parseTrace, record.outcome.boundaries));
    return {files: [caseFile, traceFile], failures};
}

/**
 * Proves an export from its text: the numbers, every indexed case's snapshots and boundaries against a live solve,
 * and that the index and the files name each other. The pins are {@link provePins}'s.
 */
export function proveExport(upstream, directory) {
    const items = new Map(gatherCases(upstream).map(item => [caseId(item), item]));
    const named = new Set(['index.txt', 'numbers.txt']);
    const failures = proveNumbers(directory);
    for (const row of readIndex(directory)) {
        const item = items.get(caseId(row));
        const proof = item === undefined
            ? {files: [], failures: [`index.txt: upstream has no case ${caseId(row)}`]}
            : proveCase(upstream, item, row, directory);
        proof.files.forEach(file => named.add(file));
        failures.push(...proof.failures);
    }
    const files = new Set(filesUnder(directory));
    return [
        ...failures,
        ...[...named].filter(path => !files.has(path)).map(path => `missing: ${path}`),
        ...[...files].filter(path => !named.has(path)).map(path => `surplus: ${path}`),
    ];
}
