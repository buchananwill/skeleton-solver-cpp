// The geometry data's files, read (geometry proof section 1's format): a case's file as the record that
// `formatGeometryCase` was given, with a digest where the file holds one, and the index. They share no code with the
// writer but the table of words: they read through the case reader's records, which know nothing of what is written.
import {readCases, readProvenance, recordsOf, takeEach, takeEachWhile} from './format_reader.mjs';
import {CHAIN_REASONS, CORNER_POLICIES, FORMS, REFUSAL_KINDS, STRIP_POLICIES} from './geometry_words.mjs';

const CORNER_ANSWERS = CORNER_POLICIES.map(policy => STRIP_POLICIES[policy].answer);

const readIds = fields => fields.list(fields.whole);
const readPoints = fields => fields.list(fields.point);

/** The records of a projection's answer, as many of each kind as follow. */
function readProjection(records) {
    const rings = takeEachWhile(records, 'ring', [], fields => fields.whole(), (count, k) => ({
        vertices: takeEach(records, 'ring_vertex', count, [k], fields =>
            ({position: fields.point(), bisector: fields.whole(), wall: fields.whole()})),
    }));
    const chains = takeEachWhile(records, 'chain', [], fields => ({
        reason: fields.oneOf(CHAIN_REASONS, 'chain reason'),
        walls: readIds(fields),
        bisectors: readIds(fields),
        start: fields.point(),
        end: fields.point(),
    }));
    const cycles = takeEachWhile(records, 'cycle', [], fields =>
        ({bisectors: readIds(fields), segments: fields.whole(), kept: fields.whole()}));
    return {rings, chains, cycles};
}

/** The holes of each strip, from the `strip_hole` records that follow in strip order and then hole order. */
function readHoles(records, strips) {
    const holes = strips.map(() => []);
    let previous = -1;
    while (records.nextIs('strip_hole')) {
        records.take('strip_hole', [], fields => {
            const [s, h] = [fields.whole(), fields.whole()];
            if (s >= strips.length || s < previous || h !== holes[s].length) fields.fail('a hole out of place');
            previous = s;
            holes[s].push(readPoints(fields));
        });
    }
    return holes;
}

function readStrips(records) {
    const heads = takeEachWhile(records, 'strip', [], fields =>
        ({walls: readIds(fields), weights: fields.list(fields.number)}));
    const boundaries = takeEach(records, 'strip_boundary', heads.length, [], readPoints);
    const holes = readHoles(records, heads);
    const frontages = takeEach(records, 'strip_frontage', heads.length, [], readPoints);
    return heads.map((head, s) => ({...head, boundary: boundaries[s], holes: holes[s], frontage: frontages[s]}));
}

const readStreetCalls = records => records.take('street_calls', [], fields =>
    Array.from({length: fields.whole()}, () => [fields.whole(), fields.whole()]));

const readCorners = records => takeEachWhile(records, 'corner', [], fields => ({
    vertex: fields.point(),
    previousWalls: readIds(fields),
    nextWalls: readIds(fields),
    previousFrontage: fields.number(),
    nextFrontage: fields.number(),
    previousWall: fields.number(),
    nextWall: fields.number(),
    angle: fields.number(),
    depth: fields.number(),
    previousStrip: fields.whole(),
    nextStrip: fields.whole(),
    answer: fields.oneOf(CORNER_ANSWERS, 'corner answer'),
}));

/**
 * A `refused` or `digest` line that stands for an answer, whose first values are `lead`, or `undefined` where neither
 * is next. Only an answer that the format writes a digest of has one.
 */
function readMark(records, lead, {digested = true} = {}) {
    if (records.nextIs('refused')) {
        return records.take('refused', lead, fields => ({refused: fields.oneOf(REFUSAL_KINDS, 'refusal kind')}));
    }
    if (digested && records.nextIs('digest')) {
        return records.take('digest', lead, fields => ({digest: fields.hex('a digest')}));
    }
    return undefined;
}

/** A top-level answer: its mark, or the line `what` that `readValue` reads. */
const readTopLevel = (records, what, readValue, held) =>
    readMark(records, [what], held) ?? records.take(what, [], fields => ({value: readValue(fields)}));

/** What follows a query's header: its mark as `{answer}`, or what `readValues` reads of its records. */
function readBody(records, readValues) {
    const answer = readMark(records, []);
    return answer === undefined ? readValues() : {answer};
}

/** The policy whose words come next, and its argument where it takes one. */
function readPolicy(fields) {
    let matching = Object.entries(STRIP_POLICIES);
    const read = [];
    for (;;) {
        read.push(fields.word());
        const at = read.length - 1;
        matching = matching.filter(([, {words}]) => words[at] === read[at]);
        if (matching.length === 0) fields.fail(`no strip policy '${read.join(' ')}'`);
        const found = matching.find(([, {words}]) => words.length === read.length);
        if (found === undefined) continue;
        const [policy, {argument}] = found;
        if (argument === undefined) return {policy};
        return {policy, argument: argument === 'whole' ? fields.whole() : fields.number()};
    }
}

function readProjectionQuery(records) {
    const offset = records.take('projection', [], fields => fields.number());
    return {offset, ...readBody(records, () => ({answer: {value: readProjection(records)}}))};
}

function readStripsQuery(records) {
    const {depth, options} = records.take('strips', [], fields =>
        ({depth: fields.number(), options: readPolicy(fields)}));
    const body = readBody(records, () => {
        const streetCalls = readStreetCalls(records);
        const value = readStrips(records);
        return {answer: {value}, streetCalls, corners: readCorners(records)};
    });
    return {depth, options, streetCalls: [], corners: [], ...body};
}

/**
 * A geometry file as `{nodeOffsets, maxOffset, projections, strips}`, each answer `{value}`, `{digest}` or `{refused}`.
 */
export function parseGeometryCase(text) {
    const records = recordsOf(text);
    records.take('skeleton_geometry', [1], () => {});
    const nodeOffsets = readTopLevel(records, 'node_offsets',
        fields => fields.list(() => fields.optional(fields.number)));
    const maxOffset = readTopLevel(records, 'max_offset', fields => fields.number(), {digested: false});
    const [projections, strips] = [[], []];
    while (records.nextIs('projection')) projections.push(readProjectionQuery(records));
    while (records.nextIs('strips')) strips.push(readStripsQuery(records));
    records.finish();
    return {nodeOffsets, maxOffset, projections, strips};
}

/** The index as `{fractions, cases}`, a case being `{suite, name, form}`. */
export function parseGeometryIndex(text) {
    const records = recordsOf(text);
    records.take('skeleton_geometry_index', [1], () => {});
    readProvenance(records);
    const fractions = records.take('fractions', [], fields => fields.list(fields.number));
    const cases = readCases(records, fields => ({
        suite: fields.caseWord(),
        name: fields.caseWord(),
        form: fields.oneOf(FORMS, 'form'),
    }));
    records.finish();
    return {fractions, cases};
}
