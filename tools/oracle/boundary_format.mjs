// The boundary data's files (boundary decision 53, oracle decisions 23 to 25, 30, 31 and 32): `skeleton_boundary 1`
// cases and `skeleton_boundary_index 1`, under a first line of their own. The two parsers share no code with the
// writers: they read through the case reader's records, which know nothing of what is written.
import {writeDataSet} from './data_sets.mjs';
import {
    readDiagnostics, readInput, readLoopMap, readLoopTable, readNormalisation, readOutcome, readProvenance,
    readRefusal, recordsOf, takeEach, takeWhile, underscored,
} from './format_reader.mjs';
import {
    diagnosticsLines, fileText, flag, formatNumber, idOrAbsent, inputLines, list, loopMapLines, loopTableLines,
    normalisationLine, point, provenanceLines, refusalLine, refusalWords, token,
} from './format_writer.mjs';
import {OUTLINE_PREDICATES} from './boundary_probe.mjs';
import {BOUNDARY_NAMING, boundaryPath} from './boundary_shapes.mjs';
import {namingCase} from './solve_record.mjs';

/** Scope §1's thirteen diagnostic kinds, in its order, as upstream spells them: the `blocking` lines of the index. */
export const DIAGNOSTIC_KINDS = [
    'winding-normalised', 'vertices-canonicalised', 'step-failure', 'unresolved-edges', 'coaxial-completion',
    'causality-violation', 'simultaneous-across-rings', 'multi-ring-step-refused', 'holed-topology-violation',
    'holed-equal-time-violation', 'holed-time-order-violation', 'holed-planarity-violation',
    'holed-unculled-self-loop',
];

function preparedLines({normalisation, loops, loopMaps, vertices, weights, diagnostics, outline}) {
    return [
        'outcome prepared',
        normalisationLine(normalisation),
        ...loopTableLines(loops),
        ...loopMapLines(loopMaps),
        ...vertices.map((vertex, id) => `unit_vertex ${id} ${point(vertex)}`),
        `exterior_weights ${list(weights, formatNumber)}`,
        ...diagnosticsLines(diagnostics),
        ...outline === undefined ? [] : [`outline ${list(outline, String)}`],
    ];
}

function forSolveLines(forSolve) {
    if (forSolve === undefined) return [];
    if ('refusal' in forSolve) return [`for_solve ${refusalWords(forSolve.refusal)}`];
    const {removedCount, maxDeviation, pinnedCount, pinnedUnderFloorCount, vertices, indexRemap} = forSolve;
    return [
        `for_solve solved ${vertices.length} ${removedCount} ${formatNumber(maxDeviation)} ${pinnedCount} `
            + `${pinnedUnderFloorCount}`,
        ...vertices.map((vertex, i) => `for_solve_vertex ${i} ${point(vertex)}`),
        `for_solve_remap ${list(indexRemap, idOrAbsent)}`,
    ];
}

export function formatBoundaryCase({item, outcome, forSolve}) {
    return namingCase(item, () => {
        const result = 'refusal' in outcome ? [refusalLine(outcome.refusal)] : preparedLines(outcome.prepared);
        return fileText(['skeleton_boundary 1', ...inputLines(item), ...result, ...forSolveLines(forSolve), 'end']);
    }, BOUNDARY_NAMING);
}

export function formatBoundaryIndex({blocking, corpusOutlines, cases}) {
    return fileText([
        'skeleton_boundary_index 1',
        ...provenanceLines(),
        ...blocking.map(({kind, blocking: holds}) => `blocking ${token(kind)} ${flag(holds)}`),
        ...corpusOutlines.map(({suite, name, holding}) => `corpus_outline ${suite} ${name} ${list(holding, String)}`),
        `cases ${cases.length}`,
        ...cases.map(({family, name}) => `case ${family} ${name}`),
        'end',
    ]);
}

/** Writes every record's file and the index under `directory`. */
export function writeBoundary({records, index}, directory) {
    const files = records.map(record => ({path: boundaryPath(record.item), text: formatBoundaryCase(record)}));
    writeDataSet({files, index: formatBoundaryIndex(index)}, directory);
}

/** The list of outline predicates a record states, each a word of {@link OUTLINE_PREDICATES}. */
function readOutline(fields) {
    return fields.list(() => {
        const word = fields.word();
        return OUTLINE_PREDICATES.includes(word) ? word : fields.fail(`no outline predicate '${word}'`);
    });
}

function readPrepared(records, singleLoop) {
    const normalisation = readNormalisation(records);
    const loops = readLoopTable(records);
    const loopMaps = Array.from({length: loops.length}, (_unused, k) => readLoopMap(records, k));
    const total = loops.reduce((sum, loop) => sum + loop.count, 0);
    const vertices = takeEach(records, 'unit_vertex', total, [], fields => fields.point());
    const weights = records.take('exterior_weights', [], fields => fields.list(fields.number));
    const diagnostics = readDiagnostics(records);
    // A single loop states its outline predicates, and a holed boundary none.
    const outline = singleLoop ? records.take('outline', [], readOutline) : undefined;
    return {normalisation, loops, loopMaps, vertices, weights, diagnostics, outline};
}

function readForSolve(records) {
    const first = records.take('for_solve', [], fields => {
        const word = fields.word();
        if (word === 'refused') return {refusal: readRefusal(fields)};
        if (word !== 'solved') fields.fail(`no for_solve '${word}'`);
        const vertexCount = fields.whole();
        return {
            vertexCount,
            removedCount: fields.whole(),
            maxDeviation: fields.number(),
            pinnedCount: fields.whole(),
            pinnedUnderFloorCount: fields.whole(),
        };
    });
    if ('refusal' in first) return first;
    const {vertexCount, ...counts} = first;
    const vertices = takeEach(records, 'for_solve_vertex', vertexCount, [], fields => fields.point());
    const indexRemap = records.take('for_solve_remap', [], fields => fields.list(fields.idOrAbsent));
    return {...counts, vertices, indexRemap};
}

/** A boundary case's file as `{vertices, options, outcome, forSolve}`: what `formatBoundaryCase` was given. */
export function parseBoundaryCase(text) {
    const records = recordsOf(text);
    records.take('skeleton_boundary', [1], () => {});
    const input = readInput(records);
    const refusal = readOutcome(records, 'prepared');
    const singleLoop = input.options.holes === undefined;
    const outcome = refusal === undefined ? {prepared: readPrepared(records, singleLoop)} : {refusal};
    const forSolve = singleLoop ? readForSolve(records) : undefined;
    records.finish();
    return {...input, outcome, forSolve};
}

/** `blocking`, `corpusOutlines` and `cases`, as `formatBoundaryIndex` was given them. */
export function parseBoundaryIndex(text) {
    const records = recordsOf(text);
    records.take('skeleton_boundary_index', [1], () => {});
    readProvenance(records);
    const blocking = DIAGNOSTIC_KINDS.map(kind => records.take('blocking', [underscored(kind)],
        fields => ({kind, blocking: fields.flag()})));
    const corpusOutlines = takeWhile(records, 'corpus_outline', fields => {
        const [suite, name, holding] = [fields.caseWord(), fields.caseWord(), readOutline(fields)];
        // Only a case that meets a predicate is listed.
        return holding.length > 0 ? {suite, name, holding} : fields.fail('a corpus outline that holds no predicate');
    });
    const count = records.take('cases', [], fields => fields.whole());
    const cases = Array.from({length: count}, () => records.take('case', [],
        fields => ({family: fields.caseWord(), name: fields.caseWord()})));
    records.finish();
    return {blocking, corpusOutlines, cases};
}
