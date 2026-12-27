// The proof of an export, and the comparison with a committed corpus (oracle decisions 40, 41 and 47).
import {createHash} from 'node:crypto';
import {existsSync, readFileSync, readdirSync} from 'node:fs';
import {join, relative} from 'node:path';
import {isDeepStrictEqual} from 'node:util';
import {CASE_NAMING, caseId, casePath, gatherCases} from './corpus.mjs';
import {DATA_DIRECTORIES, NUMERIC_DIRECTORY, dataPrefix} from './data_sets.mjs';
import {doubleFromBits, sameDouble} from './double_bits.mjs';
import {parseCase, parseIndex, parseNumbers, parseNumber, parseTrace} from './format_reader.mjs';
import {RUNTIME_WORD, isRefused, provenanceLines} from './format_writer.mjs';
import {gatherNumericGroups} from './numeric_corpus.mjs';
import {formatNumericIndex, numericPath, parseVectors} from './numeric_format.mjs';
import {recordCase} from './solve_record.mjs';

export const DIGEST_TEST = 'packages/core/tests/straight-skeleton/full-graph-digest.test.ts';
/**
 * Decision 9's count for each suite, held here apart from the case list, and upstream's table of pins for a suite that
 * has one, which pins each of its cases.
 */
const SUITES = {
    single: {count: 60, pinTable: 'PINNED_DIGESTS'},
    weighted: {count: 12},
    holed: {count: 21, pinTable: 'HOLED_PINNED_DIGESTS'},
    sweep_corpus: {count: 120},
    sweep_fine: {count: 92},
    sweep_offedge: {count: 160},
    sweep_alongedge: {count: 160},
    sweep_ladder: {count: 48},
    sweep_regular: {count: 62},
    sweep_holed: {count: 336},
};
const CASE_COUNT = 1071;
/** What the case proof leaves to each data set's own proof: every path under a data directory. */
const underOtherData = path => DATA_DIRECTORIES.some(name => path.startsWith(dataPrefix(name)));
/** The goldens of a directory that has no case index, as the numeric vectors' `index.txt` is not one. */
export const NO_GOLDENS = new Map();
const PINNED = Object.entries(SUITES).filter(([, {pinTable}]) => pinTable !== undefined);
export const PINNED_SUITES = new Set(PINNED.map(([suite]) => suite));
/** Decision 26's 19 values as IEEE 754 bit patterns, held apart from the writer's list. */
const POSITIVE_BITS = [
    0x0000000000000000n, 0x0000000000000001n, 0x000fffffffffffffn, 0x0010000000000000n, 0x7fefffffffffffffn,
    0x7ff0000000000000n, 0x3fb999999999999an, 0x3fd5555555555555n, 0x3fe0000000000001n, 0x3ff0000000000000n,
    0x3ff0000000000001n, 0x4340000000000000n, 0x4340000000000001n, 0x3e7ad7f29abcaf48n, 0x3eb0c6f7a0b5ed8dn,
    0x444b1ae4d6e2ef50n, 0x444b1ae4d6e2ef4fn, 0x44b52d02c7e14af6n, 0x00000000000000b6n,
];
/** All 39: NaN, the 19, then the 19 negated. */
const NUMBER_BITS = [0x7ff8000000000000n, ...POSITIVE_BITS, ...POSITIVE_BITS.map(bits => bits | (1n << 63n))];
/** The presence byte upstream writes before `acceptedEdges`: 1, a solve with a context. A merged result has none. */
const CONTEXT_PRESENT = 1;

const readText = (directory, path) => readFileSync(join(directory, path), 'utf8');

export function readIndex(directory) {
    const cases = parseIndex(readText(directory, 'index.txt'));
    if (new Set(cases.map(caseId)).size !== cases.length) throw new Error(`${directory}: index.txt names a case twice`);
    return cases;
}

/** Every file under `directory`, as sorted `/`-separated relative paths; none where it does not exist. */
function filesUnder(directory) {
    if (!existsSync(directory)) return [];
    return readdirSync(directory, {recursive: true, withFileTypes: true})
        .filter(entry => entry.isFile())
        .map(entry => relative(directory, join(entry.parentPath, entry.name)).replaceAll('\\', '/'))
        .sort();
}

