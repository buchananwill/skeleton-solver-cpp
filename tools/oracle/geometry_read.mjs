// The geometry data's files, read (geometry proof section 1's format): a case's file as the record that
// `formatGeometryCase` was given, with a digest where the file holds one, and the index. They share no code with the
// writer but the table of words: they read through the case reader's records, which know nothing of what is written.
import {readProvenance, recordsOf, takeEach} from './format_reader.mjs';
import {CHAIN_REASONS, FORMS, REFUSAL_KINDS, STRIP_POLICIES} from './geometry_words.mjs';

const DIGEST = /^[0-9a-f]{16}$/;
const CORNER_ANSWERS = Object.values(STRIP_POLICIES).flatMap(({answer}) => answer === undefined ? [] : [answer]);
const REASONS = Object.values(CHAIN_REASONS);

/** A word of `allowed`, or a failure that says what it is not. */
const oneOf = (fields, allowed, what) => {
    const word = fields.word();
    return allowed.includes(word) ? word : fields.fail(`no ${what} '${word}'`);
};

const refusalKind = fields => oneOf(fields, REFUSAL_KINDS, 'refusal kind');

function digestWord(fields) {
    const word = fields.word();
    return DIGEST.test(word) ? word : fields.fail(`not a digest: '${word}'`);
}

const readIds = fields => fields.list(fields.whole);
const readPoints = fields => fields.list(fields.point);

function readRing(records, k) {
    const count = records.take('ring', [k], fields => fields.whole());
    return {
        vertices: takeEach(records, 'ring_vertex', count, [k], fields =>
            ({position: fields.point(), bisector: fields.whole(), wall: fields.whole()})),
    };
}

/** The records of a projection's answer, as many of each kind as follow. */
function readProjection(records) {
    const rings = [];
    while (records.nextIs('ring')) rings.push(readRing(records, rings.length));
    const chains = [];
    while (records.nextIs('chain')) {
        chains.push(records.take('chain', [chains.length], fields => ({
            reason: oneOf(fields, REASONS, 'chain reason'),
            walls: readIds(fields),
            bisectors: readIds(fields),
            start: fields.point(),
            end: fields.point(),
        })));
    }
    const cycles = [];
    while (records.nextIs('cycle')) {
        cycles.push(records.take('cycle', [cycles.length], fields =>
            ({bisectors: readIds(fields), segments: fields.whole(), kept: fields.whole()})));
    }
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
    const heads = [];
    while (records.nextIs('strip')) {
        heads.push(records.take('strip', [heads.length], fields =>
            ({walls: readIds(fields), weights: fields.list(fields.number)})));
    }
    const boundaries = takeEach(records, 'strip_boundary', heads.length, [], readPoints);
    const holes = readHoles(records, heads);
    const frontages = takeEach(records, 'strip_frontage', heads.length, [], readPoints);
    return heads.map((head, s) => ({...head, boundary: boundaries[s], holes: holes[s], frontage: frontages[s]}));
}

const readStreetCalls = records => records.take('street_calls', [], fields =>
    Array.from({length: fields.whole()}, () => [fields.whole(), fields.whole()]));

function readCorners(records) {
    const corners = [];
    while (records.nextIs('corner')) {
        corners.push(records.take('corner', [corners.length], fields => ({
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
            answer: oneOf(fields, CORNER_ANSWERS, 'corner answer'),
        })));
    }
    return corners;
}

/** A top-level answer: `refused <what> <kind>`, `digest <what> <hex>`, or the line `what` that `readValue` reads. */
function readTopLevel(records, what, readValue) {
    if (records.nextIs('refused')) return records.take('refused', [what], fields => ({refused: refusalKind(fields)}));
    if (records.nextIs('digest')) return records.take('digest', [what], fields => ({digest: digestWord(fields)}));
    return records.take(what, [], fields => ({value: readValue(fields)}));
}

/** What follows a query's header: its refusal or digest as `{answer}`, or what `readValues` reads of its records. */
function readBody(records, readValues) {
    if (records.nextIs('refused')) {
        return {answer: records.take('refused', [], fields => ({refused: refusalKind(fields)}))};
    }
    if (records.nextIs('digest')) return {answer: records.take('digest', [], fields => ({digest: digestWord(fields)}))};
    return readValues();
}

function readPolicy(fields) {
    const first = fields.word();
    const policy = first === 'corner' ? `corner_${fields.word()}` : first;
    const entry = Object.hasOwn(STRIP_POLICIES, policy) ? STRIP_POLICIES[policy] : undefined;
    if (entry === undefined || entry.words[0] !== first) fields.fail(`no strip policy '${first}'`);
    if (entry.argument === undefined) return {policy};
    return {policy, argument: entry.argument === 'whole' ? fields.whole() : fields.number()};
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
    const nodeOffsets = {answer: readTopLevel(records, 'node_offsets',
        fields => fields.list(() => fields.optional(fields.number)))};
    const maxOffset = {answer: readTopLevel(records, 'max_offset', fields => fields.number())};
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
    const count = records.take('cases', [], fields => fields.whole());
    const cases = Array.from({length: count}, () => records.take('case', [], fields => ({
        suite: fields.caseWord(),
        name: fields.caseWord(),
        form: oneOf(fields, FORMS, 'form'),
    })));
    records.finish();
    return {fractions, cases};
}
