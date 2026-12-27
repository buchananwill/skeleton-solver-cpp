// Records to text (oracle spec, "The format", and decisions 23, 24, 28 to 30). format_reader.mjs shares none of this
// but the bits of a double (double_bits.mjs).
import {doubleHex} from './double_bits.mjs';
import {COMPILER, RUNTIME, UPSTREAM_COMMIT} from './pins.mjs';
import {REFUSAL_INDEX_WORDS, namingCase} from './solve_record.mjs';

/** What each causality oracle's violation names (decision 18). */
const ORACLE_ELEMENTS = {offset: 'edge', clearance: 'node', direction: 'edge', rate: 'edge'};

export function formatNumber(value) {
    if (typeof value !== 'number') throw new Error(`not a number: ${value}`);
    if (Object.is(value, -0)) return '-0';
    if (value === Infinity) return 'inf';
    if (value === -Infinity) return '-inf';
    return Number.isNaN(value) ? 'nan' : String(value);
}

/** A kebab-case word as a token. */
export const token = word => word.replaceAll('-', '_');
const optional = (value, format) => value === undefined || value === null ? '-' : format(value);
/** A negative id is upstream's none: a removed vertex, or no neighbour. */
export const idOrAbsent = id => id < 0 ? '-' : String(id);
export const list = (values, format) => [values.length, ...values.map(format)].join(' ');
export const flag = value => value ? '1' : '0';
/** A point's two words, each number spelled by `spell`. */
export const point = ({x, y}, spell = formatNumber) => `${spell(x)} ${spell(y)}`;
export const fileText = lines => `${lines.join('\n')}\n`;

/** The first word of the provenance line that names the platform the export ran on (SSC.D634). */
export const RUNTIME_WORD = 'runtime';

/** The lines that say what an index was exported from, under its first line (oracle decision 6). */
export const provenanceLines = () => [
    `upstream ${UPSTREAM_COMMIT}`,
    `${RUNTIME_WORD} node ${RUNTIME.node} v8 ${RUNTIME.v8} ${process.platform} ${RUNTIME.arch}`,
    `compiler typescript ${COMPILER.version} ${COMPILER.sha256}`,
];

/**
 * Turns each block's records, as `[key, text]` pairs, into the lines that are new or differ from the previous block
 * (decision 28). A record a block no longer holds is forgotten, and so is written again if its id returns.
 */
function changedRecords() {
    let previous = new Map();
    return records => {
        const lines = records.filter(([key, text]) => previous.get(key) !== text).map(([key, text]) => `${key} ${text}`);
        previous = new Map(records);
        return lines;
    };
}

export function inputLines({vertices, options}) {
    const loops = [{vertices, weights: options.weights}, ...(options.holes ?? [])];
    return [
        `loops ${loops.length}`,
        ...loops.flatMap((loop, k) => [
            `loop ${k} ${loop.vertices.length}`,
            ...loop.vertices.map((vertex, i) => `vertex ${k} ${i} ${point(vertex)}`),
            `weights ${k} ${optional(loop.weights, weights => list(weights, formatNumber))}`,
        ]),
        `option perceptual_floor ${optional(options.perceptualFloor, formatNumber)}`,
        `option noise_floor ${optional(options.noiseFloor, formatNumber)}`,
        `option winding ${optional(options.normaliseWinding, normalise => normalise ? 'normalise' : 'as_given')}`,
    ];
}

/** What a refusal says after the word that introduces it: `refused`, its kind, its loop and its place. */
export function refusalWords({kind, loop, index}) {
    const place = optional(index, at => `${REFUSAL_INDEX_WORDS[kind]} ${at}`);
    return `refused ${token(kind)} ${optional(loop, String)} ${place}`;
}

export const refusalLine = refusal => `outcome ${refusalWords(refusal)}`;

export function diagnosticLine(diagnostic, i) {
    const line = `diagnostic ${i} ${token(diagnostic.kind)}`;
    if (diagnostic.kind !== 'causality-violation') return line;
    const {oracle, elementId, magnitude} = diagnostic;
    if (!Object.hasOwn(ORACLE_ELEMENTS, oracle)) throw new Error(`no causality oracle '${oracle}'`);
    return `${line} ${oracle} ${ORACLE_ELEMENTS[oracle]} ${elementId} ${formatNumber(magnitude)}`;
}

/** One snapshot's records, in the grammar's order and then ascending id (decision 29). */
function snapshotRecords({nodes, edges, interiorEdges}) {
    return [
        ...nodes.map(node => [`node ${node.id}`, point(node.position)]),
        ...nodes.map(node => [`in ${node.id}`, list(node.inEdges, String)]),
        ...nodes.map(node => [`out ${node.id}`, list(node.outEdges, String)]),
        ...edges.map(edge => [`edge ${edge.id}`, `${edge.source} ${point(edge.basisVector)}`]),
        ...edges.map(edge => [`target ${edge.id}`, optional(edge.target, String)]),
        ...interiorEdges.map(edge => [`interior ${edge.id}`,
            `${edge.clockwiseExteriorEdgeIndex} ${edge.widdershinsExteriorEdgeIndex} ${formatNumber(edge.length)}`]),
        ...interiorEdges.map(edge => [`max_offset ${edge.id}`, optional(edge.maxOffset, formatNumber)]),
        ...interiorEdges.map(edge => [`culled ${edge.id}`, flag(edge.culled)]),
    ];
}

export function normalisationLine({centre, toUnitScale, fromUnitScale, degenerateExtent}) {
    return `normalisation ${point(centre)} ${formatNumber(toUnitScale)} ${formatNumber(fromUnitScale)} ${flag(degenerateExtent)}`;
}