/** The files `actual` lacks of `expected`, then those it holds beyond them. */
function fileSetFailures(expected, actual) {
    return [
        ...[...expected].filter(path => !actual.has(path)).map(path => `missing: ${path}`),
        ...[...actual].filter(path => !expected.has(path)).map(path => `surplus: ${path}`),
    ];
}

/** A corpus's golden cases, those a decision has reviewed (decision 45): each one's index line, by its case file. */
export function readGoldens(directory) {
    if (!existsSync(join(directory, 'index.txt'))) return new Map();
    return new Map(readIndex(directory)
        .filter(row => row.authority !== 'upstream')
        .map(row => [casePath(row, 'case'), row]));
}

/** Refuses to replace a corpus that holds a golden (decision 47). */
export function assertNoGoldens(directory) {
    const {size} = readGoldens(directory);
    if (size > 0) throw new Error(`export refused: ${directory} holds ${size} golden case(s)`);
}

/** A fresh index, with each golden's authority as the other corpus states it. */
function withAuthorities(indexText, goldens) {
    return [...goldens.values()].reduce((text, {suite, name, authority}) =>
        text.replace(`\ncase ${suite} ${name} upstream `, () => `\ncase ${suite} ${name} ${authority} `), indexText);
}

function expectedBytes(directory, path, goldens) {
    return path === 'index.txt'
        ? Buffer.from(withAuthorities(readText(directory, path), goldens))
        : readFileSync(join(directory, path));
}

/** The first word of each provenance line, in the order they stand under an index's first line. */
const PROVENANCE_WORDS = provenanceLines().map(line => line.split(' ', 1)[0]);
const RUNTIME_LINE = 1 + PROVENANCE_WORDS.indexOf(RUNTIME_WORD);

/**
 * A file's bytes with the runtime line of its provenance set aside, the one line that names the platform: `check`
 * compares an export of either platform with the corpus so (SSC.D634).
 */
export function settingAsideRuntime(bytes) {
    const lines = bytes.toString('utf8').split('\n');
    const holdsProvenance = PROVENANCE_WORDS.slice(0, RUNTIME_LINE)
        .every((word, at) => lines[1 + at]?.startsWith(`${word} `));
    return holdsProvenance ? Buffer.from(lines.toSpliced(RUNTIME_LINE, 1).join('\n')) : bytes;
}

/**
 * Compares `otherDirectory` with a fresh export, byte for byte and file for file, over the files that `isCompared`
 * takes of either, each read through `comparable`. A golden's differing case file is reported and fails nothing
 * (decision 47); a fresh export holds no golden.
 */
export function compareTrees(freshDirectory, otherDirectory,
    {goldens = readGoldens(otherDirectory), isCompared = () => true, comparable = bytes => bytes} = {}) {
    const fresh = new Set(filesUnder(freshDirectory).filter(isCompared));
    const other = new Set(filesUnder(otherDirectory).filter(isCompared));
    const differing = [...fresh].filter(path => other.has(path)
        && !comparable(expectedBytes(freshDirectory, path, goldens))
            .equals(comparable(readFileSync(join(otherDirectory, path)))));
    const differs = path => `differs: ${path}`;
    return {
        failures: [...fileSetFailures(fresh, other), ...differing.filter(path => !goldens.has(path)).map(differs)],
        reports: differing.filter(path => goldens.has(path)).map(differs),
    };
}

/** One table of the digest test, as its `count` pairs of fixture name and digest. */
function tablePins(source, table, count) {
    const body = new RegExp(`^const ${table}: Record<string, string> = \\{\\r?\\n([\\s\\S]*?)^\\};`, 'm')
        .exec(source)?.[1] ?? '';
    const rows = [...body.matchAll(/^\s+'((?:[^'\\]|\\.)*)': '([0-9a-f]{64})',\r?$/gm)];
    if (rows.length !== count) throw new Error(`${table} holds ${rows.length} pins, not ${count}`);
    return rows.map(([, name, digest]) => [name.replace(/\\(.)/g, '$1'), digest]);
}

