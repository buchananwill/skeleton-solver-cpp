// The boundary data's files (boundary decision 53, oracle decisions 23 to 25, 30, 31 and 32): `skeleton_boundary 1`
// cases and `skeleton_boundary_index 1`, under a first line of their own. The two parsers share no code with the
// writers: they read through the case reader's records, which know nothing of what is written.
import {writeUnder} from './corpus.mjs';
import {
    readDiagnostic, readInput, readLoopMap, readNormalisation, readProvenance, readRefusal, recordsOf,
    takeEach,
} from './format_reader.mjs';
import {
    diagnosticLine, fileText, flag, formatNumber, idOrAbsent, inputLines, list, loopMapLines, normalisationLine, point,
    provenanceLines, refusalLine, refusalWords,
} from './format_writer.mjs';
import {OUTLINE_PREDICATES} from './boundary_probe.mjs';
import {boundaryId} from './boundary_shapes.mjs';

/** Where the boundary data lies under an export's directory, and under `tests/oracle`. */
export const BOUNDARY_DIRECTORY = 'boundary';

/** A case's file under that directory. */
export const boundaryPath = item => `${boundaryId(item)}.boundary`;

function preparedLines({normalisation, loops, loopMaps, vertices, weights, diagnostics, outline}) {
    return [
        'outcome prepared',
        normalisationLine(normalisation),
        `loop_table ${loops.length}`,
        ...loops.map(({start, count}, k) => `loop_span ${k} ${start} ${count}`),
        ...loopMapLines(loopMaps),
        ...vertices.map((vertex, id) => `unit_vertex ${id} ${point(vertex)}`),
        `exterior_weights ${list(weights, formatNumber)}`,
        `diagnostics ${diagnostics.length}`,
        ...diagnostics.map(diagnosticLine),
        ...outline === undefined ? [] : [`outline ${list(outline, String)}`],
    ];
}

function forSolveLines(forSolve) {
    if (forSolve === undefined) return [];
    if ('refusal' in forSolve) return [`for_solve ${refusalWords(forSolve.refusal)}`];
    const {removedCount, maxDeviation, pinnedCount, pinnedUnderFloorCount, vertices, indexRemap} = forSolve;
    return [
        `for_solve ${removedCount} ${formatNumber(maxDeviation)} ${pinnedCount} ${pinnedUnderFloorCount}`,
        ...vertices.map((vertex, i) => `for_solve_vertex ${i} ${point(vertex)}`),
        `for_solve_remap ${list(indexRemap, idOrAbsent)}`,
    ];
}

export function formatBoundaryCase({item, outcome, forSolve}) {
    const result = 'refusal' in outcome ? [refusalLine(outcome.refusal)] : preparedLines(outcome.prepared);
    return fileText(['skeleton_boundary 1', ...inputLines(item), ...result, ...forSolveLines(forSolve), 'end']);
}

export function formatBoundaryIndex({blocking, corpusOutlines, cases}) {
    return fileText([
        'skeleton_boundary_index 1',
        ...provenanceLines(),
        ...blocking.map(({kind, blocking: holds}) => `blocking ${kind} ${flag(holds)}`),
        ...corpusOutlines.map(({suite, name, holding}) => `corpus_outline ${suite} ${name} ${list(holding, String)}`),
        `cases ${cases.length}`,
        ...cases.map(({family, name}) => `case ${family} ${name}`),
        'end',
    ]);
}

/** Writes every record's file and the index under `directory`. */
export function writeBoundary({records, index}, directory) {
    for (const record of records) writeUnder(directory, boundaryPath(record.item), formatBoundaryCase(record));
    writeUnder(directory, 'index.txt', formatBoundaryIndex(index));
}

function readOutlinePredicate(fields) {
    const word = fields.word();
    return OUTLINE_PREDICATES.includes(word) ? word : fields.fail(`no outline predicate '${word}'`);
}

function readPrepared(records) {
    const normalisation = readNormalisation(records);
    const count = records.take('loop_table', [], fields => fields.whole());
    const loops = takeEach(records, 'loop_span', count, [], fields => ({start: fields.whole(), count: fields.whole()}));
    const loopMaps = Array.from({length: count}, (_unused, k) => readLoopMap(records, k));
    const total = loops.reduce((sum, loop) => sum + loop.count, 0);
    const vertices = takeEach(records, 'unit_vertex', total, [], fields => fields.point());
    const weights = records.take('exterior_weights', [], fields => fields.list(fields.number));
    const diagnosticCount = records.take('diagnostics', [], fields => fields.whole());
    const diagnostics = takeEach(records, 'diagnostic', diagnosticCount, [], readDiagnostic);
    const outline = records.nextIs('outline')
        ? records.take('outline', [], fields => fields.list(() => readOutlinePredicate(fields)))
        : undefined;
    return {normalisation, loops, loopMaps, vertices, weights, diagnostics, outline};
}

function readForSolve(records) {
    const first = records.take('for_solve', [], fields => {
        if (fields.peek() !== 'refused') {
            return {
                removedCount: fields.whole(),
                maxDeviation: fields.number(),
                pinnedCount: fields.whole(),
                pinnedUnderFloorCount: fields.whole(),
            };
        }
        fields.word();
        return {refusal: readRefusal(fields)};
    });
    if ('refusal' in first) return first;
    const vertices = [];
    while (records.nextIs('for_solve_vertex')) {
        vertices.push(records.take('for_solve_vertex', [vertices.length], fields => fields.point()));
    }
    const indexRemap = records.take('for_solve_remap', [], fields => fields.list(fields.idOrAbsent));
    return {...first, vertices, indexRemap};
}

/** A boundary case's file as `{vertices, options, outcome, forSolve}`: what `formatBoundaryCase` was given. */
export function parseBoundaryCase(text) {
    const records = recordsOf(text);
    records.take('skeleton_boundary', [1], () => {});
    const input = readInput(records);
    const result = records.take('outcome', [], fields => {
        const word = fields.word();
        if (word === 'refused') return {refusal: readRefusal(fields)};
        return word === 'prepared' ? {prepared: undefined} : fields.fail(`no outcome '${word}'`);
    });
    const outcome = 'refusal' in result ? result : {prepared: readPrepared(records)};
    const forSolve = records.nextIs('for_solve') ? readForSolve(records) : undefined;
    records.finish();
    return {...input, outcome, forSolve};
}

/** `blocking`, `corpusOutlines` and `cases`, as `formatBoundaryIndex` was given them. */
export function parseBoundaryIndex(text) {
    const records = recordsOf(text);
    records.take('skeleton_boundary_index', [1], () => {});
    readProvenance(records);
    const blocking = [];
    while (records.nextIs('blocking')) {
        blocking.push(records.take('blocking', [], fields => ({kind: fields.caseWord(), blocking: fields.flag()})));
    }
    const corpusOutlines = [];
    while (records.nextIs('corpus_outline')) {
        corpusOutlines.push(records.take('corpus_outline', [], fields => ({
            suite: fields.caseWord(),
            name: fields.caseWord(),
            holding: fields.list(() => readOutlinePredicate(fields)),
        })));
    }
    const count = records.take('cases', [], fields => fields.whole());
    const cases = Array.from({length: count}, () => records.take('case', [],
        fields => ({family: fields.caseWord(), name: fields.caseWord()})));
    records.finish();
    return {blocking, corpusOutlines, cases};
}
