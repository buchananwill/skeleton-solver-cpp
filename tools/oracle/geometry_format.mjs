// The geometry data's files, written (geometry proof section 1's format, oracle decisions 23, 24, 29 and 30):
// `skeleton_geometry 1` cases and `skeleton_geometry_index 1`, under a first line of their own, and the exhibits'
// graphs as oracle 1's `.case` files. `geometry_read.mjs` shares no code with this but the table of words.
//
// A DIGEST (decision 4) is FNV-1a of 64 bits over the lines that the values form of the same answer would write, each
// ended by a line feed, with every number written as its 16 lower-case hexadecimal bits and any NaN as
// 7ff8000000000000:
//   node_offsets: the one `node_offsets` line;
//   a projection: its `ring`, `ring_vertex`, `chain` and `cycle` lines, which are none for an empty projection;
//   strips: its `strip`, `strip_boundary`, `strip_hole` and `strip_frontage` lines, not `street_calls` or `corner`.
// A strips query of the values form also writes `street_calls` and a `corner` for each call of the classifier; the
// corner policies `corner previous`, `corner next` and `corner none` each record the contexts they were called with.
import {writeDataSet} from './data_sets.mjs';
import {doubleHex} from './double_bits.mjs';
import {digestOfLines} from './geometry_digest.mjs';
import {STRIP_POLICIES} from './geometry_words.mjs';
import {fileText, formatCase, formatNumber, list, point, provenanceLines} from './format_writer.mjs';

/** Where a case's geometry file lies under the geometry directory, and an exhibit's graph beside it. */
export const geometryPath = ({suite, name}) => `${suite}/${name}.geometry`;
export const exhibitGraphPath = ({suite, name}) => `${suite}/${name}.case`;

const pointWords = ({x, y}, spell) => `${spell(x)} ${spell(y)}`;
const pointList = (points, spell) => [points.length, ...points.map(held => pointWords(held, spell))].join(' ');

/** The `node_offsets` line, an absent time as `-`. */
export const nodeOffsetsLine = (times, spell) =>
    `node_offsets ${list(times, time => time === undefined ? '-' : spell(time))}`;

/** The records of a projection's answer: rings, then chains, then degenerate cycles. */
export function projectionLines({rings, chains, cycles}, spell) {
    return [
        ...rings.flatMap(({vertices}, k) => [
            `ring ${k} ${vertices.length}`,
            ...vertices.map(({position, bisector, wall}, i) =>
                `ring_vertex ${k} ${i} ${pointWords(position, spell)} ${bisector} ${wall}`),
        ]),
        ...chains.map(({reason, walls, bisectors, start, end}, c) => `chain ${c} ${reason} ${list(walls, String)} `
            + `${list(bisectors, String)} ${pointWords(start, spell)} ${pointWords(end, spell)}`),
        ...cycles.map(({bisectors, segments, kept}, c) =>
            `cycle ${c} ${list(bisectors, String)} ${segments} ${kept}`),
    ];
}

/** The records of a strips answer, each kind in strip order. */
export function stripLines(strips, spell) {
    return [
        ...strips.map(({walls, weights}, s) => `strip ${s} ${list(walls, String)} ${list(weights, spell)}`),
        ...strips.map(({boundary}, s) => `strip_boundary ${s} ${pointList(boundary, spell)}`),
        ...strips.flatMap(({holes}, s) => holes.map((hole, h) => `strip_hole ${s} ${h} ${pointList(hole, spell)}`)),
        ...strips.map(({frontage}, s) => `strip_frontage ${s} ${pointList(frontage, spell)}`),
    ];
}

/** The digest of an answer's lines, as `lines` writes them with numbers as bits. */
export const digestOf = (lines, value) => digestOfLines(lines(value, doubleHex));

const streetCallsLine = calls => ['street_calls', calls.length, ...calls.flat()].join(' ');

function cornerLine(corner, i) {
    const {vertex, previousWalls, nextWalls, previousFrontage, nextFrontage, previousWall, nextWall} = corner;
    const {angle, depth, previousStrip, nextStrip, answer} = corner;
    return [
        'corner', i, point(vertex), list(previousWalls, String), list(nextWalls, String),
        ...[previousFrontage, nextFrontage, previousWall, nextWall, angle, depth].map(formatNumber),
        previousStrip, nextStrip, answer,
    ].join(' ');
}

/** What follows a query's header: its refusal, its digest, or the records of its answer. */
function bodyLines(answer, valueLines) {
    if ('refused' in answer) return [`refused ${answer.refused}`];
    if ('digest' in answer) return [`digest ${answer.digest}`];
    return valueLines(answer.value);
}

function policyWords({policy, argument}) {
    const {words, argument: kind} = STRIP_POLICIES[policy];
    return [...words, ...kind === undefined ? [] : [kind === 'whole' ? String(argument) : formatNumber(argument)]]
        .join(' ');
}

/** A top-level answer: `refused <what> <kind>`, `digest <what> <hex>`, or the values' own line. */
function topLevelLines(what, {answer}, valueLine) {
    if ('refused' in answer) return [`refused ${what} ${answer.refused}`];
    if ('digest' in answer) return [`digest ${what} ${answer.digest}`];
    return [valueLine(answer.value)];
}

const projectionRecord = ({offset, answer}) => [
    `projection ${formatNumber(offset)}`,
    ...bodyLines(answer, value => projectionLines(value, formatNumber)),
];

const stripsRecord = ({depth, options, answer, streetCalls, corners}) => [
    `strips ${formatNumber(depth)} ${policyWords(options)}`,
    ...bodyLines(answer, strips => [
        streetCallsLine(streetCalls),
        ...stripLines(strips, formatNumber),
        ...corners.map(cornerLine),
    ]),
];

export function formatGeometryCase({nodeOffsets, maxOffset, projections, strips}) {
    return fileText([
        'skeleton_geometry 1',
        ...topLevelLines('node_offsets', nodeOffsets, times => nodeOffsetsLine(times, formatNumber)),
        ...topLevelLines('max_offset', maxOffset, value => `max_offset ${formatNumber(value)}`),
        ...projections.flatMap(projectionRecord),
        ...strips.flatMap(stripsRecord),
        'end',
    ]);
}

export function formatGeometryIndex({fractions, cases}) {
    return fileText([
        'skeleton_geometry_index 1',
        ...provenanceLines(),
        `fractions ${list(fractions, formatNumber)}`,
        `cases ${cases.length}`,
        ...cases.map(({suite, name, form}) => `case ${suite} ${name} ${form}`),
        'end',
    ]);
}

/** Writes every record's file, each exhibit's graph and the index under `directory`. */
export function writeGeometry({records, exhibitRecords, index}, directory) {
    const files = [
        ...records.map(record => ({path: geometryPath(record.item), text: formatGeometryCase(record)})),
        ...exhibitRecords.map(record => ({path: exhibitGraphPath(record.item), text: formatCase(record)})),
    ];
    writeDataSet({files, index: formatGeometryIndex(index)}, directory);
}