/** The loop table: its count, then each loop's span. */
export const loopTableLines = loops => [
    `loop_table ${loops.length}`,
    ...loops.map(({start, count}, k) => `loop_span ${k} ${start} ${count}`),
];

/** The diagnostics: their count, then one line each. */
export const diagnosticsLines = diagnostics => [
    `diagnostics ${diagnostics.length}`,
    ...diagnostics.map(diagnosticLine),
];

/** Each loop's map, in the grammar's order. */
export const loopMapLines = loopMaps => loopMaps.flatMap((map, k) => [
    `vertex_to_node ${k} ${list(map.vertexToNode, idOrAbsent)}`,
    `edge_to_edge ${k} ${list(map.edgeToEdge, String)}`,
    `reversed ${k} ${flag(map.reversed)}`,
]);

function solvedLines({result, snapshots, firstFailedSnapshot}) {
    const {graph, normalisation} = result;
    const changed = changedRecords();
    return [
        'outcome solved',
        `complete ${flag(result.complete)}`,
        normalisationLine(normalisation),
        ...loopMapLines(result.loopMaps),
        ...diagnosticsLines(result.diagnostics),
        `exterior_nodes ${graph.numExteriorNodes}`,
        `exterior_weights ${list(graph.exteriorWeights, formatNumber)}`,
        ...loopTableLines(graph.loops),
        `snapshots ${snapshots.length} ${optional(firstFailedSnapshot, String)}`,
        ...snapshots.flatMap((snapshot, s) => [
            `snapshot ${s} ${snapshot.nodes.length} ${snapshot.edges.length}`,
            ...changed(snapshotRecords(snapshot)),
        ]),
    ];
}

export function formatCase(record, naming) {
    const {item, outcome} = record;
    return namingCase(item, () => {
        const solve = isRefused(record) ? [refusalLine(outcome.refusal)] : solvedLines(outcome.stepped);
        return fileText(['skeleton_case 1', ...inputLines(item), ...solve, 'end']);
    }, naming);
}

/** One boundary's delta records: interior ids alone for the offset bounds and the links. */
function boundaryRecords({positions, maxOffsets, accepted, wavefront}, numExteriorNodes) {
    const interiorIds = maxOffsets.map((_offset, id) => id).slice(numExteriorNodes);
    return [
        ...positions.map((position, id) => [`position ${id}`, point(position)]),
        ...interiorIds.map(id => [`max_offset ${id}`, optional(maxOffsets[id], formatNumber)]),
        ...accepted.map((isAccepted, id) => [`accepted ${id}`, flag(isAccepted)]),
        ...interiorIds.map(id => [`link ${id}`,
            `${idOrAbsent(wavefront.clockwiseNeighbour[id])} ${idOrAbsent(wavefront.widdershinsNeighbour[id])}`]),
    ];
}

/** Whether upstream refused the case, which leaves it no trace. */
export const isRefused = ({outcome}) => 'refusal' in outcome;

/** `null` for a refused case. */
export function formatTrace(record) {
    if (isRefused(record)) return null;
    const {boundaries, stepped} = record.outcome;
    const {numExteriorNodes} = stepped.result.graph;
    const changed = changedRecords();
    return fileText([
        'skeleton_trace 1',
        `boundaries ${boundaries.length}`,
        `exterior ${numExteriorNodes}`,
        ...boundaries.flatMap((boundary, s) => [
            `boundary ${s} ${boundary.positions.length} ${boundary.maxOffsets.length} ${boundary.accepted.length}`,
            `inputs ${boundary.inputs.length}`,
            ...boundary.inputs.map((input, i) => `input ${i} ${list(input, String)}`),
            ...changed(boundaryRecords(boundary, numExteriorNodes)),
        ]),
        'end',
    ]);
}

/** A record's case file as `{path, text}`, as `naming` files it. */
export const writtenCaseFile = (record, naming) =>
    ({path: naming.pathOf(record.item, 'case'), text: formatCase(record, naming)});

/** A record's case file and, unless it was refused, its trace file, each as `{path, text}` as `naming` files it. */
export function writtenFiles(record, naming) {
    const {item} = record;
    return [
        writtenCaseFile(record, naming),
        ...isRefused(record) ? [] : [{path: naming.pathOf(item, 'trace'), text: formatTrace(record)}],
    ];
}

export function formatIndex(cases) {
    return fileText([
        'skeleton_index 1',
        ...provenanceLines(),
        `cases ${cases.length}`,
        // An export's authority is always upstream (decisions 45 and 47).
        ...cases.map(({suite, name, roster, title}) => `case ${suite} ${name} upstream ${roster} ${title}`),
        'end',
    ]);
}

const MIN_NORMAL = 2 ** -1022;
/** Decision 26's 19 values, positive. */
export const POSITIVE_NUMBERS = [
    0, Number.MIN_VALUE, MIN_NORMAL - Number.MIN_VALUE, MIN_NORMAL, Number.MAX_VALUE, Infinity,
    0.1, 1 / 3, 0.5 + 2 ** -53, 1, 1 + 2 ** -52, 2 ** 53, 2 ** 53 + 2,
    1e-7, 1e-6, 1e21, 999999999999999900000, 1e23, 9e-322,
];

/** `numbers.txt`: NaN, then decision 26's 19 values positive, then the same 19 negated. */
export function formatNumbers() {
    return fileText([
        'skeleton_numbers 1',
        // A NaN's payload is no contract, so its line states the canonical one.
        `number nan ${doubleHex(NaN)}`,
        ...[...POSITIVE_NUMBERS, ...POSITIVE_NUMBERS.map(value => -value)]
            .map(value => `number ${formatNumber(value)} ${doubleHex(value)}`),
        'end',
    ]);
}
