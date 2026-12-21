// The geometry data's files, written (geometry proof section 1's format, oracle decisions 23, 24, 29 and 30):
// `skeleton_geometry 1` cases and `skeleton_geometry_index 1`, under a first line of their own, and the exhibits'
// graphs as oracle 1's `.case` files. `geometry_read.mjs` shares no code with this but the table of words.
//
// A digest (geometry proof decision 4) is of the values form's lines, numbers as bits. Of a strips query it takes
// no `street_calls` or `corner` line, and an empty projection, which has no line, is the digest of no bytes.
import {CASE_NAMING} from './corpus.mjs';
import {writeDataSet} from './data_sets.mjs';
import {doubleHex} from './double_bits.mjs';
import {digestOfLines} from './geometry_digest.mjs';
import {STRIP_POLICIES} from './geometry_words.mjs';
import {fileText, formatNumber, list, point, provenanceLines, writtenCaseFile} from './format_writer.mjs';

/** Where a case's geometry file lies under the geometry directory, or with `case` an exhibit's graph beside it. */
export const geometryFile = ({suite, name}, extension = 'geometry') => `${suite}/${name}.${extension}`;

/** How an exhibit's graph is named and filed: the case corpus's names, beside its geometry file. */
export const EXHIBIT_NAMING = {identify: CASE_NAMING.identify, pathOf: geometryFile};

const pointList = (points, spell) => list(points, held => point(held, spell));

/** The `node_offsets` line, an absent time as `-`. */
export const nodeOffsetsLine = (times, spell) =>
    `node_offsets ${list(times, time => time === undefined ? '-' : spell(time))}`;

/** The records of a projection's answer: rings, then chains, then degenerate cycles. */
export function projectionLines({rings, chains, cycles}, spell) {
    return [
        ...rings.flatMap(({vertices}, k) => [
            `ring ${k} ${vertices.length}`,
            ...vertices.map(({position, bisector, wall}, i) =>
                `ring_vertex ${k} ${i} ${point(position, spell)} ${bisector} ${wall}`),
        ]),
        ...chains.map(({reason, walls, bisectors, start, end}, c) => `chain ${c} ${reason} ${list(walls, String)} `
            + `${list(bisectors, String)} ${point(start, spell)} ${point(end, spell)}`),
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

/**
 * An answer's lines: `refused <kind>`, `digest <hex>`, or what `valueLines` writes of the value. A top-level answer
 * names itself after the first word.
 */
function answerLines(answer, valueLines, what) {
    const lead = what === undefined ? '' : `${what} `;
    if ('refused' in answer) return [`refused ${lead}${answer.refused}`];
    if ('digest' in answer) return [`digest ${lead}${answer.digest}`];
    return valueLines(answer.value);
}

function policyWords({policy, argument}) {
    const {words, argument: kind} = STRIP_POLICIES[policy];
    return [...words, ...kind === undefined ? [] : [kind === 'whole' ? String(argument) : formatNumber(argument)]]
        .join(' ');
}

const projectionRecord = ({offset, answer}) => [
    `projection ${formatNumber(offset)}`,
    ...answerLines(answer, value => projectionLines(value, formatNumber)),
];

const stripsRecord = ({depth, options, answer, streetCalls, corners}) => [
    `strips ${formatNumber(depth)} ${policyWords(options)}`,
    ...answerLines(answer, strips => [
        streetCallsLine(streetCalls),
        ...stripLines(strips, formatNumber),
        ...corners.map(cornerLine),
    ]),
];

export function formatGeometryCase({nodeOffsets, maxOffset, projections, strips}) {
    return fileText([
        'skeleton_geometry 1',
        ...answerLines(nodeOffsets, times => [nodeOffsetsLine(times, formatNumber)], 'node_offsets'),
        ...answerLines(maxOffset, value => [`max_offset ${formatNumber(value)}`], 'max_offset'),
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
        ...records.map(record => ({path: geometryFile(record.item), text: formatGeometryCase(record)})),
        ...exhibitRecords.map(record => writtenCaseFile(record, EXHIBIT_NAMING)),
    ];
    writeDataSet({files, index: formatGeometryIndex(index)}, directory);
}