/** The pins of upstream's digest test, by fixture name, read from its pinned blob. */
export function readPinnedDigests(sources) {
    const source = sources.get(DIGEST_TEST);
    if (source === undefined) throw new Error(`the pinned blobs hold no ${DIGEST_TEST}`);
    const rows = PINNED.flatMap(([, {pinTable, count}]) => tablePins(source, pinTable, count));
    const pins = new Map(rows);
    if (pins.size !== rows.length) throw new Error('two pins share a name');
    return pins;
}

/** Big-endian scalars, as upstream's digest test lays them out, gathered in one growing buffer and hashed once. */
function digestWriter() {
    let buffer = Buffer.alloc(4096);
    let length = 0;
    /** Where the next `size` bytes go. It may replace `buffer`, so it is asked before `buffer` is read. */
    const room = size => {
        if (length + size > buffer.length) buffer = Buffer.concat([buffer], 2 * buffer.length);
        const at = length;
        length += size;
        return at;
    };
    return {
        uint8(value) {
            const at = room(1);
            buffer.writeUInt8(value, at);
        },
        int32(value) {
            const at = room(4);
            buffer.writeInt32BE(value, at);
        },
        uint32(value) {
            const at = room(4);
            buffer.writeUInt32BE(value, at);
        },
        float64(value) {
            const at = room(8);
            buffer.writeDoubleBE(value, at);
        },
        digest: () => createHash('sha256').update(buffer.subarray(0, length)).digest('hex'),
    };
}

/** The digest of a solved case in upstream's byte layout, rebuilt from the two texts alone. */
export function digestFromText(caseText, traceText) {
    const {outcome} = parseCase(caseText);
    if (!('stepped' in outcome)) throw new Error('a refused case has no digest');
    const {graph, complete} = outcome.stepped.result;
    const {accepted} = parseTrace(traceText).at(-1);

    const bytes = digestWriter();
    const edgeBytes = ({id, source, target, basisVector}) => {
        bytes.int32(id);
        bytes.int32(source);
        bytes.int32(target ?? -1);
        bytes.float64(basisVector.x);
        bytes.float64(basisVector.y);
    };

    bytes.uint8(complete ? 1 : 0);
    bytes.uint32(graph.nodes.length);
    for (const {id, position} of graph.nodes) {
        bytes.int32(id);
        bytes.float64(position.x);
        bytes.float64(position.y);
    }
    bytes.uint32(graph.numExteriorNodes);
    graph.edges.slice(0, graph.numExteriorNodes).forEach(edgeBytes);
    bytes.uint32(graph.interiorEdges.length);
    for (const interior of graph.interiorEdges) {
        edgeBytes(graph.edges[interior.id]);
        bytes.int32(interior.clockwiseExteriorEdgeIndex);
        bytes.int32(interior.widdershinsExteriorEdgeIndex);
        bytes.uint8(interior.maxOffset === undefined ? 0 : 1);
        if (interior.maxOffset !== undefined) bytes.float64(interior.maxOffset);
        bytes.uint8(interior.culled ? 1 : 0);
        bytes.float64(interior.length);
    }
    bytes.uint8(CONTEXT_PRESENT);
    bytes.uint32(accepted.length);
    for (const flag of accepted) bytes.uint8(flag ? 1 : 0);
    return bytes.digest();
}

/** `check`'s failures of the text at `path`, where no text, or one the reader refuses, is a failure. */
function fileFailures(directory, path, check) {
    try {
        return check(readText(directory, path));
    } catch (error) {
        return [`${path}: ${error instanceof Error ? error.message : String(error)}`];
    }
}

/** Every pin matches the digest of the one case that bears its name. */
function pinFailures(sources, rows, directory) {
    const pinnedRows = rows.filter(row => PINNED_SUITES.has(row.suite));
    return [...readPinnedDigests(sources)].flatMap(([title, pin]) => {
        const matches = pinnedRows.filter(row => row.title === title);
        if (matches.length !== 1) return [`pin ${title}: ${matches.length} cases bear the name`];
        const [row] = matches;
        const caseFile = casePath(row, 'case');
        return fileFailures(directory, caseFile, caseText => {
            const digest = digestFromText(caseText, readText(directory, casePath(row, 'trace')));
            return digest === pin ? [] : [`pin ${title}: the digest from ${caseFile} differs`];
        });
    });
}

/** `numbers.txt` holds decision 26's numbers in its order, and each spelling gives back its bits. */
function numberFailures(numbers) {
    if (numbers.length !== NUMBER_BITS.length) {
        return [`numbers.txt: ${numbers.length} numbers, not ${NUMBER_BITS.length}`];
    }
    // `Object.is` takes any NaN as NaN.
    return numbers.flatMap(({value, bits}, i) => bits === NUMBER_BITS[i] && Object.is(value, doubleFromBits(bits))
        ? []
        : [`numbers.txt: number ${i} is not decision 26's, or its spelling does not give its bits`]);
}

/** Decision 9's counts, against the index's cases. */
function countFailures(rows) {
    const suites = Object.entries(SUITES).flatMap(([suite, {count}]) => {
        const found = rows.filter(row => row.suite === suite).length;
        return found === count ? [] : [`index.txt: suite ${suite} holds ${found} cases, not ${count}`];
    });
    return rows.length === CASE_COUNT ? suites : [...suites, `index.txt: ${rows.length} cases, not ${CASE_COUNT}`];
}

/** The reader omits `culled: false`, which says nothing. */
const withoutFalseCulled = graph => ({
    ...graph,
    interiorEdges: graph.interiorEdges.map(edge => ({...edge, culled: edge.culled || undefined})),
});

/** A live record in the shape the reader answers with: no `detail` and no `context`. */
export function asParsed(record) {
    const {item, outcome} = record;
    const input = {vertices: item.vertices, options: item.options};
    if (isRefused(record)) return {...input, outcome: {refusal: outcome.refusal}};
    const {snapshots, result, firstFailedSnapshot} = outcome.stepped;
    const {complete, normalisation, weights, loopMaps} = result;
    const diagnostics = result.diagnostics.map(({detail: _detail, ...kept}) => kept);
    const read = {graph: withoutFalseCulled(result.graph), complete, diagnostics, normalisation, weights, loopMaps};
    const stepped = {snapshots: snapshots.map(withoutFalseCulled), result: read, firstFailedSnapshot};
    return {...input, outcome: {stepped}};
}

/** Without the keys whose value is undefined, which say nothing. */
function canonical(value) {
    if (Array.isArray(value)) return value.map(canonical);
    if (value === null || typeof value !== 'object') return value;
    return Object.fromEntries(Object.entries(value)
        .filter(([, held]) => held !== undefined)
        .map(([key, held]) => [key, canonical(held)]));
}

/** The file at `path`, read back, against what the live solve gave: bit for bit, by `Object.is`. */
function difference(directory, path, parse, expected) {
    return fileFailures(directory, path, text =>
        isDeepStrictEqual(canonical(parse(text)), canonical(expected)) ? [] : [`${path}: differs from the live solve`]);
}

/** A record's case file, as the `path` that `naming` files it at, its `parse` and what it must read back as. */
export const expectedCaseFile = (record, naming) =>
    ({path: naming.pathOf(record.item, 'case'), parse: parseCase, expected: asParsed(record)});

/**
 * A record's case file and, unless upstream refused it, its trace file, each as the `path` that `naming` files it at,
 * the `parse` that reads it and what it must read back as.
 */
export function expectedFiles(record, naming) {
    const {item} = record;
    const caseFile = expectedCaseFile(record, naming);
    if (isRefused(record)) return [caseFile];
    return [caseFile, {path: naming.pathOf(item, 'trace'), parse: parseTrace, expected: record.outcome.boundaries}];
}

/** One indexed case against a fresh solve of it: the files it names, and what differs. */
function proveCase(upstream, item, row, directory) {
    const files = expectedFiles(recordCase(upstream, item, CASE_NAMING), CASE_NAMING);
    const failures = row.title === item.title && row.roster === item.roster
        ? []
        : [`index.txt: the line of ${caseId(item)} is not upstream's`];
    failures.push(...files.flatMap(({path, parse, expected}) => difference(directory, path, parse, expected)));
    return {files: files.map(({path}) => path), failures};
}

/**
 * Proves an export from its text (decision 40): the numbers, decision 9's counts, every indexed case's snapshots and
 * boundaries against a live solve, the pins, and that the index and the files name each other. Answers with the
 * failures; empty: proved. Determinism is between two exports, which {@link compareTrees} compares.
 */
export function proveExport(upstream, sources, directory) {
    const items = new Map(gatherCases(upstream).map(item => [casePath(item, 'case'), item]));
    const rows = readIndex(directory);
    const proofs = rows.map(row => {
        const item = items.get(casePath(row, 'case'));
        return item === undefined
            ? {files: [], failures: [`index.txt: upstream has no case ${caseId(row)}`]}
            : proveCase(upstream, item, row, directory);
    });
    const named = new Set(['index.txt', 'numbers.txt', ...proofs.flatMap(proof => proof.files)]);
    return [
        ...fileFailures(directory, 'numbers.txt', text => numberFailures(parseNumbers(text))),
        ...countFailures(rows),
        ...proofs.flatMap(proof => proof.failures),
        ...pinFailures(sources, rows, directory),
        ...fileSetFailures(named, new Set(filesUnder(directory).filter(path => !underOtherData(path)))),
    ];
}

/** What a data set's file says of itself against the live gather: nothing where it reads back as `expected`. */
export const matchesLive = (parse, expected) => text =>
    isDeepStrictEqual(canonical(parse(text)), canonical(expected)) ? [] : ['differs from the live gather'];

/** A data set's file as `proveDataSet` takes it, from its `parse` and what it must read back as. */
export const liveCheck = ({path, parse, expected}) => ({path, check: matchesLive(parse, expected)});

/** An index's text against the live gather:as `format` writes it, and read back by `parse` as it was. */
export const indexFailures = (format, parse, expected) => text => [
    ...text === format(expected) ? [] : ['differs from the live gather'],
    ...isDeepStrictEqual(parse(text), expected) ? [] : ['reads back as another index'],
];

/**
 * Proves one data set from its text: its index by `index`, each file by its `check`, both answering the reasons they
 * fail, and that the directory holds those files and no other. Answers with the failures; empty: proved.
 */
export function proveDataSet(directory, dataDirectory, {index, files}) {
    const prefix = dataPrefix(dataDirectory);
    const entries = [{path: 'index.txt', check: index}, ...files]
        .map(({path, check}) => ({path: `${prefix}${path}`, check}));
    const named = new Set(entries.map(({path}) => path));
    return [
        ...entries.flatMap(({path, check}) =>
            fileFailures(directory, path, text => check(text).map(reason => `${path}: ${reason}`))),
        ...fileSetFailures(named, new Set(filesUnder(directory).filter(path => path.startsWith(prefix)))),
    ];
}

/** A file's vectors against a group's: each double by its bits once decoded, and each other token by its text. */
function vectorFailures(group) {
    return text => {
        const read = parseVectors(text);
        const same = read.primitive === group.primitive && read.group === group.group
            && read.vectors.length === group.vectors.length
            && read.vectors.every(({inputs, results}, i) => tokensMatch(inputs, group.vectors[i].inputs)
                && tokensMatch(results, group.vectors[i].results));
        return same ? [] : ['differs from the live gather'];
    };
}

const tokensMatch = (read, live) => read.length === live.length
    && read.every((token, i) => typeof live[i] === 'number'
        ? sameDouble(parseNumber(token), live[i])
        : token === live[i]);

/**
 * Proves the numeric vectors of an export from their text (numeric decision 29): the index, and every file read back
 * against a fresh gather from upstream, each double decoded and compared by its bits. Answers with the failures;
 * empty: proved.
 */
export function proveNumeric(upstream, directory, window) {
    const groups = gatherNumericGroups(upstream, window);
    return proveDataSet(directory, NUMERIC_DIRECTORY, {
        index: text => text === formatNumericIndex(groups) ? [] : ['differs from the live gather'],
        files: groups.map(group => ({path: numericPath(group), check: vectorFailures(group)})),
    });
}
